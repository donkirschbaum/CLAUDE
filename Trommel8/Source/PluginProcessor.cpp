// TROMMEL-8 – Plugin-Prozessor.
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace t8;

juce::AudioProcessorValueTreeState::ParameterLayout Trommel8Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int v = 0; v < kVoices; ++v)
    {
        auto group = std::make_unique<juce::AudioProcessorParameterGroup> (voiceId (v), voiceName (v), " | ");
        for (int k = 0; k < kKnobs; ++k)
            group->addChild (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { knobId (v, k), 1 }, juce::String (voiceName (v)) + " " + knobLongName (v, k),
                juce::NormalisableRange<float> (0.0f, 1.0f), knobDefault (v, k)));
        group->addChild (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { levelId (v), 1 }, juce::String (voiceName (v)) + " Volume",
            juce::NormalisableRange<float> (0.0f, 1.0f), kLevelDefault));
        group->addChild (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { panId (v), 1 }, juce::String (voiceName (v)) + " Pan",
            juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
        if (isHat (v))
            group->addChild (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { openId (v), 1 }, juce::String (voiceName (v)) + " Open", v == Hat2));
        group->addChild (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { muteId (v), 1 }, juce::String (voiceName (v)) + " Mute", false));
        group->addChild (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { soloId (v), 1 }, juce::String (voiceName (v)) + " Solo", false));
        group->addChild (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { lenId (v), 1 }, juce::String (voiceName (v)) + " Steps", 1, kSteps,
            defaultPattern().len[(size_t) v]));
        l.add (std::move (group));
    }
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "master", 1 }, "Master",
                                                        juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "swing", 1 }, "Swing",
                                                        juce::NormalisableRange<float> (0.5f, 0.75f), 0.5f));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "accent", 1 }, "Accent",
                                                        juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "bpm", 1 }, "Tempo",
                                                        juce::NormalisableRange<float> (40.0f, 240.0f, 0.1f), 120.0f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "hostsync", 1 }, "Host Sync", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "hatchoke", 1 }, "Hi-Hat Choke", true));
    return l;
}

Trommel8Processor::Trommel8Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TROMMEL8", createLayout())
{
    const auto def = defaultPattern();
    for (int v = 0; v < kVoices; ++v)
    {
        bits[(size_t) v].store (def.bits[(size_t) v]);
        for (int k = 0; k < kKnobs; ++k) knobParams[(size_t) (v * kKnobs + k)] = apvts.getRawParameterValue (knobId (v, k));
        levelParams[(size_t) v] = apvts.getRawParameterValue (levelId (v));
        panParams[(size_t) v]   = apvts.getRawParameterValue (panId (v));
        openParams[(size_t) v]  = isHat (v) ? apvts.getRawParameterValue (openId (v)) : nullptr;
        muteParams[(size_t) v]  = apvts.getRawParameterValue (muteId (v));
        soloParams[(size_t) v]  = apvts.getRawParameterValue (soloId (v));
        lenParams[(size_t) v]   = apvts.getRawParameterValue (lenId (v));
    }
    masterParam = apvts.getRawParameterValue ("master");
    swingParam  = apvts.getRawParameterValue ("swing");
    accentParam = apvts.getRawParameterValue ("accent");
    bpmParam    = apvts.getRawParameterValue ("bpm");
    syncParam   = apvts.getRawParameterValue ("hostsync");
    chokeParam  = apvts.getRawParameterValue ("hatchoke");
    gains.fill (1.0f); panL.fill (1.0f); panR.fill (1.0f);
}

bool Trommel8Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void Trommel8Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    engine.prepare (sampleRate);
    voiceBuf.setSize (kVoices, juce::jmax (samplesPerBlock, 32), false, true, true);
}

int Trommel8Processor::trackLength (int v) const
{
    return juce::jlimit (1, kSteps, (int) std::lround (lenParams[(size_t) v]->load()));
}

Pattern Trommel8Processor::currentPattern() const
{
    Pattern p;
    for (int v = 0; v < kVoices; ++v) { p.bits[(size_t) v] = getBits (v); p.len[(size_t) v] = trackLength (v); }
    return p;
}

void Trommel8Processor::randomize (int v)
{
    Rng r; r.s = (uint32_t) random.nextInt() | 1u;
    // Bei kurzen Spuren nicht ausschließlich leere Muster liefern
    for (int tries = 0; tries < 8; ++tries)
    {
        const uint32_t b = randomTrack (v, r);
        const uint32_t mask = (1u << trackLength (v)) - 1u;
        if ((b & mask) != 0 || tries == 7) { setBits (v, b); return; }
    }
}

