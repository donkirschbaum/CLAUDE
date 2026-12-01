// Ritmo – Plugin-Prozessor.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstring>

using namespace ritmo;

// Startrhythmus (Son Montuno), damit das Plugin auch ohne geöffnete Oberfläche spielt.
static const char* kDefaultPattern =
    "{\"n\":\"Son Montuno\",\"key\":\"p0\",\"bpm\":96,\"st\":16,\"t\":{"
    "\"clave\":\"x..x..x...x.x...\",\"bell\":\"x.h.x.h.x.h.x.h.\",\"bongo\":\"o.tlo.t.o.tlo.tl\","
    "\"conga\":\"t.t.s.t.t.t.o.o.\",\"tumba\":\"..............o.\",\"guiro\":\"l.ssl.ssl.ssl.ss\","
    "\"shaker\":\"x.g.x.g.x.g.x.g.\"}}";

RitmoProcessor::RitmoProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    events.reserve (1024);
    host.store (! isStandalone());
    engine.setPattern (parsePattern (juce::JSON::parse (kDefaultPattern)));
}

void RitmoProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare (sampleRate);
    wasPlaying = false;
}

bool RitmoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

/* ---------- Audio ---------- */
void RitmoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    // Nachrichten aus der Oberfläche übernehmen
    {
        const juce::SpinLock::ScopedTryLockType tl (lock);
        if (tl.isLocked())
        {
            if (inbox.hasSettings) { engine.setSettings (inbox.settings); inbox.hasSettings = false; }
            if (inbox.hasPat) { engine.setPattern (inbox.pat); inbox.hasPat = false; }
            if (inbox.hasQueue)
            {
                if (wasPlaying) engine.queuePattern (inbox.qpat, inbox.qFill);
                else engine.setPattern (inbox.qpat);
                inbox.hasQueue = false;
            }
            for (; inbox.fills > 0; --inbox.fills) engine.triggerFill (wasPlaying);
            for (int i = 0; i < inbox.nHits; ++i) engine.hit (inbox.hits[(size_t) i].first, inbox.hits[(size_t) i].second, .9f);
            inbox.nHits = 0;
        }
    }

    // Transport: DAW (Host) oder eigene Clock
    const bool hostMode = host.load();
    double bpm = bpmInt.load(), ppq0 = 0;
    bool playing = false;
    if (hostMode)
    {
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (auto q = pos->getPpqPosition()) { ppq0 = *q; playing = pos->getIsPlaying(); }
            }
        hostBpm.store (bpm);
    }
    else
    {
        playing = playInt.load();
        if (playing && ! wasPlaying) internalPpq = 0;
        ppq0 = internalPpq;
    }
    bpm = juce::jlimit (20.0, 400.0, bpm);
    const double pps = bpm / 60.0 / sr;   // Viertel pro Sample
    transportPlaying.store (playing);

    events.clear();
    if (playing)
    {
        const double ppqEnd = ppq0 + n * pps;
        if (! wasPlaying) engine.resetSequencer();
        int curSub = engine.sub(), curSt = engine.steps();
        if (! wasPlaying || std::abs (ppq0 - lastPpqEnd) > 1e-3)
            nextStep = (int64_t) std::ceil (ppq0 * curSub - 0.04);
        const double swing = engine.settings().swing;
        bool swapPlanned = false;
        for (int guard = 0; guard < 64; ++guard)
        {
            int64_t k = nextStep; int sb = curSub, stp = curSt; bool swap = false;
            int pos = (int) (((k % stp) + stp) % stp);
            if (pos == 0 && engine.hasQueued() && ! swapPlanned)
            {
                // Wechsel am Taktanfang; Raster des neuen Rhythmus (16tel oder Triolen) übernehmen
                const double barPpq = (double) k / sb;
                sb = engine.queuedSub(); stp = engine.queuedSteps();
                k = (int64_t) std::llround (barPpq * sb); pos = 0; swap = true;
            }
            const double sw = (stp == 16 && (k & 1)) ? swing * 0.5 : 0.0;
            const double ft = ((double) k + sw) / sb;
            if (ft >= ppqEnd) break;
            if (k >= 0 && events.size() < events.capacity())
            {
                const int off = juce::jlimit (0, n - 1, (int) std::floor ((ft - ppq0) / pps));
                events.push_back ({ off, 0, pos, swap, { 0, 0, 0 }, 0 });
            }
            if (swap) { swapPlanned = true; curSub = sb; curSt = stp; }
            nextStep = k + 1;
        }
        lastPpqEnd = ppqEnd;
        if (! hostMode) internalPpq = ppqEnd;
    }
    else if (wasPlaying) engine.stopSequencer();
    wasPlaying = playing;

    // MIDI-Noten spielen die Instrumente (C1 = Clave, C#1 = Campana, …)
    for (const auto meta : midi)
    {
        if (events.size() >= events.capacity()) break;
        const int len = meta.numBytes;
        if (len != 3) continue;
        Ev e { juce::jlimit (0, juce::jmax (0, n - 1), meta.samplePosition), 1, 0, false, { 0, 0, 0 }, len };
        for (int i = 0; i < len; ++i) e.d[i] = meta.data[i];
        events.push_back (e);
    }
    for (size_t i = 1; i < events.size(); ++i)
        for (size_t j = i; j > 0 && events[j - 1].off > events[j].off; --j) std::swap (events[j - 1], events[j]);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    int at = 0;
    for (const auto& e : events)
    {
        if (e.off > at) { engine.render (L + at, R ? R + at : nullptr, e.off - at); at = e.off; }
        if (e.type == 0) engine.doStep (e.pos, e.swap);
        else if ((e.d[0] & 0xF0) == 0x90 && e.d[2] > 0)
        {
            const int inst = e.d[1] - 36;
            if (inst >= 0 && inst < NI) engine.hit (inst, kInstVars[inst][0], .4f + .7f * (e.d[2] / 127.f));
        }
    }
    if (at < n) engine.render (L + at, R ? R + at : nullptr, n - at);
    midi.clear();
}

