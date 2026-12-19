#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace traube;

// Parameter, die zu Zurück/Speicherplätzen gehören
static const juce::StringArray patternIds { "deg1", "deg2", "deg3", "deg4", "seed", "density", "sync", "notes", "length", "accent",
                                            "swing", "strum", "octave", "root", "scale", "voicing", "bass", "anticipate",
                                            "sound", "cutoff", "decay", "release", "chorus", "reverb" };

juce::AudioProcessorValueTreeState::ParameterLayout TraubeProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto i = [&] (const char* id, const char* n, int lo, int hi, int d) { l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, n, lo, hi, d)); };
    auto f = [&] (const char* id, const char* n, float lo, float hi, float d, float step = 0) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, n, NormalisableRange<float> (lo, hi, step), d)); };
    auto b = [&] (const char* id, const char* n, bool d) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, n, d)); };
    auto c = [&] (const char* id, const char* n, StringArray o, int d) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, n, o, d)); };

    i ("deg1", "Chord 1 Degree", 1, 7, 1); i ("deg2", "Chord 2 Degree", 1, 7, 6);
    i ("deg3", "Chord 3 Degree", 1, 7, 4); i ("deg4", "Chord 4 Degree", 1, 7, 5);
    i ("seed", "Rhythm Seed", 1, 99999, 7);
    i ("density", "Density", 1, 16, 5);
    f ("sync", "Syncopation", 0, 100, 65, 1);
    i ("notes", "Colour", 3, 6, 5);
    f ("length", "Length", 0, 100, 35, 1);
    f ("accent", "Accent", 0, 100, 60, 1);
    f ("swing", "Swing", 0, 100, 15, 1);
    f ("strum", "Strum", 0, 60, 8, 1);
    i ("octave", "Octave", -2, 2, 0);
    c ("root", "Root", StringArray (kRoots, 12), 9);
    c ("scale", "Scale", StringArray (kScales, 7), 1);
    c ("voicing", "Voicing", StringArray (kVoicings, 4), 0);
    b ("bass", "Bass", true);
    b ("anticipate", "Anticipate", true);
    b ("keys", "Keys Transpose", true);
    b ("play", "Play (internal clock)", false);
    f ("bpm", "Tempo (internal)", 60, 180, 122, 0.1f);
    b ("synth", "Internal Synth", true);
    c ("sound", "Sound", { "Stab", "Organ", "E-Piano", "Pad" }, 0);
    f ("cutoff", "Cutoff", 0, 1, 0.55f); f ("decay", "Decay", 0, 1, 0.4f); f ("release", "Release", 0, 1, 0.2f);
    f ("chorus", "Chorus", 0, 1, 0.3f);  f ("reverb", "Reverb", 0, 1, 0.2f); f ("volume", "Volume", 0, 1, 0.7f);
    return l;
}

TraubeProcessor::TraubeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TRAUBE", createLayout())
{
    current = getSettings();
    pattern = build (current);
}

bool TraubeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void TraubeProcessor::prepareToPlay (double sr, int block)
{
    synth.prepare (sr);
    reverb.setSampleRate (sr);
    reverb.reset();
    scratch.setSize (2, juce::jmax (block, 16));
    out.ensureSize (8192);
    player.reset();
    internalPos = 0; previewLeft = 0; previewCount = 0;
    playStep = -1;
}

Settings TraubeProcessor::getSettings() const
{
    Settings s;
    static constexpr const char* d[] = { "deg1", "deg2", "deg3", "deg4" };
    for (size_t i = 0; i < 4; ++i) s.deg[i] = juce::roundToInt (get (d[i])) - 1;
    auto n = [this] (const char* id) { return juce::roundToInt (get (id)); };
    s.seed = n ("seed"); s.density = n ("density"); s.notes = n ("notes"); s.octave = n ("octave");
    s.root = n ("root"); s.scale = n ("scale"); s.voicing = n ("voicing");
    s.sync = get ("sync"); s.length = get ("length"); s.accent = get ("accent"); s.swing = get ("swing");
    s.bass = get ("bass") > 0.5f; s.anticipate = get ("anticipate") > 0.5f;
    for (size_t i = 0; i < 3; ++i) s.edits[i] = edits[i].load();
    return s;
}

void TraubeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const double sr = getSampleRate();
    buffer.clear();
    if (n == 0) return;

    const auto s = getSettings();
    if (s != current) { current = s; pattern = build (s); }

    // --- Transport: läuft die DAW, gilt ihre Position; sonst startet Play die eigene Uhr
    double hostPos = 0, bpm = get ("bpm");
    bool hostPlays = false, haveTempo = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) if (*b > 0) { bpm = *b; haveTempo = true; }
            if (pos->getIsPlaying())
                if (auto q = pos->getPpqPosition()) { hostPlays = true; hostPos = *q * 4; }
        }
    hostBpm = haveTempo ? bpm : 0;
    const double stepsPerSample = bpm * 4 / 60 / sr;
    const bool runs = hostPlays || get ("play") > 0.5f;

    out.clear();
    auto at = [n] (double sample) { return juce::jlimit (0, n - 1, (int) sample); };
    auto send = [&] (int sample, int note, int vel)
    {
        out.addEvent (vel > 0 ? juce::MidiMessage::noteOn (1, note, (juce::uint8) juce::jlimit (1, 127, vel)) : juce::MidiMessage::noteOff (1, note), sample);
    };

    // --- eingehendes MIDI: Tasten transponieren (C3 = Original) oder spielen den Synth direkt
    const bool transpose = get ("keys") > 0.5f;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (transpose && m.isNoteOnOrOff()) { if (m.isNoteOn()) keyShift = juce::jlimit (-24, 24, m.getNoteNumber() - 60); }
        else out.addEvent (m, meta.samplePosition);
    }
    if (! transpose) keyShift = 0;

    if (runs)
    {
        const double from = hostPlays ? hostPos : internalPos;
        const double to = from + n * stepsPerSample;
        internalPos = to;
        player.process (pattern, from, to, get ("strum") * 0.001 * sr * stepsPerSample, keyShift,
                        [&] (double t, int note, int vel) { send (at ((t - from) / stepsPerSample), note, vel); });
        playStep = ((int) std::floor (from) % kLoop + kLoop) % kLoop;
    }
    else
    {
        if (player.isRunning()) player.stop (0, [&] (double, int note, int) { send (0, note, 0); });
        internalPos = 0;
        playStep = -1;
    }

    // --- Akkord vorhören
    const int wanted = previewRequest.exchange (-1);
    if (previewCount > 0 && (wanted >= 0 || runs || (previewLeft -= n) <= 0))
    {
        for (int i = 0; i < previewCount; ++i) send (0, previewNotes[(size_t) i], 0);
        previewCount = 0;
    }
    if (wanted >= 0 && ! runs)
    {
        const auto& c = pattern.chords[(size_t) (wanted % kBars)];
        for (int i = 0; i < c.count; ++i)
        {
            const int note = c.note[(size_t) i] + keyShift;
            if (note < 0 || note > 127) continue;
            previewNotes[(size_t) previewCount++] = note;
            send (0, note, 96);
        }
        previewLeft = (int) (sr * 0.7);
    }

    // --- Klang, samplegenau
    const bool useSynth = get ("synth") > 0.5f;
    synth.setParams ({ juce::roundToInt (get ("sound")), get ("cutoff"), get ("decay"), get ("release"), get ("chorus"), get ("volume") });
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);
    int done = 0;
    for (const auto meta : out)
    {
        const auto m = meta.getMessage();
        const int p = juce::jlimit (done, n, meta.samplePosition);
        if (p > done) { synth.render (l + done, r + done, p - done); done = p; }
        if (m.isNoteOn()) { if (useSynth) synth.noteOn (m.getNoteNumber(), m.getVelocity()); }
        else if (m.isNoteOff()) synth.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) synth.allOff();
    }
    if (done < n) synth.render (l + done, r + done, n - done);

    juce::Reverb::Parameters rp;
    const float wet = get ("reverb");
    rp.roomSize = 0.45f + 0.45f * wet; rp.damping = 0.45f; rp.width = 1; rp.wetLevel = wet * 0.45f; rp.dryLevel = 0.5f; // 0.5 * 2 = 1
    reverb.setParameters (rp);
    reverb.processStereo (l, r, n);

    midi.swapWith (out);
}