void Trommel8Processor::setParam (const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void Trommel8Processor::randomizeSound (int v)
{
    Rng r; r.s = (uint32_t) random.nextInt() | 1u;
    float kn[kKnobs];
    randomSound (v, r, kn);
    for (int k = 0; k < kKnobs; ++k) setParam (knobId (v, k), kn[k]);
}

void Trommel8Processor::randomizeAll()
{
    for (int v = 0; v < kVoices; ++v) { randomize (v); randomizeSound (v); }
}

bool Trommel8Processor::voiceAudible (int v, bool anySolo) const
{
    if (anySolo) return soloParams[(size_t) v]->load() > 0.5f;
    return muteParams[(size_t) v]->load() < 0.5f;
}

void Trommel8Processor::triggerTick (long long tick)
{
    const float acc = accentParam->load();
    uint32_t hits = 0;
    for (int v = 0; v < kVoices; ++v)
    {
        const uint32_t b = getBits (v);
        const int s = stepFor (tick, trackLength (v));
        if (stepOn (b, s)) { engine.trigger (v, velocityFor (stepAcc (b, s), acc)); hits |= 1u << v; }
    }
    hitFlags.fetch_or (hits);
    lastTick.store (tick);
}

void Trommel8Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n <= 0) return;
    if (voiceBuf.getNumSamples() < n) voiceBuf.setSize (kVoices, n, false, false, true);

    for (int v = 0; v < kVoices; ++v)
    {
        float kn[kKnobs];
        for (int k = 0; k < kKnobs; ++k) kn[k] = knobParams[(size_t) (v * kKnobs + k)]->load();
        engine.setVoice (v, kn, levelParams[(size_t) v]->load());
        if (openParams[(size_t) v]) engine.setHatOpen (v, openParams[(size_t) v]->load() > 0.5f);
    }
    engine.chokeHats = chokeParam->load() > 0.5f;

    // Ereignisse dieses Blocks: MIDI-Noten (C1 = Kick … G1 = Clap) und Sequencer-Ticks
    struct Ev { int off; int voice; float vel; long long tick; bool open = false; };
    Ev evs[512]; int numEv = 0;

    if (const uint32_t a = pendingAudition.exchange (0))
        for (int v = 0; v < kVoices; ++v)
            if ((a >> v) & 1u && numEv < 512) evs[numEv++] = { 0, v, 1.0f, 0, false };

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn() && numEv < 512)
        {
            const int note = m.getNoteNumber();
            // C1 (36) … G1 (43) = Kanäle 1–8, G#1/A1 (44/45) = Hi-Hat 1/2 offen; dasselbe ab C3 (60)
            int v = -1; bool open = false;
            for (const int base : { 36, 60 })
            {
                const int d = note - base;
                if (d >= 0 && d < kVoices) v = d;
                else if (d == kVoices)     { v = Hat1; open = true; }
                else if (d == kVoices + 1) { v = Hat2; open = true; }
            }
            if (v >= 0) evs[numEv++] = { juce::jlimit (0, n - 1, meta.samplePosition), v, m.getFloatVelocity(), 0, open };
        }
    }
    midi.clear();

    // Clock: Host (wenn Sync an und Host läuft) oder intern
    bool hostPlaying = false; double ppq = 0, bpm = bpmParam->load();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) { hostBpm.store (*b); }
            if (pos->getIsPlaying() && pos->getPpqPosition().hasValue() && ! isStandalone())
            {
                hostPlaying = true;
                ppq = *pos->getPpqPosition();
                if (auto b = pos->getBpm()) bpm = *b;
            }
        }

    const bool useHost = syncParam->load() > 0.5f && hostPlaying;
    const bool internal = ! useHost && playInternal.load();
    if (internal)
    {
        if (! wasInternal) internalPpq = 0.0;
        ppq = internalPpq;
    }
    wasInternal = internal;
    transportRunning.store (useHost || internal);

    if (useHost || internal)
    {
        bpm = juce::jlimit (20.0, 400.0, bpm);
        const double spb = sr * 60.0 / bpm;
        const double ppqEnd = ppq + n / spb;
        forEachTick (ppq, ppqEnd, spb, swingParam->load(), n, [&] (int off, long long tick)
        {
            if (numEv < 512) evs[numEv++] = { off, -1, 0.0f, tick, false };
        });
        if (internal) internalPpq = ppqEnd;
    }
    else
    {
        lastTick.store (-1);
    }

    std::stable_sort (evs, evs + numEv, [] (const Ev& a, const Ev& b) { return a.off < b.off; });

    float* outs[kVoices];
    for (int v = 0; v < kVoices; ++v) outs[v] = voiceBuf.getWritePointer (v);

    int done = 0;
    for (int i = 0; i < numEv; ++i)
    {
        const auto& e = evs[i];
        if (e.off > done) { engine.render (outs, done, e.off - done); done = e.off; }
        if (e.voice < 0) triggerTick (e.tick);
        else { engine.trigger (e.voice, e.vel, e.open); hitFlags.fetch_or (1u << e.voice); }
    }
    if (n > done) engine.render (outs, done, n - done);

    // Mischen mit weichen Mute/Solo-Übergängen
    bool anySolo = false;
    for (int v = 0; v < kVoices; ++v) anySolo = anySolo || soloParams[(size_t) v]->load() > 0.5f;
    const float master = std::pow (masterParam->load(), 2.0f) * 0.6f;
    const float step = 1.0f / (0.005f * (float) sr);
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int v = 0; v < kVoices; ++v)
    {
        const float target = voiceAudible (v, anySolo) ? 1.0f : 0.0f;
        float tl, tr; panGains (panParams[(size_t) v]->load(), tl, tr);
        if (! R) { tl = tr = 1.0f; }
        float g = gains[(size_t) v], pl = panL[(size_t) v], pr = panR[(size_t) v];
        const float dl = (tl - pl) / (float) n, dr = (tr - pr) / (float) n;
        const float* src = outs[v];
        for (int i = 0; i < n; ++i)
        {
            g += juce::jlimit (-step, step, target - g);
            pl += dl; pr += dr;
            const float x = src[i] * g * master;
            L[i] += x * pl;
            if (R) R[i] += x * pr;
        }
        gains[(size_t) v] = g; panL[(size_t) v] = tl; panR[(size_t) v] = tr;
    }
    for (int i = 0; i < n; ++i) L[i] = softLimit (L[i]);
    if (R) for (int i = 0; i < n; ++i) R[i] = softLimit (R[i]);
}

