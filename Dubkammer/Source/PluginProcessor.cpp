#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace dub;

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& k : kParams)
    {
        const juce::ParameterID id (k.id, 1);
        static const std::pair<const char*, const char*> gn[] = { { "osc1", "Osz 1" }, { "osc2", "Osz 2" }, { "mix", "Mischung" }, { "filter", "Filter" }, { "fenv", "Filter-Hülle" }, { "aenv", "Lautstärke-Hülle" }, { "lfo1", "LFO 1" }, { "lfo2", "LFO 2" }, { "chord", "Akkord" }, { "drive", "Drive" }, { "phaser", "Phaser" }, { "chorus", "Chorus" }, { "reverse", "Reverse" }, { "echo", "Space Echo" }, { "tape", "Tape Delay" }, { "reverb", "Hall" }, { "pan", "Auto-Pan" }, { "pump", "Pump" }, { "lofi", "Lo-Fi" }, { "out", "Ausgang" }, { "seq", "Sequencer" }, { "global", "" } };
        juce::String name = juce::String::fromUTF8 (k.name);
        for (auto& g : gn) if (juce::String (g.first) == k.group) { const auto t = juce::String::fromUTF8 (g.second); if (t.isNotEmpty() && t != name) name = t + ": " + name; }
        if (k.kind == 'c')      l.add (std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (juce::String::fromUTF8 (k.info), "|", ""), (int) k.def));
        else if (k.kind == 'b') l.add (std::make_unique<juce::AudioParameterBool> (id, name, k.def > .5f));
        else if (k.kind == 'i') l.add (std::make_unique<juce::AudioParameterInt> (id, name, (int) k.min, (int) k.max, (int) k.def));
        else
        {
            const float a = k.min, b = k.max; const juce::String unit (k.info);
            juce::NormalisableRange<float> r (a, b);
            if (k.kind == 'e') r = juce::NormalisableRange<float> (a, b, [] (float lo, float hi, float n) { return lo * std::pow (hi / lo, n); }, [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); });
            l.add (std::make_unique<juce::AudioParameterFloat> (id, name, r, k.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([unit] (float v, int) { return unit == "%" ? juce::String (juce::roundToInt (v * 100)) + " %" : juce::String (v, v < 10 ? 2 : 0) + " " + unit; })
                       .withValueFromStringFunction ([unit] (const juce::String& s) { return s.getFloatValue() * (unit == "%" ? .01f : 1.f); })));
        }
    }
    return l;
}

DubkammerProcessor::DubkammerProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "DUBKAMMER", layout())
{
    for (int i = 0; i < NP; ++i) { raw[(size_t) i] = apvts.getRawParameterValue (kParams[i].id); par[(size_t) i] = apvts.getParameter (kParams[i].id); }
    meter[2] = -1.f;
    // Startklang: erstes Preset mit seiner Sequenz
    const auto& s = kSounds[0]; const auto& q = kSeqs[0];
    for (int k = 0; k < s.n; ++k) par[(size_t) s.set[k].p]->setValueNotifyingHost (par[(size_t) s.set[k].p]->convertTo0to1 (s.set[k].v));
    for (int k = 0; k < NSEQP; ++k) par[(size_t) (SEQ0 + k)]->setValueNotifyingHost (par[(size_t) (SEQ0 + k)]->convertTo0to1 (q.p[k]));
    for (int i = 0; i < MAXSTEP; ++i) for (int f = 0; f < STEPF; ++f) steps[i][f] = i < (int) q.p[1] ? q.s[i].v[f] : (f == 2 ? -1.f : f == 3 || f == 4 ? .8f : f == 7 ? 1.f : 0.f);
}

void DubkammerProcessor::prepareToPlay (double sr, int) { for (int i = 0; i < NP; ++i) engine.P[i] = value (i); engine.prepare (sr); dirty = true; }
bool DubkammerProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled(); }

void DubkammerProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2) { buf.clear(); return; }
    for (int i = 0; i < NP; ++i) engine.P[i] = value (i);
    if (dirty.load()) { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { std::memcpy (engine.step, steps, sizeof steps); dirty = false; } }
    bool playing = false; double ppq = 0;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) if (*b > 0) engine.P[pbpm] = (float) *b; if (pos->getIsPlaying()) if (auto p = pos->getPpqPosition()) { playing = true; ppq = *p; } }
    engine.host (playing, ppq); keys.processNextMidiBuffer (midi, 0, n, true);
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const int t = juce::jlimit (at, n, m.samplePosition); if (t > at) { engine.process (L + at, R + at, t - at); at = t; }
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity()); else if (msg.isNoteOff()) engine.noteOff (msg.getNoteNumber()); else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allOff();
    }
    if (n > at) engine.process (L + at, R + at, n - at); midi.clear();
    for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    for (size_t i = 0; i < meter.size(); ++i) meter[i].store (engine.meter[i], std::memory_order_relaxed);
    for (size_t w = 0; w < 4; ++w) { juce::uint32 b = 0; for (size_t i = 0; i < 32; ++i) if (engine.lit[w * 32 + i]) b |= 1u << i; lit[w].store (b, std::memory_order_relaxed); }
}

void DubkammerProcessor::setStep (int s, int f, float v) { if (s < 0 || s >= MAXSTEP || f < 0 || f >= STEPF || ! std::isfinite (v)) return; const juce::SpinLock::ScopedLockType l (lock); steps[s][f] = v; dirty = true; }
void DubkammerProcessor::setSteps (const float (&a)[MAXSTEP][STEPF]) { const juce::SpinLock::ScopedLockType l (lock); std::memcpy (steps, a, sizeof steps); dirty = true; }
void DubkammerProcessor::getSteps (float (&a)[MAXSTEP][STEPF]) const { const juce::SpinLock::ScopedLockType l (lock); std::memcpy (a, steps, sizeof steps); }

void DubkammerProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto t = apvts.copyState(); float a[MAXSTEP][STEPF]; getSteps (a); juce::StringArray s; for (auto& r : a) for (float v : r) s.add (juce::String (v, 3));
    t.setProperty ("steps", s.joinIntoString (" "), nullptr); t.setProperty ("info", uiInfo, nullptr); t.setProperty ("w", editorW, nullptr); t.setProperty ("h", editorH, nullptr);
    if (auto x = t.createXml()) copyXmlToBinary (*x, d);
}
void DubkammerProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; const auto t = juce::ValueTree::fromXml (*x);
    apvts.replaceState (t); const auto s = juce::StringArray::fromTokens (t["steps"].toString(), " ", "");
    if (s.size() == MAXSTEP * STEPF) { float a[MAXSTEP][STEPF]; for (int i = 0; i < s.size(); ++i) a[i / STEPF][i % STEPF] = s[i].getFloatValue(); setSteps (a); }
    uiInfo = t["info"].toString(); editorW = juce::jlimit (760, 2400, (int) t.getProperty ("w", 1180)); editorH = juce::jlimit (560, 1600, (int) t.getProperty ("h", 870)); ++stateVersion;
}
juce::AudioProcessorEditor* DubkammerProcessor::createEditor() { return new DubkammerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DubkammerProcessor(); }
