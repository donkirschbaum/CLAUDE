#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static juce::String phId (int i, const char* name) { return "ph" + juce::String (i + 1) + "_" + name; }

juce::StringArray ContrapunktProcessor::rateNames()
{
    return { "1/4x", "1/3x", "1/2x", "2/3x", "3/4x", "1x", "4/3x", "3/2x", "2x", "3x", "4x" };
}

double ContrapunktProcessor::rateValue (int index)
{
    static const double r[] = { 0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 0.75, 1.0, 4.0 / 3.0, 1.5, 2.0, 3.0, 4.0 };
    return r[juce::jlimit (0, 10, index)];
}

juce::AudioProcessor::BusesProperties ContrapunktProcessor::makeBuses()
{
   #if CONTRAPUNKT_MIDI_FX
    const juce::PluginHostType host;
    return host.isAbletonLive() || host.isSonar()
         ? BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)
         : BusesProperties();
   #else
    return BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
   #endif
}

APVTS::ParameterLayout ContrapunktProcessor::createLayout()
{
    APVTS::ParameterLayout layout;
    using namespace juce;

    StringArray roots { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    StringArray scales;
    for (int i = 0; i < cp::Scale::kNumScales; ++i) scales.add (cp::Scale::name (i));

    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { "play", 1 }, "Play (internal clock)", false));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { "bpm", 1 }, "Tempo (internal)", NormalisableRange<float> (30.f, 240.f, 0.1f), 96.f));
    layout.add (std::make_unique<AudioParameterInt>    (ParameterID { "length", 1 }, "Pattern Length", 1, cp::kMaxSteps, 32));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "root", 1 }, "Root", roots, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", scales, 2));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "tmode", 1 }, "Transpose Mode", StringArray { "Semitones", "Scale degrees" }, 1));
    layout.add (std::make_unique<AudioParameterInt>    (ParameterID { "master", 1 }, "Master Transpose", -24, 24, 0));
    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { "keyfollow", 1 }, "MIDI Key Transposes", true));

    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { "synth", 1 }, "Internal Synth", true));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { "volume", 1 }, "Volume", 0.f, 1.f, 0.7f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { "bright", 1 }, "Brightness", 0.f, 1.f, 0.35f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { "release", 1 }, "Release", NormalisableRange<float> (0.02f, 3.f, 0.f, 0.5f), 0.35f));

    const bool  defOn[]  = { true, true, true, false };
    const int   defRate[] = { 5, 2, 8, 0 };          // 1x, 1/2x, 2x, 1/4x
    const int   defDir[]  = { 0, 0, 1, 2 };
    const int   defTr[]   = { 0, -7, 4, -14 };       // scale degrees by default
    const float defPan[]  = { 0.0f, -0.5f, 0.5f, 0.0f };

    for (int i = 0; i < cp::kNumPlayheads; ++i)
    {
        const String n = "Playhead " + String (i + 1) + " ";
        layout.add (std::make_unique<AudioParameterBool>   (ParameterID { phId (i, "on"), 1 }, n + "On", defOn[i]));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { phId (i, "rate"), 1 }, n + "Rate", rateNames(), defRate[i]));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { phId (i, "dir"), 1 }, n + "Direction",
                                                            StringArray { "Forward", "Reverse", "Ping-Pong", "Rev. Ping-Pong" }, defDir[i]));
        layout.add (std::make_unique<AudioParameterInt>    (ParameterID { phId (i, "tr"), 1 }, n + "Transpose", -24, 24, defTr[i]));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { phId (i, "vel"), 1 }, n + "Velocity", 0.f, 2.f, i == 0 ? 1.f : 0.8f));
        layout.add (std::make_unique<AudioParameterInt>    (ParameterID { phId (i, "ch"), 1 }, n + "MIDI Channel", 1, 16, i + 1));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { phId (i, "pan"), 1 }, n + "Pan", -1.f, 1.f, defPan[i]));
    }
    return layout;
}

ContrapunktProcessor::ContrapunktProcessor()
    : AudioProcessor (makeBuses()),
      apvts (*this, nullptr, "STATE", createLayout())
{
    loadDefaultPattern();
}

