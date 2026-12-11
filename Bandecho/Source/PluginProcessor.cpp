#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
using APF = juce::AudioParameterFloat;
using NR = juce::NormalisableRange<float>;

juce::AudioParameterFloatAttributes pct()
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; });
}
juce::AudioParameterFloatAttributes bip()
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int) { auto db = v * 12.0f; return (db >= 0 ? "+" : "") + juce::String (db, 1) + " dB"; });
}
juce::AudioParameterFloatAttributes dbAttr()
{
    return juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (
        [] (float v, int) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; });
}

struct Preset
{
    const char* name;
    float input, rate, intensity, echo, reverb, bass, treble, wow, age, spread, dry;
    int mode;
};

// Werks-Presets (Eingang, Rate, Intensity, Echo, Hall, Bass, Höhen, Wow, Alter, Spread, Dry, Mode)
const Preset presets[] = {
    { "Init – klassisch",       0.0f, 0.45f, 0.45f, 0.60f, 0.35f,  0.0f,  0.0f, 0.30f, 0.30f, 0.35f, 1.0f, 11 },
    { "Slapback Vocal",         0.0f, 0.85f, 0.10f, 0.55f, 0.00f, -0.2f,  0.1f, 0.15f, 0.15f, 0.00f, 1.0f, 1 },
    { "Dub Delay",              2.0f, 0.30f, 0.68f, 0.70f, 0.30f,  0.2f, -0.3f, 0.35f, 0.45f, 0.50f, 1.0f, 9 },
    { "Dub Siren (am Limit)",   3.0f, 0.40f, 0.86f, 0.65f, 0.25f,  0.1f, -0.1f, 0.40f, 0.40f, 0.40f, 1.0f, 4 },
    { "Galopp (1+3)",           0.0f, 0.55f, 0.40f, 0.60f, 0.20f,  0.0f,  0.0f, 0.25f, 0.30f, 0.60f, 1.0f, 10 },
    { "Wolke aus Köpfen",       0.0f, 0.20f, 0.55f, 0.65f, 0.55f,  0.0f, -0.2f, 0.30f, 0.35f, 0.70f, 1.0f, 11 },
    { "Nur Federhall",          0.0f, 0.50f, 0.00f, 0.00f, 0.60f,  0.0f,  0.1f, 0.10f, 0.20f, 0.00f, 1.0f, 12 },
    { "Altes Band, leiernd",    4.0f, 0.35f, 0.50f, 0.60f, 0.30f,  0.1f, -0.4f, 0.85f, 0.90f, 0.30f, 1.0f, 8 },
    { "Send (nur Effekt)",      0.0f, 0.45f, 0.45f, 0.70f, 0.40f,  0.0f,  0.0f, 0.30f, 0.30f, 0.35f, 0.0f, 11 },
};
constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));
} // namespace

const juce::StringArray BandechoProcessor::syncDivNames { "1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4" };

float BandechoProcessor::syncDivBeats (int i)
{
    static const float beats[] = { 0.125f, 1.0f / 6.0f, 0.25f, 1.0f / 3.0f, 0.375f, 0.5f, 2.0f / 3.0f, 0.75f, 1.0f };
    return beats[juce::jlimit (0, 8, i)];
}

juce::AudioProcessorValueTreeState::ParameterLayout BandechoProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto id = [] (const char* s) { return juce::ParameterID { s, 1 }; };

    juce::StringArray modes;
    for (int i = 1; i <= be::kNumModes; ++i) modes.add (juce::String (i));

    p.push_back (std::make_unique<APF> (id ("input"), "Input", NR (-24.0f, 18.0f, 0.1f), 0.0f, dbAttr()));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (id ("mode"), "Mode", modes, 10));
    p.push_back (std::make_unique<APF> (id ("rate"), "Repeat Rate", NR (0.0f, 1.0f), 0.45f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) {
            return juce::String (juce::roundToInt (175.0f * std::pow (55.0f / 175.0f, v))) + " ms"; })));
    p.push_back (std::make_unique<APF> (id ("intensity"), "Intensity", NR (0.0f, 1.0f), 0.45f, pct()));
    p.push_back (std::make_unique<APF> (id ("echo"), "Echo Volume", NR (0.0f, 1.0f), 0.6f, pct()));
    p.push_back (std::make_unique<APF> (id ("reverb"), "Reverb Volume", NR (0.0f, 1.0f), 0.35f, pct()));
    p.push_back (std::make_unique<APF> (id ("bass"), "Bass", NR (-1.0f, 1.0f), 0.0f, bip()));
    p.push_back (std::make_unique<APF> (id ("treble"), "Treble", NR (-1.0f, 1.0f), 0.0f, bip()));
    p.push_back (std::make_unique<APF> (id ("wow"), "Wow & Flutter", NR (0.0f, 1.0f), 0.3f, pct()));
    p.push_back (std::make_unique<APF> (id ("age"), "Tape Age", NR (0.0f, 1.0f), 0.3f, pct()));
    p.push_back (std::make_unique<APF> (id ("spread"), "Stereo Spread", NR (0.0f, 1.0f), 0.35f, pct()));
    p.push_back (std::make_unique<APF> (id ("dry"), "Dry", NR (0.0f, 1.0f), 1.0f, pct()));
    p.push_back (std::make_unique<APF> (id ("output"), "Output", NR (-24.0f, 12.0f, 0.1f), 0.0f, dbAttr()));
    p.push_back (std::make_unique<juce::AudioParameterBool> (id ("sync"), "Tempo Sync", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (id ("syncdiv"), "Sync Division", syncDivNames, 2));
    return { p.begin(), p.end() };
}

