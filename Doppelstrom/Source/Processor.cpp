#include "Processor.h"
#include "Editor.h"
#include <map>

namespace
{
using namespace juce;
using P = AudioParameterFloat;

NormalisableRange<float> expRange (float lo, float hi)
{
    return { lo, hi,
             [] (float a, float b, float t) { return a * std::pow (b / a, t); },
             [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); },
             [] (float a, float b, float v) { return jlimit (a, b, v); } };
}

AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    const auto pct = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + " %"; })
        .withValueFromStringFunction ([] (const String& s) { return s.getFloatValue() / 100.0f; });
    const auto db = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; });
    const auto hz = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return v >= 1000 ? String (v / 1000, 2) + " kHz" : String (v, v < 30 ? 2 : 0) + " Hz"; })
        .withValueFromStringFunction ([] (const String& s) { return s.getFloatValue() * (s.containsIgnoreCase ("k") ? 1000.0f : 1.0f); });
    auto add = [&l] (const char* id, const char* name, NormalisableRange<float> r, float def, const AudioParameterFloatAttributes& a)
    { l.add (std::make_unique<P> (ParameterID { id, 1 }, name, r, def, a)); };
    const NormalisableRange<float> uni { 0.0f, 1.0f }, bi { -1.0f, 1.0f };

    add ("gain", "Drive", { -12.0f, 36.0f }, 0.0f, db);
    add ("lfo", "LFO Amount", bi, 0.0f, pct);
    add ("rate", "LFO Rate", expRange (0.15f, 22.0f), 1.0f, hz);
    add ("cutA", "Cutoff A", expRange (20.0f, 18000.0f), 1200.0f, hz);
    add ("cutB", "Cutoff B", expRange (20.0f, 18000.0f), 1800.0f, hz);
    add ("resA", "Resonance A", bi, 0.3f, pct);     add ("resB", "Resonance B", bi, 0.3f, pct);
    add ("envA", "Mod Depth A", bi, 0.0f, pct);     add ("envB", "Mod Depth B", bi, 0.0f, pct);
    add ("dinA", "Delay In A", bi, 0.4f, pct);      add ("dinB", "Delay In B", bi, 0.4f, pct);
    add ("dfbA", "Delay Feedback A", uni, 0.3f, pct); add ("dfbB", "Delay Feedback B", uni, 0.3f, pct);
    add ("crossBA", "Cross B to A", bi, 0.0f, pct); add ("crossAB", "Cross A to B", bi, 0.0f, pct);
    add ("fmBA", "FM B to A", uni, 0.0f, pct);      add ("fmAB", "FM A to B", uni, 0.0f, pct);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "prog", 1 }, "Delay Program",
        StringArray { "Chorus + Reverb", "Flanger + Reverb", "Pipes 4", "Pipes 6", "Twin Delay", "Long + Short", "Reverb Small", "Reverb Large" }, 4));
    add ("p1", "Para 1", uni, 0.8f, pct);           add ("p2", "Para 2", uni, 0.86f, pct);
    add ("mix", "Mix", uni, 1.0f, pct);             add ("out", "Output", { -36.0f, 12.0f }, 0.0f, db);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "safe", 1 }, "Safety Limiter", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    // Added in 1.1: version hint 2 keeps the order of existing Audio Unit parameters.
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "lsync", 2 }, "LFO Sync", false));
    StringArray divisions; for (auto& d : ds::lfoDivisions) divisions.add (d.name);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "ldiv", 2 }, "LFO Note", divisions, 8));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "dsync", 2 }, "Delay Sync", false));
    return l;
}

