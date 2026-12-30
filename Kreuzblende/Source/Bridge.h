// KREUZBLENDE - Befehlsschicht: dieselben Textbefehle fuer Plugin (WebView) und Browser (WebAssembly)
#pragma once
#include "Presets.h"
#include <cstdarg>
#include <cstdio>
#include <deque>

namespace kb {
struct Trims { static const float* get(); };

struct Json { std::string s; Json() { s.reserve (1 << 15); }
    Json& raw (const char* t) { s += t; return *this; }
    Json& str (const std::string& t) { s += '"'; for (char c : t) { if (c == '"' || c == '\\') { s += '\\'; s += c; } else if ((unsigned char) c < 32) s += ' '; else s += c; } s += '"'; return *this; }
    Json& num (double v) { char b[32]; if (! std::isfinite (v)) v = 0; if (v == std::floor (v) && std::fabs (v) < 1e9) std::snprintf (b, sizeof b, "%d", (int) v); else std::snprintf (b, sizeof b, "%.5g", v); s += b; return *this; } };

inline std::string b64 (const uint8_t* d, size_t n) { static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string o; o.reserve (n * 4 / 3 + 4); for (size_t i = 0; i < n; i += 3) { const uint32_t v = (uint32_t) d[i] << 16 | (uint32_t) (i + 1 < n ? d[i+1] : 0) << 8 | (uint32_t) (i + 2 < n ? d[i+2] : 0); o += T[v >> 18]; o += T[v >> 12 & 63]; o += i + 1 < n ? T[v >> 6 & 63] : '='; o += i + 2 < n ? T[v & 63] : '='; } return o; }
inline std::vector<uint8_t> unb64 (const char* p, size_t n) { std::vector<uint8_t> o; o.reserve (n * 3 / 4); uint32_t v = 0; int b = 0; for (size_t i = 0; i < n; ++i) { const char c = p[i]; int x; if (c >= 'A' && c <= 'Z') x = c - 'A'; else if (c >= 'a' && c <= 'z') x = c - 'a' + 26; else if (c >= '0' && c <= '9') x = c - '0' + 52; else if (c == '+') x = 62; else if (c == '/') x = 63; else continue; v = v << 6 | (uint32_t) x; b += 6; if (b >= 8) { b -= 8; o.push_back ((uint8_t) (v >> b)); } } return o; }

class Bridge {
public:
    Engine& e; std::unique_ptr<Project> prj { new Project() }; int setIdx = -1; uint32_t version = 1;
    std::function<void (const std::function<void()>&)> locked = [] (const std::function<void()>& f) { f(); };
    explicit Bridge (Engine& en) : e (en) { e.prj = prj.get(); loadSet (0); }

    void adopt (std::unique_ptr<Project> n) { locked ([&] { prj.swap (n); e.prj = prj.get(); e.projectChanged(); }); undo.clear(); redo.clear(); ++version; }
    void loadSet (int i) { std::unique_ptr<Project> n (new Project()); buildSet (i, *n); n->gain = Trims::get()[i]; setIdx = i; adopt (std::move (n)); }

