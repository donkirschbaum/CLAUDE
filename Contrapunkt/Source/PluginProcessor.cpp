#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <numeric>

using APVTS = juce::AudioProcessorValueTreeState;

static juce::String phId (int i, const char* name) { return "ph" + juce::String (i + 1) + "_" + name; }

juce::StringArray ContrapunktProcessor::rateNames()
{
    return { "1/4x", "1/3x", "1/2x", "2/3x", "3/4x", "1x", "4/3x", "3/2x", "2x", "3x", "4x" };
}

std::pair<int,int> ContrapunktProcessor::rateFraction (int index)
{
    static const std::pair<int,int> f[] = { {1,4}, {1,3}, {1,2}, {2,3}, {3,4}, {1,1}, {4,3}, {3,2}, {2,1}, {3,1}, {4,1} };
    return f[juce::jlimit (0, 10, index)];
}

double ContrapunktProcessor::rateValue (int index)
{
    static const double r[] = { 0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 0.75, 1.0, 4.0 / 3.0, 1.5, 2.0, 3.0, 4.0 };
    return r[juce::jlimit (0, 10, index)];
}

juce::StringArray ContrapunktProcessor::lfoDivisionNames()
{
    return { "16 Takte", "8 Takte", "4 Takte", "2 Takte", "1 Takt", "1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16" };
}

static double lfoBeats (int index)
{
    static const double b[] = { 64, 32, 16, 8, 4, 2, 1, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25 };
    return b[juce::jlimit (0, 10, index)];
}

juce::StringArray ContrapunktProcessor::lfoShapeNames()
{
    return { "Sinus", "Dreieck", "Saege auf", "Saege ab", "Rechteck", "Zufall (S&H)" };
}

juce::String ContrapunktProcessor::matrixId (int lfo, int head, int target)
{
    static const char* t[] = { "rate", "tr", "vel", "pan" };
    return "mx" + juce::String (lfo + 1) + "_" + juce::String (head + 1) + "_" + t[target];
}

cp::ModSetup ContrapunktProcessor::readModSetup() const
{
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    cp::ModSetup s;
    for (int i = 0; i < cp::kNumPlayheads; ++i)
    {
        auto& h = s.heads[(size_t) i];
        h.on        = get (phId (i, "on")) > 0.5f;
        h.rate      = rateValue ((int) get (phId (i, "rate")));
        h.direction = (int) get (phId (i, "dir"));
        h.transpose = (int) get (phId (i, "tr"));
        h.velScale  = get (phId (i, "vel"));
        h.channel   = (int) get (phId (i, "ch"));
        s.pan[(size_t) i] = get (phId (i, "pan"));
    }
    for (int l = 0; l < cp::kNumLfos; ++l)
    {
        const juce::String id = "lfo" + juce::String (l + 1) + "_";
        auto& f = s.lfo[(size_t) l];
        f.sync   = get (id + "sync") > 0.5f;
        f.hz     = get (id + "rate");
        f.beats  = lfoBeats ((int) get (id + "div"));
        f.shape  = (int) get (id + "shape");
        f.offset = get (id + "offset");
        f.phase  = get (id + "phase");
        for (int h = 0; h < cp::kNumPlayheads; ++h)
            for (int t = 0; t < cp::kNumTargets; ++t)
                s.amount[l][h][t] = get (matrixId (l, h, t));
    }
    return s;
}

int ContrapunktProcessor::getModTranspose (int h) const
{
    return isRunning() ? liveTr[(size_t) h].load() : (int) apvts.getRawParameterValue (phId (h, "tr"))->load();
}
float ContrapunktProcessor::getModVelocity (int h) const
{
    return isRunning() ? liveVel[(size_t) h].load() : apvts.getRawParameterValue (phId (h, "vel"))->load();
}
float ContrapunktProcessor::getModPan (int h) const
{
    return isRunning() ? livePan[(size_t) h].load() : apvts.getRawParameterValue (phId (h, "pan"))->load();
}
int ContrapunktProcessor::getSemitoneOffset() const
{
    const bool kf = apvts.getRawParameterValue ("keyfollow")->load() > 0.5f && ! externalActive.load();
    return (int) apvts.getRawParameterValue ("master")->load() + (kf ? keyTranspose.load() : 0);
}