/* ---------- Oberfläche ---------- */
Pattern RitmoProcessor::parsePattern (const juce::var& p)
{
    Pattern out;
    const int st = (int) p.getProperty ("st", 16);
    out.st = st == 12 ? 12 : 16;
    if (auto* o = p.getProperty ("t", {}).getDynamicObject())
        for (const auto& prop : o->getProperties())
        {
            const int i = instIndex (prop.name.toString().toStdString());
            if (i < 0) continue;
            const auto s = prop.value.toString();
            for (int k = 0; k < out.st && k < s.length(); ++k)
            {
                const char c = (char) s[k];
                out.t[i][k] = std::strchr (kInstVars[i], c) != nullptr && c != 0 ? c : '.';
            }
        }
    return out;
}

Settings RitmoProcessor::makeSettings (const juce::var& u)
{
    Settings s;
    s.kit = juce::jlimit (0, NKITS - 1, (int) u.getProperty ("kit", 0));
    s.inten = (float) (double) u.getProperty ("inten", .6);
    s.jam = (float) (double) u.getProperty ("jam", .2);
    s.swing = (float) (double) u.getProperty ("swing", 0.0);
    s.rev = (bool) u.getProperty ("rev", true);
    if (auto* mix = u.getProperty ("mix", {}).getDynamicObject())
        for (int i = 0; i < NI; ++i)
        {
            const auto m = mix->getProperty (kInstIds[i]);
            if (! m.isObject()) continue;
            s.vol[i] = (float) (double) m.getProperty ("v", s.vol[i]);
            s.mute[i] = (bool) m.getProperty ("m", false);
            s.solo[i] = (bool) m.getProperty ("s", false);
        }
    return s;
}

void RitmoProcessor::applyUi (const juce::var& u)
{
    const Settings s = makeSettings (u);
    if (u.hasProperty ("host")) host.store ((bool) u["host"]);
    if (u.hasProperty ("bpm")) bpmInt.store (juce::jlimit (40.f, 260.f, (float) (double) u["bpm"]));
    const juce::SpinLock::ScopedLockType sl (lock);
    inbox.settings = s; inbox.hasSettings = true;
}

void RitmoProcessor::effectivePattern()
{
    // Wurde ein vorgemerkter Rhythmus inzwischen übernommen, gilt er als aktuell.
    if (! queuedPat.isVoid() && engine.swapCount.load() != queueSwapBase)
    {
        if (auto* o = ui.getDynamicObject()) o->setProperty ("pat", queuedPat);
        queuedPat = juce::var();
    }
}