    // Befehl ausfuehren; Rueckgabe ist JSON fuer die Oberflaeche (leer = nichts zu melden)
    std::string exec (const std::string& c) {
        const char* s = c.c_str(); if (! *s) return {}; const char op = *s++; Args a { s };
        Project& J = *prj; const int cp = e.curPattern; Pattern& P = J.pat[cp];
        switch (op) {
        case 'E': { const int tg = a.i (0, 3), st = a.i (0, 63), t = a.i (0, 7), p = a.i (0, NP - 1); const bool clr = a.isX(); const float v = clr ? kNoLock : clampP (p, a.f());
            float* d = tg == 0 ? &P.kit[t][p] : tg == 1 ? &P.steps[t][st].lock[p] : &P.scenes[tg == 2 ? J.sceneA : J.sceneB].v[t][p]; if (tg == 0 && clr) { *d = def (p).def; return {}; } gesture (c.substr (0, c.rfind (' ')));
            locked ([&] { *d = v; if (tg == 1 && P.steps[t][st].on == 0 && ! clr) P.steps[t][st].on = 2; if (tg == 1 && clr && P.steps[t][st].on == 2 && ! P.steps[t][st].hasLocks()) P.steps[t][st].on = 0; }); return {}; }
        case 'T': { const int t = a.i (0, 7), st = a.i (0, 63), on = a.i (0, 2); push(); locked ([&] { Step& S = P.steps[t][st]; if (on == 0) S = Step(); else S.on = (uint8_t) on; }); return {}; }
        case 'V': { const int t = a.i (0, 7), st = a.i (0, 63), f = a.i (0, 2), v = a.i (-23, 127); gesture (c.substr (0, c.rfind (' '))); locked ([&] { Step& S = P.steps[t][st]; if (f == 0) S.vel = (uint8_t) std::max (1, v); else if (f == 1) S.cond = (uint8_t) std::min (kConds - 1, std::max (0, v)); else S.micro = (int8_t) std::min (23, v); }); return {}; }
        case 'L': { const int t = a.i (0, 7), n = a.i (1, 64); push(); P.len[t] = n; return {}; }
        case 'G': { const int t = a.i (0, 7), n = a.i (0, 6); push(); P.speed[t] = n; return {}; }
        case 'W': P.swing = std::min (.9f, std::max (0.f, a.f())); return {};
        case 'M': { push(); const int on = a.i (0, 1); locked ([&] { P.master8 = on; }); return dump(); }
        case 'B': J.bpm = std::min (300.f, std::max (30.f, a.f())); return {};
        case 'A': J.sceneA = a.i (0, 15); return dump(); case 'Z': J.sceneB = a.i (0, 15); return dump();
        case 'Q': { const int p = a.i (0, 15); locked ([&] { if (e.isPlaying()) e.nextPattern = p; else e.curPattern = p; }); return e.isPlaying() ? std::string() : dump(); }
        case 'Y': loadSet (a.i (0, kSets - 1)); return dump();
        case 'F': { const int t = a.i (0, 7), n = a.i (0, kSounds - 1); push(); const int sl = slotFor (t, soundSample (n)); if (sl < 0) return err ("Alle 128 Sample-Plätze sind belegt"); float k[NP]; buildSound (n, k); k[SMP] = (float) sl; locked ([&] { std::memcpy (P.kit[t], k, sizeof k); }); return dump(); }
        case 'S': { const int t = a.i (0, 7), n = a.i (0, (int) Library::get().defs.size() - 1); push(); const int sl = slotFor (t, n); if (sl < 0) return err ("Alle 128 Sample-Plätze sind belegt"); locked ([&] { P.kit[t][SMP] = (float) sl; const auto& c2 = J.slot[sl]->cat; const float m = c2 == "Schleife" ? SLICED : c2 == "Fläche" || c2 == "Textur" ? LOOP : ONESHOT; if (P.kit[t][MODE] >= BUFFER || P.kit[t][MODE] != m) P.kit[t][MODE] = m; }); return dump(); }
        case 'H': { const int n = a.i (0, 127), t = a.i (0, 7); if (J.slot[n]) { push(); P.kit[t][SMP] = (float) n; } return dump(); }
        case 'I': return importSample (a);
        case 'D': { const int t = a.i (0, 7), n = a.i (0, 64); auto sp = J.slot[(int) P.kit[t][SMP]]; if (! sp) return {}; auto q = std::make_shared<Sample> (*sp); if (n == 0) q->transientSlices (a.fOr (.5f)); else q->gridSlices (n); const int sl = (int) P.kit[t][SMP]; SamplePtr hold = q; locked ([&] { e.sampleGone (J.slot[sl].get()); J.slot[sl].swap (hold); }); return dump(); }
        case 'R': return randomize (a);
        case 'C': { const int k = a.i (0, 3), t = a.i (0, 7); clipKind = k; if (! clip) clip.reset (new Pattern()); *clip = P; clipT = t; clipS = k == 2 ? J.sceneA : J.sceneB; return {}; }
        case 'P': { const int k = a.i (0, 3), t = a.i (0, 7); if (! clip || clipKind != k) return err ("Nichts Passendes kopiert"); push(); locked ([&] { if (k == 0) P = *clip; else if (k == 1) { std::memcpy (P.kit[t], clip->kit[clipT], sizeof P.kit[t]); for (int i = 0; i < kSteps; ++i) P.steps[t][i] = clip->steps[clipT][i]; P.len[t] = clip->len[clipT]; P.speed[t] = clip->speed[clipT]; } else P.scenes[k == 2 ? J.sceneA : J.sceneB] = clip->scenes[clipS]; }); return dump(); }
        case 'X': { const int k = a.i (0, 4), t = a.i (0, 7); push(); locked ([&] { if (k == 0) for (int q = 0; q < kTracks; ++q) for (auto& x : P.steps[q]) x = Step(); else if (k == 1) for (auto& x : P.steps[t]) x = Step(); else if (k == 4) for (auto& x : P.steps[t]) { x.clearLocks(); if (x.on == 2) x.on = 0; } else P.scenes[k == 2 ? J.sceneA : J.sceneB].clear(); }); return dump(); }
        case 'O': { const int t = a.i (0, 7), d = a.i (-32, 32); push(); locked ([&] { const int n = P.len[t]; std::vector<Step> o (P.steps[t], P.steps[t] + n); for (int i = 0; i < n; ++i) P.steps[t][((i + d) % n + n) % n] = o[(size_t) i]; }); return dump(); }
        case 'k': { const int t = a.i (0, 7), h = a.i (0, 64), rot = a.i (0, 63); push(); locked ([&] { const int n = P.len[t], hh = std::min (h, n); for (int i = 0; i < n; ++i) { Step& S = P.steps[t][(i + rot) % n]; const bool on = hh > 0 && (i * hh) % n < hh; if (on && ! S.on) { S = Step(); S.on = 1; } else if (! on) S = Step(); } }); return dump(); }
        case 'U': return swapUndo (undo, redo); case 'J': return swapUndo (redo, undo);
        case 'g': { const int r = a.i (0, kSongRows - 1); J.song[r].pattern = a.i (0, 15); J.song[r].bars = a.i (0, 64); return {}; }
        case 'N': e.songMode = a.i (0, 1); return {};
        case 'r': { J.recSrc = a.i (0, 9); J.recLen = std::max (4, a.i (4, 64)); const int m = a.i (0, 2); J.recLoop = m == 2; e.recMode = m; return {}; }
        case 't': { const int t = a.i (0, 7); locked ([&] { const int o = e.selTrack; e.selTrack = t; e.noteOn (36 + t, .85f, 0); e.selTrack = o; }); return {}; }
        case 'n': { const int n = a.i (0, 127); const float v = a.f(); locked ([&] { if (v > 0) e.noteOn (n, v, 0); else e.noteOff (n); }); return {}; }
        case 's': e.selTrack = a.i (0, 7); return {};
        case 'v': { const int n = a.i (-1, (int) Library::get().defs.size() - 1); auto p = n < 0 ? nullptr : Library::get().sample (n); locked ([&] { if (p) e.startPreview (p.get()); else e.stopPreview(); }); return {}; }
        case 'f': e.fill = a.i (0, 1); return {}; case 'l': e.liveRec = a.i (0, 1); return {};
        case 'm': J.name = clean (a.rest()); return {};
        case 'd': return dump(); case 'w': return wave (a.i (0, 7)); case 'b': return lib();
        case 'z': return save(); case 'y': return load (std::string (a.p)) ? dump() : err ("Diese Datei ist kein KREUZBLENDE-Projekt");
        // Host-Parameter (im Plugin laufen sie ueber die DAW-Automation) und Transport
        case 'h': { const int n = a.i (0, 33); setHost (e, n, a.f()); return {}; }
        case 'p': { const int on = a.i (0, 1); locked ([&] { e.setPlaying (on != 0); }); return {}; }
        default: return {};
        }
    }
    // 0 Crossfader, 1 Master, 2-9 Pegel, 10-17 DJ-Filter, 18-25 Mute, 26-33 Solo
    static void setHost (Engine& e, int n, float v) { if (n == 0) e.xfade = std::min (1.f, std::max (0.f, v)); else if (n == 1) e.master = std::min (1.f, std::max (0.f, v)); else if (n < 10) e.level[n - 2] = std::min (1.5f, std::max (0.f, v)); else if (n < 18) e.filter[n - 10] = std::min (1.f, std::max (-1.f, v)); else if (n < 26) e.mute[n - 18] = v > .5f; else if (n < 34) e.solo[n - 26] = v > .5f; }
    static float getHost (const Engine& e, int n) { return n == 0 ? e.xfade.load() : n == 1 ? e.master.load() : n < 10 ? e.level[n - 2].load() : n < 18 ? e.filter[n - 10].load() : n < 26 ? (float) e.mute[n - 18].load() : (float) e.solo[n - 26].load(); }

