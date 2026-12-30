// KNETWERK - text commands between the page and the engine, presets, undo, project files
#pragma once
#include "Presets.h"
#if __has_include("Trims.h")
 #include "Trims.h"
#else
namespace kw { static const uint8_t kTrim[1] = { 0 }; }
#endif
namespace kw {
inline std::string b64 (const uint8_t* d, size_t n) { static const char* a = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string o; o.reserve (n * 4 / 3 + 4); for (size_t i = 0; i < n; i += 3) { const uint32_t v = (uint32_t) d[i] << 16 | (i + 1 < n ? (uint32_t) d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0); o += a[v >> 18]; o += a[v >> 12 & 63]; o += i + 1 < n ? a[v >> 6 & 63] : '='; o += i + 2 < n ? a[v & 63] : '='; } return o; }
inline std::vector<uint8_t> unb64 (const char* s, size_t n) { std::vector<uint8_t> o; o.reserve (n * 3 / 4); uint32_t v = 0; int b = 0; for (size_t i = 0; i < n; ++i) { const char c = s[i]; const int x = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 71 : c >= '0' && c <= '9' ? c + 4 : c == '+' ? 62 : c == '/' ? 63 : -1; if (x < 0) continue; v = v << 6 | (uint32_t) x; if ((b += 6) >= 8) { b -= 8; o.push_back ((uint8_t) (v >> b)); } } return o; }
inline std::string js (const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += c; } else if ((unsigned char) c >= 32) o += c; } return o + "\""; }
inline std::string num (double v) { char b[32]; std::snprintf (b, sizeof b, "%.5g", v); return b; }

class Bridge
{
public:
    Engine& e; std::string name = "Init"; int idx = -1; Rng rng { 4711 };
    std::function<void (int, float)> put; std::function<void (const std::function<void()>&)> locked = [] (const std::function<void()>& f) { f(); };
    explicit Bridge (Engine& x) : e (x) { put = [this] (int i, float v) { e.norm[i] = v; }; }

    void apply (const Patch& P)
    {
        for (int i = 0; i < kGlobal; ++i) if (i != MASTER && i != MIDITO) put (i, toNorm (gdef[i], P.g[i])); for (int t = 0; t < kTracks; ++t) for (int p = 0; p < kTrack; ++p) put (pid (t, p), toNorm (def (pid (t, p)), P.v[t][p]));
        need(); locked ([&] { for (int t = 0; t < kTracks; ++t) for (int s = 0; s < kSteps; ++s) e.t[t].st[s] = P.st[t][s]; });
    }
    void preset (int i) { i = (i % kPresets + kPresets) % kPresets; Patch P; makePreset (P, i); if (sizeof kTrim > 1) { const float g = std::sqrt (std::pow (10.f, ((float) kTrim[(size_t) i < sizeof kTrim ? (size_t) i : 0] - 100) / 100)); for (auto& v : P.v) v[LEVEL] = clampf (v[LEVEL] * g, 0, 1.5f); } apply (P); name = P.name; idx = i; }
    void need() { for (int t = 0; t < kTracks; ++t) { const int s = (int) e.val (pid (t, SMP)); if (s < kLib && ! e.lib.ready[s]) make (s); } }
    std::function<void (int)> make = [] (int s) { Library::get().make (s); };
    void randomAll() { Patch P; makePatch (P, rng.i (16), rng); for (int t = 0; t < kTracks; ++t) if (e.val (pid (t, SMP)) >= kUser) { P.v[t][SMP] = kUser; } apply (P); name = "Random " + word (kCat[P.cat].adj, rng.i (8)) + " " + word (kCat[rng.i (16)].noun, rng.i (8)); idx = -1; }
    void randomSec (int t, int sec)
    {
        float v[kTrack]; for (int p = 0; p < kTrack; ++p) v[p] = e.val (pid (t, p)); Step st[kSteps]; for (int s = 0; s < kSteps; ++s) st[s] = e.t[t].st[s]; randomSection (rng, v, st, sec, v[SMP] >= kUser);
        for (int p = 0; p < kTrack; ++p) { const float n = toNorm (def (pid (t, p)), v[p]); if (std::fabs (n - e.norm[pid (t, p)]) > 1e-5f) put (pid (t, p), n); } need(); if (sec == SEQ) locked ([&] { for (int s = 0; s < kSteps; ++s) e.t[t].st[s] = st[s]; });
    }