void RitmoProcessor::handleUI (const juce::var& m)
{
    const juce::String t = m["t"].toString();
    if (t == "ui")
    {
        ui = m["u"];
        if (! ui.isObject()) return;
        applyUi (ui);
    }
    else if (t == "pat")
    {
        const auto p = parsePattern (m["p"]);
        if (auto* o = ui.getDynamicObject()) o->setProperty ("pat", m["p"]);
        queuedPat = juce::var();
        const juce::SpinLock::ScopedLockType sl (lock);
        inbox.pat = p; inbox.hasPat = true; inbox.hasQueue = false;
    }
    else if (t == "queue")
    {
        const auto p = parsePattern (m["p"]);
        queuedPat = m["p"]; queueSwapBase = engine.swapCount.load();
        const juce::SpinLock::ScopedLockType sl (lock);
        inbox.qpat = p; inbox.hasQueue = true; inbox.qFill = (bool) m["fill"];
    }
    else if (t == "play") playInt.store ((bool) m["v"]);
    else if (t == "fill") { const juce::SpinLock::ScopedLockType sl (lock); ++inbox.fills; }
    else if (t == "hit")
    {
        const int i = instIndex (m["id"].toString().toStdString());
        const auto c = m["c"].toString();
        if (i < 0 || c.isEmpty()) return;
        const juce::SpinLock::ScopedLockType sl (lock);
        if (inbox.nHits < (int) inbox.hits.size()) inbox.hits[(size_t) inbox.nHits++] = { i, (char) c[0] };
    }
}

juce::var RitmoProcessor::restoreState()
{
    effectivePattern();
    auto* o = new juce::DynamicObject();
    o->setProperty ("t", "restore");
    o->setProperty ("u", ui);
    o->setProperty ("standalone", isStandalone());
    o->setProperty ("host", host.load());
    return juce::var (o);
}

/* ---------- Zustand ---------- */
void RitmoProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    effectivePattern();
    juce::ValueTree st ("RITMO");
    st.setProperty ("ui", juce::JSON::toString (ui, true), nullptr);
    st.setProperty ("host", host.load(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, destData);
}

void RitmoProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (! xml || ! xml->hasTagName ("RITMO")) return;
    auto st = juce::ValueTree::fromXml (*xml);
    ui = juce::JSON::parse (st["ui"].toString());
    queuedPat = juce::var();
    if (ui.isObject())
    {
        applyUi (ui);
        const auto p = ui["pat"];
        if (p.isObject())
        {
            const auto pat = parsePattern (p);
            const juce::SpinLock::ScopedLockType sl (lock);
            inbox.pat = pat; inbox.hasPat = true;
        }
    }
    host.store ((bool) st.getProperty ("host", ! isStandalone()));
}

/* ---------- Audio-Export ---------- */
double RitmoProcessor::exportBpm() const
{
    if (host.load() && hostBpm.load() > 0) return hostBpm.load();
    return bpmInt.load();
}

juce::String RitmoProcessor::exportKey (const ExportOptions& o)
{
    effectivePattern();
    return juce::JSON::toString (ui, true) + "|" + juce::String (exportBpm(), 2) + "|" + juce::String (o.bars)
         + (o.fill ? "f" : "") + (o.stems ? "s" : "") + "|" + juce::String (sr);
}

static bool writeWav (const juce::File& f, const float* const* ch, int n, double rate)
{
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
    if (os == nullptr) return false;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rate, 2, 24, {}, 0));
    if (w == nullptr) return false;
    os.release();
    return w->writeFromFloatArrays (ch, 2, n);
}

