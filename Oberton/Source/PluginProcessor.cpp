#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace ob;

ObertonProcessor::ObertonProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    for (int i = 0; i < NGP; ++i) g[(size_t) i] = kGlobal[i].def;
    if (! juce::JUCEApplicationBase::isStandaloneApp()) g[g_play] = 1; else g[g_hst] = 0;      // in der DAW startet der Sequencer mit dem Transport
    for (auto& k : t) for (int i = 0; i < NTP; ++i) k[(size_t) i] = kTrack[i].def;
    auto gg = std::make_unique<juce::AudioProcessorParameterGroup> ("global", "Global", "|");
    for (int i = 0; i < NGP; ++i) if (kGlobal[i].host)
    {
        const juce::String grp (kGlobal[i].group), pre = grp == "dly" ? "Delay " : grp == "rev" ? "Reverb " : ""; juce::String n (kGlobal[i].name); if (pre.isNotEmpty() && ! n.startsWith (pre)) n = pre + n;
        auto p = std::make_unique<ObParam> (kGlobal[i].id, n, kGlobal[i], g[(size_t) i], g[(size_t) i].load()); gp[(size_t) i] = p.get(); gg->addChild (std::move (p));
    }
    addParameterGroup (std::move (gg));
    for (int k = 0; k < NT; ++k)
    {
        const auto no = juce::String (k + 1); auto q = std::make_unique<juce::AudioProcessorParameterGroup> ("t" + no, "Track " + no, "|");
        for (int i = 0; i < NTP; ++i) if (kTrack[i].host) { const juce::String gr (kTrack[i].group); auto p = std::make_unique<ObParam> ("t" + no + "_" + kTrack[i].id, "T" + no + " " + (gr == "amp" ? "Amp " : "") + kTrack[i].name, kTrack[i], t[(size_t) k][(size_t) i], kTrack[i].def); tp[(size_t) k][(size_t) i] = p.get(); q->addChild (std::move (p)); }
        addParameterGroup (std::move (q));
    }
    for (auto& p : pat) for (auto& k : p) for (auto& s : k.st) Engine::blank (s);
    for (auto& p : dirty) for (bool& d : p) d = true;
}
void ObertonProcessor::put (int k, int i, float v, bool gesture)
{
    if (k < -1 || k >= NT || i < 0 || i >= (k < 0 ? (int) NGP : (int) NTP) || ! std::isfinite (v)) return; const auto& inf = k < 0 ? kGlobal[i] : kTrack[i]; v = juce::jlimit (inf.min, inf.max, v);
    auto& s = k < 0 ? g[(size_t) i] : t[(size_t) k][(size_t) i]; auto* q = k < 0 ? gp[(size_t) i] : tp[(size_t) k][(size_t) i]; if (q == nullptr) { s = v; return; }
    if (std::abs (ObParam::to01 (inf, v) - q->getValue()) < 1e-7f) { s = v; return; } if (gesture) q->beginChangeGesture(); q->setValueNotifyingHost (ObParam::to01 (inf, v)); s = v; if (gesture) q->endChangeGesture();
}
void ObertonProcessor::setStep (int p, int k, int s, const float* a) { if (p < 0 || p >= NPAT || k < 0 || k >= NT || s < 0 || s >= MAXSTEP) return; for (int i = 0; i < SF; ++i) if (! std::isfinite (a[i])) return; const juce::SpinLock::ScopedLockType l (lock); std::memcpy (pat[p][k].st[s], a, sizeof (float) * SF); dirty[p][k] = true; any = true; }
void ObertonProcessor::setLen (int p, int k, float len, float spd) { if (p < 0 || p >= NPAT || k < 0 || k >= NT) return; const juce::SpinLock::ScopedLockType l (lock); pat[p][k].len = juce::jlimit (1.f, (float) MAXSTEP, len); pat[p][k].spd = juce::jlimit (0.f, 8.f, spd); dirty[p][k] = true; any = true; }
void ObertonProcessor::setChain (const std::vector<int>& c) { std::vector<int> n; n.reserve (NCHAIN); for (int x : c) if (x >= 0 && x < NPAT && n.size() < NCHAIN) n.push_back (x); const juce::SpinLock::ScopedLockType l (lock); chain.swap (n); chainDirty = true; any = true; }
void ObertonProcessor::uiNote (int k, int n, float v) { const auto w = nf.write (1); if (w.blockSize1 > 0) nb[(size_t) w.startIndex1] = { juce::jlimit (0, NT - 1, k), juce::jlimit (0, 127, n), v }; }
std::vector<Rec> ObertonProcessor::takeRec() { std::vector<Rec> o; const auto r = rf.read (rf.getNumReady()); for (int i = 0; i < r.blockSize1; ++i) o.push_back (rb[(size_t) (r.startIndex1 + i)]); for (int i = 0; i < r.blockSize2; ++i) o.push_back (rb[(size_t) (r.startIndex2 + i)]); return o; }