    // ---- project text ----
    std::string save (bool audio) const
    {
        std::string o = "KNETWERK1\n" + name + "\n" + std::to_string (idx) + "\n"; for (int i = 0; i < kParams; ++i) o += idOf (i) + "=" + num (e.norm[i]) + (i + 1 < kParams ? " " : "\n");
        for (const auto& t : e.t) { for (const auto& s : t.st) o += std::to_string (s.on) + "," + std::to_string (s.note) + "," + std::to_string (s.vel) + " "; o += "\n"; }
        if (audio) for (int t = 0; t < kTracks; ++t) { const auto& u = e.t[t].user; if (u.n > 0) o += "U " + std::to_string (t) + " " + std::to_string (u.n) + " " + num (u.sr) + " " + b64 ((const uint8_t*) u.d.data(), (size_t) u.n * 4) + " " + u.name + "\n"; } return o;
    }
    bool load (const std::string& s, bool audio)
    {
        size_t p = 0; auto line = [&] { const size_t q = s.find ('\n', p); std::string l = s.substr (std::min (p, s.size()), q == std::string::npos ? std::string::npos : q - p); p = q == std::string::npos ? s.size() : q + 1; return l; }; if (line() != "KNETWERK1") return false; name = line(); idx = std::atoi (line().c_str());
        const std::string l = line(); std::vector<float> v ((size_t) kParams); for (int i = 0; i < kParams; ++i) v[(size_t) i] = toNorm (def (i), def (i).def); size_t a = 0; int guess = 0; while (a < l.size()) { size_t b = l.find (' ', a); if (b == std::string::npos) b = l.size(); const size_t q = l.find ('=', a); if (q < b) { const std::string k = l.substr (a, q - a); for (int j = 0; j < kParams; ++j) { const int i = (guess + j) % kParams; if (idOf (i) == k) { v[(size_t) i] = clampf ((float) std::atof (l.c_str() + q + 1), 0, 1); guess = i + 1; break; } } } a = b + 1; }
        for (int i = 0; i < kParams; ++i) put (i, v[(size_t) i]); need(); Step st[kTracks][kSteps]; for (auto& t : st) { const std::string x = line(); const char* c = x.c_str(); for (auto& y : t) { int o = 0, n = 0, w = 100, k = 0; if (std::sscanf (c, "%d,%d,%d%n", &o, &n, &w, &k) < 3) break; y.on = (int8_t) (o != 0); y.note = (int8_t) clampf ((float) n, -24, 24); y.vel = (uint8_t) clampf ((float) w, 1, 127); c += k; while (*c == ' ') ++c; } }
        locked ([&] { for (int t = 0; t < kTracks; ++t) for (int q = 0; q < kSteps; ++q) e.t[t].st[q] = st[t][q]; }); if (! audio) return true;
        for (int t = 0; t < kTracks; ++t) setUser (t, {}, 0, 44100, ""); while (p < s.size()) { const std::string u = line(); if (u.size() < 4 || u[0] != 'U') continue; int t = 0, n = 0, k = 0; float r = 44100; if (std::sscanf (u.c_str(), "U %d %d %f %n", &t, &n, &r, &k) < 3 || t < 0 || t >= kTracks || n < 1) continue; const size_t q = u.find (' ', (size_t) k); const auto d = unb64 (u.c_str() + k, (q == std::string::npos ? u.size() : q) - (size_t) k); user (t, d, r, q == std::string::npos ? "Sample" : u.substr (q + 1)); }
        return true;
    }
    void setUser (int t, std::vector<int16_t> d, int n, float sr, const std::string& nm) { auto& u = e.t[t].user; locked ([&] { u.d.swap (d); u.n = n; u.sr = sr; for (auto& v : e.t[t].v) v.on = false; e.t[t].tapeRun = false; }); u.name = nm; ++u.ver; }
    void user (int t, const std::vector<uint8_t>& b, float sr, const std::string& nm) { const int n = (int) std::min<size_t> (b.size() / 4, 44100 * 60); std::vector<int16_t> d ((size_t) n * 2); if (n) std::memcpy (d.data(), b.data(), (size_t) n * 4); setUser (t, std::move (d), n, clampf (sr, 8000, 192000), nm); }

    // ---- undo ----
    std::vector<std::string> back, fwd; void mark() { std::string s = save (false); if (! back.empty() && back.back() == s) return; back.push_back (std::move (s)); if (back.size() > 80) back.erase (back.begin()); fwd.clear(); }
    void undo (bool f) { auto& a = f ? fwd : back; auto& b = f ? back : fwd; const std::string now = save (false); while (! a.empty() && a.back() == now) a.pop_back(); if (a.empty()) return; b.push_back (now); const std::string s = a.back(); a.pop_back(); load (s, false); }

