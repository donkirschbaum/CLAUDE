#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace pw;

juce::AudioProcessorValueTreeState::ParameterLayout PulswerkProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;
    for (auto& d : params())
    {
        const juce::ParameterID pid { juce::String (d.id), 1 };
        if (d.choices != nullptr)
        {
            out.add (std::make_unique<juce::AudioParameterChoice> (pid, U (d.name),
                     juce::StringArray::fromTokens (U (d.choices), "|", ""), (int) d.def));
            continue;
        }
        juce::NormalisableRange<float> r (d.lo, d.hi);
        if (juce::String (d.id).contains ("len")) r.interval = 1.0f;
        out.add (std::make_unique<juce::AudioParameterFloat> (pid, U (d.name), r, d.def,
                 juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                 { return juce::String (v, std::abs (v) >= 10 || v == std::floor (v) ? 0 : 2); })));
    }
    return out;
}

PulswerkProcessor::PulswerkProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PULSWERK", createLayout())
{
    for (int i = 0; i < kNumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue (juce::String (params()[(size_t) i].id));
    engine.prepare (48000);
    setCurrentProgram (0);
}

bool PulswerkProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() && (in == out || in == juce::AudioChannelSet::mono());
}

void PulswerkProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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

void PulswerkProcessor::setValue (int id, float plain)
{
    auto* p = apvts.getParameter (juce::String (params()[(size_t) id].id));
    p->setValueNotifyingHost (p->convertTo0to1 (plain));
}

void PulswerkProcessor::setCurrentProgram (int i)
{
    if (i < 0 || i >= kPresets) return;
    program = i; userName.clear();
    const auto d = std::make_unique<PresetData> (makePreset (i));
    for (int k = 0; k < kNumParams; ++k) setValue (k, d->p[(size_t) k]);
    applyPatterns (engine, *d);
    engine.resetOrder();
}

void PulswerkProcessor::resetToInit()
{
    for (int k = 0; k < kNumParams; ++k) setValue (k, params()[(size_t) k].def);
    for (auto& l : engine.pat) for (auto& y : l) y.clear();
    engine.resetOrder();
    userName = "Init";
}

void PulswerkProcessor::step (int delta)
{
    if (! isUserPreset()) { setCurrentProgram ((program + delta + kPresets) % kPresets); return; }
    const auto files = Library::files();
    if (files.isEmpty()) { setCurrentProgram (program); return; }
    int at = 0;
    for (int i = 0; i < files.size(); ++i) if (files[i].getFileNameWithoutExtension() == userName) at = i;
    loadFile (files[(at + delta + files.size()) % files.size()]);
}

void PulswerkProcessor::moveLane (int lane, int delta)
{
    for (int i = 0; i < kLanes; ++i)
        if (engine.order[(size_t) i] == lane)
        {
            const int j = i + delta;
            if (j < 0 || j >= kLanes) return;
            const int other = engine.order[(size_t) j];
            engine.order[(size_t) j] = lane; engine.order[(size_t) i] = other;
            return;
        }
}

void PulswerkProcessor::randomise()
{
    auto& r = juce::Random::getSystemRandom();
    const int keep = program;
    setCurrentProgram (r.nextInt (kPresets));
    program = keep; userName = "Zufall";
    for (int l = 0; l < kLanes; ++l)
    {
        auto& pt = engine.pat[(size_t) l][0];
        for (int i = 0; i < kSteps; ++i)
            if (r.nextFloat() < 0.25f) { const bool hit = r.nextFloat() < 0.6f; pt.v[(size_t) i] = hit ? 0.4f + 0.6f * r.nextFloat() : 0.0f; pt.s[(size_t) i] = r.nextInt (kShapes); }
    }
}

std::unique_ptr<juce::XmlElement> PulswerkProcessor::stateXml()
{
    auto xml = apvts.copyState().createXml();
    xml->setAttribute ("program", program);
    xml->setAttribute ("userName", userName);
    juce::StringArray o;
    for (auto& x : engine.order) o.add (juce::String (x.load()));
    xml->setAttribute ("order", o.joinIntoString (","));
    auto* pats = xml->createNewChildElement ("PATTERNS");
    for (int l = 0; l < kLanes; ++l)
        for (int y = 0; y < kLayers; ++y)
        {
            juce::StringArray steps;
            for (int i = 0; i < kSteps; ++i)
                steps.add (juce::String (engine.pat[(size_t) l][(size_t) y].v[(size_t) i].load(), 3) + ":" + juce::String (engine.pat[(size_t) l][(size_t) y].s[(size_t) i].load()));
            auto* e = pats->createNewChildElement ("P");
            e->setAttribute ("lane", l); e->setAttribute ("layer", y);
            e->setAttribute ("steps", steps.joinIntoString (" "));
        }
    return xml;
}

bool PulswerkProcessor::applyXml (const juce::XmlElement& in)
{
    if (! in.hasTagName (apvts.state.getType())) return false;
    juce::XmlElement xml (in);
    program = juce::jlimit (0, kPresets - 1, xml.getIntAttribute ("program"));
    userName = xml.getStringAttribute ("userName");

    const auto o = juce::StringArray::fromTokens (xml.getStringAttribute ("order"), ",", "");
    engine.resetOrder();
    if (o.size() == kLanes)
    {
        int seen = 0;
        for (auto& s : o) seen |= 1 << juce::jlimit (0, kLanes - 1, s.getIntValue());
        if (seen == (1 << kLanes) - 1)
            for (int i = 0; i < kLanes; ++i) engine.order[(size_t) i] = o[i].getIntValue();
    }
    for (auto& l : engine.pat) for (auto& y : l) y.clear();
    if (auto* pats = xml.getChildByName ("PATTERNS"))
    {
        for (auto* e : pats->getChildIterator())
        {
            auto& pt = engine.pat[(size_t) juce::jlimit (0, kLanes - 1, e->getIntAttribute ("lane"))][(size_t) juce::jlimit (0, kLayers - 1, e->getIntAttribute ("layer"))];
            const auto steps = juce::StringArray::fromTokens (e->getStringAttribute ("steps"), " ", "");
            for (int i = 0; i < juce::jmin (kSteps, steps.size()); ++i)
            {
                pt.v[(size_t) i] = juce::jlimit (0.0f, 1.0f, steps[i].upToFirstOccurrenceOf (":", false, false).getFloatValue());
                pt.s[(size_t) i] = juce::jlimit (0, (int) kShapes - 1, steps[i].fromFirstOccurrenceOf (":", false, false).getIntValue());
            }
        }
        xml.removeChildElement (pats, true);
    }
    apvts.replaceState (juce::ValueTree::fromXml (xml));
    return true;
}

bool PulswerkProcessor::saveFile (const juce::File& f)
{
    const auto before = userName;
    userName = f.getFileNameWithoutExtension();
    f.getParentDirectory().createDirectory();
    if (stateXml()->writeTo (f)) return true;
    userName = before;
    return false;
}

bool PulswerkProcessor::loadFile (const juce::File& f)
{
    auto xml = juce::parseXML (f);
    if (xml == nullptr || ! applyXml (*xml)) return false;
    userName = f.getFileNameWithoutExtension();
    return true;
}

void PulswerkProcessor::getStateInformation (juce::MemoryBlock& dest) { copyXmlToBinary (*stateXml(), dest); }
void PulswerkProcessor::setStateInformation (const void* data, int size) { if (auto xml = getXmlFromBinary (data, size)) applyXml (*xml); }

juce::AudioProcessorEditor* PulswerkProcessor::createEditor() { return new PulswerkEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PulswerkProcessor(); }