void ContrapunktProcessor::loadDefaultPattern()
{
    // An original little subject in C minor (two bars of 16ths, 32 steps)
    cp::Pattern p;
    p.lengthSteps = 32;
    const int notes[][3] = { // start, length, pitch
        { 0, 2, 60 }, { 2, 2, 67 }, { 4, 1, 63 }, { 5, 1, 62 }, { 6, 2, 60 },
        { 8, 2, 68 }, { 10, 2, 67 }, { 12, 1, 65 }, { 13, 1, 63 }, { 14, 2, 62 },
        { 16, 3, 63 }, { 19, 1, 65 }, { 20, 2, 67 }, { 22, 2, 70 },
        { 24, 1, 68 }, { 25, 1, 67 }, { 26, 1, 65 }, { 27, 1, 63 }, { 28, 4, 62 },
    };
    for (auto& n : notes)
        p.add ({ n[0], n[1], n[2], 96 });
    setPattern (p, true);
}

cp::Pattern ContrapunktProcessor::getPattern() const
{
    const juce::SpinLock::ScopedLockType sl (patternLock);
    return sharedPattern;
}

void ContrapunktProcessor::setPattern (const cp::Pattern& p, bool syncLengthParam)
{
    {
        const juce::SpinLock::ScopedLockType sl (patternLock);
        sharedPattern = p;
    }
    patternDirty = true;
    ++patternVersion;
    if (! syncLengthParam) return;
    if (auto* lp = apvts.getParameter ("length"))
        if ((int) apvts.getRawParameterValue ("length")->load() != p.lengthSteps)
            lp->setValueNotifyingHost (lp->convertTo0to1 ((float) p.lengthSteps));
}

bool ContrapunktProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
   #if CONTRAPUNKT_MIDI_FX
    juce::ignoreUnused (layouts);
    return true;
   #else
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
   #endif
}

void ContrapunktProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    monoScratch.reserve ((size_t) juce::jmax (samplesPerBlock, 8192));
    engine.prepare (sampleRate);
    synth.prepare (sampleRate);
    internalPpq = 0.0;
    running = false;
}

template <typename Emit>
void ContrapunktProcessor::emitEvent (const cp::SeqEvent& e, juce::MidiBuffer& out, Emit&& toSynth)
{
    const auto msg = e.velocity > 0.0f
        ? juce::MidiMessage::noteOn  (e.channel, e.pitch, juce::jlimit ((juce::uint8) 1, (juce::uint8) 127, (juce::uint8) juce::roundToInt (e.velocity * 127.0f)))
        : juce::MidiMessage::noteOff (e.channel, e.pitch);
    out.addEvent (msg, e.sampleOffset);
    toSynth (e);
}

void ContrapunktProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    // --- pattern hand-over (never blocks the audio thread)
    if (patternDirty.load())
    {
        const juce::SpinLock::ScopedTryLockType tl (patternLock);
        if (tl.isLocked())
        {
            audioPattern = sharedPattern;
            patternDirty = false;
        }
    }

    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };

    audioPattern.lengthSteps = (int) get ("length");

    std::array<cp::PlayheadSettings, cp::kNumPlayheads> heads;
    for (int i = 0; i < cp::kNumPlayheads; ++i)
    {
        auto& h = heads[(size_t) i];
        h.on        = get (phId (i, "on")) > 0.5f;
        h.rate      = rateValue ((int) get (phId (i, "rate")));
        h.direction = (int) get (phId (i, "dir"));
        h.transpose = (int) get (phId (i, "tr"));
        h.velScale  = get (phId (i, "vel"));
        h.channel   = (int) get (phId (i, "ch"));
        synth.setPan (i, get (phId (i, "pan")));
    }

    cp::Scale scale;
    scale.root = (int) get ("root");
    scale.type = (int) get ("scale");
    scale.diatonicShift = (int) get ("tmode") == 1;

    // --- incoming MIDI: key transposition or pass-through
    juce::MidiBuffer out;
    const bool keyFollow = get ("keyfollow") > 0.5f;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (keyFollow && m.isNoteOnOrOff())
        {
            if (m.isNoteOn()) keyTranspose = m.getNoteNumber() - 60;
            continue; // consumed as transposition
        }
        out.addEvent (m, meta.samplePosition);
    }

    // --- transport
    double ppq = 0.0, bpm = get ("bpm");
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (pos->getIsPlaying())
                if (auto p = pos->getPpqPosition()) { hostPlaying = true; ppq = *p; }
        }
    }

    const bool internalPlay = get ("play") > 0.5f;
    const bool shouldRun = hostPlaying || internalPlay;

   #if CONTRAPUNKT_MIDI_FX
    const bool useSynth = false;
   #else
    const bool useSynth = get ("synth") > 0.5f;
   #endif
    synth.setParams (get ("bright"), get ("release"), get ("volume"));

    numSynthEvents = 0;
    auto toSynth = [this] (const cp::SeqEvent& e)
    {
        if (numSynthEvents < (int) synthEvents.size())
            synthEvents[(size_t) numSynthEvents++] = e;
    };

    if (! shouldRun)
    {
        if (running.exchange (false))
            engine.allNotesOff ([&] (const cp::SeqEvent& e) { emitEvent (e, out, toSynth); });
        internalPpq = 0.0;
    }
    else
    {
        if (! hostPlaying)
        {
            if (! running.load()) internalPpq = 0.0;
            ppq = internalPpq;
            internalPpq += numSamples * (bpm / 60.0) / getSampleRate();
        }
        running = true;

        const int semis = (int) get ("master") + (keyFollow ? keyTranspose : 0);
        engine.process (ppq, bpm, numSamples, audioPattern, heads, scale, semis,
                        [&] (const cp::SeqEvent& e) { emitEvent (e, out, toSynth); });
    }

    midi.swapWith (out);

    // --- render synth sample-accurately
    if (buffer.getNumChannels() > 0)
    {
        float* l = buffer.getWritePointer (0);
        float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        if (r == nullptr)
        {
            monoScratch.resize ((size_t) numSamples); // no-op after prepareToPlay reserved enough
            std::fill (monoScratch.begin(), monoScratch.end(), 0.0f);
            r = monoScratch.data();
        }

        int pos = 0;
        for (int i = 0; i < numSynthEvents; ++i)
        {
            const auto& e = synthEvents[(size_t) i];
            const int at = juce::jlimit (0, numSamples, e.sampleOffset);
            if (at > pos) { synth.render (l, r, pos, at - pos); pos = at; }
            if (useSynth || e.velocity <= 0.0f) synth.handle (e);
        }
        if (pos < numSamples) synth.render (l, r, pos, numSamples - pos);

        if (buffer.getNumChannels() == 1)
            juce::FloatVectorOperations::add (l, r, numSamples);
    }
}

//==============================================================================
void ContrapunktProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("PATTERN"), nullptr);

    juce::ValueTree pt ("PATTERN");
    const auto p = getPattern();
    pt.setProperty ("length", p.lengthSteps, nullptr);
    for (int i = 0; i < p.count; ++i)
    {
        const auto& n = p.notes[(size_t) i];
        juce::ValueTree nt ("NOTE");
        nt.setProperty ("s", n.start, nullptr);
        nt.setProperty ("l", n.length, nullptr);
        nt.setProperty ("p", n.pitch, nullptr);
        nt.setProperty ("v", n.velocity, nullptr);
        pt.appendChild (nt, nullptr);
    }
    state.appendChild (pt, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void ContrapunktProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType (apvts.state.getType())) return;

    auto pt = state.getChildWithName ("PATTERN");
    state.removeChild (pt, nullptr);
    apvts.replaceState (state);

    if (pt.isValid())
    {
        cp::Pattern p;
        p.lengthSteps = pt.getProperty ("length", 32);
        for (const auto& nt : pt)
            p.add ({ (int) nt.getProperty ("s"), juce::jmax (1, (int) nt.getProperty ("l")),
                     (int) nt.getProperty ("p"), (int) nt.getProperty ("v", 100) });
        setPattern (p, true);
    }
}

juce::AudioProcessorEditor* ContrapunktProcessor::createEditor() { return new ContrapunktEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ContrapunktProcessor(); }
