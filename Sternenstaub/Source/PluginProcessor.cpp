#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace stern;

juce::AudioProcessorValueTreeState::ParameterLayout SternProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& d = params()[(size_t) i];
        const auto name = juce::String (juce::CharPointer_UTF8 (d.name));
        const juce::ParameterID pid { d.id, 1 };
        if (d.choices != nullptr)
        {
            out.add (std::make_unique<juce::AudioParameterChoice> (pid, name,
                     juce::StringArray::fromTokens (juce::String (juce::CharPointer_UTF8 (d.choices)), "|", ""), (int) d.def));
            continue;
        }
        juce::NormalisableRange<float> r (d.lo, d.hi);
        if (i == size) r.setSkewForCentre (200.0f);

        std::function<juce::String (float, int)> text;
        if (i == size)                      text = [] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; };
        else if (i == pitch)                text = [] (float v, int) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " HT"; };
        else if (i == output)               text = [] (float v, int) { return juce::String (v, 1) + " dB"; };
        else                                text = [] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; };

        std::function<float (const juce::String&)> parse;
        if (i == size || i == pitch || i == output) parse = [] (const juce::String& s) { return s.getFloatValue(); };
        else                                        parse = [] (const juce::String& s) { return s.getFloatValue() / 100.0f; };

        out.add (std::make_unique<juce::AudioParameterFloat> (pid, name, r, d.def,
                 juce::AudioParameterFloatAttributes().withStringFromValueFunction (text).withValueFromStringFunction (parse)));
    }
    return out;
}

SternProcessor::SternProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STERNENSTAUB", createLayout())
{
    for (int i = 0; i < kNumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue (params()[(size_t) i].id);
    engine.prepare (48000);
}

void SternProcessor::prepareToPlay (double sampleRate, int) { engine.prepare (sampleRate); }

bool SternProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() && (in == out || in == juce::AudioChannelSet::mono());
}

void SternProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2) return;
    if (getTotalNumInputChannels() == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    double bpm = 120.0, ppq = -1.0;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (pos->getIsPlaying())
                if (auto q = pos->getPpqPosition()) ppq = juce::jmax (0.0, *q);
        }

    for (int i = 0; i < kNumParams; ++i) engine.v[(size_t) i] = raw[(size_t) i]->load();
    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, bpm, ppq);

    const juce::SpinLock::ScopedTryLockType lock (sparkLock);
    if (lock.isLocked()) engine.sparks (sparkCopy);
}

void SternProcessor::copySparks (std::array<Spark, kMaxVoices>& out)
{
    const juce::SpinLock::ScopedLockType lock (sparkLock);
    out = sparkCopy;
}

void SternProcessor::setValue (int id, float plain)
{
    auto* p = apvts.getParameter (params()[(size_t) id].id);
    p->setValueNotifyingHost (p->convertTo0to1 (plain));
}

void SternProcessor::releasePad()
{
    setValue (padTouch, 0.0f);
}

void SternProcessor::setCurrentProgram (int i)
{
    if (i < 0 || i >= kNumPresets) return;
    program = i;
    userPreset.clear();
    const auto values = presetValues (kPresets[i]);
    for (int k = 0; k < kNumParams; ++k)
        if (k != output) setValue (k, values[(size_t) k]);
}

const juce::String SternProcessor::getProgramName (int i)
{
    if (i < 0 || i >= kNumPresets) return {};
    return juce::String (juce::CharPointer_UTF8 (kPresets[i].name));
}

void SternProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", program, nullptr);
    state.setProperty ("userPreset", userPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void SternProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            program = juce::jlimit (0, kNumPresets - 1, (int) state.getProperty ("program", 0));
            userPreset = state.getProperty ("userPreset", "").toString();
            apvts.replaceState (state);
            releasePad();
        }
}

juce::File SternProcessor::userPresetFolder()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("Sternenstaub").getChildFile ("Presets");
}

bool SternProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    const auto folder = userPresetFolder();
    if (! folder.createDirectory()) return false;
    auto xml = apvts.copyState().createXml();
    if (xml == nullptr || ! xml->writeTo (folder.getChildFile (clean + ".sternpreset"))) return false;
    userPreset = clean;
    return true;
}

bool SternProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    releasePad();
    userPreset = file.getFileNameWithoutExtension();
    return true;
}

juce::AudioProcessorEditor* SternProcessor::createEditor() { return new SternEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SternProcessor(); }