void ObertonProcessor::sync()
{
    for (int i = 0; i < NGP; ++i) engine.G[i] = g[(size_t) i].load (std::memory_order_relaxed); for (int k = 0; k < NT; ++k) for (int i = 0; i < NTP; ++i) engine.T[k].P[i] = t[(size_t) k][(size_t) i].load (std::memory_order_relaxed);
    if (any.load()) { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { any = false; for (int p = 0; p < NPAT; ++p) for (int k = 0; k < NT; ++k) if (dirty[p][k]) { std::memcpy (&engine.pat[p][k], &pat[p][k], sizeof (PTrack)); dirty[p][k] = false; } if (chainDirty) { engine.nchain = (int) chain.size(); for (size_t i = 0; i < chain.size(); ++i) engine.chain[i] = chain[i]; chainDirty = false; } } }
}
void ObertonProcessor::prepareToPlay (double sr, int) { sync(); engine.prepare (sr); }
bool ObertonProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled(); }
void ObertonProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2) { buf.clear(); return; } sync();
    bool on = false, daw = false; double ppq = 0; if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm(); b && *b > 0 && engine.G[g_hst] > .5f) engine.G[g_bpm] = (float) *b; if (auto q = pos->getPpqPosition()) { daw = true; ppq = *q; on = pos->getIsPlaying(); } }
    if (juce::JUCEApplicationBase::isStandaloneApp()) daw = on = false;
    engine.hostSeen = daw; engine.host (on, ppq); if (go.exchange (false)) engine.force = true; const int s = sel.load(); engine.sel = s; engine.recOn = rec.load();
    { const auto r = nf.read (nf.getNumReady()); auto f = [this] (const N& x) { engine.noteOn (x.t, x.n, x.v); }; for (int i = 0; i < r.blockSize1; ++i) f (nb[(size_t) (r.startIndex1 + i)]); for (int i = 0; i < r.blockSize2; ++i) f (nb[(size_t) (r.startIndex2 + i)]); }
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const int x = juce::jlimit (at, n, m.samplePosition); if (x > at) { engine.process (L + at, R + at, x - at); at = x; } const auto e = m.getMessage(); const int k = engine.G[g_mch] > .5f ? juce::jlimit (0, 15, e.getChannel() - 1) : s;
        if (e.isNoteOn()) engine.noteOn (k, e.getNoteNumber(), e.getFloatVelocity()); else if (e.isNoteOff()) { if (engine.G[g_mch] > .5f) engine.noteOff (k, e.getNoteNumber()); else for (int j = 0; j < NT; ++j) engine.noteOff (j, e.getNoteNumber()); } else if (e.isPitchWheel()) engine.bend ((float) (e.getPitchWheelValue() - 8192) / 4096.f); else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff();
    }
    if (n > at) engine.process (L + at, R + at, n - at); midi.clear(); for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    if (engine.nrec) { const auto w = rf.write (engine.nrec); for (int i = 0; i < w.blockSize1; ++i) rb[(size_t) (w.startIndex1 + i)] = engine.rec[i]; for (int i = 0; i < w.blockSize2; ++i) rb[(size_t) (w.startIndex2 + i)] = engine.rec[w.blockSize1 + i]; engine.nrec = 0; }
    for (size_t i = 0; i < meter.size(); ++i) meter[i].store (engine.met[i], std::memory_order_relaxed); for (size_t i = 0; i < scope.size(); ++i) scope[i].store (engine.scope[i], std::memory_order_relaxed);
}