    std::string exec (const std::string& c)
    {
        if (c.empty()) return {}; const char* a = c.c_str() + 1; int x = 0, y = 0, z = 0, w = 0; float f = 0;
        switch (c[0])
        {
            case 'b': return info(); case 'd': return dump(); case 'w': return wave (std::atoi (a));
            case 's': if (std::sscanf (a, "%d %f", &x, &f) == 2 && x >= 0 && x < kParams) { put (x, clampf (f, 0, 1)); if (x >= kGlobal && (x - kGlobal) % kTrack == SMP) need(); } return {};
            case 'q': { int o = 0; if (std::sscanf (a, "%d %d %d %d %d", &x, &y, &o, &z, &w) == 5 && x >= 0 && x < kTracks && y >= 0 && y < kSteps) { auto& s = e.t[x].st[y]; s.on = (int8_t) (o != 0); s.note = (int8_t) clampf ((float) z, -24, 24); s.vel = (uint8_t) clampf ((float) w, 1, 127); } return {}; }
            case 'g': mark(); return {}; case 'P': mark(); preset (std::atoi (a)); return dump();
            case 'R': mark(); if (std::sscanf (a, "%d %d", &x, &y) == 2 && x >= 0 && x < kTracks && y >= 0 && y < kSecs) randomSec (x, y); else randomAll(); return dump();
            case 'S': rng.seed ((uint32_t) std::strtoul (a, nullptr, 10)); return {};
            case 'z': undo (false); return dump(); case 'y': undo (true); return dump();
            case 'I': mark(); { Patch P; P.g[BPM] = e.val (BPM); P.v[0][SMP] = 0; P.v[0][SON] = 1; for (int t = 1; t < kTracks; ++t) { P.v[t][SMP] = (float) (t == 1 ? 30 : t == 2 ? 18 : 46); P.v[t][MUTE] = 1; if (t == 1) P.v[t][SYNC] = 2; } apply (P); name = "Init"; idx = -1; } return dump();
            case 'p': { const bool on = std::atoi (a) != 0; locked ([&] { e.setPlaying (on); }); return {}; }
            case 'k': e.hostBpm = (float) std::atof (a); return {};
            case 'f': e.focus = std::min (3, std::max (0, std::atoi (a))); return {};
            case 'n': if (std::sscanf (a, "%d %d", &x, &y) == 2) locked ([&] { const float keep = e.norm[MIDITO]; e.norm[MIDITO] = 0; if (y > 0) e.noteOn (0, x, (float) y / 127); else e.noteOff (0, x); e.norm[MIDITO] = keep; }); return {};
            case 'm': if (std::sscanf (a, "%d %d %d", &x, &y, &z) == 3) locked ([&] { if (z > 0) e.noteOn (x, y, (float) z / 127); else e.noteOff (x, y); }); return {};
            case 'r': if (std::sscanf (a, "%d %d", &x, &y) == 2 && x >= 0 && x < kTracks) { if (y) locked ([&] { e.t[x].recN = 0; e.t[x].recOn = y; }); else { e.t[x].recOn = 0; e.recDone = x; } } return {};
            case 'U': { int k = 0; if (std::sscanf (a, "%d %f %n", &x, &f, &k) >= 2 && x >= 0 && x < kTracks) { const std::string s (a + k); const size_t q = s.find (' '); mark(); user (x, unb64 (s.c_str(), q == std::string::npos ? s.size() : q), f, q == std::string::npos ? "Sample" : s.substr (q + 1)); put (pid (x, SMP), 1); if (e.val (pid (x, MODE)) > 1.5f) put (pid (x, MODE), 0); } return dump(); }
            case 'X': return "{\"proj\":" + quoteLines (save (true)) + "}";
            case 'L': { mark(); std::string s = c.substr (1); return load (s, true) ? dump() : "{\"err\":\"This file is not a KNETWERK project\"}"; }
            case 'N': name = c.substr (1); idx = -1; return dump();
            default: return {};
        }
    }
    static std::string quoteLines (const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '\n') o += "\\n"; else if (c == '"' || c == '\\') { o += '\\'; o += c; } else o += c; } return o + "\""; }
    std::string takeRec()
    {
        const int t = e.recDone.exchange (-1); if (t < 0) return {}; auto& T = e.t[t]; const int n = T.recN; if (n < 500) return "{\"err\":\"Nothing recorded\"}"; const int m = (int) e.val (pid (t, MODE)); std::vector<int16_t> d (T.rec.begin(), T.rec.begin() + n * 2); int pk = 0; for (auto x : d) pk = std::max (pk, std::abs ((int) x)); if (pk < 40) return "{\"err\":\"The recording is silent. Check the input.\"}";
        mark(); setUser (t, std::move (d), n, e.sr, "Take " + std::to_string (T.user.ver + 1)); put (pid (t, SMP), 1); put (pid (t, START), 0); put (pid (t, LEN), 1); if (m == 2) put (pid (t, MODE), 0); return dump();
    }
    std::string status()
    {
        if (auto r = takeRec(); ! r.empty()) return r; std::string o = "{\"s\":1,\"p\":" + std::to_string (e.playing ? 1 : 0) + ",\"bpm\":" + num (e.bpm) + ",\"beat\":" + num (std::fmod (e.beat, 4096)) + ",\"out\":[" + num (e.outPk[0]) + "," + num (e.outPk[1]) + "],\"t\":["; e.outPk[0] *= .75f; e.outPk[1] *= .75f;
        for (int k = 0; k < kTracks; ++k) { const auto& T = e.t[k]; float ph = -1; int nv = 0; for (const auto& v : T.v) if (v.on && ! v.kill) { ++nv; const Sound s = e.soundOf (k); if (s.n > 0 && (ph < 0 || v.gate)) { const double st = T.V[START] * s.n, L = std::max (400., T.V[LEN] * (s.n - st)); ph = (float) ((st + (v.rev ? L - v.u : v.u)) / s.n); } } o += std::string (k ? "," : "") + "[" + num (T.peak) + "," + num (ph) + "," + std::to_string (T.cur) + "," + std::to_string (T.active) + "," + std::to_string (nv) + "," + std::to_string (T.recOn ? T.recN * 1000ll / std::max (1, (int) T.rec.size() / 2) : -1); for (float m : T.mo) o += "," + num (m); o += "]"; }
        return o + "]}";
    }
    std::string info() const
    {
        std::string o = "{\"info\":1,\"kg\":" + std::to_string (kGlobal) + ",\"kt\":" + std::to_string (kTrack) + ",\"m1\":" + std::to_string (M1) + ",\"km\":" + std::to_string (kMod) + ",\"def\":["; for (int i = 0; i < kGlobal + kTrack; ++i) { const auto& d = def (i); std::string id = idOf (i); if (i >= kGlobal) id = id.substr (3); o += std::string (i ? "," : "") + "[" + js (id) + "," + js (d.name) + "," + num (d.lo) + "," + num (d.hi) + "," + num (toNorm (d, d.def)) + "," + num (d.curve) + "," + js (d.opts) + "," + js (d.unit) + "]"; }
        o += "],\"lib\":["; for (int i = 0; i < kLib; ++i) o += std::string (i ? "," : "") + "[" + js (kInfo[i].name) + "," + std::to_string (kInfo[i].kind) + "]"; o += "],\"cats\":["; for (int i = 0; i < 16; ++i) o += std::string (i ? "," : "") + js (kCat[i].name); o += "],\"presets\":["; for (int i = 0; i < kPresets; ++i) o += std::string (i ? "," : "") + js (presetName (i)); return o + "]}";
    }
    std::string dump() const
    {
        std::string o = "{\"dump\":1,\"name\":" + js (name) + ",\"idx\":" + std::to_string (idx) + ",\"undo\":" + std::to_string (back.size()) + ",\"redo\":" + std::to_string (fwd.size()) + ",\"focus\":" + std::to_string (e.focus.load()) + ",\"v\":["; for (int i = 0; i < kParams; ++i) o += std::string (i ? "," : "") + num (e.norm[i]); o += "],\"st\":["; for (int t = 0; t < kTracks; ++t) { o += t ? ",[" : "["; for (int s = 0; s < kSteps; ++s) { const auto& q = e.t[t].st[s]; o += std::string (s ? "," : "") + "[" + std::to_string (q.on) + "," + std::to_string (q.note) + "," + std::to_string (q.vel) + "]"; } o += "]"; } o += "],\"user\":["; for (int t = 0; t < kTracks; ++t) o += std::string (t ? "," : "") + js (e.t[t].user.n ? e.t[t].user.name : ""); return o + "]}";
    }
    std::string wave (int t) const
    {
        t = std::min (3, std::max (0, t)); const int i = (int) e.val (pid (t, SMP)); Sound s; if (i < kLib) s = e.lib.sound (i); else { const auto& u = e.t[t].user; s.d = u.d.data(); s.n = u.n; s.sr = u.sr; } std::string o = "{\"wave\":" + std::to_string (t) + ",\"sec\":" + num (s.n / s.sr) + ",\"pk\":["; const int N = 180; for (int k = 0; k < N; ++k) { int m = 0; const int a = (int) ((long long) s.n * k / N), b = (int) ((long long) s.n * (k + 1) / N), st = std::max (1, (b - a) / 200); for (int j = a; j < b; j += st) m = std::max (m, std::abs ((int) s.d[(size_t) j * 2])); o += (k ? "," : "") + std::to_string (m * 100 / 32768); } return o + "]}";
    }
};
}