//==============================================================================
void TraubeProcessor::set (const juce::String& id, float value)
{
    auto* p = apvts.getParameter (id);
    const float v = p->convertTo0to1 (value);
    if (juce::approximatelyEqual (v, p->getValue())) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (v);
    p->endChangeGesture();
}

void TraubeProcessor::toggleStep (int lane, int step)
{
    const bool now = build (getSettings()).lanes[(size_t) lane][(size_t) step];
    auto e = edits[(size_t) lane].load();
    e |= 1u << (16 + step);
    e = now ? e & ~(1u << step) : e | 1u << step;
    edits[(size_t) lane] = e;
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

void TraubeProcessor::rollHarmony()
{
    const auto d = traube::rollHarmony (getSettings(), [this] { return random.nextDouble(); });
    for (int i = 0; i < kBars; ++i) set ("deg" + juce::String (i + 1), (float) d[(size_t) i] + 1);
}

void TraubeProcessor::rollRhythm()
{
    for (auto& e : edits) e = 0;
    set ("seed", (float) (1 + random.nextInt (99999)));
}

// Alle Pattern- und Klangparameter über ihren vollen Bereich. Tempo, Lautstärke und Schalter wie Play bleiben.
void TraubeProcessor::randomAll()
{
    for (auto& id : patternIds)
        if (! id.startsWith ("deg"))
        {
            auto* p = apvts.getParameter (id);
            set (id, p->convertFrom0to1 (id == "cutoff" ? 0.15f + 0.85f * random.nextFloat() : random.nextFloat()));
        }
    for (auto& e : edits) e = 0;
    rollHarmony();      // zuletzt: richtet sich nach der neuen Skala
}

TraubeProcessor::Snapshot TraubeProcessor::takeSnapshot() const
{
    Snapshot s;
    for (auto& id : patternIds) s.values.push_back (apvts.getRawParameterValue (id)->load());
    for (size_t i = 0; i < 3; ++i) s.edits[i] = edits[i].load();
    s.valid = true;
    return s;
}

void TraubeProcessor::applySnapshot (const Snapshot& s)
{
    if (! s.valid || (int) s.values.size() != patternIds.size()) return;
    for (int i = 0; i < patternIds.size(); ++i)
        if (std::isfinite (s.values[(size_t) i])) set (patternIds[i], s.values[(size_t) i]);
    for (size_t i = 0; i < 3; ++i) edits[i] = s.edits[i];
}

TraubeProcessor::Snapshot TraubeProcessor::getSlot (int i) const
{
    const juce::ScopedLock sl (slotLock);
    return slots[(size_t) i];
}

void TraubeProcessor::storeSlot (int i)
{
    { const juce::ScopedLock sl (slotLock); slots[(size_t) i] = takeSnapshot(); }
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

//==============================================================================
static juce::String joinEdits (const std::array<uint32_t, 3>& e)
{
    return juce::String::toHexString ((int) e[0]) + " " + juce::String::toHexString ((int) e[1]) + " " + juce::String::toHexString ((int) e[2]);
}
static std::array<uint32_t, 3> parseEdits (const juce::String& t)
{
    const auto a = juce::StringArray::fromTokens (t, false);
    std::array<uint32_t, 3> e {};
    for (int i = 0; i < juce::jmin (3, a.size()); ++i) e[(size_t) i] = (uint32_t) a[i].getHexValue32();
    return e;
}

void TraubeProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::XmlElement root ("TRAUBE_STATE");
    root.setAttribute ("version", 1);
    root.setAttribute ("edits", joinEdits ({ edits[0].load(), edits[1].load(), edits[2].load() }));
    if (auto x = apvts.copyState().createXml()) root.addChildElement (x.release());
    for (int i = 0; i < (int) slots.size(); ++i)
    {
        const auto s = getSlot (i);
        if (! s.valid) continue;
        auto* e = root.createNewChildElement ("SLOT");
        e->setAttribute ("index", i);
        e->setAttribute ("edits", joinEdits (s.edits));
        for (int k = 0; k < patternIds.size(); ++k)
            if (std::isfinite (s.values[(size_t) k])) e->setAttribute (patternIds[k], (double) s.values[(size_t) k]);
    }
    copyXmlToBinary (root, dest);
}

void TraubeProcessor::setStateInformation (const void* data, int size)
{
    const auto root = getXmlFromBinary (data, size);
    if (root == nullptr || ! root->hasTagName ("TRAUBE_STATE")) return;
    if (auto* x = root->getChildByName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*x));
    const auto e = parseEdits (root->getStringAttribute ("edits"));
    for (size_t i = 0; i < 3; ++i) edits[i] = e[i];

    const juce::ScopedLock sl (slotLock);
    slots = {};
    for (auto* s : root->getChildWithTagNameIterator ("SLOT"))
    {
        const int i = s->getIntAttribute ("index", -1);
        if (i < 0 || i >= (int) slots.size()) continue;
        Snapshot n;
        for (auto& id : patternIds)
            n.values.push_back (s->hasAttribute (id) ? (float) s->getDoubleAttribute (id)
                                                     : std::numeric_limits<float>::quiet_NaN());   // Plätze aus 1.0 haben keinen Klang: der aktuelle bleibt
        n.edits = parseEdits (s->getStringAttribute ("edits"));
        n.valid = true;
        slots[(size_t) i] = n;
    }
}