// ---------- Einzelspur als Audio ----------
bool ObertonProcessor::hasSteps (int k) const
{
    if (k < 0 || k >= NT) return false; const juce::SpinLock::ScopedLockType l (lock); auto in = [&] (int p) { for (int s = 0; s < (int) pat[p][k].len; ++s) if (pat[p][k].st[s][s_on] > .5f) return true; return false; };
    if (chain.size() > 1) { for (int p : chain) if (in (p)) return true; return false; } return in (juce::jlimit (0, NPAT - 1, juce::roundToInt (g[g_pat].load()) - 1));
}
bool ObertonProcessor::renderTrack (int k, juce::AudioBuffer<float>& out, double& rate, double& bpm) const
{
    if (! hasSteps (k)) return false; auto e = std::make_unique<Engine>(); for (int i = 0; i < NGP; ++i) e->G[i] = g[(size_t) i].load(); for (int a = 0; a < NT; ++a) { for (int i = 0; i < NTP; ++i) e->T[a].P[i] = t[(size_t) a][(size_t) i].load(); e->T[a].P[t_mut] = a == k ? 0.f : 1.f; }
    { const juce::SpinLock::ScopedLockType l (lock); std::memcpy (e->pat, pat, sizeof pat); e->nchain = (int) chain.size(); for (size_t i = 0; i < chain.size(); ++i) e->chain[i] = chain[i]; }
    // Tempo der DAW, falls sie führt. Master-Drive und Glue bleiben weg, damit sich die Spuren in der DAW sauber mischen lassen.
    bpm = meter[37].load() > 1 && g[g_hst].load() > .5f ? (double) meter[37].load() : (double) g[g_bpm].load(); rate = getSampleRate() > 1000 ? getSampleRate() : 48000; e->G[g_bpm] = (float) bpm; e->G[g_play] = 1; e->G[g_hst] = 0; e->G[g_fil] = 0; e->G[g_mdr] = 0; e->G[g_cmp] = 0; e->prepare (rate);
    const int n = juce::roundToInt (e->totalSteps() * 15 / bpm * rate); if (n <= 0 || n > rate * 600) return false; out.setSize (2, n); for (int pass = 0; pass < 2; ++pass) e->process (out.getWritePointer (0), out.getWritePointer (1), n);   // der zweite Durchlauf enthält die Hallfahne des ersten
    return true;
}
juce::File ObertonProcessor::exportTrack (int k) const
{
    juce::AudioBuffer<float> b; double rate = 0, bpm = 0; if (! renderTrack (k, b, rate, bpm)) return {}; const juce::String nm = juce::JSON::parse (meta)["n"][k]["n"].toString();
    const auto name = juce::File::createLegalFileName (juce::String (k + 1).paddedLeft ('0', 2) + " " + (nm.isEmpty() ? "Track" : nm) + " " + juce::String (juce::roundToInt (bpm)) + " BPM") + ".wav";
    for (auto dir : { juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("OBERTON"), juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("OBERTON") })
    {
        if (dir.createDirectory().failed()) continue; const auto f = dir.getNonexistentChildFile (name.upToLastOccurrenceOf (".", false, false), ".wav");       // nie überschreiben: die DAW verweist auf die Datei
        juce::MemoryBlock d; { juce::MemoryOutputStream o (d, false); const int n = b.getNumSamples(), r = (int) rate, bytes = n * 6; o.write ("RIFF", 4); o.writeInt (36 + bytes); o.write ("WAVEfmt ", 8); o.writeInt (16); o.writeShort (1); o.writeShort (2); o.writeInt (r); o.writeInt (r * 6); o.writeShort (6); o.writeShort (24); o.write ("data", 4); o.writeInt (bytes);
            for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const int v = juce::roundToInt (juce::jlimit (-1.f, 1.f, b.getSample (c, i)) * 8388607.f); const char q[3] = { (char) (v & 255), (char) ((v >> 8) & 255), (char) ((v >> 16) & 255) }; o.write (q, 3); } }
        if (f.replaceWithData (d.getData(), d.getSize())) return f;
    }
    return {};
}