/* ---------- Presets ---------- */
void Trommel8Processor::applyPreset (const PresetData& p)
{
    for (int v = 0; v < kVoices; ++v)
    {
        for (int k = 0; k < kKnobs; ++k) setParam (knobId (v, k), p.knobs[v][k]);
        setParam (levelId (v), p.vol[v]);
        setParam (panId (v), p.pan[v]);
        if (isHat (v)) setParam (openId (v), p.open[v] ? 1.0f : 0.0f);
        setParam (lenId (v), (float) juce::jlimit (1, kSteps, p.len[v]));
        setBits (v, p.bits[v]);
    }
    setParam ("swing", juce::jlimit (0.5f, 0.75f, p.swing));
    setParam ("accent", p.accent);
    setParam ("bpm", juce::jlimit (40.0f, 240.0f, p.bpm));
    setParam ("hatchoke", p.choke ? 1.0f : 0.0f);
    presetName = juce::String::fromUTF8 (p.name.c_str());
    presetGenre = juce::String::fromUTF8 (p.genre.c_str());
}

PresetData Trommel8Processor::capturePreset (const juce::String& name) const
{
    PresetData p;
    p.name = name.toStdString();
    p.genre = "Eigene";
    for (int v = 0; v < kVoices; ++v)
    {
        for (int k = 0; k < kKnobs; ++k) p.knobs[v][k] = knobParams[(size_t) (v * kKnobs + k)]->load();
        p.vol[v] = levelParams[(size_t) v]->load();
        p.pan[v] = panParams[(size_t) v]->load();
        p.open[v] = openParams[(size_t) v] && openParams[(size_t) v]->load() > 0.5f;
        p.bits[v] = getBits (v);
        p.len[v] = trackLength (v);
    }
    p.swing = swingParam->load();
    p.accent = accentParam->load();
    p.bpm = bpmParam->load();
    p.choke = chokeParam->load() > 0.5f;
    return p;
}

juce::File Trommel8Processor::userPresetDir()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Application Support/TROMMEL-8/Presets");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("TROMMEL-8/Presets");
   #endif
}

juce::Array<juce::File> Trommel8Processor::userPresetFiles() const
{
    auto files = userPresetDir().findChildFiles (juce::File::findFiles, false, "*.t8preset");
    files.sort();
    return files;
}