BandechoProcessor::BandechoProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BANDECHO", createLayout())
{
    raw.input = apvts.getRawParameterValue ("input");
    raw.mode = apvts.getRawParameterValue ("mode");
    raw.rate = apvts.getRawParameterValue ("rate");
    raw.intensity = apvts.getRawParameterValue ("intensity");
    raw.echo = apvts.getRawParameterValue ("echo");
    raw.reverb = apvts.getRawParameterValue ("reverb");
    raw.bass = apvts.getRawParameterValue ("bass");
    raw.treble = apvts.getRawParameterValue ("treble");
    raw.wow = apvts.getRawParameterValue ("wow");
    raw.age = apvts.getRawParameterValue ("age");
    raw.spread = apvts.getRawParameterValue ("spread");
    raw.dry = apvts.getRawParameterValue ("dry");
    raw.output = apvts.getRawParameterValue ("output");
    raw.sync = apvts.getRawParameterValue ("sync");
    raw.syncDiv = apvts.getRawParameterValue ("syncdiv");
}

bool BandechoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo()) return false;
    return true;
}

be::Params BandechoProcessor::readParams() const
{
    be::Params p;
    p.inputDb = raw.input->load();
    p.mode = (int) raw.mode->load() + 1;
    p.rate = raw.rate->load();
    p.intensity = raw.intensity->load();
    p.echo = raw.echo->load();
    p.reverb = raw.reverb->load();
    p.bass = raw.bass->load();
    p.treble = raw.treble->load();
    p.wow = raw.wow->load();
    p.age = raw.age->load();
    p.spread = raw.spread->load();
    p.dry = raw.dry->load();
    p.outputDb = raw.output->load();
    p.sync = raw.sync->load() > 0.5f;
    p.syncMs = (float) (60000.0 / hostBpm) * syncDivBeats ((int) raw.syncDiv->load());
    return p;
}

void BandechoProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);
    engine.setParams (readParams());
    engine.snapToTargets();
    monoScratch.setSize (2, juce::jmax (1, samplesPerBlock), false, true, true);
}

void BandechoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0 && *bpm < 400.0) hostBpm = *bpm;

    engine.setParams (readParams());

    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();
    for (int c = inCh; c < outCh; ++c) buffer.clear (c, 0, n);

    if (monoScratch.getNumSamples() < n) monoScratch.setSize (2, n, false, true, true);

    float* l = buffer.getWritePointer (0);
    if (outCh >= 2)
    {
        float* r = buffer.getWritePointer (1);
        if (inCh < 2) std::copy (l, l + n, r); // Mono-Eingang auf beide Seiten
        engine.process (l, r, l, r, n);
    }
    else
    {
        float* r = monoScratch.getWritePointer (0);
        std::copy (l, l + n, r);
        float* tmp = monoScratch.getWritePointer (1);
        engine.process (l, r, l, tmp, n);
        for (int i = 0; i < n; ++i) l[i] = 0.5f * (l[i] + tmp[i]);
    }

    vu.store (engine.getVu());
    delayMs.store (engine.getBaseDelayMs());
    activeMode.store ((int) raw.mode->load() + 1);
}

int BandechoProcessor::getNumPrograms() { return numPresets; }

const juce::String BandechoProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, numPresets) ? juce::String::fromUTF8 (presets[i].name) : juce::String();
}

void BandechoProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, numPresets)) return;
    currentProgram = i;
    const auto& pr = presets[i];
    auto set = [this] (const char* pid, float v) {
        if (auto* p = apvts.getParameter (pid)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    set ("input", pr.input); set ("rate", pr.rate); set ("intensity", pr.intensity);
    set ("echo", pr.echo); set ("reverb", pr.reverb); set ("bass", pr.bass); set ("treble", pr.treble);
    set ("wow", pr.wow); set ("age", pr.age); set ("spread", pr.spread); set ("dry", pr.dry);
    set ("mode", (float) (pr.mode - 1)); set ("output", 0.0f); set ("sync", 0.0f);
}

void BandechoProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void BandechoProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) vt.getProperty ("program", 0);
            apvts.replaceState (vt);
        }
}

juce::AudioProcessorEditor* BandechoProcessor::createEditor() { return new BandechoEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BandechoProcessor(); }
