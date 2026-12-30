#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace sw;

static const Project& startSet() { static const std::unique_ptr<Project> p = [] { auto q = std::make_unique<Project>(); makeSet (*q, 64); return q; }(); return *p; }
juce::AudioProcessorValueTreeState::ParameterLayout StellwerkProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; const auto& st = startSet(); static const char* pre[NT] = { "t1","t2","t3","t4","t5","t6","t7","t8","b1","b2","b3","b4","s1","s2","s3","mix" };
    for (int i = 0; i < NP; ++i)
    {
        if (! usable (i)) continue; const auto& d = defOf (i); const bool g = i >= NT * NPT; const juce::String pf (g ? "g" : pre[i / NPT]); const juce::ParameterID id (pf + "_" + d.id, 1); const juce::String name = g ? juce::String (d.name) : pf.toUpperCase() + " " + d.name; const float v = st.p[i];
        if (d.kind == K_SWITCH) l.add (std::make_unique<juce::AudioParameterBool> (id, name, v > .5f));
        else if (d.kind == K_INT) l.add (std::make_unique<juce::AudioParameterInt> (id, name, (int) d.lo, (int) d.hi, (int) v));
        else if (d.kind == K_CHOICE) l.add (std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (d.choices, "|", ""), (int) v));
        else l.add (std::make_unique<juce::AudioParameterFloat> (id, name, juce::NormalisableRange<float> (d.lo, d.hi), v));
    }
    return l;
}
StellwerkProcessor::StellwerkProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), Thread ("STELLWERK Samples"), project (std::make_unique<Project> (startSet())), engine (project.get()), apvts (*this, nullptr, "STELLWERK", layout())
{
    static const char* pre[NT] = { "t1","t2","t3","t4","t5","t6","t7","t8","b1","b2","b3","b4","s1","s2","s3","mix" };
    for (int i = 0; i < NP; ++i) if (usable (i)) { const juce::String id = juce::String (i >= NT * NPT ? "g" : pre[i / NPT]) + "_" + defOf (i).id; pars[(size_t) i] = apvts.getParameter (id); raw[(size_t) i] = apvts.getRawParameterValue (id); }
    startThread();
}
StellwerkProcessor::~StellwerkProcessor() { stopThread (8000); }
void StellwerkProcessor::run() { while (! threadShouldExit()) { ensureSamples(); wait (30); } }
void StellwerkProcessor::ensureSamples()
{
    const juce::ScopedLock rl (renderLock); for (int k = 0; k < 64; ++k) { if (juce::Thread::getCurrentThread() == this && threadShouldExit()) return; int id; { const juce::ScopedLock l (projLock); id = engine.missing(); } if (id < 0) return; engine.install (id, makeSample (id)); }
}
void StellwerkProcessor::prepareToPlay (double sr, int)
{
    for (int i = 0; i < NP; ++i) if (raw[(size_t) i]) project->p[i] = value (i); ensureSamples(); const juce::SpinLock::ScopedLockType l (lock); if (rate != sr) { engine.prepare ((float) sr); rate = sr; } engine.panic();
}
void StellwerkProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (isNonRealtime()) ensureSamples();
    const juce::SpinLock::ScopedTryLockType l (lock); if (! l.isLocked() || b.getNumChannels() < 2 || rate <= 0) { b.clear(); midi.clear(); return; }
    auto& p = *engine.pr; for (int i = 0; i < NP; ++i) if (auto* r = raw[(size_t) i]) p.p[i] = r->load (std::memory_order_relaxed);
    if (doPanic.exchange (false)) { engine.run = false; engine.panic(); engine.fxClear(); }
    bool ht = false; if (auto* h = getPlayHead(); h && wrapperType != wrapperType_Standalone) if (auto q = h->getPosition()) { const auto t = q->getBpm(); const auto pp = q->getPpqPosition(); if (t && *t > 1) { ht = true; engine.hostBpm = (float) *t; if (pp) engine.hostSync (q->getIsPlaying(), *pp * 4, (float) *t, n); } } engine.hostTempo = ht; if (! ht && engine.host) engine.host = false;
    { const auto s = fifo.read (fifo.getNumReady()); s.forEach ([&] (int i) { const auto& q = notes[(size_t) i]; if (q.v > 0) engine.noteOn (q.k, q.n, q.v); else engine.noteOff (q.k, q.n); }); }
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); int at = 0; const bool byCh = p.g (MIDIM) > .5f;
    for (const auto m : midi)
    {
        const int s = juce::jlimit (at, n, m.samplePosition); if (s > at) { engine.process (L + at, R + at, s - at); at = s; } const auto e = m.getMessage(); const int k = byCh ? juce::jlimit (0, 7, e.getChannel() - 1) : engine.sel.load();
        if (e.isNoteOn()) engine.noteOn (k, e.getNoteNumber(), e.getFloatVelocity()); else if (e.isNoteOff()) { if (byCh) engine.noteOff (k, e.getNoteNumber()); else for (int t = 0; t < NA; ++t) engine.noteOff (t, e.getNoteNumber()); }
        else if (e.isPitchWheel()) engine.bend = (float) (e.getPitchWheelValue() - 8192) / 8192.f; else if (e.isControllerOfType (1)) engine.wheel = (float) e.getControllerValue() / 127.f; else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff();
    }
    if (at < n) engine.process (L + at, R + at, n - at); midi.clear(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
}
void StellwerkProcessor::note (int k, int n, float v) { const auto s = fifo.write (1); s.forEach ([&] (int i) { notes[(size_t) i] = { juce::jlimit (0, 7, k), juce::jlimit (0, 127, n), v }; }); }
void StellwerkProcessor::control (bool r, bool rec, bool fill, int want, int sel) { const juce::SpinLock::ScopedLockType l (lock); if (r && ! engine.run) engine.restart = true; if (! r && engine.run) engine.allOff(); engine.run = r; engine.rec = rec; engine.fill = fill; engine.want = want & 7; engine.sel = sel & 7; }
void StellwerkProcessor::adopt (std::unique_ptr<Project> q)
{
    for (int i = 0; i < NP; ++i) if (auto* a = pars[(size_t) i]) { const float v = a->convertTo0to1 (q->p[i]); if (std::abs (v - a->getValue()) > 1e-6f) a->setValueNotifyingHost (v); }
    { const juce::ScopedLock pl (projLock); { const juce::SpinLock::ScopedLockType l (lock); project.swap (q); engine.pr = project.get(); if (engine.songRow >= project->song[0]) engine.songRow = 0; } q.reset(); } notify();
}
juce::MemoryBlock StellwerkProcessor::pack() { for (int i = 0; i < NP; ++i) if (raw[(size_t) i]) project->p[i] = value (i); juce::MemoryBlock m ((size_t) project->size()); project->save (static_cast<uint8_t*> (m.getData())); return m; }
bool StellwerkProcessor::load (const void* d, int size) { auto q = std::make_unique<Project>(); if (! q->load (static_cast<const uint8_t*> (d), size)) return false; adopt (std::move (q)); return true; }
void StellwerkProcessor::generate (int kind, int id, int track) { pack(); auto q = std::make_unique<Project> (*project); if (kind == 0) { setNo = juce::jlimit (0, nSets() - 1, id); makeSet (*q, setNo); } else applySound (*q, juce::jlimit (0, 7, track), juce::jlimit (0, nSounds() - 1, id)); adopt (std::move (q)); }
void StellwerkProcessor::setSample (int slot, std::unique_ptr<Smp> s, const juce::String& name)
{
    if (slot < 0 || slot >= NUSER) return; Smp* old; { const juce::SpinLock::ScopedLockType l (lock); engine.panic(); old = engine.pool[(size_t) (NFMAX + slot)].exchange (s.release()); } delete old; names[(size_t) slot] = name;
}
void StellwerkProcessor::getStateInformation (juce::MemoryBlock& out)
{
    juce::ValueTree s ("STELLWERK"); s.setProperty ("set", juce::var (pack()), nullptr); s.setProperty ("no", setNo, nullptr); s.setProperty ("pat", (int) engine.want, nullptr); s.setProperty ("sel", (int) engine.sel, nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr);
    for (int i = 0; i < NUSER; ++i) if (auto* q = engine.pool[(size_t) (NFMAX + i)].load(); q && q->nz > 0)
    {
        const auto& z = q->z[0]; juce::AudioBuffer<float> b (z.ch, z.frames()); for (int c = 0; c < z.ch; ++c) for (int k = 0; k < z.frames(); ++k) b.setSample (c, k, z.d[(size_t) (k * z.ch + c)]); juce::MemoryBlock m;
        { auto o = std::make_unique<juce::MemoryOutputStream> (m, false); juce::FlacAudioFormat fl; std::unique_ptr<juce::AudioFormatWriter> w (fl.createWriterFor (o.get(), 44100, (unsigned) z.ch, 16, {}, 5)); if (w) { o.release(); w->writeFromAudioSampleBuffer (b, 0, z.frames()); } }
        juce::ValueTree u ("smp"); u.setProperty ("i", i, nullptr); u.setProperty ("n", names[(size_t) i], nullptr); u.setProperty ("sr", z.sr, nullptr); u.setProperty ("root", z.root, nullptr); u.setProperty ("d", juce::var (m), nullptr); s.appendChild (u, nullptr);
    }
    juce::MemoryOutputStream o (out, false); s.writeToStream (o);
}
void StellwerkProcessor::setStateInformation (const void* d, int n)
{
    auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("STELLWERK")) return; for (int i = 0; i < NUSER; ++i) if (engine.pool[(size_t) (NFMAX + i)].load()) setSample (i, nullptr, {});
    for (const auto& u : s) if (auto* m = u["d"].getBinaryData()) { juce::FlacAudioFormat fl; std::unique_ptr<juce::AudioFormatReader> r (fl.createReaderFor (new juce::MemoryInputStream (*m, false), true)); if (! r || r->numChannels > 2 || r->lengthInSamples > 20000000) continue; const int ch = (int) r->numChannels, len = (int) r->lengthInSamples; juce::AudioBuffer<float> b (ch, len); r->read (&b, 0, len, 0, true, true); auto q = std::make_unique<Smp>(); Zone z; z.ch = ch; z.sr = (float) (double) u["sr"]; z.root = (int) u.getProperty ("root", 60); z.d.resize ((size_t) (len * ch)); for (int c = 0; c < ch; ++c) for (int k = 0; k < len; ++k) z.d[(size_t) (k * ch + c)] = b.getSample (c, k); q->z.push_back (std::move (z)); q->nz = 1; setSample ((int) u["i"], std::move (q), u["n"].toString()); }
    if (auto* m = s["set"].getBinaryData()) load (m->getData(), (int) m->getSize()); setNo = s["no"]; engine.want = (int) s["pat"] & 7; engine.sel = (int) s["sel"] & 7; editorW = juce::jlimit (420, 2400, (int) s.getProperty ("w", 1280)); editorH = juce::jlimit (480, 1600, (int) s.getProperty ("h", 900)); ++stateVersion;
}
juce::AudioProcessorEditor* StellwerkProcessor::createEditor() { return new StellwerkEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StellwerkProcessor(); }