void ContrapunktProcessor::randomizePlayhead (int h)
{
    auto& rng = juce::Random::getSystemRandom();
    auto set = [this] (const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
    };
    // only musically useful values
    const int rates[] = { 2, 3, 4, 5, 5, 6, 7, 8 };
    const bool degrees = apvts.getRawParameterValue ("tmode")->load() > 0.5f;
    const int trDeg[] = { -14, -7, -4, -3, 0, 2, 4, 7 }, trSemi[] = { -24, -12, -7, -5, 0, 5, 7, 12 };
    set (phId (h, "rate"), (float) rates[rng.nextInt (8)]);
    set (phId (h, "dir"), (float) rng.nextInt (4));
    set (phId (h, "tr"), (float) (degrees ? trDeg : trSemi)[rng.nextInt (8)]);
    set (phId (h, "vel"), 0.6f + 0.5f * rng.nextFloat());
    set (phId (h, "pan"), -0.8f + 1.6f * rng.nextFloat());
}

//==============================================================================
juce::ValueTree ContrapunktProcessor::patternToTree (const cp::Pattern& p)
{
    juce::ValueTree pt ("PATTERN");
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
    return pt;
}

cp::Pattern ContrapunktProcessor::patternFromTree (const juce::ValueTree& pt)
{
    cp::Pattern p;
    p.lengthSteps = pt.getProperty ("length", 32);
    for (const auto& nt : pt)
        p.add ({ (int) nt.getProperty ("s"), juce::jmax (1, (int) nt.getProperty ("l")),
                 (int) nt.getProperty ("p"), (int) nt.getProperty ("v", 100) });
    return p;
}

// transport, sound and export settings stay as they are when switching slots
bool ContrapunktProcessor::isSlotParameter (const juce::String& id)
{
    static const juce::StringArray global { "play", "hostsync", "bpm", "synth", "volume", "bright", "release", "exportbars", "keyfollow" };
    return ! global.contains (id);
}

void ContrapunktProcessor::saveSlot (int index)
{
    if (index < 0 || index >= kBanks * kSlots) return;
    juce::ValueTree slot ("SLOT");
    slot.setProperty ("index", index, nullptr);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (isSlotParameter (rp->paramID))
                slot.setProperty (rp->paramID, rp->getValue(), nullptr);
    auto pat = getPattern();
    pat.lengthSteps = (int) apvts.getRawParameterValue ("length")->load();
    slot.appendChild (patternToTree (pat), nullptr);

    const juce::ScopedLock sl (slotLock);
    slots[(size_t) index] = slot;
    currentSlot = index;
}

bool ContrapunktProcessor::loadSlot (int index)
{
    juce::ValueTree slot;
    {
        const juce::ScopedLock sl (slotLock);
        if (index < 0 || index >= kBanks * kSlots) return false;
        slot = slots[(size_t) index].createCopy();
    }
    if (! slot.isValid()) return false;

    setPattern (patternFromTree (slot.getChildWithName ("PATTERN")), false);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (isSlotParameter (rp->paramID))
            {
                const float v = slot.hasProperty (rp->paramID) ? (float) slot.getProperty (rp->paramID) : rp->getDefaultValue();
                if (! juce::approximatelyEqual (v, rp->getValue()))
                    rp->setValueNotifyingHost (v);
            }
    phaseReset = true;
    currentSlot = index;
    return true;
}

void ContrapunktProcessor::clearSlot (int index)
{
    const juce::ScopedLock sl (slotLock);
    if (index < 0 || index >= kBanks * kSlots) return;
    slots[(size_t) index] = {};
    if (currentSlot == index) currentSlot = -1;
}