struct Preset { const char* name; std::map<String, float> v; };
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list {
        { "Init", {} },
        { "Ping Currents", { { "crossBA", .25f }, { "crossAB", .25f }, { "p1", .82f }, { "p2", .9f }, { "dfbA", .6f }, { "dfbB", .6f }, { "cutA", 2200 }, { "cutB", 3400 } } },
        { "Dub Tide", { { "prog", 5 }, { "p1", .9f }, { "p2", .75f }, { "dfbA", .85f }, { "dfbB", .4f }, { "cutA", 700 }, { "cutB", 1600 }, { "resA", .55f }, { "crossAB", .4f }, { "lfo", .3f }, { "rate", .2f }, { "envA", .4f }, { "envB", -.4f } } },
        { "Copper Pipes", { { "prog", 2 }, { "p1", .62f }, { "p2", .48f }, { "dinA", .7f }, { "dinB", -.7f }, { "dfbA", .35f }, { "dfbB", .35f }, { "cutA", 4200 }, { "cutB", 5200 }, { "lfo", .15f }, { "rate", .4f } } },
        { "Chord Hull", { { "prog", 3 }, { "p1", .75f }, { "p2", .86f }, { "dinA", .75f }, { "dinB", .75f }, { "dfbA", .5f }, { "dfbB", .5f }, { "cutA", 2600 }, { "cutB", 2600 }, { "crossBA", -.3f }, { "crossAB", .3f }, { "lfo", .2f }, { "rate", .16f } } },
        { "Envelope Bite", { { "lfo", -1.0f }, { "rate", .15f }, { "envA", .8f }, { "envB", .6f }, { "cutA", 180 }, { "cutB", 260 }, { "resA", .7f }, { "resB", .7f }, { "gain", 8 }, { "dinA", .2f }, { "dinB", .2f } } },
        { "Harbour Hall", { { "prog", 7 }, { "p1", .3f }, { "p2", .6f }, { "dinA", .65f }, { "dinB", .65f }, { "dfbA", .1f }, { "dfbB", .1f }, { "cutA", 6000 }, { "cutB", 6000 }, { "resA", .1f }, { "resB", .1f }, { "mix", .6f } } },
        { "Slow Chorus", { { "prog", 0 }, { "p1", .35f }, { "p2", .3f }, { "lfo", .6f }, { "dinA", .6f }, { "dinB", .6f }, { "dfbA", 0 }, { "dfbB", 0 }, { "cutA", 9000 }, { "cutB", 9000 }, { "resA", 0 }, { "resB", 0 } } },
        { "Storm Surge", { { "prog", 4 }, { "p1", .7f }, { "p2", .55f }, { "crossBA", .85f }, { "crossAB", -.9f }, { "fmBA", .6f }, { "fmAB", .45f }, { "resA", .85f }, { "resB", .75f }, { "dfbA", .8f }, { "dfbB", .8f }, { "cutA", 380 }, { "cutB", 900 }, { "gain", 6 }, { "out", -9 } } },
        { "Undertow", { { "resA", -.8f }, { "resB", -.55f }, { "cutA", 160 }, { "cutB", 240 }, { "crossAB", .3f }, { "dinA", .5f }, { "dinB", .5f }, { "dfbA", .5f }, { "dfbB", .5f }, { "out", -8 } } },
    };
    return list;
}
} // namespace

DoppelstromProcessor::DoppelstromProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Doppelstrom", layout())
{
    state.state.setProperty ("preset", 0, nullptr);
}

bool DoppelstromProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono || in == stereo) && (out == stereo || (out == mono && in == mono));
}

void DoppelstromProcessor::prepareToPlay (double rate, int block)
{
    maxBlock = juce::jmax (1, block);
    over = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    over->initProcessing ((size_t) maxBlock);
    latency = juce::roundToInt (over->getLatencyInSamples());
    setLatencySamples (latency);
    wet.setSize (2, maxBlock);
    dryDelay.prepare ({ rate, (juce::uint32) maxBlock, 2 });
    dryDelay.setDelay ((float) latency);
    engine.prepare (rate * 2.0);
    for (auto* s : { &mix, &output, &active }) s->reset (rate, 0.02);
    mix.setCurrentAndTargetValue (get ("mix"));
    output.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (get ("out")));
    active.setCurrentAndTargetValue (get ("bypass") > 0.5f ? 0.0f : 1.0f);
}

void DoppelstromProcessor::reset()
{
    if (over == nullptr) return;
    over->reset(); dryDelay.reset(); engine.prepare (getSampleRate() * 2.0);
}

void DoppelstromProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (over == nullptr || buffer.getNumChannels() == 0) return;
    // Mono input into a stereo output feeds both streams.
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());

    double beat = -1.0;     // song position in quarter notes, < 0 while the host is stopped
    bool fromHost = false;
    if (auto* head = getPlayHead())
        if (const auto info = head->getPosition())
        {
            if (const auto bpm = info->getBpm(); bpm && *bpm > 0) { tempo = (float) juce::jlimit (10.0, 999.0, *bpm); fromHost = true; }
            if (const auto ppq = info->getPpqPosition(); ppq && info->getIsPlaying()) beat = juce::jmax (0.0, *ppq + 1024.0);
        }
    hostTempo = fromHost;
    const double beatsPerSample = tempo.load() / 60.0 / getSampleRate();
    float* l = buffer.getWritePointer (0);
    float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int pos = 0; pos < buffer.getNumSamples(); pos += maxBlock)
        render (l + pos, r != nullptr ? r + pos : nullptr, juce::jmin (maxBlock, buffer.getNumSamples() - pos), beat < 0 ? beat : beat + pos * beatsPerSample);
}

