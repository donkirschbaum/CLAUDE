#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace sw;

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    static const std::pair<const char*, const char*> gn[] = { { "a", "A " }, { "b", "B " }, { "noise", "Noise: " }, { "arp", "Arp: " } };
    for (const auto& k : kParams)
    {
        const juce::ParameterID id (k.id, 1); juce::String name (k.name); for (auto& g : gn) if (juce::String (g.first) == k.group && name != "Noise" && name != "Arpeggiator") name = g.second + name;
        if (k.kind == 'c')      l.add (std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (k.info, "|", ""), (int) k.def));
        else if (k.kind == 'b') l.add (std::make_unique<juce::AudioParameterBool> (id, name, k.def > .5f));
        else if (k.kind == 'i') l.add (std::make_unique<juce::AudioParameterInt> (id, name, (int) k.min, (int) k.max, (int) k.def));
        else
        {
            const float a = k.min, b = k.max; const juce::String unit (k.info); juce::NormalisableRange<float> r (a, b);
            if (k.kind == 'e') r = juce::NormalisableRange<float> (a, b, [] (float lo, float hi, float n) { return lo * std::pow (hi / lo, n); }, [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); });
            l.add (std::make_unique<juce::AudioParameterFloat> (id, name, r, k.def, juce::AudioParameterFloatAttributes()
                       .withStringFromValueFunction ([unit] (float v, int) { return unit == "%" ? juce::String (juce::roundToInt (v * 100)) + " %" : juce::String (v, std::abs (v) < 10 ? 2 : 0) + " " + unit; })
                       .withValueFromStringFunction ([unit] (const juce::String& s) { return s.getFloatValue() * (unit == "%" ? .01f : 1.f); })));
        }
    }
    return l;
}

SchwingwerkProcessor::SchwingwerkProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "SCHWINGWERK", layout())
{
    for (int i = 0; i < NP; ++i) { raw[(size_t) i] = apvts.getRawParameterValue (kParams[i].id); par[(size_t) i] = apvts.getParameter (kParams[i].id); }
    setCurrentProgram (0);
}
void SchwingwerkProcessor::setCurrentProgram (int n)
{
    if (n < 0 || n >= NSOUND) return; program = n;
    for (int i = 0; i < NP; ++i) if (i != pvol && i != pbpm) par[(size_t) i]->setValueNotifyingHost (par[(size_t) i]->convertTo0to1 (kSounds[n].v[i]));
    auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("n", juce::String::fromUTF8 (kSounds[n].name)); o->setProperty ("u", false); uiInfo = juce::JSON::toString (v, true); ++stateVersion;
}
void SchwingwerkProcessor::prepareToPlay (double sr, int) { for (int i = 0; i < NP; ++i) engine.P[i] = value (i); engine.prepare (sr); }
bool SchwingwerkProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled(); }

void SchwingwerkProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2) { buf.clear(); return; }
    for (int i = 0; i < NP; ++i) engine.P[i] = value (i);
    bool playing = false; double ppq = 0;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) if (*b > 0) engine.P[pbpm] = (float) *b; if (pos->getIsPlaying()) if (auto p = pos->getPpqPosition()) { playing = true; ppq = *p; } }
    engine.host (playing, ppq); keys.processNextMidiBuffer (midi, 0, n, true);
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const int t = juce::jlimit (at, n, m.samplePosition); if (t > at) { engine.process (L + at, R + at, t - at); at = t; } const auto msg = m.getMessage();
        if (msg.isNoteOn()) engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity()); else if (msg.isNoteOff()) engine.noteOff (msg.getNoteNumber());
        else if (msg.isPitchWheel()) engine.bend = (float) (msg.getPitchWheelValue() - 8192) / 8192.f;
        else if (msg.isAllSoundOff()) engine.panic(); else if (msg.isAllNotesOff()) engine.allOff();
        else if (msg.isControllerOfType (1)) engine.wheel = (float) msg.getControllerValue() / 127.f; else if (msg.isControllerOfType (64)) engine.sustain (msg.getControllerValue() > 63);
    }
    if (n > at) engine.process (L + at, R + at, n - at); midi.clear();
    for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    for (size_t i = 0; i < meter.size(); ++i) meter[i].store (engine.meter[i], std::memory_order_relaxed);
}
void SchwingwerkProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto t = apvts.copyState(); t.setProperty ("info", uiInfo, nullptr); t.setProperty ("program", program, nullptr); t.setProperty ("w", editorW, nullptr); t.setProperty ("h", editorH, nullptr); if (auto x = t.createXml()) copyXmlToBinary (*x, d);
}
void SchwingwerkProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; const auto t = juce::ValueTree::fromXml (*x); apvts.replaceState (t);
    uiInfo = t["info"].toString(); program = juce::jlimit (0, NSOUND - 1, (int) t.getProperty ("program", 0)); editorW = juce::jlimit (760, 2400, (int) t.getProperty ("w", 1180)); editorH = juce::jlimit (560, 1600, (int) t.getProperty ("h", 870)); ++stateVersion;
}
juce::AudioProcessorEditor* SchwingwerkProcessor::createEditor() { return new SchwingwerkEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SchwingwerkProcessor(); }