    std::string status() {
        Json j; j.raw ("{\"s\":["); j.num (e.isPlaying()).raw (",").num (e.curPattern).raw (",").num (e.nextPattern).raw (",").num (e.tempo()).raw (",").num (e.uiPos).raw (",").num (e.meterMain).raw (",").num (e.recBusy ? 1 : e.recMode ? 2 : 0).raw (",").num (e.recProg).raw (",").num (e.songRowNow).raw (",").num (e.hostBpm > 0);
        j.raw ("],\"st\":["); for (int t = 0; t < 8; ++t) j.raw (t ? "," : "").num (e.stepNow[t]); j.raw ("],\"mt\":["); for (int t = 0; t < 8; ++t) j.raw (t ? "," : "").num (std::floor (e.meter[t] * 1000) / 1000); j.raw ("],\"pp\":["); for (int t = 0; t < 8; ++t) j.raw (t ? "," : "").num (e.playPos[t]); j.raw ("],\"h\":["); for (int i = 0; i < 34; ++i) j.raw (i ? "," : "").num (getHost (e, i)); j.raw ("]");
        if (e.recDone.exchange (false)) { const auto r = takeRecording(); if (! r.empty()) j.raw (",\"d\":").raw (r.c_str()); }
        return j.raw ("}").s;
    }
    std::string dump() {
        const Project& J = *prj; const int cp = e.curPattern; const Pattern& P = J.pat[cp]; Json j; j.raw ("{\"dump\":1,\"name\":").str (J.name).raw (",\"set\":").num (setIdx).raw (",\"bpm\":").num (J.bpm).raw (",\"cp\":").num (cp).raw (",\"sw\":").num (P.swing).raw (",\"m8\":").num (P.master8).raw (",\"a\":").num (J.sceneA).raw (",\"b\":").num (J.sceneB).raw (",\"rec\":[").num (J.recSrc).raw (",").num (J.recLen).raw (",").num (J.recLoop ? 2 : 0).raw ("],\"kit\":[");
        for (int t = 0; t < 8; ++t) { j.raw (t ? ",[" : "["); for (int p = 0; p < NP; ++p) j.raw (p ? "," : "").num (P.kit[t][p]); j.raw ("]"); }
        j.raw ("],\"len\":["); for (int t = 0; t < 8; ++t) j.raw (t ? "," : "").num (P.len[t]); j.raw ("],\"spd\":["); for (int t = 0; t < 8; ++t) j.raw (t ? "," : "").num (P.speed[t]);
        j.raw ("],\"steps\":["); bool f = true; for (int t = 0; t < 8; ++t) for (int i = 0; i < kSteps; ++i) { const Step& S = P.steps[t][i]; if (! S.on) continue; j.raw (f ? "[" : ",[").num (t).raw (",").num (i).raw (",").num (S.on).raw (",").num (S.vel).raw (",").num (S.cond).raw (",").num (S.micro).raw (",{"); f = false; bool g = true; for (int p = 0; p < NP; ++p) if (S.lock[p] != kNoLock) { j.raw (g ? "\"" : ",\"").num (p).raw ("\":").num (S.lock[p]); g = false; } j.raw ("}]"); }
        j.raw ("],\"sc\":["); for (int s = 0; s < 2; ++s) { j.raw (s ? ",{" : "{"); bool g = true; const Scene& S = P.scenes[s ? J.sceneB : J.sceneA]; for (int t = 0; t < 8; ++t) for (int p = 0; p < NP; ++p) if (S.v[t][p] != kNoLock) { j.raw (g ? "\"" : ",\"").num (t * 100 + p).raw ("\":").num (S.v[t][p]); g = false; } j.raw ("}"); }
        j.raw ("],\"scu\":["); for (int s = 0; s < kScenes; ++s) j.raw (s ? "," : "").num (! P.scenes[s].empty()); j.raw ("],\"pu\":["); for (int s = 0; s < kPatterns; ++s) j.raw (s ? "," : "").num (! J.pat[s].empty());
        j.raw ("],\"slots\":["); f = true; for (int s = 0; s < kSlots; ++s) if (J.slot[s]) { j.raw (f ? "[" : ",[").num (s).raw (",").str (J.slot[s]->name).raw (",").num (J.slot[s]->numSlices).raw (",").num (J.slot[s]->bpm).raw (",").num (J.slot[s]->factory).raw ("]"); f = false; }
        j.raw ("],\"song\":["); for (int s = 0; s < kSongRows; ++s) { if (J.song[s].bars <= 0) break; j.raw (s ? ",[" : "[").num (J.song[s].pattern).raw (",").num (J.song[s].bars).raw ("]"); } j.raw ("],\"sm\":").num (e.songMode).raw (",\"undo\":[").num (! undo.empty()).raw (",").num (! redo.empty()); return j.raw ("]}").s;
    }
    std::string wave (int t) {
        const Pattern& P = prj->pat[e.curPattern]; const int m = (int) P.kit[t][MODE]; const Sample* s = m == BUFFER ? &e.rec : prj->slot[(int) P.kit[t][SMP]].get(); Json j; j.raw ("{\"wave\":").num (t).raw (",\"n\":").str (s ? s->name : "").raw (",\"sec\":").num (s && s->sr > 0 ? s->frames / s->sr : 0).raw (",\"pk\":[");
        if (s && s->frames > 0) { const int n = 480; for (int i = 0; i < n; ++i) { float mx = 0; const int64_t a = (int64_t) s->frames * i / n, b = std::max (a + 1, (int64_t) s->frames * (i + 1) / n); const int64_t h = std::max<int64_t> (1, (b - a) / 64); for (int64_t k = a; k < b; k += h) mx = std::max (mx, std::fabs (s->l[(size_t) k])); j.raw (i ? "," : "").num (std::floor (mx * 100) / 100); } }
        j.raw ("],\"sl\":["); if (s) { const bool bf = m == BUFFER; const int n = bf ? 16 : s->numSlices; for (int i = 0; i <= n; ++i) j.raw (i ? "," : "").num (bf ? i / 16. : s->frames ? (double) s->slices[i] / s->frames : 0); } return j.raw ("]}").s;
    }
    static std::string lib() {
        auto& L = Library::get(); Json j; j.raw ("{\"lib\":1,\"smp\":["); for (size_t i = 0; i < L.defs.size(); ++i) j.raw (i ? ",[" : "[").str (L.defs[i].name).raw (",").str (L.defs[i].cat).raw ("]");
        j.raw ("],\"gen\":["); for (int i = 0; i < kGenres; ++i) j.raw (i ? "," : "").str (genres()[i].name); j.raw ("],\"sets\":["); for (int i = 0; i < kSets; ++i) j.raw (i ? "," : "").str (setName (i)); j.raw ("],\"snd\":["); for (int i = 0; i < kSounds; ++i) j.raw (i ? ",[" : "[").str (soundName (i)).raw (",").str (soundCat (i)).raw ("]");
        j.raw ("],\"def\":["); for (int p = 0; p < NP; ++p) { const auto& d = def (p); j.raw (p ? ",[" : "[").str (d.name).raw (",").num (d.lo).raw (",").num (d.hi).raw (",").num (d.def).raw (",").num (d.isInt).raw ("]"); }
        auto L1 = [&j] (const char* k, const char* const* n, int c) { j.raw (",\"").raw (k).raw ("\":["); for (int i = 0; i < c; ++i) j.raw (i ? "," : "").str (n[i]); j.raw ("]"); }; j.raw ("]");
        L1 ("mode", modeNames(), NMODES); L1 ("fx", fxNames(), NFX); L1 ("ft", filterNames(), 4); L1 ("shp", shapeNames(), 6); L1 ("lfo", lfoNames(), kLfoN); L1 ("rt", rtNames(), 9); L1 ("div", divNames(), kDivN); L1 ("cond", condNames(), kConds); L1 ("spd", speedNames(), 7); L1 ("scn", sceneNames(), kScenes);
        j.raw (",\"dst\":["); for (int i = 0; i < kDstN; ++i) j.raw (i ? "," : "").num (lfoDst()[i]); j.raw ("],\"fxl\":["); for (int i = 0; i < NFX; ++i) { j.raw (i ? ",[" : "["); for (int k = 0; k < 3; ++k) j.raw (k ? "," : "").str (fxLabel (i, k)); j.raw ("]"); } return j.raw ("]}").s;
    }

