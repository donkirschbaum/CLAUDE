#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <thread>
using namespace r1;

// ---------------------------------------------------------------- library
juce::File Library::folder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    d = d.getChildFile ("R1000"); d.getChildFile ("Samples").createDirectory(); return d;
}
juce::var Library::list() { auto v = juce::JSON::parse (folder().getChildFile ("library.json")); return v.isArray() ? v : juce::var (juce::Array<juce::var>()); }
bool Library::save (const juce::var& v) { return folder().getChildFile ("library.json").replaceWithText (juce::JSON::toString (v, true)); }
static juce::String makeWav (const juce::File& f, const float* const* d, int ch, int n, double sr, int bits)
{
    f.getParentDirectory().createDirectory(); f.deleteFile(); auto s = f.createOutputStream(); if (! s) return "error"; juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (s.get(), sr, (unsigned) ch, bits, {}, 0)); if (! w) return "error"; s.release(); return w->writeFromFloatArrays (d, ch, n) ? "" : "error";
}
juce::String Library::import (std::unique_ptr<juce::InputStream> in, const juce::String& name, const juce::String& sub, juce::String* sameId)
{
    if (! in) return {}; juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (std::move (in))); if (! r || r->lengthInSamples < 8 || r->sampleRate < 1000) return {};
    const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 60)), ch = std::min (2, (int) r->numChannels); juce::AudioBuffer<float> b (ch, n); if (! r->read (&b, 0, n, 0, true, ch > 1)) return {};
    const auto id = sameId ? *sameId : juce::Uuid().toString().substring (0, 16); if (makeWav (file (id), b.getArrayOfReadPointers(), ch, n, r->sampleRate, 24).isNotEmpty()) return {};
    juce::Array<juce::var> pk; for (int k = 0; k < 90; ++k) { const int a = (int) ((juce::int64) k * n / 90), e = std::max (a + 1, (int) ((juce::int64) (k + 1) * n / 90)); pk.add (std::round (b.getMagnitude (0, a, std::min (e, n) - a) * 1000) / 1000); }
    auto* o = new juce::DynamicObject(); juce::var v (o); o->setProperty ("id", id); o->setProperty ("name", name.substring (0, 60)); o->setProperty ("folder", sub.isEmpty() ? juce::String ("Imported") : sub); o->setProperty ("sr", r->sampleRate); o->setProperty ("sec", n / r->sampleRate); o->setProperty ("pk", pk); auto l = list(); l.append (v); return save (l) ? id : juce::String();
}
void Library::remove (const juce::String& id) { auto l = list(); for (int i = l.size(); --i >= 0;) if (l[i]["id"].toString() == id) l.remove (i); save (l); file (id).deleteFile(); }
void Library::edit (const juce::String& id, const juce::String& name, const juce::String& sub) { auto l = list(); for (int i = 0; i < l.size(); ++i) if (l[i]["id"].toString() == id) if (auto* o = l[i].getDynamicObject()) { o->setProperty ("name", name); o->setProperty ("folder", sub); } save (l); }
std::shared_ptr<Smp> Library::load (const juce::String& ref)
{
    if (ref.isEmpty()) return {}; auto s = std::make_shared<Smp>(); if (! ref.startsWith ("u:")) { s->l = renderFactory (ref.getIntValue()); return s; }
    juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatReader> r (wav.createReaderFor (file (ref.substring (2)).createInputStream().release(), true)); if (! r) return {}; const int n = (int) r->lengthInSamples; juce::AudioBuffer<float> b ((int) r->numChannels, n); r->read (&b, 0, n, 0, true, true); s->sr = (float) r->sampleRate; s->l.assign (b.getReadPointer (0), b.getReadPointer (0) + n); if (b.getNumChannels() > 1) s->r.assign (b.getReadPointer (1), b.getReadPointer (1) + n); return s;
}
// ---------------------------------------------------------------- processor
juce::AudioProcessor::BusesProperties R1000Processor::buses() { auto b = BusesProperties().withOutput ("Mix", juce::AudioChannelSet::stereo(), true); for (int i = 0; i < NT; ++i) b = b.withOutput (juce::String (trackName[i]), juce::AudioChannelSet::stereo(), false); return b; }
R1000Processor::R1000Processor() : AudioProcessor (buses()), engine (std::make_unique<Engine>())
{
    for (int i = 0; i < NumPar; ++i)
    {
        const auto& t = r1::par (i); const auto x = (size_t) i; const bool trk = i < NT * NTP; const juce::ParameterID id (trk ? "t" + juce::String (i / NTP) + "_" + t.id : juce::String (t.id), 1); const auto nm = (trk ? juce::String (trackName[i / NTP]) + " " : juce::String()) + t.sec + " " + t.name; const float def = defVal (i);
        if (t.kind == Pick) par[x] = new juce::AudioParameterChoice (id, nm, juce::StringArray::fromTokens (t.opt, "|", ""), (int) def);
        else if (t.kind == Log) par[x] = new juce::AudioParameterFloat (id, nm, juce::NormalisableRange<float> (t.lo, t.hi, [] (float a, float b, float v) { return a * std::pow (b / a, v); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); }, [] (float a, float b, float v) { return juce::jlimit (a, b, v); }), def);
        else par[x] = new juce::AudioParameterFloat (id, nm, t.lo, t.hi, def);
        addParameter (par[x]); seen[x] = -1;
    }
}
bool R1000Processor::isBusesLayoutSupported (const BusesLayout& l) const { if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false; for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false; return true; }
void R1000Processor::prepareToPlay (double sr, int n) { engine->prepare ((float) sr); seen.fill (-1); spare.assign ((size_t) std::max (n, 8192), 0); }
void R1000Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; b.clear(); if (b.getNumChannels() < 2) { midi.clear(); return; } auto& e = *engine; const int n = b.getNumSamples();
    for (int i = 0; i < NumPar; ++i) if (const float x = par[(size_t) i]->getValue(); x != seen[(size_t) i]) { seen[(size_t) i] = x; e.p[i] = clampPar (i, par[(size_t) i]->convertFrom0to1 (x)); }
    for (int i = 0; i < NT; ++i) if (swapped[(size_t) i].exchange (false)) e.t[i].sOn = false;
    bool on = false; double ppq = 0; float tp = value (bpm); if (synced()) if (auto* h = getPlayHead()) if (auto p = h->getPosition()) { if (auto t = p->getBpm(); t && *t > 1) tp = (float) juce::jlimit (20., 400., *t); if (auto q = p->getPpqPosition()) { on = p->getIsPlaying(); ppq = *q; } }
    tempo = tp; e.p[bpm] = tp; seen[bpm] = -1; if (hostOn && ! on) inner = false; hostOn = on; e.start (inner || on); if (on) e.host (std::max (0., ppq * 4)); if (! e.playing) e.cur = (int) e.p[pattern];
    { int a, x, c, y; fifo.prepareToRead (64, a, x, c, y); for (int i = 0; i < x + y; ++i) { const auto& t = taps[i < x ? a + i : c + i - x]; e.trig (t.t, t.v, t.s); } fifo.finishedRead (x + y); }
    float* sl[NT] {}; float* sr[NT] {}; for (int i = 0; i < NT; ++i) if (i + 1 < getBusCount (false)) if (auto* bus = getBus (false, i + 1); bus->isEnabled()) { const int c = getChannelIndexInProcessBlockBuffer (false, i + 1, 0); if (c + 1 < b.getNumChannels()) { sl[i] = b.getWritePointer (c); sr[i] = b.getWritePointer (c + 1); } } e.sep = e.p[outs] > .5f;
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); int at = 0; auto run = [&] (int to) { if (to <= at) return; for (int i = 0; i < NT; ++i) { e.outL[i] = sl[i] ? sl[i] + at : nullptr; e.outR[i] = sr[i] ? sr[i] + at : nullptr; } e.process (L + at, R + at, to - at); at = to; };
    static constexpr signed char map[60] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, 0, 4, 1, 5, 1, 2, 6, 2, 6, 2, 7, 3, 3, 8, 3, 9, 8, 9, 9, 8, 5, 8, -1, 9 };
    for (const auto m : midi) { const auto g = m.getMessage(); run (juce::jlimit (at, n, m.samplePosition)); if (g.isNoteOn()) { const int k = g.getNoteNumber(); if (k >= 60) e.trig (selected, g.getFloatVelocity(), (float) (k - 72)); else if (map[k] >= 0) e.trig (map[k], g.getFloatVelocity(), 0); } else if (g.isAllSoundOff()) e.panic(); }
    run (n); midi.clear();
    { const juce::SpinLock::ScopedTryLockType l (prevLock); if (l.isLocked() && prev) { const auto& s = *prev; const double inc = s.sr / getSampleRate(); const size_t N = s.l.size(); for (int i = 0; i < n && prevPos + 1 < (double) N; ++i, prevPos += inc) { const auto k = (size_t) prevPos; const float f = (float) (prevPos - (double) k), x = s.l[k] + (s.l[k + 1] - s.l[k]) * f, y = s.stereo() ? s.r[k] + (s.r[k + 1] - s.r[k]) * f : x; L[i] += x * .7f; R[i] += y * .7f; } } }
}
void R1000Processor::trig (int t, float v, float semi) { int a, x, c, y; fifo.prepareToWrite (1, a, x, c, y); if (x + y > 0) { taps[x > 0 ? a : c] = { juce::jlimit (0, NT - 1, t), juce::jlimit (0.f, 1.f, v), juce::jlimit (-60.f, 60.f, semi) }; fifo.finishedWrite (1); } }
void R1000Processor::setValue (int i, float v) { if (i < 0 || i >= NumPar) return; auto* q = par[(size_t) i]; const float x = q->convertTo0to1 (clampPar (i, v)); if (std::abs (x - q->getValue()) > 1e-7f) q->setValueNotifyingHost (x); }
void R1000Processor::gesture (int i, bool on) { if (i >= 0 && i < NumPar) { if (on) par[(size_t) i]->beginChangeGesture(); else par[(size_t) i]->endChangeGesture(); } }
void R1000Processor::retire (std::shared_ptr<Smp> s) { const auto now = juce::Time::getMillisecondCounter(); old.erase (std::remove_if (old.begin(), old.end(), [now] (const Old& o) { return now - o.at > 3000; }), old.end()); if (s) old.push_back ({ std::move (s), now }); }
void R1000Processor::setSample (int t, const juce::String& ref) { if (t < 0 || t >= NT) return; const auto i = (size_t) t; auto s = Library::load (ref); if (s && s->l.empty()) s = nullptr; engine->smp[i] = s.get(); swapped[i] = true; retire (smp[i]); smp[i] = s; refs[i] = ref; }
void R1000Processor::preview (const juce::String& ref) { auto s = Library::load (ref); std::shared_ptr<Smp> o; { const juce::SpinLock::ScopedLockType l (prevLock); o = prev; prev = s; prevPos = 0; } }
void R1000Processor::setTarget (const std::vector<float>& v) { target = v.size() == (size_t) (NT * NTP) ? v : std::vector<float>(); engine->setTarget (target.empty() ? nullptr : target.data()); }

