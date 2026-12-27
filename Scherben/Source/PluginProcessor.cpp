#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace scherben;

juce::AudioProcessorValueTreeState::ParameterLayout ScherbenProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;
    for (auto& d : params())
    {
        if (d.choices != nullptr)
        {
            out.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { d.id, 1 }, d.name,
                     juce::StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
            continue;
        }
        const juce::String id (d.id);
        juce::NormalisableRange<float> r (d.lo, d.hi);
        if (d.mid > 0) r.setSkewForCentre (d.mid);
        if (id == "pa" || id == "pb" || id == "pc") r.interval = 0.01f;
        out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 1 }, d.name, r, d.def,
                 juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                 { return juce::String (v, std::abs (v) >= 100 ? 0 : std::abs (v) >= 10 ? 1 : 2); })));
    }
    return out;
}

ScherbenProcessor::ScherbenProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SCHERBEN", createLayout())
{
    for (int i = 0; i < kNumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue (params()[(size_t) i].id);
    engine.prepare (48000);
}

bool ScherbenProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() && (in == out || in == juce::AudioChannelSet::mono());
}

void ScherbenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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
    pull();
    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, bpm, ppq);
}

void ScherbenProcessor::setValue (int id, float plain)
{
    auto* p = apvts.getParameter (params()[(size_t) id].id);
    p->setValueNotifyingHost (p->convertTo0to1 (plain));
}

void ScherbenProcessor::setCurrentProgram (int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i;
    for (int k = 0; k < kNumParams; ++k) setValue (k, params()[(size_t) k].def);
    for (auto& v : presets()[(size_t) i].values) setValue (v.first, v.second);
}

void ScherbenProcessor::randomise()
{
    auto& r = juce::Random::getSystemRandom();
    auto f = [&] (int id, float lo, float hi) { setValue (id, lo + r.nextFloat() * (hi - lo)); };
    f (scherben::size, 30, 500); f (rate, 6, 45); f (offset, 0, 1); f (spray, 0, 0.8f); f (jitter, 0, 0.8f);
    f (stereo, 0.2f, 1); f (reverse, 0, r.nextBool() ? 0.0f : 0.8f); f (shape, 0.2f, 0.8f); f (tilt, -0.6f, 0.6f);
    f (padx, 0, 1); f (pady, 0, 1); f (feedback, 0, 0.5f); f (rsend, 0, 0.5f); f (dsend, 0, 0.4f); f (chain, 0.3f, 1);
    static const float notes[] = { -12, -5, 0, 0, 3, 4, 7, 12 };
    for (int id : { pa, pb, pc }) setValue (id, notes[r.nextInt (8)]);
    for (int base : { (int) fx1type, (int) fx2type })
    {
        setValue (base, (float) r.nextInt (9));
        f (base + 1, 0.1f, 0.8f); f (base + 2, 0.1f, 0.7f); f (base + 3, 0, 1); f (base + 4, 0.2f, 0.8f);
    }
}

void ScherbenProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", program, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void ScherbenProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            program = juce::jlimit (0, getNumPrograms() - 1, (int) apvts.state.getProperty ("program", 0));
        }
}

juce::AudioProcessorEditor* ScherbenProcessor::createEditor() { return new ScherbenEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ScherbenProcessor(); }