    // ---- Projektformat: Zeilen, ein Buchstabe je Datensatz ----
    std::string save() const {
        const Project& J = *prj; std::string o; o.reserve (1 << 16); auto w = [&o] (const char* f, auto... x) { char b[256]; if constexpr (sizeof...(x) == 0) { o += f; return; } else std::snprintf (b, sizeof b, f, x...); o += b; };
        w ("KREUZBLENDE 1\nN "); o += J.name; w ("\nG %.3f %.5f %d %d %d %d %d %d\n", (double) J.bpm, (double) J.gain, J.sceneA, J.sceneB, J.recSrc, J.recLen, (int) J.recLoop, e.curPattern.load()); w ("O %d\n", (int) e.songMode); for (int i = 0; i < kSongRows; ++i) if (J.song[i].bars > 0) w ("R %d %d %d\n", i, J.song[i].pattern, J.song[i].bars);
        for (int i = 0; i < kSlots; ++i) if (const auto& s = J.slot[i]) { if (s->factory >= 0) { w ("F %d %d", i, s->factory); w (" %d", s->numSlices); for (int k = 0; k < s->numSlices; ++k) w (" %d", s->slices[k]); o += '\n'; } else { w ("U %d %.1f %.3f %d %d %d", i, s->sr, s->bpm, s->frames, s->r.empty() ? 1 : 2, s->numSlices); for (int k = 0; k < s->numSlices; ++k) w (" %d", s->slices[k]); o += '|'; o += s->name; o += '|'; o.append (s->blob.data(), s->blob.size()); o += '\n'; } }
        static const Pattern blank; for (int p = 0; p < kPatterns; ++p) { const Pattern& P = J.pat[p]; if (std::memcmp (&P.kit, &blank.kit, sizeof P.kit) == 0 && P.empty()) continue; w ("P %d %.4f %d", p, (double) P.swing, (int) P.master8); for (int t = 0; t < 8; ++t) w (" %d %d", P.len[t], P.speed[t]); o += '\n';
            for (int t = 0; t < 8; ++t) { w ("K %d", t); for (float v : P.kit[t]) w (" %.6g", (double) v); o += '\n'; for (int i = 0; i < kSteps; ++i) { const Step& S = P.steps[t][i]; if (! S.on) continue; w ("S %d %d %d %d %d %d", t, i, S.on, S.vel, S.cond, S.micro); for (int q = 0; q < NP; ++q) if (S.lock[q] != kNoLock) w (" %d %.6g", q, (double) S.lock[q]); o += '\n'; } }
            for (int s = 0; s < kScenes; ++s) for (int t = 0; t < 8; ++t) { bool any = false; for (int q = 0; q < NP; ++q) if (P.scenes[s].v[t][q] != kNoLock) { if (! any) w ("C %d %d", s, t); any = true; w (" %d %.6g", q, (double) P.scenes[s].v[t][q]); } if (any) o += '\n'; } }
        return o;
    }
    bool load (const std::string& d) {
        if (d.compare (0, 13, "KREUZBLENDE 1") != 0) return false; std::unique_ptr<Project> n (new Project()); Pattern* P = &n->pat[0]; size_t at = d.find ('\n'); int cp = 0, sm = 0;
        while (at != std::string::npos && at + 1 < d.size()) { const size_t b = at + 1; at = d.find ('\n', b); const size_t en = at == std::string::npos ? d.size() : at; if (en <= b + 1) continue; const char k = d[b]; if (k == 'N') { n->name = clean (d.substr (b + 2, en - b - 2)); continue; }
            if (k == 'U') { const size_t q = d.find ('|', b), r = q == std::string::npos ? q : d.find ('|', q + 1); if (r == std::string::npos || r > en) continue; const std::string h = d.substr (b + 1, q - b - 1); Args a { h.c_str() }; const int sl = a.i (0, 127); auto s = std::make_shared<Sample>(); s->sr = std::max (4000.f, a.f()); s->bpm = a.f(); const int fr = a.i (0, 1 << 26), ch = a.i (1, 2); s->name = clean (d.substr (q + 1, r - q - 1)); s->cat = "Eigene"; if (! decode (*s, d.data() + r + 1, en - r - 1, ch) || s->frames != fr) continue; readSlices (*s, a); n->slot[sl] = s; continue; }
            const std::string line = d.substr (b + 1, en - b - 1); Args a { line.c_str() };
            switch (k) { case 'G': n->bpm = std::min (300.f, std::max (30.f, a.f())); n->gain = std::min (8.f, std::max (.05f, a.f())); n->sceneA = a.i (0, 15); n->sceneB = a.i (0, 15); n->recSrc = a.i (0, 9); n->recLen = a.i (4, 64); n->recLoop = a.i (0, 1); cp = a.i (0, 15); break;
                case 'O': sm = a.i (0, 1); break;
                case 'R': { const int r = a.i (0, kSongRows - 1); n->song[r].pattern = a.i (0, 15); n->song[r].bars = a.i (0, 64); break; }
                case 'F': { const int sl = a.i (0, 127), f = a.i (0, 1 << 20); auto s = Library::get().sample (f); if (! s) break; auto c = std::make_shared<Sample> (*s); readSlices (*c, a); bool same = c->numSlices == s->numSlices; for (int i = 0; same && i <= s->numSlices; ++i) same = c->slices[i] == s->slices[i]; n->slot[sl] = same ? s : c; break; }
                case 'P': P = &n->pat[a.i (0, 15)]; P->swing = std::min (.9f, std::max (0.f, a.f())); P->master8 = a.i (0, 1); for (int t = 0; t < 8; ++t) { P->len[t] = a.i (1, 64); P->speed[t] = a.i (0, 6); } break;
                case 'K': { const int t = a.i (0, 7); for (int p = 0; p < NP && a.more(); ++p) P->kit[t][p] = clampP (p, a.f()); break; }
                case 'S': { const int t = a.i (0, 7); Step& S = P->steps[t][a.i (0, 63)]; S.on = (uint8_t) a.i (0, 2); S.vel = (uint8_t) a.i (1, 127); S.cond = (uint8_t) a.i (0, kConds - 1); S.micro = (int8_t) a.i (-23, 23); while (a.more()) { const int p = a.i (0, NP - 1); S.lock[p] = clampP (p, a.f()); } break; }
                case 'C': { const int s = a.i (0, 15), t = a.i (0, 7); while (a.more()) { const int p = a.i (0, NP - 1); P->scenes[s].v[t][p] = clampP (p, a.f()); } break; }
                default: break; } }
        setIdx = -1; adopt (std::move (n)); e.curPattern = cp; e.songMode = sm; return true;
    }
private:
    struct Args { const char* p; bool more() { while (*p == ' ') ++p; return *p && *p != '|'; } bool isX() { return more() && *p == 'x'; }
        float f() { if (! more()) return 0; char* q; const float v = std::strtof (p, &q); if (q == p) { while (*p && *p != ' ') ++p; return 0; } p = q; return std::isfinite (v) ? v : 0; } float fOr (float d) { return more() ? f() : d; } int i (int lo, int hi) { return (int) std::min ((float) hi, std::max ((float) lo, f())); }
        std::string rest() { while (*p == ' ') ++p; return p; } };
    struct Snap { int pat; std::unique_ptr<Pattern> p; }; std::deque<Snap> undo, redo; std::string lastGest; std::unique_ptr<Pattern> clip; int clipKind = -1, clipT = 0, clipS = 0; Rng rng;
    static std::string clean (std::string s) { for (auto& c : s) if ((unsigned char) c < 32 || c == '|') c = ' '; if (s.size() > 120) { size_t n = 120; while (n > 0 && ((unsigned char) s[n] & 0xC0) == 0x80) --n; s.resize (n); } return s; }
    static std::string err (const char* m) { Json j; return j.raw ("{\"err\":").str (m).raw ("}").s; }
    void push() { lastGest.clear(); snap(); } void gesture (const std::string& k) { if (k == lastGest) return; snap(); lastGest = k; }
    void snap() { undo.push_back ({ e.curPattern, std::unique_ptr<Pattern> (new Pattern (prj->pat[e.curPattern])) }); if (undo.size() > 40) undo.pop_front(); redo.clear(); }
    std::string swapUndo (std::deque<Snap>& from, std::deque<Snap>& to) { if (from.empty()) return {}; lastGest.clear(); Snap s = std::move (from.back()); from.pop_back(); to.push_back ({ s.pat, std::unique_ptr<Pattern> (new Pattern (prj->pat[s.pat])) }); locked ([&] { prj->pat[s.pat] = *s.p; }); return dump(); }
    bool used (int s) const { for (const auto& P : prj->pat) { for (int t = 0; t < 8; ++t) { if ((int) P.kit[t][SMP] == s && (! P.empty() || &P == &prj->pat[e.curPattern])) return true; for (const auto& S : P.steps[t]) if (S.lock[SMP] == (float) s) return true; } for (const auto& S : P.scenes) for (const auto& v : S.v) if (v[SMP] == (float) s) return true; } return false; }
    int freeSlot() { for (int i = 0; i < kSlots; ++i) if (! prj->slot[i]) return i; for (int i = 0; i < kSlots; ++i) if (! used (i)) return i; return -1; }
    int slotFor (int, int lib) { for (int i = 0; i < kSlots; ++i) if (prj->slot[i] && prj->slot[i]->factory == lib) return i; const int s = freeSlot(); if (s < 0) return -1; put (s, Library::get().sample (lib)); return s; }
    void put (int sl, SamplePtr s) { locked ([&] { if (prj->slot[sl]) e.sampleGone (prj->slot[sl].get()); prj->slot[sl].swap (s); }); }
    static void readSlices (Sample& s, Args& a) { const int n = a.i (0, 64); if (n < 1) { s.gridSlices (16); return; } int last = 0; s.numSlices = n; for (int i = 0; i < n; ++i) { last = std::max (last, a.i (0, s.frames)); s.slices[i] = last; } s.slices[n] = s.frames; }
    static bool decode (Sample& s, const char* p, size_t n, int ch) { const auto b = unb64 (p, n); const size_t fr = b.size() / 2 / (size_t) ch; if (fr < 16) return false; s.frames = (int) fr; s.l.resize (fr); s.r.resize (ch > 1 ? fr : 0); for (size_t i = 0; i < fr; ++i) { auto g = [&] (size_t k) { return (float) (int16_t) (uint16_t) (b[k * 2] | b[k * 2 + 1] << 8) / 32767.f; }; s.l[i] = g (i * (size_t) ch); if (ch > 1) s.r[i] = g (i * 2 + 1); } s.blob.assign (p, p + n); return true; }
    static float guessBpm (double sec) { if (sec < 1 || sec > 40) return 0; for (int beats : { 4, 8, 16, 32, 64 }) { const double b = beats * 60 / sec; if (b >= 80 && b < 160) return (float) b; } return 0; }
    // I <spur> <sr> <kanaele>|name|base64
    std::string importSample (Args& a) { const int t = a.i (0, 7); const float sr = std::max (4000.f, a.f()); const int ch = a.i (1, 2); const char* q = std::strchr (a.p, '|'); if (! q) return {}; const char* r = std::strchr (q + 1, '|'); if (! r) return {}; auto s = std::make_shared<Sample>(); s->sr = sr; s->name = clean (std::string (q + 1, r)); s->cat = "Eigene"; if (! decode (*s, r + 1, std::strlen (r + 1), ch)) return err ("Sample konnte nicht gelesen werden"); s->bpm = guessBpm (s->frames / s->sr); s->gridSlices (16); const int sl = freeSlot(); if (sl < 0) return err ("Alle 128 Sample-Plätze sind belegt"); push(); put (sl, s); locked ([&] { float* k = prj->pat[e.curPattern].kit[t]; k[SMP] = (float) sl; if (k[MODE] >= BUFFER) k[MODE] = ONESHOT; }); return dump(); }
    std::string takeRecording() { const int fr = e.rec.frames; if (fr < 64) return {}; auto s = std::make_shared<Sample>(); s->sr = e.rec.sr; s->frames = fr; s->bpm = e.rec.bpm; s->l.assign (e.rec.l.begin(), e.rec.l.begin() + fr); s->r.assign (e.rec.r.begin(), e.rec.r.begin() + fr); static int no = 0; char b[48]; std::snprintf (b, sizeof b, "Aufnahme %02d", ++no); s->name = b; s->cat = "Eigene"; std::vector<uint8_t> d ((size_t) fr * 4); for (int i = 0; i < fr; ++i) for (int c = 0; c < 2; ++c) { const int v = (int) std::lround (std::min (1.f, std::max (-1.f, (c ? s->r : s->l)[(size_t) i])) * 32767); d[(size_t) (i * 4 + c * 2)] = (uint8_t) (v & 255); d[(size_t) (i * 4 + c * 2 + 1)] = (uint8_t) (v >> 8 & 255); } const auto z = b64 (d.data(), d.size()); s->blob.assign (z.begin(), z.end()); s->gridSlices (16); const int sl = freeSlot(); if (sl < 0) return {}; const int t = e.selTrack; push(); put (sl, s); locked ([&] { float* k = prj->pat[e.curPattern].kit[t]; k[SMP] = (float) sl; k[MODE] = SLICED; }); return dump(); }
    // R <art> <spur> <zielszene>: 0 Trigs der Spur, 1 Klang der Spur, 2 Locks, 3 Szene, 4 ganzes Pattern
    std::string randomize (Args& a) {
        const int k = a.i (0, 4), t = a.i (0, 7), z = a.i (0, 1); push(); rng.s ^= (uint32_t) (e.uiPos * 1000) + 0x51ED27u; if (! rng.s) rng.s = 1; rng.u(); Pattern& P = prj->pat[e.curPattern]; Pattern N = P;
        auto trigs = [&] (int q) { const int n = N.len[q]; const int h = 2 + (int) (rng.u() % (uint32_t) std::max (1, n / 2 - 1)), rot = (int) (rng.u() % 4) * (q == 0 ? 4 : 1); for (int i = 0; i < n; ++i) { Step& S = N.steps[q][(i + rot) % n]; std::vector<float> keep (S.lock, S.lock + NP); const bool on = q == 0 && rng.s % 3 ? i % 4 == 0 : (i * h) % n < h; const bool had = S.on != 0; S = Step(); if (on) { S.on = 1; S.vel = (uint8_t) (75 + rng.u() % 50); if (rng.f() < .12f) S.cond = (uint8_t) (4 + rng.u() % 6); if (had) std::copy (keep.begin(), keep.end(), S.lock); else if ((int) N.kit[q][MODE] == SLICED) S.lock[SLICE] = (float) (i % 32); } } };
        auto locks = [&] (int q) { static const int ps[] = {PITCH,START,CUT,RES,PAN,SLICE,RTRG,X1MIX,X2MIX,DRIVE,HOLD}; for (int i = 0; i < N.len[q]; ++i) { Step& S = N.steps[q][i]; if (S.on != 1 || rng.f() > .45f) continue; const int p = ps[rng.u() % 11]; const auto& d = def (p); if (p == PITCH) { static const int iv[] = {-12,-5,0,3,5,7,12}; S.lock[p] = clampP (p, N.kit[q][p] + (float) iv[rng.u() % 7]); } else if (p == RTRG) S.lock[p] = (float) (1 + rng.u() % 5); else if (p == SLICE) S.lock[p] = (float) (rng.u() % 32); else if (p == HOLD) S.lock[p] = .5f + 3 * rng.f(); else S.lock[p] = clampP (p, d.lo + (d.hi - d.lo) * (.15f + .7f * rng.f())); } };
        if (k == 0) trigs (t); else if (k == 1) { const int n = (int) (rng.u() % 24); float* K = N.kit[t]; const float sm = K[SMP], md = K[MODE], vo = K[VOL], pi = K[PITCH]; buildSound (n, K); K[SMP] = sm; K[MODE] = md; K[VOL] = vo; K[PITCH] = pi; K[HOLD] = P.kit[t][HOLD]; K[CUT] = clampP (CUT, K[CUT] + rng.b() * .15f); K[RES] = rng.f() * .6f; } else if (k == 2) locks (t);
        else if (k == 3) { Scene& S = N.scenes[z ? prj->sceneB : prj->sceneA]; S.clear(); static const int ps[] = {PITCH,START,CUT,RES,CRUSH,DRIVE,RTRG,X1MIX,X2MIX,X1A,HOLD,PAN,RATE}; for (int q = 0; q < 7; ++q) for (int i = 0; i < 3; ++i) { if (rng.f() < .25f) continue; const int p = ps[rng.u() % 13]; const auto& d = def (p); S.v[q][p] = p == RTRG ? (float) (1 + rng.u() % 5) : p == RATE ? -1.f : p == HOLD ? .5f + rng.f() * 2 : p == PITCH ? (float) (((int) (rng.u() % 5) - 2) * 6) : clampP (p, d.lo + (d.hi - d.lo) * (.15f + .75f * rng.f())); } }
        else for (int q = 0; q < (N.master8 ? 7 : 8); ++q) { if (q != 5 && q != 6) trigs (q); if (rng.f() < .5f) locks (q); }
        locked ([&] { P = N; }); return dump();
    }
};
} // namespace kb