// ---------------------------------------------------------------- export
R1000Processor::Job R1000Processor::job (const Opt& o) const
{
    Job j; for (int i = 0; i < NumPar; ++i) j.p[(size_t) i] = value (i); if (synced()) j.p[bpm] = tempo; j.mem.assign (engine->mem, engine->mem + MemSize); j.target = target; j.smp = smp; j.o = o; if (o.bars == 0) { j.p[chainOn] = 1; int s = 0; const int n = std::clamp ((int) j.mem[ChainAt], 1, 32); for (int i = 0; i < n; ++i) s += std::max<int> (1, j.mem[(size_t) (LenAt + std::min<int> (7, j.mem[(size_t) (ChainAt + 1 + i)]))]); j.o.bars = std::max (1, (s + 15) / 16); }
    auto nm = juce::File::createLegalFileName (juce::JSON::parse (uiInfo).getProperty ("name", "R1000").toString()).trim(); j.o.name = nm.isEmpty() ? juce::String ("R1000") : nm; const auto lib = Library::list(); const auto models = juce::StringArray::fromTokens (R1_MODELS, "|", "");
    for (int t = 0; t < NT; ++t) { auto l = models[(int) value (t * NTP + model)]; if (value (t * NTP + engLev) < .02f && refs[(size_t) t].isNotEmpty()) { const auto r = refs[(size_t) t]; if (! r.startsWith ("u:")) l = factory[(size_t) std::clamp (r.getIntValue(), 0, (int) factory.size() - 1)].name; else for (int i = 0; i < lib.size(); ++i) if ("u:" + lib[i]["id"].toString() == r) l = lib[i]["name"].toString(); } j.label[(size_t) t] = juce::File::createLegalFileName (l); }
    juce::uint64 h = 1469598103934665603ull; auto mix = [&h] (const void* d, size_t n) { auto* c = static_cast<const uint8_t*> (d); for (size_t i = 0; i < n; ++i) h = (h ^ c[i]) * 1099511628211ull; }; mix (j.p.data(), sizeof j.p); mix (j.mem.data(), j.mem.size()); mix (j.target.data(), j.target.size() * 4); for (auto& s : j.smp) { const auto* q = s.get(); mix (&q, sizeof q); } const double x[] = { (double) j.o.bars, (double) o.tail, (double) o.fx, o.sr, (double) o.bits }; mix (x, sizeof x); j.key = h; return j;
}
bool R1000Processor::audible (const Job& j, int t) { const bool ch = j.p[chainOn] > .5f; const int n = ch ? std::clamp ((int) j.mem[ChainAt], 1, 32) : 1; for (int i = 0; i < n; ++i) { const int q = ch ? std::min<int> (7, j.mem[(size_t) (ChainAt + 1 + i)]) : (int) j.p[pattern]; for (int s = 0; s < NS; ++s) if (j.mem[(size_t) r1::at (q, t, s)]) return true; } return false; }
juce::Array<juce::File> R1000Processor::render (const Job& j, const juce::Array<int>& tracks)
{
    auto base = juce::File::getSpecialLocation (juce::File::userMusicDirectory); if (! base.isDirectory()) base = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory); const auto tag = j.o.name + " " + juce::String (juce::roundToInt (j.p[bpm])) + " BPM"; auto dir = base.getChildFile ("R1000"); if (tracks.size() > 1) dir = dir.getNonexistentChildFile (tag + " Stems", "", false); if (! dir.createDirectory()) return {};
    juce::Array<juce::File> files; for (int t : tracks) { const auto n = t < 0 ? tag : tag + " " + juce::String (t + 1).paddedLeft ('0', 2) + " " + trackName[t] + " " + j.label[(size_t) t]; files.add (dir.getNonexistentChildFile (n, t == -2 ? ".mid" : ".wav", false)); }
    std::vector<char> good ((size_t) tracks.size(), 0); std::atomic<int> next { 0 }; auto work = [&] { for (int k; (k = next++) < tracks.size();) { const int t = tracks[k]; auto r = std::make_unique<Render>(); for (int i = 0; i < NT; ++i) r->e.smp[i] = j.smp[(size_t) i].get(); r->begin (j.p.data(), j.target.empty() ? nullptr : j.target.data(), j.mem.data(), (float) j.o.sr, j.o.bars, t < 0 ? -1 : t, ! j.o.tail, t < 0 || j.o.fx); while (r->step (400)) {} const auto& f = files.getReference (k); if (t == -2) { const auto m = midiFile (r->ev, j.p[bpm], -1); good[(size_t) k] = f.replaceWithData (m.data(), m.size()); } else { const float* d[2] = { r->l.data(), r->r.data() }; good[(size_t) k] = makeWav (f, d, 2, (int) r->l.size(), j.o.sr, j.o.bits).isEmpty(); } } };
    std::vector<std::thread> th; const int n = std::min (tracks.size(), std::max (1, (int) std::thread::hardware_concurrency())); for (int i = 1; i < n; ++i) th.emplace_back (work); work(); for (auto& t : th) t.join(); for (char g : good) if (! g) return {}; return files;
}
// ---------------------------------------------------------------- state
void R1000Processor::getStateInformation (juce::MemoryBlock& out)
{
    juce::ValueTree s ("R1000"); for (auto* p : par) s.setProperty (juce::Identifier (p->getParameterID()), p->convertFrom0to1 (p->getValue()), nullptr); { juce::MemoryBlock z; { juce::MemoryOutputStream o (z, false); juce::GZIPCompressorOutputStream g (o); g.write (engine->mem, MemSize); } s.setProperty ("mem", z, nullptr); }
    s.setProperty ("ui", uiInfo, nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr); s.setProperty ("bars", opt.bars, nullptr); if (! target.empty()) s.setProperty ("tgt", juce::MemoryBlock (target.data(), target.size() * 4), nullptr); juce::StringArray done; const auto lib = Library::list();
    for (int t = 0; t < NT; ++t) { const auto r = refs[(size_t) t]; s.setProperty ("smp" + juce::String (t), r, nullptr); if (r.startsWith ("u:") && ! done.contains (r)) { done.add (r); const auto f = Library::file (r.substring (2)); if (f.existsAsFile() && f.getSize() < 20000000) { juce::ValueTree c ("SAMPLE"); juce::MemoryBlock b; f.loadFileAsData (b); c.setProperty ("id", r.substring (2), nullptr); c.setProperty ("data", b, nullptr); for (int i = 0; i < lib.size(); ++i) if (lib[i]["id"].toString() == r.substring (2)) { c.setProperty ("name", lib[i]["name"], nullptr); c.setProperty ("folder", lib[i]["folder"], nullptr); } s.appendChild (c, nullptr); } } }
    juce::MemoryOutputStream m (out, false); s.writeToStream (m);
}
void R1000Processor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return; const auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("R1000")) return; for (int i = 0; i < NumPar; ++i) if (const juce::Identifier id (par[(size_t) i]->getParameterID()); s.hasProperty (id)) setValue (i, (float) s[id]);
    if (auto* b = s["mem"].getBinaryData()) { juce::MemoryInputStream i (*b, false); juce::GZIPDecompressorInputStream g (i); std::vector<uint8_t> m ((size_t) MemSize, 0); if (g.read (m.data(), MemSize) == MemSize) std::memcpy (engine->mem, m.data(), (size_t) MemSize); }
    for (int i = 0; i < s.getNumChildren(); ++i) { const auto c = s.getChild (i); auto id = c["id"].toString(); if (id.isNotEmpty() && ! Library::file (id).existsAsFile()) if (auto* b = c["data"].getBinaryData()) Library::import (std::make_unique<juce::MemoryInputStream> (*b, false), c["name"].toString(), c["folder"].toString(), &id); } // project from another computer
    for (int t = 0; t < NT; ++t) setSample (t, s["smp" + juce::String (t)].toString()); { std::vector<float> v; if (auto* b = s["tgt"].getBinaryData()) if (b->getSize() == sizeof (float) * NT * NTP) { v.resize ((size_t) (NT * NTP)); std::memcpy (v.data(), b->getData(), b->getSize()); } setTarget (v); }
    uiInfo = s["ui"].toString(); opt.bars = juce::jlimit (0, 32, (int) s.getProperty ("bars", 4)); editorW = juce::jlimit (480, 2600, (int) s.getProperty ("w", 1400)); editorH = juce::jlimit (420, 1800, (int) s.getProperty ("h", 960)); ++stateVersion;
}
juce::AudioProcessorEditor* R1000Processor::createEditor() { return new R1000Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new R1000Processor(); }
