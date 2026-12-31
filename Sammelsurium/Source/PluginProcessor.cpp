#include "PluginProcessor.h"
#include "PluginEditor.h"
using Lock = juce::ScopedLock;
static const char* emptyRack = R"({"bpm":122,"modules":[{"id":1,"p":"Sammelsurium","m":"Mix16","v":{}}],"cables":[],"names":{},"info":{"genre":"House","name":"Empty rack","idx":-1}})";
juce::AudioProcessor::BusesProperties SamProcessor::buses() { BusesProperties b; b = b.withOutput ("Mix", juce::AudioChannelSet::stereo(), true); for (int i = 1; i <= SamProcessor::NumCh; ++i) b = b.withOutput ("Channel " + juce::String (i), juce::AudioChannelSet::mono(), false); return b; }
SamProcessor::SamProcessor() : AudioProcessor (buses())
{
    for (int i = 0; i < NumMacros; ++i) addParameter (macro[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID ("m" + juce::String (i + 1), 1), "Macro " + juce::String (i + 1), 0.f, 1.f, 0.f));
    for (int i = 0; i < NumCh; ++i) addParameter (level[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID ("l" + juce::String (i + 1), 1), "Level " + juce::String (i + 1), 0.f, 2.f, .8f));
    for (int i = 0; i < NumCh; ++i) addParameter (mute[(size_t) i] = new juce::AudioParameterBool (juce::ParameterID ("u" + juce::String (i + 1), 1), "Mute " + juce::String (i + 1), false));
    if (api.ok) load (emptyRack);
}
SamProcessor::~SamProcessor() { if (lastExport.size()) lastExport[0].getParentDirectory().deleteRecursively(); if (h) api.sam_destroy (h); }
bool SamProcessor::isBusesLayoutSupported (const BusesLayout& l) const { if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false; for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::mono() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false; return true; }
void SamProcessor::prepareToPlay (double r, int n) { const Lock l (lock); sr = r; tmp.setSize (SAM_CH, juce::jmax (n, 64)); if (h) api.sam_rate (h, (float) r); }
void SamProcessor::findMixer (const juce::var& v) { mixId = -1; if (auto* a = v["modules"].getArray()) for (auto& m : *a) if (m["p"].toString() == "Sammelsurium" && m["m"].toString() == "Mix16") mixId = m["id"]; }
void SamProcessor::sync()
{
    if (! h) return; // Regler im Host auf den Stand des Racks bringen
    std::array<float, NumMacros + 2 * NumCh> v {}; { const Lock l (lock); for (int i = 0; i < NumMacros; ++i) { auto& m = macros[(size_t) i]; v[(size_t) i] = m.m >= 0 ? juce::jlimit (0.f, 1.f, (api.sam_get (h, m.m, m.p) - m.lo) / (m.hi - m.lo)) : macro[(size_t) i]->get(); } for (int i = 0; i < NumCh; ++i) { v[(size_t) (NumMacros + i)] = mixId >= 0 ? api.sam_get (h, mixId, i) : .8f; v[(size_t) (NumMacros + NumCh + i)] = mixId >= 0 ? api.sam_get (h, mixId, 32 + i) : 0.f; } for (size_t i = 0; i < v.size(); ++i) seen[i] = v[i]; }
    for (int i = 0; i < NumMacros; ++i) if (std::abs (macro[(size_t) i]->get() - v[(size_t) i]) > 1e-5f) *macro[(size_t) i] = v[(size_t) i];
    for (int i = 0; i < NumCh; ++i) { if (const float x = v[(size_t) (NumMacros + i)]; std::abs (level[(size_t) i]->get() - x) > 1e-5f) *level[(size_t) i] = x; if (const bool b = v[(size_t) (NumMacros + NumCh + i)] > .5f; mute[(size_t) i]->get() != b) *mute[(size_t) i] = b; }
}
bool SamProcessor::load (const juce::String& s)
{
    if (! api.ok) return false; const auto v = juce::JSON::parse (s); if (! v["modules"].isArray()) return false;
    void* n = api.sam_create ((float) sr); api.sam_load (n, s.toRawUTF8()); if (const double b = v["bpm"]; b > 1) ownBpm = b; void* old;
    { const Lock l (lock); old = h; h = n; last.clear(); findMixer (v); for (auto& m : macros) m.m = -1; if (auto* a = v["macros"].getArray()) for (int i = 0; i < juce::jmin (NumMacros, a->size()); ++i) { auto& q = a->getReference (i); macros[(size_t) i].m = (int) q[0]; macros[(size_t) i].p = (int) q[1]; macros[(size_t) i].lo = (float) (double) q[2]; macros[(size_t) i].hi = (float) (double) q[3]; } }
    if (old) api.sam_destroy (old); keep (s); sync(); return true;
}
void SamProcessor::ops (const juce::var& list)
{
    auto* a = list.getArray(); if (! a || ! api.ok) return;
    for (auto& o : *a)
    {
        const auto t = o[0].toString(); auto n = [&] (int i) { return (int) o[i]; };
        if (t == "load") { load (juce::JSON::toString (o[1], true)); continue; }
        if (t == "tr") { ownBpm = juce::jlimit (20., 300., (double) o[1]); continue; } if (t == "watch") continue;
        if (t == "par") { setParam (n (1), n (2), (float) (double) o[3]); continue; }
        const Lock l (lock); if (! h) return;
        if (t == "add") { api.sam_add (h, n (1), o[2].toString().toRawUTF8(), o[3].toString().toRawUTF8()); if (o[2].toString() == "Sammelsurium" && o[3].toString() == "Mix16") mixId = n (1); }
        else if (t == "del") { api.sam_remove (h, n (1)); last.erase (n (1)); for (auto& m : macros) if (m.m == n (1)) m.m = -1; if (mixId == n (1)) mixId = -1; }
        else if (t == "cab") api.sam_cable (h, n (1), n (2), n (3), n (4), n (5)); else if (t == "unc") api.sam_uncable (h, n (1)); else if (t == "act") api.sam_action (h, n (1), n (2)); else if (t == "set") api.sam_setstate (h, n (1), o[2].toString().toRawUTF8()); else if (t == "tmp") api.sam_tempo (h, n (1), n (2), (double) o[3], (double) o[4], (double) o[5]); else if (t == "midi") api.sam_midi (h, n (1), n (2), n (3));
    }
}
void SamProcessor::setParam (int id, int p, float v)
{
    int slot = -1; juce::RangedAudioParameter* q = nullptr; float nv = 0;
    { const Lock l (lock); if (! h) return; api.sam_param (h, id, p, v); if (auto i = last.find (id); i != last.end() && p < (int) i->second.size()) i->second[(size_t) p] = v;
      for (int i = 0; i < NumMacros; ++i) if (macros[(size_t) i].m == id && macros[(size_t) i].p == p) { auto& m = macros[(size_t) i]; slot = i; nv = juce::jlimit (0.f, 1.f, (v - m.lo) / (m.hi - m.lo)); q = macro[(size_t) i]; seen[(size_t) i] = nv; }
      if (id == mixId && p < 16) { slot = NumMacros + p; q = level[(size_t) p]; seen[(size_t) slot] = v; nv = v / 2; } if (id == mixId && p >= 32 && p < 48) { slot = NumMacros + p - 16; q = mute[(size_t) (p - 32)]; seen[(size_t) slot] = v; nv = v; } }
    if (q) q->setValueNotifyingHost (nv);
}
bool SamProcessor::assign (int id, int p, float lo, float hi) { if (hi <= lo) return false; for (int i = 0; i < NumMacros; ++i) if (macros[(size_t) i].m < 0) { { const Lock l (lock); macros[(size_t) i].p = p; macros[(size_t) i].lo = lo; macros[(size_t) i].hi = hi; macros[(size_t) i].m = id; } sync(); return true; } return false; }
void SamProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); b.clear(); if (n == 0) return; const juce::ScopedTryLock l (lock); if (! l.isLocked() || ! h || tmp.getNumSamples() < n) { midi.clear(); return; }
    bool on = false, host = false; double ppq = -1, t = ownBpm; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { if (auto q = p->getBpm(); q && *q > 1) { t = *q; host = true; } if (auto q = p->getPpqPosition()) { on = p->getIsPlaying(); if (on) ppq = *q; } }
    hasHost = host; bpm = t; if (hostWas && ! on) inner = false; hostWas = on; const bool run = on || inner; playing = run; api.sam_transport (h, (float) t, run ? 1 : 0, on ? ppq : -1);
    for (int i = 0; i < NumMacros + 2 * NumCh; ++i) { const float v = i < NumMacros ? macro[(size_t) i]->get() : i < NumMacros + NumCh ? level[(size_t) (i - NumMacros)]->get() : mute[(size_t) (i - NumMacros - NumCh)]->get() ? 1.f : 0.f; if (v == seen[(size_t) i]) continue; seen[(size_t) i] = v; if (i < NumMacros) { auto& m = macros[(size_t) i]; if (m.m >= 0) api.sam_param (h, m.m, m.p, m.lo + v * (m.hi - m.lo)); } else if (mixId >= 0) api.sam_param (h, mixId, i < NumMacros + NumCh ? i - NumMacros : 32 + i - NumMacros - NumCh, v); }
    float* out[SAM_CH]; int at = 0; auto run_ = [&] (int to) { if (to <= at) return; for (int c = 0; c < SAM_CH; ++c) out[c] = tmp.getWritePointer (c, at); api.sam_process (h, out, to - at); at = to; };
    for (const auto m : midi) { run_ (juce::jlimit (at, n, m.samplePosition)); if (m.numBytes >= 2 && m.numBytes <= 3) api.sam_midi (h, m.data[0], m.data[1], m.numBytes > 2 ? m.data[2] : 0); } run_ (n); midi.clear();
    for (int k = 0; k < getBusCount (false); ++k) if (auto* bus = getBus (false, k); bus && bus->isEnabled()) { auto o = getBusBuffer (b, false, k); for (int c = 0; c < juce::jmin (2, o.getNumChannels()); ++c) o.copyFrom (c, 0, tmp, 2 * k + c, 0, n); }
}
juce::String SamProcessor::patchNow()
{
    juce::String s; { const Lock l (textLock); s = patch; } auto v = juce::JSON::parse (s); auto* a = v["modules"].getArray(); if (! a) return s;
    { const Lock l (lock); if (! h) return s; std::vector<float> x (4096); for (auto& m : *a) { const int id = m["id"], n = api.sam_params (h, id, x.data(), (int) x.size()); if (n <= 0) continue; juce::Array<juce::var> q; for (int i = 0; i < n; ++i) q.add ((double) x[(size_t) i]); auto* o = m.getDynamicObject(); o->setProperty ("v", q); if (m["p"].toString() != "Sammelsurium") if (const auto st = juce::String::fromUTF8 (api.sam_state (h, id)); st.isNotEmpty()) o->setProperty ("s", juce::JSON::parse (st)); }
      juce::Array<juce::var> mc; for (auto& m : macros) mc.add (juce::Array<juce::var> { m.m.load(), m.p.load(), m.lo.load(), m.hi.load() }); v.getDynamicObject()->setProperty ("macros", mc); v.getDynamicObject()->setProperty ("bpm", ownBpm.load()); }
    return juce::JSON::toString (v, true);
}
juce::String SamProcessor::tick (const juce::Array<int>& watch, const juce::Array<int>& all, bool params)
{
    juce::String s ("{\"p\":["); s.preallocateBytes (8192); const Lock l (lock); if (! h) return {}; for (int c = 0; c < SAM_CH; c += 2) s << (c ? "," : "") << juce::String (juce::jmax (api.sam_meter (h, c), api.sam_meter (h, c + 1)), 3); s << "],\"l\":{"; float x[1024]; bool first = true;
    for (int id : watch) if (const int n = api.sam_lights (h, id, x, 160); n > 0) { s << (first ? "\"" : ",\"") << id << "\":["; first = false; for (int i = 0; i < n; ++i) s << (i ? "," : "") << juce::String (std::isfinite (x[i]) ? x[i] : 0.f, 2); s << "]"; } s << "}";
    if (params) { s << ",\"c\":{"; first = true; for (int id : all) { const int n = api.sam_params (h, id, x, 1024); auto& q = last[id]; if ((int) q.size() != n) { q.assign (x, x + n); continue; } bool any = false; for (int i = 0; i < n; ++i) if (std::abs (q[(size_t) i] - x[i]) > 1e-5f * (1 + std::abs (x[i]))) { q[(size_t) i] = x[i]; if (! any) { s << (first ? "\"" : ",\"") << id << "\":["; first = false; } s << (any ? "," : "") << "[" << i << "," << juce::String (x[i], 6) << "]"; any = true; } if (any) s << "]"; } s << "}"; }
    return s + "}";
}
juce::Array<juce::File> SamProcessor::render (const Job& j, double sr, juce::String& error)
{
    juce::Array<juce::File> out; auto& api = SamApi::get(); void* e = api.sam_create ((float) sr); if (api.sam_load (e, j.patch.toRawUTF8()) < 0) { api.sam_destroy (e); error = "This rack could not be rendered."; return out; }
    const double bpm = juce::JSON::parse (j.patch)["bpm"]; const int len = (int) std::lround (15. / bpm * j.steps * sr); const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("SAMMELSURIUM audio").getChildFile (juce::Uuid().toString()); if (dir.createDirectory().failed()) { api.sam_destroy (e); error = "The temporary folder cannot be written."; return out; }
    std::vector<std::unique_ptr<juce::AudioFormatWriter>> w; juce::WavAudioFormat wav; for (int i = 0; i <= j.ch.size(); ++i) { const auto f = dir.getChildFile (juce::File::createLegalFileName (j.base + " - " + (i ? j.names[i - 1] : juce::String ("Mix"))) + ".wav"); auto s = f.createOutputStream(); if (! s) { error = "Could not write " + f.getFileName(); break; } w.emplace_back (wav.createWriterFor (s.get(), sr, i ? 1 : 2, 24, {}, 0)); if (w.back()) s.release(); out.add (f); }
    if (error.isEmpty()) { api.sam_transport (e, (float) bpm, 1, -1); juce::AudioBuffer<float> b (SAM_CH, 512); float* p[SAM_CH]; for (int c = 0; c < SAM_CH; ++c) p[c] = b.getWritePointer (c); for (int at = 0; at < 2 * len;) { const int n = juce::jmin (512, at < len ? len - at : 2 * len - at); api.sam_process (e, p, n); if (at >= len) for (size_t i = 0; i < w.size(); ++i) { const int c = i ? 2 + 2 * j.ch[(int) i - 1] : 0; const float* q[2] = { p[c], p[c + 1] }; w[i]->writeFromFloatArrays (q, i ? 1 : 2, n); } at += n; } } // der zweite Durchlauf enthaelt die Ausklaenge und laesst sich loopen
    w.clear(); api.sam_destroy (e); return out;
}
void SamProcessor::getStateInformation (juce::MemoryBlock& m) { juce::ValueTree s ("SAMMELSURIUM"); s.setProperty ("patch", patchNow(), nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr); juce::MemoryOutputStream o (m, false); s.writeToStream (o); }
void SamProcessor::setStateInformation (const void* d, int n) { if (! d || n <= 0) return; const auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("SAMMELSURIUM") || ! load (s["patch"].toString())) return; editorW = juce::jlimit (640, 3000, (int) s.getProperty ("w", 1280)); editorH = juce::jlimit (480, 2000, (int) s.getProperty ("h", 860)); ++version; }
juce::AudioProcessorEditor* SamProcessor::createEditor() { return new SamEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SamProcessor(); }