// ---------- Projekt als JSON ----------
static juce::var arr (const juce::Array<juce::var>& a) { return juce::var (a); }
juce::String ObertonProcessor::project() const
{
    auto* o = new juce::DynamicObject(); const juce::var res (o); juce::Array<juce::var> a, tt, pl, st, ch, ids, gids; for (auto& v : g) a.add (v.load()); o->setProperty ("g", a);
    for (auto& k : t) { juce::Array<juce::var> r; for (auto& v : k) r.add (v.load()); tt.add (arr (r)); } o->setProperty ("t", tt); for (auto& p : kTrack) ids.add (p.id); for (auto& p : kGlobal) gids.add (p.id); o->setProperty ("ti", ids); o->setProperty ("gi", gids);
    const juce::SpinLock::ScopedLockType l (lock);
    for (int p = 0; p < NPAT; ++p) { juce::Array<juce::var> q; for (int k = 0; k < NT; ++k) { juce::Array<juce::var> z; z.add (pat[p][k].len); z.add (pat[p][k].spd); q.add (arr (z)); for (int s = 0; s < MAXSTEP; ++s) if (pat[p][k].st[s][0] > .5f) { juce::Array<juce::var> v, e; for (float f : pat[p][k].st[s]) v.add (f); e.add (p); e.add (k); e.add (s); e.add (arr (v)); st.add (arr (e)); } } pl.add (arr (q)); }
    for (int c : chain) ch.add (c); o->setProperty ("pl", pl); o->setProperty ("st", st); o->setProperty ("ch", ch); return juce::JSON::toString (res, true, 5);
}
bool ObertonProcessor::load (const juce::var& v, bool notify)
{
    const auto* a = v["g"].getArray(); const auto* tt = v["t"].getArray(); const auto* pl = v["pl"].getArray(); const auto* st = v["st"].getArray(); if (a == nullptr || tt == nullptr || pl == nullptr || st == nullptr) return false;
    // Zuordnung über Namen, damit spätere Versionen Regler ergänzen können
    auto look = [] (const juce::var& ids, const Param* ps, int n) { std::vector<int> m; if (const auto* q = ids.getArray()) for (auto& id : *q) { int r = -1; for (int i = 0; i < n; ++i) if (id.toString() == ps[i].id) r = i; m.push_back (r); } else for (int i = 0; i < n; ++i) m.push_back (i); return m; };
    const auto gm = look (v["gi"], kGlobal, NGP), tm = look (v["ti"], kTrack, NTP);
    auto set = [&] (int k, int i, const juce::var& x) { const float f = (float) (double) x; if (notify) put (k, i, f, false); else { const auto& p = k < 0 ? kGlobal[i] : kTrack[i]; if (std::isfinite (f)) (k < 0 ? g[(size_t) i] : t[(size_t) k][(size_t) i]) = juce::jlimit (p.min, p.max, f); } };
    for (int i = 0; i < a->size() && i < (int) gm.size(); ++i) if (gm[(size_t) i] >= 0) set (-1, gm[(size_t) i], (*a)[i]);
    for (int k = 0; k < juce::jmin (NT, tt->size()); ++k) if (const auto* r = (*tt)[k].getArray()) for (int i = 0; i < r->size() && i < (int) tm.size(); ++i) if (tm[(size_t) i] >= 0) set (k, tm[(size_t) i], (*r)[i]);
    { const juce::SpinLock::ScopedLockType l (lock); for (auto& p : pat) for (auto& k : p) for (auto& s : k.st) Engine::blank (s); for (auto& p : dirty) for (bool& d : p) d = true; any = true; }
    for (int p = 0; p < juce::jmin (NPAT, pl->size()); ++p) for (int k = 0; k < NT; ++k) setLen (p, k, (float) (double) (*pl)[p][k][0], (float) (double) (*pl)[p][k][1]);
    for (auto& e : *st) if (const auto* x = e[3].getArray(); x != nullptr && x->size() == SF) { float f[SF]; for (int i = 0; i < SF; ++i) f[i] = (float) (double) (*x)[i]; for (int i = 0; i < NLOCK; ++i) { const int id = (int) f[s_lock + 2 * i]; f[s_lock + 2 * i] = (float) (id >= 0 && id < (int) tm.size() ? tm[(size_t) id] : -1); } setStep ((int) e[0], (int) e[1], (int) e[2], f); }
    std::vector<int> c; if (const auto* q = v["ch"].getArray()) for (auto& x : *q) c.push_back ((int) x); setChain (c); return true;
}
void ObertonProcessor::getStateInformation (juce::MemoryBlock& d)
{
    juce::ValueTree v ("OBERTON"); v.setProperty ("p", project(), nullptr); v.setProperty ("meta", meta, nullptr); v.setProperty ("w", editorW, nullptr); v.setProperty ("h", editorH, nullptr); if (auto x = v.createXml()) copyXmlToBinary (*x, d);
}
void ObertonProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName ("OBERTON")) return; const auto v = juce::ValueTree::fromXml (*x); if (! load (juce::JSON::parse (v["p"].toString()), false)) return;
    meta = v["meta"].toString(); editorW = juce::jlimit (1000, 2400, (int) v.getProperty ("w", 1240)); editorH = juce::jlimit (560, 1600, (int) v.getProperty ("h", 900)); ++version; updateHostDisplay (ChangeDetails().withParameterInfoChanged (true));
}
juce::AudioProcessorEditor* ObertonProcessor::createEditor() { return new ObertonEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ObertonProcessor(); }