bool ContrapunktProcessor::isSlotUsed (int index) const
{
    const juce::ScopedLock sl (slotLock);
    return index >= 0 && index < kBanks * kSlots && slots[(size_t) index].isValid();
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
    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { "hostsync", 1 }, "Host Sync", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "exportbars", 1 }, "MIDI Export Length",
                                                        StringArray { "Auto", "1 Bar", "2 Bars", "4 Bars", "8 Bars", "16 Bars", "32 Bars" }, 0));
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

    for (int l = 0; l < cp::kNumLfos; ++l)
    {
        const String id = "lfo" + String (l + 1) + "_", n = "LFO " + String (l + 1) + " ";
        layout.add (std::make_unique<AudioParameterBool>   (ParameterID { id + "sync", 1 }, n + "Sync", true));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { id + "rate", 1 }, n + "Rate (Hz)",
                                                            NormalisableRange<float> (0.02f, 20.f, 0.f, 0.3f), 0.5f));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "div", 1 }, n + "Rate (synced)", lfoDivisionNames(), 4 - l % 2));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "shape", 1 }, n + "Shape", lfoShapeNames(), l == 3 ? 5 : l));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { id + "offset", 1 }, n + "Offset", -1.f, 1.f, 0.f));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { id + "phase", 1 }, n + "Phase", 0.f, 1.f, 0.f));
    }
    const char* targets[] = { "Rate", "Transpose", "Velocity", "Pan" };
    for (int l = 0; l < cp::kNumLfos; ++l)
        for (int h = 0; h < cp::kNumPlayheads; ++h)
            for (int t = 0; t < cp::kNumTargets; ++t)
                layout.add (std::make_unique<AudioParameterFloat> (ParameterID { matrixId (l, h, t), 1 },
                    "LFO " + String (l + 1) + " > P" + String (h + 1) + " " + targets[t], -1.f, 1.f, 0.f));
    return layout;
}

ContrapunktProcessor::ContrapunktProcessor()
    : AudioProcessor (makeBuses()),
      apvts (*this, nullptr, "STATE", createLayout())
{
    loadDefaultPattern();
}

ContrapunktProcessor::~ContrapunktProcessor() { setMidiOutput ({}, {}); }

//==============================================================================
static void sendAllOff (juce::MidiOutput& out)
{
    for (int ch = 1; ch <= 16; ++ch)
    {
        out.sendMessageNow (juce::MidiMessage::allNotesOff (ch));
        // some instruments ignore CC 123, so release every key explicitly
        for (int n = 0; n < 128; ++n)
            out.sendMessageNow (juce::MidiMessage::noteOff (ch, n));
    }
}

bool ContrapunktProcessor::setMidiOutput (const juce::String& id, const juce::String& name)
{
    std::unique_ptr<juce::MidiOutput> next;
    juce::String nextId = id, nextName = name;

    // detach the old port first so the audio thread can no longer use it
    std::unique_ptr<juce::MidiOutput> old;
    {
        const juce::SpinLock::ScopedLockType sl (midiOutLock);
        old = std::move (midiOut);
    }
    if (old != nullptr)
    {
        old->stopBackgroundThread();
        old->clearAllPendingMessages();
        sendAllOff (*old);
        old.reset();
    }

    if (id == kVirtualPortId)
    {
       #if JUCE_MAC || JUCE_LINUX
        next = juce::MidiOutput::createNewDevice ("Contrapunkt Out");
       #endif
    }
    else if (id.isNotEmpty())
    {
        const auto devices = juce::MidiOutput::getAvailableDevices();
        for (const auto& d : devices)
            if (d.identifier == id) { next = juce::MidiOutput::openDevice (d.identifier); nextName = d.name; break; }

        if (next == nullptr) // identifiers can change between sessions: match by name
            for (const auto& d : devices)
                if (d.name == name) { next = juce::MidiOutput::openDevice (d.identifier); nextId = d.identifier; break; }
    }

    const bool ok = id.isEmpty() || next != nullptr;
    midiOutId = nextId;
    midiOutName = nextName;
    externalActive = next != nullptr;
    externalPanic = true; // release notes still held on the previous route

    if (next != nullptr)
    {
        next->startBackgroundThread();
        const juce::SpinLock::ScopedLockType sl (midiOutLock);
        midiOut = std::move (next);
    }
    return ok;
}

void ContrapunktProcessor::silenceExternal()
{
    const juce::SpinLock::ScopedLockType sl (midiOutLock);
    if (midiOut != nullptr)
    {
        midiOut->clearAllPendingMessages();
        sendAllOff (*midiOut);
    }
}

void ContrapunktProcessor::sendTestNote()
{
    const juce::SpinLock::ScopedLockType sl (midiOutLock);
    if (midiOut == nullptr) return;
    juce::MidiBuffer b;
    b.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
    b.addEvent (juce::MidiMessage::noteOff (1, 60), 500);
    midiOut->sendBlockOfMessages (b, juce::Time::getMillisecondCounter() + 1.0, 1000.0);
}

void ContrapunktProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (running.exchange (false))
    {
        engine.allNotesOff ([&] (const cp::SeqEvent& e)
        {
            midi.addEvent (juce::MidiMessage::noteOff (e.channel, e.pitch), 0);
        });
        synth.allOff();
        silenceExternal();
    }
    AudioProcessor::processBlockBypassed (buffer, midi);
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

    const auto setup = readModSetup();

    cp::Scale scale;
    scale.root = (int) get ("root");
    scale.type = (int) get ("scale");
    scale.diatonicShift = (int) get ("tmode") == 1;

    // --- incoming MIDI: key transposition or pass-through
    juce::MidiBuffer out;
    // With an external port everything generated goes there instead of to the host. Incoming
    // MIDI is ignored then, so an IAC port routed back to this track cannot create a loop.
    const bool external = externalActive.load();
    const bool keyFollow = get ("keyfollow") > 0.5f && ! external;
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
    //  Host Sync on : tempo + position from the DAW (Play button runs on the host tempo while the DAW is stopped)
    //  Host Sync off: own tempo slider; starts with the DAW transport or the Play button, from bar 1
    const bool hostSync = get ("hostsync") > 0.5f;
    double ppq = 0.0, bpm = get ("bpm");
    bool hostPlaying = false;
    double hostPpq = 0.0;
    bool haveHostBpm = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) { lastHostBpm = *b; haveHostBpm = true; }
            if (pos->getIsPlaying())
                if (auto p = pos->getPpqPosition()) { hostPlaying = true; hostPpq = *p; }
        }
    }
    hostTempoActive = hostSync && haveHostBpm;
    if (hostSync && haveHostBpm) bpm = lastHostBpm.load();

    const bool internalPlay = get ("play") > 0.5f;
    const bool shouldRun = hostPlaying || internalPlay;
    const bool useHostPosition = hostSync && hostPlaying;
    if (useHostPosition) ppq = hostPpq;

   #if CONTRAPUNKT_MIDI_FX
    const bool useSynth = false;
   #else
    const bool useSynth = get ("synth") > 0.5f && ! external;
   #endif
    synth.setParams (get ("bright"), get ("release"), get ("volume"));

    numSynthEvents = 0;
    auto toSynth = [this] (const cp::SeqEvent& e)
    {
        if (numSynthEvents < (int) synthEvents.size())
            synthEvents[(size_t) numSynthEvents++] = e;
    };

    if (phaseReset.exchange (false))
        engine.resetPhase();

    if (! shouldRun)
    {
        if (running.exchange (false))
            engine.allNotesOff ([&] (const cp::SeqEvent& e) { emitEvent (e, out, toSynth); });
        internalPpq = 0.0;
    }
    else
    {
        if (! running.load())
        {
            internalPpq = 0.0;
            freeSeconds = 0.0;
            engine.resetPhase();
        }
        if (! useHostPosition)
        {
            ppq = internalPpq;
            internalPpq += numSamples * (bpm / 60.0) / getSampleRate();
        }
        running = true;

        const int semis = (int) get ("master") + (keyFollow ? keyTranspose.load() : 0);
        const double beatsPerSample = bpm / 60.0 / getSampleRate();

        // LFOs are updated every few samples
        constexpr int chunk = 64;
        for (int done = 0; done < numSamples; done += chunk)
        {
            const int n = juce::jmin (chunk, numSamples - done);
            const double at = ppq + done * beatsPerSample;
            const auto mod = cp::modulate (setup, at, freeSeconds);

            for (int l = 0; l < cp::kNumLfos; ++l) liveLfo[(size_t) l] = mod.lfo[(size_t) l];
            for (int h = 0; h < cp::kNumPlayheads; ++h)
            {
                liveRate[(size_t) h] = (float) mod.heads[(size_t) h].rateMod;
                liveTr[(size_t) h]   = mod.heads[(size_t) h].transpose;
                liveVel[(size_t) h]  = mod.heads[(size_t) h].velScale;
                livePan[(size_t) h]  = mod.pan[(size_t) h];
            }

            engine.process (at, bpm, n, audioPattern, mod.heads, scale, semis, [&] (const cp::SeqEvent& e)
            {
                auto ev = e;
                ev.sampleOffset += done;
                ev.pan = mod.pan[(size_t) e.playhead];
                emitEvent (ev, out, toSynth);
            });
            freeSeconds += n / getSampleRate();
        }
    }

    if (externalPanic.exchange (false))
    {
        synth.allOff();
        if (! external)
            for (int ch = 1; ch <= 16; ++ch)
                out.addEvent (juce::MidiMessage::allNotesOff (ch), 0);
    }

    if (external)
    {
        // generated notes only (no pass-through)
        juce::MidiBuffer ext;
        for (int i = 0; i < numSynthEvents; ++i)
        {
            const auto& e = synthEvents[(size_t) i];
            ext.addEvent (e.velocity > 0.0f
                              ? juce::MidiMessage::noteOn (e.channel, e.pitch, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (e.velocity * 127.0f)))
                              : juce::MidiMessage::noteOff (e.channel, e.pitch),
                          e.sampleOffset);
        }
        const juce::SpinLock::ScopedTryLockType tl (midiOutLock);
        if (tl.isLocked() && midiOut != nullptr && ! ext.isEmpty())
            midiOut->sendBlockOfMessages (ext, juce::Time::getMillisecondCounter() + 1.0, getSampleRate());
        midi.clear();
    }
    else
    {
        midi.swapWith (out);
    }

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

    state.appendChild (patternToTree (getPattern()), nullptr);

    state.removeChild (state.getChildWithName ("SLOTS"), nullptr);
    juce::ValueTree st ("SLOTS");
    {
        const juce::ScopedLock sl (slotLock);
        for (const auto& slot : slots)
            if (slot.isValid()) st.appendChild (slot.createCopy(), nullptr);
        st.setProperty ("current", currentSlot, nullptr);
        st.setProperty ("bank", currentBank, nullptr);
    }
    state.appendChild (st, nullptr);
    state.setProperty ("midiOutId", midiOutId, nullptr);
    state.setProperty ("midiOutName", midiOutName, nullptr);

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
    auto st = state.getChildWithName ("SLOTS");
    state.removeChild (st, nullptr);
    apvts.replaceState (state);
    setMidiOutput (state.getProperty ("midiOutId").toString(), state.getProperty ("midiOutName").toString());

    if (pt.isValid())
        setPattern (patternFromTree (pt), true);

    {
        const juce::ScopedLock sl (slotLock);
        for (auto& slot : slots) slot = {};
        for (const auto& slot : st)
        {
            const int i = slot.getProperty ("index", -1);
            if (i >= 0 && i < kBanks * kSlots) slots[(size_t) i] = slot.createCopy();
        }
        currentSlot = st.getProperty ("current", -1);
        setBank (st.getProperty ("bank", 0));
    }
}