void DoppelstromProcessor::render (float* l, float* r, int n, double beat)
{
    ds::Settings s;
    s.gain = juce::Decibels::decibelsToGain (get ("gain"));
    s.lfoAmount = get ("lfo"); s.lfoRate = get ("rate");
    s.cutoff = { get ("cutA"), get ("cutB") };      s.resonance = { get ("resA"), get ("resB") };
    s.env = { get ("envA"), get ("envB") };         s.delayIn = { get ("dinA"), get ("dinB") };
    s.delayFb = { get ("dfbA"), get ("dfbB") };     s.cross = { get ("crossBA"), get ("crossAB") };
    s.fm = { get ("fmBA"), get ("fmAB") };          s.para = { get ("p1"), get ("p2") };
    s.program = juce::roundToInt (get ("prog"));
    if (get ("lsync") > 0.5f)
    {
        const int div = juce::roundToInt (get ("ldiv"));
        s.lfoSync = true; s.lfoRate = ds::syncedLfoHz (div, tempo);
        if (beat >= 0) { const double c = beat / ds::lfoDivisions[div].beats; s.lfoPhase = (float) (c - std::floor (c)); }
    }
    if (delayIsSynced())
    {
        s.syncTime[0] = ds::syncedDelay (s.para[0], tempo);
        if (s.program == 4) s.syncTime[1] = ds::syncedDelay (s.para[1], tempo);   // program 6 keeps its short comb free
    }
    const bool safe = get ("safe") > 0.5f;
    mix.setTargetValue (get ("mix"));
    output.setTargetValue (juce::Decibels::decibelsToGain (get ("out")));
    active.setTargetValue (get ("bypass") > 0.5f ? 0.0f : 1.0f);

    // A host may hand over a broken sample; it must never reach the feedback loops.
    for (int i = 0; i < n; ++i)
    {
        wet.setSample (0, i, std::isfinite (l[i]) ? l[i] : 0.0f);
        wet.setSample (1, i, r == nullptr ? wet.getSample (0, i) : (std::isfinite (r[i]) ? r[i] : 0.0f));
    }
    auto block = juce::dsp::AudioBlock<float> (wet).getSubBlock (0, (size_t) n);
    auto up = over->processSamplesUp (block);
    engine.process (up.getChannelPointer (0), up.getChannelPointer (1), (int) up.getNumSamples(), s);
    over->processSamplesDown (block);
    modulation = engine.modulation();

    for (int i = 0; i < n; ++i)
    {
        const float m = mix.getNextValue(), g = output.getNextValue(), on = active.getNextValue();
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            const float raw = c == 0 ? l[i] : (r != nullptr ? r[i] : l[i]);
            dryDelay.pushSample (c, std::isfinite (raw) ? raw : 0.0f);
            const float dry = dryDelay.popSample (c);
            float x = (dry * (1.0f - m) + wet.getSample (c, i) * m) * g;
            const float mag = std::abs (x);
            if (safe && mag > 0.7f)     // linear below -3 dBFS, never above -0.4 dBFS
                x = std::copysign (0.7f + 0.25f * std::tanh ((mag - 0.7f) / 0.25f), x);
            out[c] = dry + on * (x - dry);
            scopePeak[(size_t) c] = std::abs (out[c]) > std::abs (scopePeak[(size_t) c]) ? out[c] : scopePeak[(size_t) c];
        }
        if (r != nullptr) { l[i] = out[0]; r[i] = out[1]; }
        else l[i] = 0.5f * (out[0] + out[1]);
        if (++scopeCount >= 220)
        {
            scopeCount = 0;
            const int w = scopePos.load();
            for (size_t c = 0; c < 2; ++c) { scope[c][(size_t) w] = scopePeak[c]; scopePeak[c] = 0; }
            scopePos = (w + 1) % scopeSize;
        }
    }
}