static juce::var toVar (const PresetData& p)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("format", "TROMMEL-8 preset");
    o->setProperty ("version", 1);
    o->setProperty ("name", juce::String::fromUTF8 (p.name.c_str()));
    o->setProperty ("bpm", p.bpm);
    o->setProperty ("swing", p.swing);
    o->setProperty ("accent", p.accent);
    o->setProperty ("hatChoke", p.choke);
    juce::Array<juce::var> voices;
    for (int v = 0; v < kVoices; ++v)
    {
        auto* vo = new juce::DynamicObject();
        vo->setProperty ("voice", voiceId (v));
        for (int k = 0; k < kKnobs; ++k) vo->setProperty (t8::knobId (v, k), p.knobs[v][k]);
        vo->setProperty ("volume", p.vol[v]);
        vo->setProperty ("pan", p.pan[v]);
        if (isHat (v)) vo->setProperty ("open", p.open[v]);
        juce::String steps;
        for (int s = 0; s < kSteps; ++s) steps << (stepAcc (p.bits[v], s) ? "X" : stepOn (p.bits[v], s) ? "x" : ".");
        vo->setProperty ("steps", steps);   // x = Step, X = Akzent, . = leer
        vo->setProperty ("length", p.len[v]);
        voices.add (juce::var (vo));
    }
    o->setProperty ("voices", voices);
    return juce::var (o);
}

bool Trommel8Processor::readPresetFile (const juce::File& f, PresetData& p)
{
    const auto j = juce::JSON::parse (f);
    if (! j.isObject() || ! j["voices"].isArray()) return false;
    p = initPreset();
    p.name = (j.hasProperty ("name") ? j["name"].toString() : f.getFileNameWithoutExtension()).toStdString();
    p.genre = "Eigene";
    p.bpm = (float) (double) j.getProperty ("bpm", 120.0);
    p.swing = (float) (double) j.getProperty ("swing", 0.5);
    p.accent = (float) (double) j.getProperty ("accent", 0.5);
    p.choke = (bool) j.getProperty ("hatChoke", true);
    const auto* arr = j["voices"].getArray();
    for (int v = 0; v < kVoices && v < arr->size(); ++v)
    {
        const auto& vo = arr->getReference (v);
        for (int k = 0; k < kKnobs; ++k) p.knobs[v][k] = juce::jlimit (0.0f, 1.0f, (float) (double) vo.getProperty (t8::knobId (v, k), knobDefault (v, k)));
        p.vol[v] = juce::jlimit (0.0f, 1.0f, (float) (double) vo.getProperty ("volume", kLevelDefault));
        p.pan[v] = juce::jlimit (0.0f, 1.0f, (float) (double) vo.getProperty ("pan", 0.5));
        p.open[v] = (bool) vo.getProperty ("open", v == Hat2);
        p.len[v] = juce::jlimit (1, kSteps, (int) vo.getProperty ("length", kSteps));
        const auto steps = vo["steps"].toString();
        uint32_t b = 0;
        for (int s = 0; s < kSteps && s < steps.length(); ++s)
        {
            const auto c = steps[s];
            if (c == 'x' || c == 'X') b |= 1u << s;
            if (c == 'X') b |= 1u << (16 + s);
        }
        p.bits[v] = b;
    }
    return true;
}

juce::File Trommel8Processor::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty()) return {};
    auto dir = userPresetDir();
    if (! dir.createDirectory()) return {};
    const auto f = dir.getChildFile (name + ".t8preset");
    const auto p = capturePreset (name);
    if (! f.replaceWithText (juce::JSON::toString (toVar (p)))) return {};
    presetName = name;
    presetGenre = "Eigene";
    return f;
}

