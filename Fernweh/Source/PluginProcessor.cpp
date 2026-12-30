#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace fw;

juce::AudioProcessorValueTreeState::ParameterLayout FernwehProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < NP; ++i)
    {
        const auto& d = defs[i]; const juce::ParameterID id (d.id, 1);
        if (isSwitch (i)) l.add (std::make_unique<juce::AudioParameterBool> (id, d.name, d.def > .5f));
        else if (isInt (i)) l.add (std::make_unique<juce::AudioParameterInt> (id, d.name, (int) d.lo, (int) d.hi, (int) d.def));
        else if (isChoice (i)) l.add (std::make_unique<juce::AudioParameterChoice> (id, d.name, juce::StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
        else l.add (std::make_unique<juce::AudioParameterFloat> (id, d.name, juce::NormalisableRange<float> (d.lo, d.hi), d.def));
    }
    return l;
}
FernwehProcessor::FernwehProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "FERNWEH", layout())
{
    for (int i = 0; i < NP; ++i) { pars[(size_t) i] = apvts.getParameter (defs[i].id); raw[(size_t) i] = apvts.getRawParameterValue (defs[i].id); }
    keys.reset (44100);
}
void FernwehProcessor::prepareToPlay (double sr, int)
{
    const juce::SpinLock::ScopedLockType l (lock); keys.reset (sr);
    if (rate > 0 && engine.tape.cap > 0 && rate != sr)      // Band an die neue Abtastrate anpassen
    {
        auto& t = engine.tape; const int nl = std::min ((int) (sr * 64), (int) std::lround (t.len * sr / rate)); const int ol = t.len;
        for (auto& d : t.d) { std::vector<float> n ((size_t) (sr * 64) * 2, 0.f); if (ol > 1) for (int i = 0; i < nl; ++i) { const double x = (double) i * ol / nl; const int a = std::min (ol - 1, (int) x), b = (a + 1) % ol; const float f = (float) (x - a); for (int c = 0; c < 2; ++c) n[(size_t) (i * 2 + c)] = d[(size_t) (a * 2 + c)] * (1 - f) + d[(size_t) (b * 2 + c)] * f; } d.swap (n); }
        t.cap = (int) (sr * 64); t.len = nl; t.pos = 0; t.lastIdx = -1; ++t.version;
    }
    rate = sr; for (int i = 0; i < NP; ++i) engine.p[i] = value (i); engine.prepare ((float) sr);
}
void FernwehProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); keys.removeNextBlockOfMessages (midi, n);
    const juce::SpinLock::ScopedTryLockType l (lock); if (! l.isLocked() || b.getNumChannels() < 2) { b.clear(); return; }
    for (int i = 0; i < NP; ++i) engine.p[i] = value (i);
    if (doPanic.exchange (false)) { engine.allOff(); engine.panic(); }
    if (auto* h = getPlayHead()) if (auto p = h->getPosition()) { if (auto t = p->getBpm(); t && *t > 1) engine.bpm = (float) *t; const bool on = p->getIsPlaying(); if (on) if (auto q = p->getPpqPosition()) { if (std::abs (*q - engine.beat) > .002) { if (*q < engine.beat || ! engine.hostPlay) engine.lastStep = -1; engine.beat = *q; } } if (! on && engine.hostPlay) { engine.lastStep = -1; if (engine.run) engine.waitHost = true; } if (on) engine.waitHost = false; engine.hostPlay = on; }
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const int s = juce::jlimit (at, n, m.samplePosition); if (s > at) { engine.process (L + at, R + at, s - at); at = s; } const auto e = m.getMessage();
        if (e.isNoteOn()) engine.noteOn (e.getNoteNumber(), e.getFloatVelocity()); else if (e.isNoteOff()) engine.noteOff (e.getNoteNumber());
        else if (e.isPitchWheel()) engine.bend = (e.getPitchWheelValue() - 8192) / 8192.f; else if (e.isControllerOfType (1)) engine.wheel = e.getControllerValue() / 127.f;
        else if (e.isSustainPedalOn()) engine.sustain (true); else if (e.isSustainPedalOff()) engine.sustain (false); else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff();
    }
    if (at < n) engine.process (L + at, R + at, n - at); midi.clear();
    for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
    for (int i = 0; i < n; ++i) if (++scopeSkip >= 12) { scopeSkip = 0; scope[(size_t) scopeAt] = L[i]; scopeAt = (scopeAt + 1) & 63; }
    bpm = engine.bpm; beat = (float) std::fmod (engine.beat, 64.0);
}
void FernwehProcessor::setSample (std::vector<float> d, double sr, const juce::String& name)
{
    std::shared_ptr<SampleData> s; if (d.size() > 16 && sr > 1000) { s = std::make_shared<SampleData>(); s->d = std::move (d); s->sr = sr; s->name = name.toStdString(); } else s = builtinSample();
    { const juce::SpinLock::ScopedLockType l (lock); engine.sample.swap (s); for (auto& v : engine.v) v.on = false; }   // altes Sample wird hier, nicht im Audio-Thread freigegeben
}
void FernwehProcessor::needTape()
{
    if (engine.tape.cap > 0) return; const double sr = rate > 0 ? rate : 44100; const int cap = (int) (sr * 64); std::vector<float> d[4]; for (auto& x : d) x.assign ((size_t) cap * 2, 0.f);
    const juce::SpinLock::ScopedLockType l (lock); for (int i = 0; i < 4; ++i) engine.tape.d[i].swap (d[i]); engine.tape.cap = cap; if (rate <= 0) rate = sr;
}
void FernwehProcessor::tape (bool play, bool rec, int arm) { if (play || rec) needTape(); engine.tape.arm = juce::jlimit (0, 3, arm); engine.tape.play = play; engine.tape.rec = rec; }
bool FernwehProcessor::exportTape (const juce::File& f)
{
    juce::AudioBuffer<float> mix; { const juce::SpinLock::ScopedLockType l (lock); auto& t = engine.tape; if (t.len <= 0 || t.empty()) return false; mix.setSize (2, t.len); }
    mix.clear(); auto& t = engine.tape; const int n = mix.getNumSamples();
    for (int k = 0; k < 4; ++k) if (t.used[k] && value (U1 + k) < .5f) { const float g = value (V1 + k) * 1.25f, pn = value (B1 + k); for (int i = 0; i < n; ++i) { mix.addSample (0, i, t.d[k][(size_t) i * 2] * g * std::min (1.f, 1 - pn)); mix.addSample (1, i, t.d[k][(size_t) i * 2 + 1] * g * std::min (1.f, 1 + pn)); } }
    if (const float pk = mix.getMagnitude (0, n); pk > .99f) mix.applyGain (.99f / pk);
    auto out = f.createOutputStream(); if (! out) return false; juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (out.get(), rate, 2, 24, {}, 0)); if (! w) return false; out.release(); return w->writeFromAudioSampleBuffer (mix, 0, n);
}
juce::MemoryBlock FernwehProcessor::packAudio (const float* d, int frames, int ch) const
{
    juce::AudioBuffer<float> b (ch, frames); for (int c = 0; c < ch; ++c) for (int i = 0; i < frames; ++i) b.setSample (c, i, juce::jlimit (-1.f, 1.f, d[i * ch + c] * .5f));
    juce::MemoryBlock m; { auto o = std::make_unique<juce::MemoryOutputStream> (m, false); juce::FlacAudioFormat fl; std::unique_ptr<juce::AudioFormatWriter> w (fl.createWriterFor (o.get(), 44100, (unsigned) ch, 24, {}, 5)); if (w) { o.release(); w->writeFromAudioSampleBuffer (b, 0, frames); } } return m;
}
bool FernwehProcessor::unpackAudio (const juce::MemoryBlock& m, std::vector<float>& out, int ch)
{
    juce::FlacAudioFormat fl; std::unique_ptr<juce::AudioFormatReader> r (fl.createReaderFor (new juce::MemoryInputStream (m, false), true)); if (! r || (int) r->numChannels != ch || r->lengthInSamples > 40000000) return false; const int n = (int) r->lengthInSamples;
    juce::AudioBuffer<float> b (ch, n); r->read (&b, 0, n, 0, true, true); out.resize ((size_t) n * (size_t) ch); for (int c = 0; c < ch; ++c) for (int i = 0; i < n; ++i) out[(size_t) (i * ch + c)] = b.getSample (c, i) * 2; return true;
}
void FernwehProcessor::getStateInformation (juce::MemoryBlock& out)
{
    const juce::ScopedLock cl (cacheLock); auto s = apvts.copyState(); juce::StringArray st; for (int i = 0; i < 8; ++i) { juce::String t; for (auto x : getPattern (i)) t << juce::String::toHexString ((int) x).paddedLeft ('0', 8); st.add (t); }
    s.setProperty ("patterns", st.joinIntoString (","), nullptr); s.setProperty ("run", (bool) engine.run, nullptr); s.setProperty ("pattern", (int) engine.want, nullptr); s.setProperty ("chain", (int) engine.chain, nullptr); s.setProperty ("ui", uiInfo, nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr);
    std::shared_ptr<SampleData> smp; { const juce::SpinLock::ScopedLockType l (lock); smp = engine.sample; }
    if (smp && smp->name.rfind ("Glass (", 0) != 0) { s.setProperty ("sample", juce::var (packAudio (smp->d.data(), (int) smp->d.size(), 1)), nullptr); s.setProperty ("sampleRate", smp->sr, nullptr); s.setProperty ("sampleName", juce::String (smp->name), nullptr); }
    auto& t = engine.tape; if (t.cap > 0 && ! t.empty())
    {
        if (const int v = t.version; v != cacheVersion || cacheLen != t.len) { cacheVersion = v; cacheLen = t.len; for (int i = 0; i < 4; ++i) { tapeCache[i].reset(); if (t.used[i]) tapeCache[i] = packAudio (t.d[i].data(), t.len, 2); } }
        s.setProperty ("tapeRate", rate, nullptr); for (int i = 0; i < 4; ++i) if (tapeCache[i].getSize() > 0) s.setProperty ("tape" + juce::String (i), juce::var (tapeCache[i]), nullptr);
    }
    juce::MemoryOutputStream o (out, false); s.writeToStream (o);
}
void FernwehProcessor::setStateInformation (const void* d, int n)
{
    auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType (apvts.state.getType())) return; const juce::ScopedLock cl (cacheLock);
    for (int i = 0; i < 8; ++i) setPattern (i, {});
    if (s.hasProperty ("patterns")) { auto st = juce::StringArray::fromTokens (s["patterns"].toString(), ",", ""); for (int i = 0; i < 8; ++i) { std::vector<juce::uint32> v; for (int k = 0; k + 8 <= st[i].length() && v.size() < 128; k += 8) v.push_back ((juce::uint32) st[i].substring (k, k + 8).getHexValue32()); setPattern (i, v); } }
    else if (auto st = juce::StringArray::fromTokens (s["steps"].toString(), ",", ""); st.size() == 16)      // Projekte aus der ersten Version
    { std::vector<juce::uint32> v; for (int i = 0; i < 16; ++i) { const int x = st[i].getIntValue(); if (! (x & 1)) continue; Note n; n.step = i; n.pitch = ((x >> 2) & 127) - 64; n.vel = std::max (1, (x >> 9) & 127); while (i < 15 && (st[i].getIntValue() & 2) && (st[i + 1].getIntValue() & 1)) { ++n.len; ++i; } v.push_back (packNote (n)); } setPattern (0, v); }
    engine.want = (int) s["pattern"] & 7; engine.chain = (int) s["chain"] & 255; engine.rec = false; engine.waitHost = (bool) s["run"]; engine.run = (bool) s["run"];
    uiInfo = s["ui"].toString(); editorW = juce::jlimit (420, 2400, (int) s.getProperty ("w", 1240)); editorH = juce::jlimit (480, 1600, (int) s.getProperty ("h", 900));
    if (auto* m = s["sample"].getBinaryData()) { std::vector<float> a; if (unpackAudio (*m, a, 1)) setSample (std::move (a), (double) s["sampleRate"], s["sampleName"].toString()); } else setSample ({}, 0, {});
    { std::vector<float> a[4]; int len = 0; const double tr = s.getProperty ("tapeRate", 44100.0); bool any = false; for (int i = 0; i < 4; ++i) if (auto* m = s["tape" + juce::String (i)].getBinaryData()) if (unpackAudio (*m, a[i], 2)) { any = true; len = std::max (len, (int) a[i].size() / 2); }
      if (any || engine.tape.cap > 0) { const double sr = rate > 0 ? rate : tr; const int cap = (int) (sr * 64), nl = std::min (cap, (int) std::lround (len * sr / tr)); std::vector<float> x[4];
        for (int i = 0; i < 4; ++i) { x[i].assign ((size_t) cap * 2, 0.f); const int ol = (int) a[i].size() / 2; for (int j = 0; ol > 0 && j < nl; ++j) { const double q = j * tr / sr; const int k = std::min (ol - 1, (int) q), k2 = (k + 1) % ol; const float f = (float) (q - k); for (int c = 0; c < 2; ++c) x[i][(size_t) (j * 2 + c)] = a[i][(size_t) (k * 2 + c)] * (1 - f) + a[i][(size_t) (k2 * 2 + c)] * f; } }
        auto& t = engine.tape; const juce::SpinLock::ScopedLockType l (lock); t.play = t.rec = false; for (int i = 0; i < 4; ++i) { t.d[i].swap (x[i]); t.used[i] = ! a[i].empty(); t.filled[i] = t.used[i]; } t.cap = cap; t.len = nl; t.pos = 0; t.lastIdx = -1; ++t.version; if (rate <= 0) rate = sr; } }
    for (const char* k : { "sample", "tape0", "tape1", "tape2", "tape3" }) s.removeProperty (k, nullptr);
    apvts.replaceState (s); ++stateVersion;
}
juce::AudioProcessorEditor* FernwehProcessor::createEditor() { return new FernwehEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FernwehProcessor(); }