//==============================================================================
double ContrapunktProcessor::getCurrentBpm() const
{
    if (apvts.getRawParameterValue ("hostsync")->load() > 0.5f && lastHostBpm.load() > 0.0)
        return lastHostBpm.load();
    return apvts.getRawParameterValue ("bpm")->load();
}

juce::File ContrapunktProcessor::exportMidi (int only)
{
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    constexpr int ppqTicks = 960;              // ticks per quarter
    constexpr int64_t barTicks = ppqTicks * 4; // 4/4

    cp::Pattern pat = getPattern();
    pat.lengthSteps = (int) get ("length");

    auto setup = readModSetup();
    auto& heads = setup.heads;
    std::array<int, cp::kNumPlayheads> rateIdx {};
    for (int i = 0; i < cp::kNumPlayheads; ++i)
    {
        rateIdx[(size_t) i] = (int) get (phId (i, "rate"));
        if (only >= 0) heads[(size_t) i].on = (i == only);
    }

    cp::Scale scale;
    scale.root = (int) get ("root");
    scale.type = (int) get ("scale");
    scale.diatonicShift = (int) get ("tmode") == 1;
    const int semis = (int) get ("master") + (get ("keyfollow") > 0.5f ? keyTranspose.load() : 0);

    // --- length: chosen bars, or the full cycle until all playheads line up again
    int64_t total = 0;
    const int barsChoice = (int) get ("exportbars");
    if (barsChoice > 0)
        total = barTicks * (1 << (barsChoice - 1));
    else
    {
        int64_t l = barTicks;
        for (int i = 0; i < cp::kNumPlayheads; ++i)
        {
            if (! heads[(size_t) i].on) continue;
            const auto [num, den] = rateFraction (rateIdx[(size_t) i]);
            const int c = heads[(size_t) i].direction >= cp::PingPong ? 2 : 1;
            const int64_t cyc = (int64_t) c * pat.lengthSteps * (ppqTicks / 4) * den / num;
            l = std::lcm (l, cyc);
            if (l > 64 * barTicks) { l = 16 * barTicks; break; }
        }
        // synced LFOs that are in use should complete their cycle too
        for (int f = 0; f < cp::kNumLfos; ++f)
        {
            bool used = false;
            for (int h = 0; h < cp::kNumPlayheads; ++h)
                for (int t = 0; t < cp::kNumTargets; ++t)
                    used = used || (heads[(size_t) h].on && setup.amount[f][h][t] != 0.0f);
            if (! used || ! setup.lfo[(size_t) f].sync) continue;
            l = std::lcm (l, (int64_t) std::llround (setup.lfo[(size_t) f].beats * ppqTicks));
            if (l > 64 * barTicks) { l = 16 * barTicks; break; }
        }
        total = l;
    }

    // --- offline render: sampleRate 960 @ 60 bpm  ->  1 sample == 1 tick
    auto engineOffline = std::make_unique<cp::SequencerEngine>();
    engineOffline->prepare ((double) ppqTicks);
    std::array<juce::MidiMessageSequence, cp::kNumPlayheads> seqs;
    int64_t pos = 0;
    auto collect = [&] (const cp::SeqEvent& e)
    {
        const double t = (double) (pos + e.sampleOffset);
        auto m = e.velocity > 0.0f
            ? juce::MidiMessage::noteOn (e.channel, e.pitch, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (e.velocity * 127.0f)))
            : juce::MidiMessage::noteOff (e.channel, e.pitch);
        m.setTimeStamp (t);
        seqs[(size_t) e.playhead].addEvent (m);
    };
    const double secondsPerBeat = 60.0 / getCurrentBpm();
    while (pos < total)
    {
        const int block = (int) std::min<int64_t> (60, total - pos);
        const double at = (double) pos / ppqTicks;
        const auto mod = cp::modulate (setup, at, at * secondsPerBeat);
        engineOffline->process (at, 60.0, block, pat, mod.heads, scale, semis, collect);
        pos += block;
    }
    pos = total;
    engineOffline->allNotesOff ([&] (const cp::SeqEvent& e) { auto ev = e; ev.sampleOffset = 0; collect (ev); });

    // --- write type-1 MIDI file: tempo track + one track per playhead
    juce::MidiFile file;
    file.setTicksPerQuarterNote (ppqTicks);

    juce::MidiMessageSequence tempo;
    tempo.addEvent (juce::MidiMessage::textMetaEvent (3, "Contrapunkt"));
    tempo.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / getCurrentBpm())));
    tempo.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4));
    auto eot = juce::MidiMessage::endOfTrack(); eot.setTimeStamp ((double) total);
    tempo.addEvent (eot);
    file.addTrack (tempo);

    for (int i = 0; i < cp::kNumPlayheads; ++i)
    {
        if (! heads[(size_t) i].on) continue;
        juce::MidiMessageSequence tr;
        tr.addEvent (juce::MidiMessage::textMetaEvent (3, "Contrapunkt P" + juce::String (i + 1)));
        tr.addSequence (seqs[(size_t) i], 0.0);
        tr.sort();
        tr.updateMatchedPairs();
        auto end = juce::MidiMessage::endOfTrack(); end.setTimeStamp ((double) total);
        tr.addEvent (end);
        file.addTrack (tr);
    }

    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Contrapunkt");
    dir.createDirectory();
    const int bars = (int) (total / barTicks);
    const juce::String name = "Contrapunkt_" + (only < 0 ? juce::String ("alle") : "P" + juce::String (only + 1))
                            + "_" + juce::String (bars) + "T_" + juce::Time::getCurrentTime().formatted ("%H%M%S") + ".mid";
    auto f = dir.getChildFile (name);
    f.deleteFile();
    if (auto out = f.createOutputStream())
        file.writeTo (*out, 1);
    return f;
}

juce::AudioProcessorEditor* ContrapunktProcessor::createEditor() { return new ContrapunktEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ContrapunktProcessor(); }