/* ---------- Zustand ---------- */
void Trommel8Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    juce::ValueTree pat ("PATTERN");
    for (int v = 0; v < kVoices; ++v) pat.setProperty (juce::Identifier ("t" + juce::String (v)), juce::String ((juce::int64) getBits (v)), nullptr);
    state.removeChild (state.getChildWithName ("PATTERN"), nullptr);
    state.appendChild (pat, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("presetGenre", presetGenre, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void Trommel8Processor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (! xml || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    const auto pat = state.getChildWithName ("PATTERN");
    if (pat.isValid())
        for (int v = 0; v < kVoices; ++v)
        {
            const juce::Identifier id ("t" + juce::String (v));
            if (pat.hasProperty (id)) setBits (v, (uint32_t) pat[id].toString().getLargeIntValue());
        }
    state.removeChild (pat, nullptr);
    presetName = state.getProperty ("presetName", "Init").toString();
    presetGenre = state.getProperty ("presetGenre", "Init").toString();
    apvts.replaceState (state);
}

/* ---------- Audio-Export ---------- */
double Trommel8Processor::exportBpm() const
{
    if (! isStandalone() && syncParam->load() > 0.5f && hostBpm.load() > 1.0) return hostBpm.load();
    return bpmParam->load();
}

juce::String Trommel8Processor::exportKey (const ExportOptions& o) const
{
    juce::String k;
    k << o.bars << "|" << (int) o.respectMuteSolo << (int) o.includeMix << "|" << exportBpm() << "|" << sr;
    for (auto* p : getParameters())
        k << "|" << juce::String (p->getValue(), 4);
    for (int v = 0; v < kVoices; ++v) k << "|" << (juce::int64) getBits (v);
    return k;
}

juce::Array<juce::File> Trommel8Processor::renderExport (const ExportOptions& o, juce::String& info)
{
    RenderSettings rs;
    rs.sampleRate = sr > 1000 ? sr : 48000.0;
    rs.bpm = exportBpm();
    rs.bars = juce::jlimit (1, 64, o.bars);
    rs.swing = swingParam->load();
    rs.accent = accentParam->load();
    rs.pattern = currentPattern();
    rs.chokeHats = chokeParam->load() > 0.5f;
    for (int v = 0; v < kVoices; ++v) rs.hatOpen[v] = openParams[(size_t) v] && openParams[(size_t) v]->load() > 0.5f;
    for (int v = 0; v < kVoices; ++v)
    {
        for (int k = 0; k < kKnobs; ++k) rs.knobs[v][k] = knobParams[(size_t) (v * kKnobs + k)]->load();
        rs.level[v] = levelParams[(size_t) v]->load();
    }
    const auto stems = renderStems (rs);

    bool anySolo = false;
    for (int v = 0; v < kVoices; ++v) anySolo = anySolo || soloParams[(size_t) v]->load() > 0.5f;
    const float master = std::pow (masterParam->load(), 2.0f) * 0.6f;

    const auto now = juce::Time::getCurrentTime();
    const auto bpmText = juce::String (rs.bpm, rs.bpm == std::floor (rs.bpm) ? 0 : 1);
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory)
                   .getChildFile ("TROMMEL-8 Exports")
                   .getChildFile (now.formatted ("%Y-%m-%d %H-%M-%S") + " " + bpmText + " BPM");
    if (! dir.createDirectory()) { info = "Ordner nicht anlegbar"; return {}; }

    auto writeWav = [&] (const juce::File& f, const std::vector<float>& l, const std::vector<float>& r) -> bool
    {
        f.deleteFile();
        std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
        if (! os) return false;
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rs.sampleRate, 2, 24, {}, 0));
        if (! w) return false;
        os.release();
        const float* ch[2] = { l.data(), r.data() };
        return w->writeFromFloatArrays (ch, 2, (int) l.size());
    };

    juce::Array<juce::File> files;
    const size_t len = stems[0].size();
    std::vector<float> mixL (len, 0.0f), mixR (len, 0.0f);
    int exported = 0;
    for (int v = 0; v < kVoices; ++v)
    {
        if (o.respectMuteSolo && ! voiceAudible (v, anySolo)) continue;
        if ((rs.pattern.bits[(size_t) v] & 0xFFFFu) == 0) continue;   // leere Spur
        float gl, gr; panGains (panParams[(size_t) v]->load(), gl, gr);
        std::vector<float> l (len), r (len);
        const auto& d = stems[(size_t) v];
        for (size_t i = 0; i < len; ++i)
        {
            l[i] = d[i] * master * gl; r[i] = d[i] * master * gr;
            mixL[i] += l[i]; mixR[i] += r[i];
        }
        const auto name = juce::String (v + 1).paddedLeft ('0', 2) + " " + voiceName (v) + " " + bpmText + "bpm.wav";
        auto f = dir.getChildFile (name);
        if (writeWav (f, l, r)) { files.add (f); ++exported; }
    }
    if (o.includeMix && exported > 0)
    {
        for (size_t i = 0; i < len; ++i) { mixL[i] = softLimit (mixL[i]); mixR[i] = softLimit (mixR[i]); }
        auto f = dir.getChildFile ("00 Mix " + bpmText + "bpm.wav");
        if (writeWav (f, mixL, mixR)) files.insert (0, f);
    }
    info = juce::String (exported) + (exported == 1 ? " Spur" : " Spuren") + (o.includeMix ? " + Mix" : "")
         + ", " + juce::String (rs.bars) + (rs.bars == 1 ? " Takt @ " : " Takte @ ") + bpmText + " BPM";
    return files;
}

juce::AudioProcessorEditor* Trommel8Processor::createEditor() { return new Trommel8Editor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Trommel8Processor(); }
