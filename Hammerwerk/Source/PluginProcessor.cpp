#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace hw;
static juce::var item (const juce::var& v, int i) { return v.isArray() && i >= 0 && i < v.size() ? v[i] : juce::var(); }   // sicher bei leeren oder fremden Projektdaten

juce::String HammerwerkProcessor::paramId (int i) { return i < Base ? "t" + juce::String (i / NT + 1) + "_" + tdefs[i % NT].id : juce::String (mdefs[i - Base].id); }
juce::AudioProcessorValueTreeState::ParameterLayout HammerwerkProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; auto u = [] (const char* s) { return juce::String::fromUTF8 (s); };
    auto make = [&] (int i) -> std::unique_ptr<juce::RangedAudioParameter>
    {
        const auto& d = defOfP (i); const juce::ParameterID id (paramId (i), 1); const auto name = i < Base ? juce::String (i / NT + 1) + " " + u (d.name) : u (d.name);
        if (d.kind == 'b') return std::make_unique<juce::AudioParameterBool> (id, name, d.def > .5f);
        if (d.kind == 'i') return std::make_unique<juce::AudioParameterInt> (id, name, (int) d.lo, (int) d.hi, (int) d.def);
        if (d.kind == 'c') return std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (u (d.choices), "|", ""), (int) d.def);
        return std::make_unique<juce::AudioParameterFloat> (id, name, juce::NormalisableRange<float> (d.lo, d.hi), d.def);
    };
    for (int t = 0; t < 12; ++t) { auto g = std::make_unique<juce::AudioProcessorParameterGroup> ("t" + juce::String (t + 1), "Spur " + juce::String (t + 1), "|"); for (int k = 0; k < NT; ++k) g->addChild (make (t * NT + k)); l.add (std::move (g)); }
    for (int k = Base; k < NP; ++k) l.add (make (k));
    return l;
}
juce::AudioProcessor::BusesProperties HammerwerkProcessor::busses() { auto b = BusesProperties().withOutput ("Summe", juce::AudioChannelSet::stereo(), true); for (int i = 1; i <= 12; ++i) b = b.withOutput ("Spur " + juce::String (i), juce::AudioChannelSet::stereo(), false); return b; }
HammerwerkProcessor::HammerwerkProcessor() : AudioProcessor (busses()), engine (std::make_unique<Engine>()), apvts (*this, nullptr, "HAMMERWERK", layout())
{
    for (int i = 0; i < NP; ++i) { pars[(size_t) i] = apvts.getParameter (paramId (i)); raw[(size_t) i] = apvts.getRawParameterValue (paramId (i)); } bank();
}
bool HammerwerkProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
    return true;
}
void HammerwerkProcessor::prepareToPlay (double sr, int n)
{
    const juce::SpinLock::ScopedLockType l (lock); rate = sr; block = std::max (n, 64); for (auto& a : auxBuf) a.assign ((size_t) block * 2, 0.f);
    for (int i = 0; i < NP; ++i) engine->p[i] = value (i); engine->prepare ((float) sr);
}
void HammerwerkProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); const juce::SpinLock::ScopedTryLockType l (lock); b.clear();
    if (! l.isLocked() || b.getNumChannels() < 2 || block == 0) { midi.clear(); return; }
    auto& e = *engine; for (int i = 0; i < NP; ++i) e.p[i] = value (i);
    if (doPanic.exchange (false)) { e.run = false; e.panic(); }
    if (auto* h = getPlayHead()) if (auto p = h->getPosition())
    {
        if (auto t = p->getBpm(); t && *t > 1) { e.bpm = (float) *t; e.hostTempo = true; } const bool on = p->getIsPlaying(), sync = e.p[Base + HST] > .5f;
        if (sync) { if (on) if (auto q = p->getPpqPosition()) { if (! e.hostPlay || std::abs (*q - e.beat) > .004) { e.beat = *q; e.restart = true; } } if (! on && e.hostPlay) e.run = false; }
        e.hostPlay = on;
    }
    { int a, x, c, y; tapFifo.prepareToRead (64, a, x, c, y); for (int i = 0; i < x + y; ++i) { const auto& t = taps[i < x ? a + i : c + i - x]; e.play (t.track, t.vel, t.note); } tapFifo.finishedRead (x + y); }
    juce::AudioBuffer<float> bus[12]; for (int t = 0; t < 12; ++t) if (t + 1 < getBusCount (false) && getBus (false, t + 1)->isEnabled()) bus[t] = getBusBuffer (b, false, t + 1);
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); int at = 0;
    auto run = [&] (int to) { while (at < to) { const int k = std::min (to - at, block); for (int t = 0; t < 12; ++t) e.aux[t] = bus[t].getNumChannels() > 1 ? auxBuf[t].data() : nullptr; e.process (L + at, R + at, k); for (int t = 0; t < 12; ++t) if (e.aux[t]) { auto* x = bus[t].getWritePointer (0, at); auto* y = bus[t].getWritePointer (1, at); for (int i = 0; i < k; ++i) { x[i] = auxBuf[t][(size_t) i * 2]; y[i] = auxBuf[t][(size_t) i * 2 + 1]; } } at += k; } };
    for (const auto m : midi)
    {
        const auto msg = m.getMessage(); if (msg.isAllSoundOff()) { e.panic(); continue; } if (! msg.isNoteOn()) continue; run (juce::jlimit (at, n, m.samplePosition));
        const int ch = msg.getChannel(), k = msg.getNoteNumber(); if (ch > 1 && ch < 14) e.play (ch - 2, msg.getFloatVelocity(), (float) (k - 60)); else if (k >= 36 && k < 48) e.play (k - 36, msg.getFloatVelocity(), 0);
    }
    run (n); midi.clear(); for (auto& a : e.aux) a = nullptr;
}
void HammerwerkProcessor::play (int t, float v, float note) { int a, x, c, y; tapFifo.prepareToWrite (1, a, x, c, y); if (x + y > 0) { taps[x > 0 ? a : c] = { juce::jlimit (0, 11, t), juce::jlimit (0.f, 1.f, v), juce::jlimit (-60.f, 60.f, note) }; tapFifo.finishedWrite (1); } }
void HammerwerkProcessor::control (bool run, bool rec, int sel, int solo)
{
    const juce::SpinLock::ScopedLockType l (lock); auto& e = *engine; if (run && ! e.run && ! e.hostPlay) { e.beat = 0; e.restart = true; } e.run = run; e.rec = rec; e.want = sel & 15; e.solo = solo & 4095;
}
void HammerwerkProcessor::setPattern (int i, const juce::var& v)
{
    if (i < 0 || i >= NumPat) return; auto P = std::make_unique<Pattern>(); const uint32_t empty = pack (Step()); for (auto& t : P->st) for (auto& s : t) s = empty;
    if (auto* s = v["s"].getArray()) for (int k = 0; k < juce::jmin (13 * MaxSteps, s->size()); ++k) P->st[k / MaxSteps][k % MaxSteps] = (uint32_t) (juce::int64) (double) (*s)[k];
    if (auto* s = v["l"].getArray()) for (int k = 0; k < juce::jmin (13, s->size()); ++k) P->len[k] = (uint8_t) juce::jlimit (1, MaxSteps, (int) (*s)[k]);
    if (auto* s = v["r"].getArray()) for (int k = 0; k < juce::jmin (13, s->size()); ++k) P->spd[k] = (uint8_t) juce::jlimit (0, 6, (int) (*s)[k]);
    P->mlen = juce::jlimit (0, 1024, (int) v["m"]); if (auto* s = v["k"].getArray()) for (auto& q : *s) if (P->nl < MaxLocks && q.size() == 3) { const int loc = (int) q[0], par = (int) q[1]; if (loc >= 0 && loc < 13 * MaxSteps && par >= 0 && par < (loc < 12 * MaxSteps ? NT : NM)) { const auto& d = loc < 12 * MaxSteps ? tdefs[par] : mdefs[par]; P->lk[P->nl++] = { (uint16_t) loc, (uint16_t) par, juce::jlimit (d.lo, d.hi, (float) (double) q[2]) }; } }
    pats[i] = v; const juce::SpinLock::ScopedLockType l (lock); engine->pat[(size_t) i] = *P;
}
void HammerwerkProcessor::setMacros (const juce::var& s, const juce::var& p)
{
    auto M = std::make_unique<Perform>(); for (int w = 0; w < 2; ++w) for (int i = 0; i < 12; ++i) { const auto g = item (w ? p : s, i); for (int k = 0; k < juce::jmin (24, g.size()); ++k) if (const int par = item (g[k], 0); g[k].size() == 2 && par >= 0 && par < NP) (w ? M->perf : M->scene)[i][k] = MacroSlot { par, (float) (double) g[k][1] }; }
    scene = s; perf = p; const juce::SpinLock::ScopedLockType l (lock); engine->perf = *M;
}
void HammerwerkProcessor::setChain (const juce::var& c) { chain = c; const juce::SpinLock::ScopedLockType l (lock); const int n = juce::jmin (32, c.size()); for (int i = 0; i < n; ++i) engine->chain[i] = (uint8_t) ((int) c[i] & 15); engine->chainN = n; engine->restart = true; }
void HammerwerkProcessor::setSample (int t, std::vector<float> d, double sr, const juce::String& name)
{
    if (t < 0 || t > 11) return; std::shared_ptr<Sample> s; auto& u = samples[t]; u = {};
    if (d.size() > 16 && sr > 1000) { s = std::make_shared<Sample>(); s->d = std::move (d); s->sr = sr; u.name = name; u.data = s; juce::AudioBuffer<float> b (1, (int) s->d.size()); b.copyFrom (0, 0, s->d.data(), (int) s->d.size()); auto o = std::make_unique<juce::MemoryOutputStream> (u.flac, false); juce::FlacAudioFormat fl; if (std::unique_ptr<juce::AudioFormatWriter> w { fl.createWriterFor (o.get(), 44100, 1, 16, {}, 5) }) { o.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); } }
    SampleRef old = s; { const juce::SpinLock::ScopedLockType l (lock); auto& v = engine->v[t]; v.on = false; v.cur = nullptr; v.user.swap (old); }   // altes Sample wird hier freigegeben, nicht im Audio-Thread
}
int HammerwerkProcessor::exportAudio (const juce::File& dir, const juce::String& name, bool stems)
{
    auto e = std::make_unique<Engine>(); { const juce::SpinLock::ScopedLockType l (lock); e->pat = engine->pat; e->perf = engine->perf; e->want = (int) engine->want; for (int i = 0; i < 32; ++i) e->chain[i] = engine->chain[i].load(); e->chainN = (int) engine->chainN; e->bpm = engine->bpm; e->hostTempo = engine->hostTempo; for (int t = 0; t < 12; ++t) e->v[t].user = engine->v[t].user; }
    for (int i = 0; i < NP; ++i) e->p[i] = value (i); if (! e->hostTempo) e->bpm = value (Base + BPM); const double sr = 48000; e->prepare ((float) sr); int steps = 0; if (e->chainN > 0) for (int i = 0; i < e->chainN; ++i) steps += e->pat[(size_t) (e->chain[i] & 15)].length(); else steps = e->pat[(size_t) (int) e->want].length();
    const int N = (int) std::lround (steps * 15. / e->bpm * sr), nf = stems ? 13 : 1; std::vector<juce::AudioBuffer<float>> o; for (int i = 0; i < nf; ++i) o.emplace_back (2, N); std::vector<float> a[12]; for (auto& x : a) x.assign (1024, 0.f); float L[512], R[512]; e->run = true; e->restart = true;
    for (int i = 0; i < N * 2;) { const int n = juce::jmin (512, (i < N ? N : N * 2) - i); for (int t = 0; t < 12; ++t) e->aux[t] = stems ? a[t].data() : nullptr; e->process (L, R, n); if (i >= N) { o[0].copyFrom (0, i - N, L, n); o[0].copyFrom (1, i - N, R, n); for (int t = 0; t + 1 < nf; ++t) for (int j = 0; j < n; ++j) { o[(size_t) t + 1].setSample (0, i - N + j, a[t][(size_t) j * 2]); o[(size_t) t + 1].setSample (1, i - N + j, a[t][(size_t) j * 2 + 1]); } } i += n; }
    int done = 0; juce::WavAudioFormat wav; for (int i = 0; i < nf; ++i) { auto f = dir.getChildFile (nf == 1 ? name + ".wav" : juce::String (i).paddedLeft ('0', 2) + (i ? " Spur " + juce::String (i) : juce::String (" Mix")) + ".wav"); f.deleteFile(); auto s = f.createOutputStream(); if (! s) continue; if (std::unique_ptr<juce::AudioFormatWriter> w { wav.createWriterFor (s.get(), sr, 2, 24, {}, 0) }) { s.release(); done += w->writeFromAudioSampleBuffer (o[(size_t) i], 0, N) ? 1 : 0; } } return done;
}
void HammerwerkProcessor::getStateInformation (juce::MemoryBlock& out)
{
    auto s = apvts.copyState(); auto* o = new juce::DynamicObject(); const juce::var v (o); juce::Array<juce::var> g; for (auto& p : pats) g.add (p); o->setProperty ("g", g); o->setProperty ("scene", scene); o->setProperty ("perf", perf); o->setProperty ("chain", chain);
    s.setProperty ("data", juce::JSON::toString (v, true), nullptr); s.setProperty ("ui", uiInfo, nullptr); s.setProperty ("sel", (int) engine->want, nullptr); s.setProperty ("run", (bool) engine->run && ! engine->hostPlay, nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr);
    for (int t = 0; t < 12; ++t) if (samples[t].data) { const auto k = "smp" + juce::String (t); s.setProperty (k, juce::var (samples[t].flac), nullptr); s.setProperty (k + "n", samples[t].name, nullptr); s.setProperty (k + "r", samples[t].data->sr, nullptr); }
    juce::MemoryOutputStream m (out, false); s.writeToStream (m);
}
void HammerwerkProcessor::setStateInformation (const void* d, int n)
{
    auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType (apvts.state.getType())) return; const auto v = juce::JSON::parse (s["data"].toString());
    for (int i = 0; i < NumPat; ++i) setPattern (i, item (v["g"], i)); setMacros (v["scene"], v["perf"]); setChain (v["chain"]); uiInfo = s["ui"].toString(); editorW = juce::jlimit (380, 2400, (int) s.getProperty ("w", 1280)); editorH = juce::jlimit (480, 1600, (int) s.getProperty ("h", 940));
    for (int t = 0; t < 12; ++t)
    {
        const auto k = "smp" + juce::String (t); std::vector<float> a; if (auto* m = s[juce::Identifier (k)].getBinaryData()) { juce::FlacAudioFormat fl; if (std::unique_ptr<juce::AudioFormatReader> r { fl.createReaderFor (new juce::MemoryInputStream (*m, false), true) }; r && r->lengthInSamples < 10000000) { juce::AudioBuffer<float> b (1, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, false); a.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples()); } }
        setSample (t, std::move (a), (double) s.getProperty (juce::Identifier (k + "r"), 0.0), s[juce::Identifier (k + "n")].toString()); for (const char* q : { "", "n", "r" }) s.removeProperty (juce::Identifier (k + q), nullptr);
    }
    s.removeProperty ("data", nullptr); control (false, false, (int) s["sel"], 0); apvts.replaceState (s); ++stateVersion;
}
juce::AudioProcessorEditor* HammerwerkProcessor::createEditor() { return new HammerwerkEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HammerwerkProcessor(); }