//==============================================================================
juce::MidiFile TraubeProcessor::makeMidiFile (Part part) const
{
    constexpr int perStep = 240;                      // 960 Ticks pro Viertel
    constexpr double end = kLoop * perStep;
    const auto p = build (getSettings());
    const double strum = get ("strum") * 0.001 * getBpm() * 4 / 60 * perStep;

    juce::MidiMessageSequence t;
    t.addEvent (juce::MidiMessage::textMetaEvent (3, part == Part::Bass ? "Traube Bass" : part == Part::Chords ? "Traube Chords" : "Traube"));
    t.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / getBpm())));
    t.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4));
    for (int i = 0; i < p.count; ++i)
    {
        const auto& e = p.events[(size_t) i];
        const auto& c = p.chords[(size_t) e.chord];
        for (int v = 0; v < c.count; ++v)
        {
            const bool isBass = c.hasBass && v == 0;
            if ((part == Part::Bass && ! isBass) || (part == Part::Chords && isBass)) continue;
            const double on = std::round (e.at * perStep + v * strum);
            if (on > end - 24) continue;
            // die nächste gleiche Note begrenzt das Ende, damit sich nichts überlappt
            double off = std::min (end, std::max (on + 24, std::round ((e.at + e.dur) * perStep)));
            for (int k = i + 1; k < p.count; ++k)
            {
                const auto& c2 = p.chords[(size_t) p.events[(size_t) k].chord];
                for (int w = 0; w < c2.count; ++w)
                    if (c2.note[(size_t) w] == c.note[(size_t) v])
                    {
                        const double next = std::round (p.events[(size_t) k].at * perStep + w * strum);
                        if (next > on) off = std::min (off, next);
                    }
            }
            t.addEvent (juce::MidiMessage::noteOn (1, c.note[(size_t) v], (juce::uint8) e.velocity), on);
            t.addEvent (juce::MidiMessage::noteOff (1, c.note[(size_t) v]), off);
        }
    }
    t.sort();
    t.addEvent (juce::MidiMessage::endOfTrack(), end);
    juce::MidiFile f;
    f.setTicksPerQuarterNote (960);
    f.addTrack (t);
    return f;
}

juce::File TraubeProcessor::exportMidi (Part part) const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Traube");
    if (! dir.createDirectory()) dir = juce::File::getSpecialLocation (juce::File::tempDirectory);
    const auto s = getSettings();
    const juce::String kind = part == Part::Bass ? "Bass" : part == Part::Chords ? "Chords" : "All";
    const auto f = dir.getNonexistentChildFile ("Traube_" + kind + "_" + juce::String (kRoots[s.root]).replace ("#", "is") + "_"
                                                + juce::String (kScales[s.scale]).replace (" ", ""), ".mid", false);
    juce::FileOutputStream o (f);
    return o.openedOk() && makeMidiFile (part).writeTo (o, 0) ? f : juce::File();
}

juce::AudioProcessorEditor* TraubeProcessor::createEditor() { return new TraubeEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TraubeProcessor(); }