juce::Array<juce::File> RitmoProcessor::renderExport (const ExportOptions& o, juce::String& info)
{
    effectivePattern();
    juce::var pv = ui.isObject() ? ui["pat"] : juce::var();
    if (! pv.isObject()) pv = juce::JSON::parse (kDefaultPattern);
    const Pattern pat = parsePattern (pv);
    const Settings s = ui.isObject() ? makeSettings (ui) : Settings();
    const double rate = sr > 0 ? sr : 48000.0;
    const double bpm = juce::jlimit (20.0, 400.0, exportBpm());
    const int bars = juce::jlimit (1, 64, o.bars);
    const int sub = pat.st == 12 ? 3 : 4, nSteps = bars * pat.st;
    const double stepLen = rate * 60.0 / bpm / sub;
    const int loopLen = (int) std::llround (nSteps * stepLen), tail = (int) (rate * 2.5), total = loopLen + tail;

    auto eng = std::make_unique<Engine>();
    eng->prepare (rate);
    eng->setSettings (s);
    eng->setPattern (pat);
    eng->resetSequencer();

    const int NS = NI + 1;
    juce::AudioBuffer<float> mix (2, total), stL, stR;
    mix.clear();
    if (o.stems) { stL.setSize (NS, total); stR.setSize (NS, total); stL.clear(); stR.clear(); }
    std::vector<float*> pl ((size_t) NS), pr ((size_t) NS);
    int at = 0;
    auto renderTo = [&] (int end)
    {
        end = juce::jlimit (0, total, end);
        if (end <= at) return;
        if (o.stems)
            for (int k = 0; k < NS; ++k) { pl[(size_t) k] = stL.getWritePointer (k) + at; pr[(size_t) k] = stR.getWritePointer (k) + at; }
        eng->render (mix.getWritePointer (0) + at, mix.getWritePointer (1) + at, end - at,
                     o.stems ? pl.data() : nullptr, o.stems ? pr.data() : nullptr);
        at = end;
    };
    for (int k = 0; k < nSteps; ++k)
    {
        const double sw = (pat.st == 16 && (k & 1)) ? s.swing * 0.5 : 0.0;
        renderTo ((int) std::llround ((k + sw) * stepLen));
        if (o.fill && k == (bars - 1) * pat.st + pat.st / 2) eng->triggerFill (true);
        eng->doStep (k % pat.st, false);
    }
    renderTo (total);

    // Ausklang an den Anfang falten: die Datei loopt nahtlos
    auto fold = [&] (juce::AudioBuffer<float>& b)
    {
        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            float* d = b.getWritePointer (c);
            for (int i = 0; i < tail && loopLen + i < total; ++i) d[i % loopLen] += d[loopLen + i];
        }
    };
    fold (mix);
    if (o.stems) { fold (stL); fold (stR); }

    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Ritmo Exports");
    if (! dir.createDirectory()) dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Ritmo Exports");
    dir.createDirectory();
    const juce::String name = juce::File::createLegalFileName (pv["n"].toString().isEmpty() ? juce::String ("Ritmo") : pv["n"].toString());
    const juce::String bpmStr = juce::String (bpm, std::abs (bpm - std::round (bpm)) < 0.05 ? 0 : 1);
    const juce::String base = "Ritmo " + name + " " + bpmStr + " BPM " + juce::String (bars) + " Takte" + (o.fill ? " Fill" : "");

    juce::Array<juce::File> files;
    if (! o.stems)
    {
        const auto f = dir.getChildFile (base + ".wav");
        const float* ch[2] = { mix.getReadPointer (0), mix.getReadPointer (1) };
        if (writeWav (f, ch, loopLen, rate)) files.add (f);
    }
    else
    {
        const auto sub2 = dir.getChildFile (base);
        sub2.createDirectory();
        static const char* names[] = { "Clave", "Campana", "Guiro", "Maracas", "Bongo", "Conga", "Tumba", "Timbales", "Cajon",
                                       "Djembe", "Agogo", "Shekere", "Tambora", "Surdo", "Triangel", "Palmas", "Becken", "Hall" };
        for (int k = 0; k < NS; ++k)
        {
            float peak = 0;
            for (int c = 0; c < 2; ++c) { auto* b = c == 0 ? &stL : &stR; peak = juce::jmax (peak, b->getMagnitude (k, 0, loopLen)); }
            if (peak < 1e-4f) continue;   // stumme Spuren weglassen
            const auto f = sub2.getChildFile (juce::String (k < NI ? k + 1 : NS).paddedLeft ('0', 2) + " " + names[k] + ".wav");
            const float* ch[2] = { stL.getReadPointer (k), stR.getReadPointer (k) };
            if (writeWav (f, ch, loopLen, rate)) files.add (f);
        }
    }
    info = juce::String (bars) + (bars == 1 ? " Takt" : " Takte") + " · " + bpmStr + " BPM · " + pv["n"].toString()
         + (o.stems ? " · " + juce::String (files.size()) + " Spuren" : "");
    return files;
}

juce::AudioProcessorEditor* RitmoProcessor::createEditor() { return new RitmoEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RitmoProcessor(); }