bool DoppelstromProcessor::delayIsSynced() const
{
    const int program = juce::roundToInt (get ("prog"));
    return get ("dsync") > 0.5f && (program == 4 || program == 5);
}

int DoppelstromProcessor::numStarters() { return (int) presets().size(); }
int DoppelstromProcessor::numPresets()  { return numStarters() + (int) std::size (bank::presets); }

juce::String DoppelstromProcessor::presetName (int i)
{
    if (! juce::isPositiveAndBelow (i, numPresets())) return {};
    return i < numStarters() ? presets()[(size_t) i].name : bank::presets[i - numStarters()].name;
}

void DoppelstromProcessor::set (const char* id, float value)
{
    auto* p = state.getParameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (value));
    p->endChangeGesture();
}

void DoppelstromProcessor::applyPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, numPresets())) return;
    if (index >= numStarters())
    {
        const auto& row = bank::presets[index - numStarters()];
        for (int i = 0; i < bank::numValues; ++i) set (bank::ids[i], row.v[i]);
    }
    else
        for (auto* p : getParameters())
            if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (p))
                if (q->paramID != "bypass" && q->paramID != "safe")
                {
                    const auto& v = presets()[(size_t) index].v;
                    const auto it = v.find (q->paramID);
                    q->beginChangeGesture();
                    q->setValueNotifyingHost (it != v.end() ? q->convertTo0to1 (it->second) : q->getDefaultValue());
                    q->endChangeGesture();
                }
    state.state.setProperty ("preset", index, nullptr);
}

// Ranges are narrower than the knobs so that a roll nearly always gives a usable sound.
void DoppelstromProcessor::randomise (Section section, juce::Random& rnd)
{
    auto u = [&rnd] (float lo, float hi) { return lo + (hi - lo) * rnd.nextFloat(); };
    auto sign = [&rnd] { return rnd.nextBool() ? 1.0f : -1.0f; };
    const bool all = section == Section::everything;

    auto stream = [&] (const char* cut, const char* res, const char* env, const char* din, const char* dfb, const char* para)
    {
        set (cut, ds::mapExp (rnd.nextFloat(), 120.0f, 9000.0f));
        set (res, rnd.nextFloat() < 0.88f ? u (0.0f, 0.85f) : u (-0.75f, -0.25f));
        set (env, rnd.nextFloat() < 0.35f ? 0.0f : sign() * u (0.1f, 0.8f));
        set (din, (rnd.nextFloat() < 0.75f ? 1.0f : -1.0f) * u (0.2f, 0.9f));
        set (dfb, u (0.0f, 0.8f));
        set (para, u (0.1f, 0.95f));
    };
    if (all || section == Section::a) stream ("cutA", "resA", "envA", "dinA", "dfbA", "p1");
    if (all || section == Section::b) stream ("cutB", "resB", "envB", "dinB", "dfbB", "p2");
    if (all || section == Section::exchange)
    {
        for (auto* id : { "crossAB", "crossBA" }) set (id, rnd.nextFloat() < 0.3f ? 0.0f : sign() * u (0.05f, 0.75f));
        for (auto* id : { "fmAB", "fmBA" })       set (id, rnd.nextFloat() < 0.5f ? 0.0f : u (0.05f, 0.6f));
        set ("prog", (float) rnd.nextInt (8));
        set ("dsync", rnd.nextFloat() < 0.75f ? 1.0f : 0.0f);
    }
    if (all)    // mix, output, limiter and bypass stay as they are
    {
        set ("gain", u (-3.0f, 9.0f));
        set ("lfo", sign() * u (0.1f, 1.0f));
        set ("lsync", rnd.nextFloat() < 0.75f ? 1.0f : 0.0f);
        set ("ldiv", (float) rnd.nextInt ({ 1, 16 }));
        set ("rate", ds::mapExp (rnd.nextFloat(), 0.15f, 9.0f));
    }
    state.state.setProperty ("preset", -1, nullptr);
}

void DoppelstromProcessor::getStateInformation (juce::MemoryBlock& m)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, m);
}

void DoppelstromProcessor::setStateInformation (const void* d, int n)
{
    if (auto xml = getXmlFromBinary (d, n))
        if (xml->hasTagName (state.state.getType())) state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* DoppelstromProcessor::createEditor() { return new DoppelstromEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DoppelstromProcessor(); }
