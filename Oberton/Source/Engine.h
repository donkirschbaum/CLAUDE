// OBERTON – Klangkern: 16 Spuren, 24 Stimmen, vier Klangmaschinen, Sequencer mit Locks, drei Send-Effekte.
// Reines C++17 ohne Abhängigkeiten, läuft im Plugin und als WebAssembly.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "Params.h"
namespace ob {
constexpr int NT = 16, NV = 24, NPAT = 8, MAXSTEP = 128, SF = 32, NLOCK = 8, BLK = 16, NCHAIN = 32, NMET = 48, NSCOPE = 256;
// Ein Schritt = 32 Zahlen: an, Anschlag, Länge, Versatz, Chance, Bedingung, Retrig, Retrig-Verlauf, Notenzahl, 6 Noten, Lockzahl, 8 x (Regler, Wert)
enum { s_on, s_vel, s_len, s_mic, s_chn, s_cnd, s_rtg, s_rvl, s_nn, s_note, s_nl = 15, s_lock = 16 };
struct PTrack { float len = 16, spd = 4; float st[MAXSTEP][SF] {}; };

inline float sn(float p) { p -= std::floor(p + .5f); float a = std::fabs(p); a = .25f - std::fabs(a - .25f); const float z = 6.2831853f * a, q = z * z; return std::copysign(z * (1 - q * (.16666667f - q * (.0083333f - q * .00019841f))), p); }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat(float x) { x = clampf(x, -3, 3); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float p2(float x) { return std::exp2(x); }

struct Tables {
    static constexpr int N = 1024, OCT = 10, W = 8; std::vector<float> d;
    Tables() : d((size_t) W * OCT * (N + 1)) {
        for (int w = 0; w < W; ++w) for (int o = 0; o < OCT; ++o) {
            const int H = 400 >> o; float* t = at(w, o); if (H < 1) { for (int i = 0; i <= N; ++i) t[i] = at(w, o - 1)[i]; continue; }
            for (int h = 1; h <= H; ++h) { const float a = amp(w, h); if (a == 0) continue; for (int i = 0; i < N; ++i) t[i] += a * sn((float) ((i * h) % N) / N); }
            float r = 0; for (int i = 0; i < N; ++i) r += t[i] * t[i]; r = std::sqrt(r / N); static float g[W]; if (o == 0) g[w] = .5f / r;
            for (int i = 0; i < N; ++i) t[i] *= g[w]; t[N] = t[0];
        }
    }
    float* at(int w, int o) { return d.data() + (w * OCT + o) * (N + 1); }
    const float* at(int w, int o) const { return d.data() + (w * OCT + o) * (N + 1); }
    static float amp(int w, int h) {
        const float f = (float) h;
        switch (w) { case 0: return h == 1; case 1: return h % 2 ? ((h / 2) % 2 ? -1.f : 1.f) / (f * f) : 0; case 2: return 1 / f; case 3: return h % 2 ? 1 / f : 0;
            case 4: return std::sin(3.14159f * f * .12f) / f; case 5: return (std::exp(-(f - 6) * (f - 6) / 5) + .7f * std::exp(-(f - 11) * (f - 11) / 6) + .5f / f) * (h < 60);
            case 6: return h == 1 || h == 2 ? 1.f : h == 3 ? .7f : h == 4 ? .6f : h == 6 ? .45f : h == 8 ? .4f : h == 16 ? .15f : 0; default: return h == 1 ? 1.f : h % 4 == 1 && h < 60 ? 1.4f / std::sqrt(f) : 0; }
    }
    static const Tables& get() { static const Tables t; return t; }
};
struct WaveRef { const float *a, *b; float m;
    void set(float w, float hz, float sr) { const auto& t = Tables::get(); w = clampf(w, 0, 6.999f); const int i = (int) w; int o = 0; float top = hz * 400; while (top > sr * .47f && o < 9) { top *= .5f; ++o; } a = t.at(i, o); b = t.at(i + 1, o); m = w - i; }
    float rd(float p) const { const float x = p * Tables::N; const int i = (int) x & 1023; const float f = x - std::floor(x); const float u = a[i] + f * (a[i + 1] - a[i]), v = b[i] + f * (b[i + 1] - b[i]); return u + m * (v - u); } };
inline float warp(float p, float w) { const float k = .5f - .46f * w; return p < k ? .5f * p / k : .5f + .5f * (p - k) / (1 - k); }

struct Env { float v = 0; int s = 0;                       // 0 aus, 1 Anstieg, 2 Abfall, 3 Loslassen
    void on(bool zero) { if (zero) v = 0; s = 1; } void off() { if (s) s = 3; }
    float tick(float a, float d, float su, float r, float dt) {
        if (s == 1) { v += dt / a; if (v >= 1) { v = 1; s = 2; } } else if (s == 2) v = su + (v - su) * std::exp(-dt * 4.6f / d); else if (s == 3) { v *= std::exp(-dt * 5.5f / r); if (v < 2e-5f) { v = 0; s = 0; } } return v; } };
struct Svf { float a = 0, b = 0; void tick(float x, float g, float k, float& lp, float& bp, float& hp) { hp = (x - (g + k) * a - b) / (1 + g * (g + k)); bp = g * hp + a; a = g * hp + bp; lp = g * bp + b; b = g * bp + lp; } void clear() { a = b = 0; } };
struct One { float z = 0; float lp(float x, float c) { return z += c * (x - z); } };
struct Ring { std::vector<float> d; int w = 0, m = 0; void size(int n) { int s = 1; while (s < n) s <<= 1; d.assign((size_t) s, 0); m = s - 1; w = 0; } void put(float x) { d[(size_t) w] = x; w = (w + 1) & m; }
    float at(float t) const { const int i = (int) t; const float f = t - i; const float a = d[(size_t) ((w - 1 - i) & m)], b = d[(size_t) ((w - 2 - i) & m)]; return a + f * (b - a); } float at(int t) const { return d[(size_t) ((w - 1 - t) & m)]; } void clear() { std::fill(d.begin(), d.end(), 0.f); } };

struct Voice {
    bool act = false, held = false, live = false; int tr = 0, note = 60, nl = 0; float vel = 1, lk[NLOCK][2] {}, off = -1; uint32_t age = 0;
    float ph[7] {}, fbz[2] {}, pit = 60, tm = 0, lph[3] {}, lrn[3] {}, lcg = 0, il[4] {}, gz = 0, lvz = -1, pl = 0, pr = 0, resL = 0, resR = 0, lastL = 0, lastR = 0, dr[7] {}, drt[7] {}, metal[6] {};
    Env ea, eb, ef, ev; Svf f1, f2, h1, n1, m1; float combz = 0; std::vector<float> comb; int cw = 0;
};
struct Live { int n = 0; int note[12] {}; };
struct Track {
    float P[NTP] {}, E[NTP] {}; Live key, sq; float sqEnd = -1, arpT = 0, arpVel = .8f, meter = 0, lph[3] {}, lrn[3] {}, lastPit = -1, lk[NLOCK][2] {}; int nl = 0, arpI = 0; float holdL = 0, holdR = 0, hc = 0, dz = 0; int curStep = -1; uint32_t lastTrig = 0;
};
struct Pend { float at; int tr, note; float vel, len; int nl; float lk[NLOCK][2]; bool on = false; };
struct Rec { int pat, tr, step, note; float vel, len, mic; };

class Engine {
public:
    Track T[NT]; float G[NGP] {}; PTrack pat[NPAT][NT]; int chain[NCHAIN] {}, nchain = 0; float met[NMET] {}, scope[NSCOPE] {}; int sel = 0; bool recOn = false; Rec rec[64]; int nrec = 0; bool force = false, hostSeen = false;   // hostSeen: es gibt eine DAW mit eigenem Transport

    Engine() { for (auto& t : T) for (int i = 0; i < NTP; ++i) t.P[i] = kTrack[i].def; for (int i = 0; i < NGP; ++i) G[i] = kGlobal[i].def; for (auto& p : pat) for (auto& t : p) for (auto& s : t.st) blank(s); }
    static void blank(float* s) { std::memset(s, 0, sizeof(float) * SF); s[s_vel] = .8f; s[s_len] = 1; s[s_chn] = 1; s[s_rvl] = 0; }
    void prepare(double rate) {
        sr = (float) rate; dt = 1 / sr; Tables::get(); for (auto& v : V) { v = Voice(); v.comb.assign(4096, 0); }
        dl.size((int) (sr * 3.1f)); dr.size((int) (sr * 3.1f)); cl.size((int) (sr * .06f)); cr.size((int) (sr * .06f)); pre.size((int) (sr * .25f)); for (auto& r : fd) r.size((int) (sr * .16f)); for (auto& r : ap) r.size((int) (sr * .03f));
        std::memset(fz, 0, sizeof fz); std::memset(fh, 0, sizeof fh); std::memset(eq, 0, sizeof eq); cenv = 0; lim = 1; dtime = -1; vz = G[g_vol]; pos = 0; base = 0; cur = pidx(); run = false; time = 0; for (auto& p : pend) p.on = false; for (auto& t : T) { t.key.n = t.sq.n = 0; t.nl = 0; t.curStep = -1; t.lastPit = -1; }
    }
    // Takt der DAW (in Vierteln); on = läuft
    void host(bool on, double ppq) { hostOn = on; hostPos = ppq * 4; hostNew = true; }
    void noteOn(int t, int n, float v) {
        if (v <= 0) { noteOff(t, n); return; } auto& k = T[t].key; for (int i = 0; i < k.n; ++i) if (k.note[i] == n) { drop(k, i); break; } if (k.n < 12) k.note[k.n++] = n; T[t].arpVel = v; if (recOn && run) recStart(t, n, v);
        if (T[t].P[t_arm] > .5f) { if (k.n == 1 && T[t].sq.n == 0) { T[t].arpT = 0; T[t].arpI = 0; } } else trig(t, n, v, -1, 0, nullptr, true);
    }
    void noteOff(int t, int n) { auto& k = T[t].key; for (int i = 0; i < k.n; ++i) if (k.note[i] == n) { drop(k, i); break; } recEnd(t, n);
        if (T[t].P[t_pmd2] > .5f && k.n > 0 && T[t].P[t_arm] < .5f) { for (auto& v : V) if (v.act && v.live && v.tr == t && v.note == n && v.held) { v.note = k.note[k.n - 1]; } return; }
        for (auto& v : V) if (v.act && v.live && v.tr == t && v.note == n) rel(v); }
    void allOff() { for (auto& v : V) if (v.act) rel(v); for (auto& t : T) t.key.n = t.sq.n = 0; for (auto& p : pend) p.on = false; }
    void bend(float s) { bnd = s; }
    double totalSteps() const { if (nchain < 2) return plen(pidx()); double t = 0; for (int i = 0; i < nchain; ++i) t += plen(chain[i]); return t; }   // Pattern oder ganze Kette in 16teln

    void process(float* L, float* R, int n) { while (n > 0) { const int m = n < BLK ? n : BLK; block(L, R, m); L += m; R += m; n -= m; } }

private:
    float sr = 48000, dt = 1.f / 48000, bnd = 0; Voice V[NV]; Pend pend[64]; uint32_t rng = 0x1234567, age = 0; double pos = 0, base = 0, hostPos = 0; int cur = 0, chi = 0; bool run = false, hostOn = false, hostNew = false; double time = 0;
    Ring dl, dr, cl, cr, pre, fd[8], ap[4]; float fz[24] {}, fh[8] {}, eq[8] {}, cenv = 0, lim = 1, dtime = -1, vz = .75f, clf = 0, rlf[8] {}, wob = 0; int sci = 0; float scTmp[NSCOPE] {}, scPrev = 0; int scSt = 0;
    struct RHold { bool on = false; Rec r; double t; } rh[16];

    float rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (rng >> 8) * (1.f / 16777216.f); }
    static void drop(Live& k, int i) { for (; i + 1 < k.n; ++i) k.note[i] = k.note[i + 1]; --k.n; }
    int pidx() const { return (int) clampf(G[g_pat] - .5f, 0, NPAT - 1); }
    static void rel(Voice& v) { v.held = false; v.off = -1; v.ea.off(); v.eb.off(); v.ef.off(); v.ev.off(); }
    static double spd(float i) { static const double s[] = { .125, .25, .5, .75, 1, 1.5, 2, 3, 4 }; return s[(int) clampf(i + .5f, 0, 8)]; }
    double plen(int p) const { double m = 16; for (auto& t : pat[p]) { bool any = false; for (int i = 0; i < (int) t.len && ! any; ++i) any = t.st[i][s_on] > .5f; if (any) m = std::fmax(m, std::ceil(t.len / spd(t.spd) / 16 - 1e-6) * 16); } return m; }
    void recStart(int t, int n, float v) { const auto& p = pat[cur][t]; const double q = (pos - base) * spd(p.spd); const double k = std::floor(q + .5); for (auto& h : rh) if (! h.on) { h.on = true; h.t = q; h.r = { cur, t, (int) std::fmod(k, std::fmax(1.f, p.len)), n, v, 1, 0 }; return; } }
    void recEnd(int t, int n) { for (auto& h : rh) if (h.on && h.r.tr == t && h.r.note == n) { h.on = false; const double q = (pos - base) * spd(pat[cur][t].spd); h.r.len = (float) std::fmin(64, std::fmax(.5, std::round((q - h.t) * 2) / 2)); if (nrec < 64) rec[nrec++] = h.r; } }

    void trig(int t, int note, float vel, float len, int nl, const float (*lk)[2], bool live) {
        auto& tk = T[t]; if (tk.P[t_mut] > .5f && ! live) return; float P[NTP]; std::memcpy(P, tk.P, sizeof P); for (int i = 0; i < nl; ++i) P[(int) lk[i][0]] = lk[i][1];
        tk.nl = nl; for (int i = 0; i < nl; ++i) { tk.lk[i][0] = lk[i][0]; tk.lk[i][1] = lk[i][1]; } if (! live) tk.lastTrig = age;
        if (const int g = (int) P[t_chk]) for (auto& v : V) if (v.act && v.tr != t && (int) T[v.tr].P[t_chk] == g) { v.resL += v.lastL; v.resR += v.lastR; v.act = false; }
        const int mode = (int) P[t_pmd2], mc = (int) P[t_mach]; Voice* v = nullptr; bool legato = false;
        if (mode > 0) for (auto& x : V) if (x.act && x.tr == t) { if (v) x.act = false; else v = &x; }
        if (v) legato = mode == 2 && v->held; else {
            for (auto& x : V) if (x.act && x.tr == t && x.note == note && ! x.held) { v = &x; break; }
            if (! v) for (auto& x : V) if (! x.act) { v = &x; break; }
            if (! v) { float best = 1e9f; for (auto& x : V) { const float s = x.ev.v * (x.held ? 2.f : 1.f) + (x.tr == t ? 0 : .3f) - (float) (age - x.age) * 1e-4f; if (s < best) { best = s; v = &x; } } }
        }
        const bool same = v->act && v->tr == t && mode > 0; if (v->act && ! (same && mc != 1)) { v->resL += v->lastL; v->resR += v->lastR; }
        const float target = (float) note; if (! same) { v->pit = P[t_gld] > .002f && tk.lastPit >= 0 && mode > 0 ? tk.lastPit : target; } tk.lastPit = target;
        if (! same || mc == 1) { for (int i = 0; i < 7; ++i) { v->ph[i] = mc == 3 ? rnd() : 0; v->dr[i] = v->drt[i] = 0; } for (int i = 0; i < 6; ++i) v->metal[i] = rnd(); v->fbz[0] = v->fbz[1] = 0; v->f1.clear(); v->f2.clear(); v->h1.clear(); v->n1.clear(); v->m1.clear(); std::fill(v->comb.begin(), v->comb.end(), 0.f); v->combz = 0; v->lvz = -1; v->gz = 0; for (float& x : v->il) x = -1; }
        v->act = v->held = true; v->live = live; v->tr = t; v->note = note; v->vel = vel; v->nl = nl; for (int i = 0; i < nl; ++i) { v->lk[i][0] = lk[i][0]; v->lk[i][1] = lk[i][1]; } v->age = ++age; v->off = len;
        if (! legato) { const bool z = ! same || mc == 1; v->ea.on(true); v->eb.on(true); v->ef.on(z); v->ev.on(z); v->tm = 0; for (int i = 0; i < 3; ++i) { v->lph[i] = 0; v->lrn[i] = rnd() * 2 - 1; } }
    }

    // ---------- Sequencer ----------
    void locate() { if (nchain > 1) { double tot = 0; for (int i = 0; i < nchain; ++i) tot += plen(chain[i]); double r = std::fmod(pos, tot), s = pos - r; for (int i = 0; i < nchain; ++i) { const double l = plen(chain[i]); if (r < l) { chi = i; cur = chain[i]; base = s; return; } r -= l; s += l; } } cur = pidx(); base = 0; }
    static bool cond(int c, long cyc, bool fill) { switch (c) { case 0: return true; case 1: return cyc % 2 == 0; case 2: return cyc % 2 == 1; case 3: case 4: case 5: return cyc % 3 == c - 3; case 6: case 7: case 8: case 9: return cyc % 4 == c - 6; case 10: return cyc == 0; case 11: return cyc > 0; case 12: return fill; case 13: return ! fill; default: return true; } }
    void fire(int t, long k, const PTrack& p, double stepSec) {
        const int L = (int) clampf(p.len, 1, MAXSTEP); const float* s = p.st[k % L]; if (s[s_on] < .5f || ! cond((int) s[s_cnd], k / L, G[g_fil] > .5f)) return; if (s[s_chn] < .999f && rnd() > s[s_chn]) return;
        const int nl = (int) clampf(s[s_nl], 0, NLOCK), nn = (int) clampf(s[s_nn], 0, 6); const auto* lk = reinterpret_cast<const float (*)[2]>(s + s_lock); int ok = 0; float good[NLOCK][2]; for (int i = 0; i < nl; ++i) if (lk[i][0] >= 0 && lk[i][0] < NTP) { good[ok][0] = lk[i][0]; good[ok++][1] = lk[i][1]; }
        const float len = (float) (s[s_len] * stepSec); const int r = (int) s[s_rtg];
        if (T[t].P[t_arm] > .5f && nn > 0) { if (T[t].P[t_mut] > .5f) return; auto& q = T[t].sq; const bool idle = q.n == 0 && T[t].key.n == 0; q.n = 0; for (int i = 0; i < nn; ++i) q.note[q.n++] = (int) s[s_note + i]; T[t].sqEnd = len; T[t].arpVel = s[s_vel]; T[t].nl = ok; std::memcpy(T[t].lk, good, sizeof good); if (idle) { T[t].arpT = 0; T[t].arpI = 0; } return; }
        for (int i = 0; i < (nn ? nn : 1); ++i) {
            const int note = nn ? (int) clampf(s[s_note + i], 0, 127) : 60;
            if (r < 2) { trig(t, note, s[s_vel], len, ok, good, false); continue; }
            const float gap = (float) stepSec * std::fmax(1.f, s[s_len]) / r; for (int j = 0; j < r; ++j) { const float v = clampf(s[s_vel] * (1 + s[s_rvl] * ((float) j / (r - 1) - (s[s_rvl] > 0 ? 1 : 0))), .03f, 1); if (j == 0) { trig(t, note, v, gap * .9f, ok, good, false); continue; } for (auto& q : pend) if (! q.on) { q.on = true; q.at = gap * j; q.tr = t; q.note = note; q.vel = v; q.len = gap * .9f; q.nl = ok; std::memcpy(q.lk, good, sizeof good); break; } }
        }
    }
    void seq(int n) {
        const bool follow = G[g_hst] > .5f; bool want; const double bpm = clampf(G[g_bpm], 20, 400), dq = n * bpm / 60 * 4 / sr; double from = pos;
        if (follow && hostOn && G[g_play] > .5f) { want = true; if (hostNew) { if (! run || std::fabs(hostPos - pos) > .5) { pos = hostPos; locate(); quiet(); } else pos = hostPos; from = pos; } } else want = G[g_play] > .5f && (! follow || force || ! hostSeen);
        if (hostOn) force = false; hostNew = false; if (G[g_play] < .5f) force = false;
        waiting = G[g_play] > .5f && ! want;
        if (want && ! run) { if (! (follow && hostOn)) { pos = 0; locate(); chi = 0; } from = pos; run = true; } else if (! want && run) { run = false; for (auto& p : pend) p.on = false; for (auto& t : T) { t.sq.n = 0; t.curStep = -1; } for (auto& v : V) if (v.act && ! v.live) rel(v); }
        if (! run) { cur = nchain > 1 ? chain[0] : pidx(); return; }
        const double to = from + dq;
        { // Musterwechsel am Ende des laufenden Musters
            const double l = plen(cur), r = from - base; const double nb = std::floor(r / l + 1e-9) * l; const bool edge = r - nb < dq && r > .5; const int nx = nchain > 1 ? chain[(chi + 1) % nchain] : pidx();
            if (edge && (nchain > 1 || nx != cur)) { base += nb; if (nchain > 1) chi = (chi + 1) % nchain; cur = nx; }
        }
        for (int t = 0; t < NT; ++t) {
            const auto& p = pat[cur][t]; const double sp = spd(p.spd), a = (from - base) * sp, b = (to - base) * sp, ss = 60 / bpm / 4 / sp; const int L = (int) clampf(p.len, 1, MAXSTEP); T[t].curStep = a >= 0 ? (int) ((long) a % L) : -1;
            for (long k = (long) std::floor(a) - 1; k <= (long) std::floor(b) + 1; ++k) { if (k < 0) continue; const float* s = p.st[k % L]; double at = k + (double) s[s_mic] + (k & 1 ? G[g_swg] * .5 : 0); if (k == 0 && at < 0) at = 0; if (at >= a && at < b) fire(t, k, p, ss); }
        }
        pos = to;
    }
    void quiet() { for (auto& p : pend) p.on = false; for (auto& v : V) if (v.act && ! v.live) rel(v); }
    void arp(int t, float d) {
        auto& k = T[t]; if (k.sqEnd >= 0) { k.sqEnd -= d; if (k.sqEnd < 0) k.sq.n = 0; } if (k.P[t_arm] < .5f) return; int a[24], n = 0; for (int i = 0; i < k.key.n; ++i) a[n++] = k.key.note[i]; for (int i = 0; i < k.sq.n; ++i) a[n++] = k.sq.note[i]; if (n == 0) return;
        k.arpT -= d; if (k.arpT > 0) return; static const float rt[] = { 1, .5f, .33333333f, .25f, .125f }; const float step = 60 / clampf(G[g_bpm], 20, 400) * rt[(int) k.P[t_arr]]; k.arpT += step; if (k.arpT < 0) k.arpT = step;
        const int m = (int) k.P[t_arm]; if (m != 5) for (int i = 1; i < n; ++i) for (int j = i; j > 0 && a[j] < a[j - 1]; --j) { const int x = a[j]; a[j] = a[j - 1]; a[j - 1] = x; }
        const int tot = n * (int) k.P[t_aro]; int i = k.arpI++; if (m == 1 || m == 5) i %= tot; else if (m == 2) i = tot - 1 - i % tot; else if (m == 3) { const int c = tot > 1 ? 2 * tot - 2 : 1; i %= c; if (i >= tot) i = c - i; } else i = (int) (rnd() * tot) % tot;
        trig(t, a[i % n] + 12 * (i / n), k.arpVel, step * k.P[t_arg], k.sq.n ? k.nl : 0, k.lk, true);
    }

    // ---------- Stimmen ----------
    static float lfo(int w, float p, float r) { switch (w) { case 0: return sn(p); case 1: return 1 - 4 * std::fabs(p - .5f); case 2: return 1 - 2 * p; case 3: return 2 * p - 1; case 4: return p < .5f ? 1.f : -1.f; case 5: return r; default: return std::exp(-6 * p); } }
    float lrate(const float* P, int i) const { static const float b[] = { 0, 16, 8, 4, 2, 1, .5f, .33333333f, .25f, .125f }; const int s = (int) P[t_ls1 + i * 6]; return s ? clampf(G[g_bpm], 20, 400) / 60 / b[s] : P[t_lr1 + i * 6]; }
    void voice(Voice& v, float* L, float* R, int n) {
        auto& tk = T[v.tr]; float P[NTP]; std::memcpy(P, tk.P, sizeof P); for (int i = 0; i < v.nl; ++i) P[(int) v.lk[i][0]] = v.lk[i][1]; const float h = n * dt, in = 1.f / n;
        float M[14] {}; for (int i = 0; i < 3; ++i) { const int tg = (int) P[t_lt1 + i * 6], md = (int) P[t_lm1 + i * 6], w = (int) P[t_lw1 + i * 6]; if (! tg || P[t_lp1 + i * 6] == 0) continue; float ph, r;
            if (md == 0) { ph = tk.lph[i]; r = tk.lrn[i]; } else { ph = v.lph[i]; r = v.lrn[i]; v.lph[i] += lrate(P, i) * h; if (v.lph[i] >= 1) { if (md == 2) v.lph[i] = .99999f; else { v.lph[i] -= std::floor(v.lph[i]); v.lrn[i] = rnd() * 2 - 1; } } } M[tg] += lfo(w, ph, r) * P[t_lp1 + i * 6]; }
        P[t_res] = clampf(P[t_res] + M[3], 0, 1); P[t_pan] = clampf(P[t_pan] + M[5], -1, 1); P[t_shp] = clampf(P[t_shp] + M[8], -1, 1); P[t_fb] = clampf(P[t_fb] + M[9], 0, 1); P[t_xy] = clampf(P[t_xy] + M[10], 0, 1);
        const int mc = (int) P[t_mach]; const float tg = (float) v.note; if (P[t_gld] > .002f) v.pit += (tg - v.pit) * (1 - std::exp(-h * 4.f / P[t_gld])); else v.pit = tg;
        const float vl = 1 - P[t_vel] * (1 - v.vel), note = v.pit + 12 * P[t_oct] + P[t_tun] + bnd + M[1] * M[1] * (M[1] < 0 ? -24.f : 24.f); const float hz = clampf(440 * p2((note - 69) / 12), 4, sr * .45f);
        v.tm += h; float x[BLK], y[BLK]; bool st = false; const float ev0 = v.ev.v;
        if (mc == 0) ops(v, P, M, hz, note, vl, x, n); else if (mc == 1) strike(v, P, M, hz, vl, x, n); else if (mc == 2) duo(v, P, M, hz, x, n); else { flock(v, P, M, hz, x, y, n); st = true; }
        // Filter
        const float fe = v.ef.tick(P[t_fa], P[t_fd], P[t_fs], P[t_fr], h); const int ft = (int) P[t_ft]; const float fc = clampf(P[t_cut] * p2((fe * P[t_fen] * 7) * (.5f + .5f * vl) + P[t_fkt] * (note - 60) / 12 + M[2] * 5), 18, sr * .45f);
        if (P[t_hpf] > 11) { const float g = std::tan(3.14159f * clampf(P[t_hpf], 10, sr * .4f) * dt); float a, b, c; for (int i = 0; i < n; ++i) { v.h1.tick(st ? .5f * (x[i] + y[i]) : x[i], g, 1.2f, a, b, c); if (st) { const float o = .5f * (x[i] + y[i]) - c; x[i] -= o; y[i] -= o; } else x[i] = c; } }
        const float drg = 1 + P[t_fdr] * 7, drn = 1 / (1 + P[t_fdr] * 2.2f);
        if (ft >= 6) { const float D = clampf(sr / fc, 1.5f, 4090), fbk = (ft == 6 ? 1 : -1) * (.3f + .69f * std::sqrt(P[t_res])); const int di = (int) D; const float df = D - di; for (int i = 0; i < n; ++i) { const float s = st ? .5f * (x[i] + y[i]) : x[i]; const float a = v.comb[(size_t) ((v.cw - di) & 4095)], b = v.comb[(size_t) ((v.cw - di - 1) & 4095)], q = a + df * (b - a); v.combz += .7f * (q - v.combz); const float o = sat(s * drg + v.combz * fbk); v.comb[(size_t) v.cw] = o; v.cw = (v.cw + 1) & 4095; x[i] = .7f * o * drn; if (st) y[i] = x[i]; } }
        else if (ft > 0) {
            const float g1 = std::tan(3.14159f * fc * dt), g0 = v.gz > 0 ? v.gz : g1; v.gz = g1; const float k = 2 - 1.96f * std::sqrt(P[t_res]), mk = 1 + P[t_res] * .8f; float lp, bp, hp;
            for (int i = 0; i < n; ++i) { const float g = g0 + (g1 - g0) * (i + 1) * in; float s = x[i]; if (P[t_fdr] > 0) s = sat(s * drg) * drn * 1.4f; auto f = [&] (float q, Svf& A, Svf& B) { A.tick(q, g, ft == 1 ? .5f * k + .65f : k, lp, bp, hp); switch (ft) { case 1: { B.tick(lp, g, k, lp, bp, hp); return sat(lp * mk * .6f) * 1.6667f; } case 2: return lp * mk; case 3: return bp * (.6f + .5f * k); case 4: return hp; default: return lp + hp; } };
                if (! st) x[i] = f(s, v.f1, v.f2); else { const float mid = .5f * (s + y[i]), sd = .5f * (s - y[i]); const float a = f(mid, v.f1, v.f2); float l2, b2, h2; v.n1.tick(sd, g, 1.4f, l2, b2, h2); const float e = ft == 4 ? h2 : ft == 3 ? b2 : ft == 5 ? l2 + h2 : l2; x[i] = a + e; y[i] = a - e; } }
        }
        // Verstärker
        const float ev = v.ev.tick(P[t_aa], P[t_ad], P[t_as], P[t_ar], h); const float lv = P[t_lev] * P[t_lev] * vl * clampf(1 + M[4], 0, 2), pa = (P[t_pan] + 1) * .125f; const float gl = lv * sn(.25f - pa) * 1.4142f, gr = lv * sn(pa) * 1.4142f; if (v.lvz < 0) { v.lvz = 1; v.pl = gl; v.pr = gr; }
        for (int i = 0; i < n; ++i) { const float q = (i + 1) * in, e = ev0 + (ev - ev0) * q, a = (v.pl + (gl - v.pl) * q) * e, b = (v.pr + (gr - v.pr) * q) * e; v.lastL = x[i] * a; v.lastR = (st ? y[i] : x[i]) * b; L[i] += v.lastL; R[i] += v.lastR; }
        v.pl = gl; v.pr = gr; if (v.ev.s == 0 || (v.ev.s == 2 && ev < 2e-5f && P[t_as] < 1e-4f)) v.act = false; if (v.off >= 0) { v.off -= h; if (v.off < 0) rel(v); }
        if (mc == 1 && v.tm > .15f + 1.9f * std::fmax(P[t_pbl] > 0 ? P[t_pbd] : 0, P[t_pnl] + P[t_pmt] > 0 ? P[t_pnd] : 0)) v.act = false;
    }
    // Operator: vier Sinus-Operatoren, zehn Verschaltungen, X-Y-Ausgang
    void ops(Voice& v, const float* P, const float* M, float hz, float note, float vl, float* x, int n) {
        // mod[a][ziel][quelle] als Bits; X/Y = welche Operatoren hörbar sind
        struct A { uint8_t m1, m2, m3, x, y; }; static const A al[10] = { { 2, 4, 8, 1, 4 }, { 10, 4, 0, 1, 8 }, { 2, 0, 8, 1, 4 }, { 2, 8, 8, 1, 4 }, { 6, 0, 8, 1, 2 }, { 14, 0, 0, 1, 2 }, { 8, 8, 8, 1, 6 }, { 2, 0, 8, 1, 12 }, { 4, 0, 8, 1, 2 }, { 0, 0, 0, 3, 12 } }; const A& a = al[(int) P[t_alg]];
        const float h = n * dt, in = 1.f / n, soft = clampf(p2(-(note - 60) / 12 * P[t_kt] * .7f), 0, 1.6f), vm = .45f + .55f * vl;
        const float e1 = v.ea.tick(P[t_a1], P[t_d1], P[t_s1], 1.5f, h), e2 = v.eb.tick(P[t_a2], P[t_d2], P[t_s2], 1.5f, h); const float lv[4] = { 1, clampf(P[t_l2] + M[6], 0, 1), clampf(P[t_l3] + M[7], 0, 1), clampf(P[t_l4] + M[7] * .7f, 0, 1) };
        const float am[4] = { 1, lv[1] * lv[1] * e1 * 1.7f * soft * vm, lv[2] * lv[2] * e2 * 1.7f * soft * vm, lv[3] * lv[3] * e2 * 1.7f * soft * vm }, ca[4] = { 1, lv[1] * e1, lv[2] * e2, lv[3] * e2 }; const float dc = P[t_dtn] * P[t_dtn] * 2.2f; const float inc[4] = { hz * P[t_r1] * dt, (hz * P[t_r2] + dc * 1.0f) * dt, (hz * P[t_r3] - dc * .83f) * dt, (hz * P[t_r4] + dc * 1.37f) * dt };
        if (v.il[0] < 0) for (int i = 0; i < 4; ++i) v.il[i] = am[i]; const float fb = P[t_fb] * P[t_fb] * .32f, sh = P[t_shp]; float gx[4], gy[4]; for (int i = 0; i < 4; ++i) { gx[i] = (a.x >> i & 1) ? (i ? ca[i] : 1) : 0; gy[i] = (a.y >> i & 1) ? ca[i] : 0; } const float mx = sn((1 - P[t_xy]) * .25f), my = sn(P[t_xy] * .25f); const float nx = a.x == 3 ? .6f : 1, ny = (a.y & (a.y - 1)) ? .6f : 1;
        for (int i = 0; i < n; ++i) {
            const float q = (i + 1) * in; float I[4]; for (int j = 1; j < 4; ++j) I[j] = v.il[j] + (am[j] - v.il[j]) * q;
            auto w = [&] (float p) { if (sh > .001f) p += sh * .16f * sn(p); else if (sh < -.001f) p += sh * .11f * sn(2 * p); return sn(p); };
            const float o4 = w(v.ph[3] + fb * (v.fbz[0] + v.fbz[1])); v.fbz[1] = v.fbz[0]; v.fbz[0] = o4; const float m4 = o4 * I[3], o3 = w(v.ph[2] + (a.m3 & 8 ? m4 : 0)), m3 = o3 * I[2], o2 = w(v.ph[1] + (a.m2 & 8 ? m4 : 0) + (a.m2 & 4 ? m3 : 0)), m2 = o2 * I[1], o1 = w(v.ph[0] + (a.m1 & 2 ? m2 : 0) + (a.m1 & 4 ? m3 : 0) + (a.m1 & 8 ? m4 : 0));
            x[i] = .6f * (mx * nx * (o1 * gx[0] + o2 * gx[1]) + my * ny * (o2 * gy[1] + o3 * gy[2] + o4 * gy[3])); for (int j = 0; j < 4; ++j) { v.ph[j] += inc[j]; v.ph[j] -= std::floor(v.ph[j]); }
        }
        for (int i = 0; i < 4; ++i) v.il[i] = am[i];
    }
    // Strike: Trommeln und Becken
    void strike(Voice& v, const float* P, const float* M, float hz, float vl, float* x, int n) {
        const float t = v.tm - n * dt; auto dec = [&] (float d) { return std::exp(-dt * 4.6f / d); }; float sw = std::exp(-t * 4.6f / P[t_psd]), bd = std::exp(-t * 4.6f / P[t_pbd]), md = std::exp(-t * 4.6f / P[t_pmd]), nd = std::exp(-t * 4.6f / P[t_pnd]), cd = std::exp(-t * 900); const float ks = dec(P[t_psd]), kb = dec(P[t_pbd]), km = dec(P[t_pmd]), kn = dec(P[t_pnd]), kc = std::exp(-dt * 900);
        const float oct = P[t_psw] * P[t_psw] * 5, fm = clampf(P[t_pml] + M[6], 0, 1), idx = fm * fm * 1.6f * (.5f + .5f * vl), nq = 2 - 1.85f * P[t_pnq], ng = std::tan(3.14159f * clampf(P[t_pnc] * p2(M[7] * 4), 60, sr * .42f) * dt); const float fo = P[t_pdr]; static const float mr[6] = { 1, 1.342f, 1.4814f, 1.7387f, 2.3121f, 2.8173f }; const float mb = clampf(hz * 1.25f, 120, 2400);
        for (int i = 0; i < n; ++i) {
            const float f = std::fmin(hz * p2(oct * sw), sr * .4f) * dt; float o = 0; const float m = idx * md * sn(v.ph[1]);
            if (P[t_pbl] > 0) { o = sn(v.ph[0] + m); if (P[t_ptn] > 0) o = (o + P[t_ptn] * sn(v.ph[2] + m * .6f)) / (1 + .4f * P[t_ptn]); if (fo > 0) o = o * (1 - fo) + fo * sn(o * (.25f + fo * .75f)); o *= bd * P[t_pbl]; }
            float ns = 0; if (P[t_pnl] > 0 || P[t_pmt] > 0) { float s = (rnd() * 2 - 1) * P[t_pnl] * 1.3f; if (P[t_pmt] > 0) { float c = 0; for (int j = 0; j < 6; ++j) { v.metal[j] += mb * mr[j] * dt; v.metal[j] -= std::floor(v.metal[j]); c += v.metal[j] < .5f ? 1.f : -1.f; } s += c * .42f * P[t_pmt]; } float lp, bp, hp; v.n1.tick(s, ng, nq, lp, bp, hp); ns = (P[t_pmt] > 0 && P[t_pnl] < P[t_pmt] ? hp * .8f + bp * .5f : bp * (.7f + 1.1f * P[t_pnq])) * nd; }
            x[i] = .85f * o + ns + P[t_pcl] * cd * (rnd() * .9f + .35f); v.ph[0] += f; v.ph[1] += f * P[t_pmr]; v.ph[2] += f * P[t_ptr]; for (int j = 0; j < 3; ++j) v.ph[j] -= std::floor(v.ph[j]); sw *= ks; bd *= kb; md *= km; nd *= kn; cd *= kc;
        }
    }
    void duo(Voice& v, const float* P, const float* M, float hz, float* x, int n) {
        const float h2 = clampf(hz * p2((P[t_o2] + P[t_f2] * .01f) / 12), 4, sr * .45f); const int md = (int) P[t_wmd]; const float am = P[t_wma]; const float hs = md == 2 ? std::fmin(h2 * (1 + am * 5), sr * .4f) : h2; WaveRef a, b; const float wp = 1 + 1.5f * std::fmax(std::fabs(P[t_p1]), std::fabs(P[t_p2])); a.set(P[t_w1] + M[6] * 7, hz * wp, sr); b.set(P[t_w2] + M[7] * 7, hs * wp, sr); const float d1 = hz * dt, d2 = hs * dt, p1 = P[t_p1], p2_ = P[t_p2], g1 = sn((1 - P[t_wmx]) * .25f), g2 = sn(P[t_wmx] * .25f), sb = P[t_wsb], nz = P[t_wns];
        for (int i = 0; i < n; ++i) { float q = v.ph[0]; const float o2 = b.rd(p2_ != 0 ? warp(v.ph[1], p2_) : v.ph[1]); if (md == 3) { q += o2 * am * am * 1.2f; q -= std::floor(q); } float o1 = a.rd(p1 != 0 ? warp(q, p1) : q); if (md == 1) o1 += am * (o1 * o2 * 2.4f - o1); float o = o1 * g1 + o2 * g2; if (sb > 0) o += sb * .6f * sn(v.ph[2]); if (nz > 0) o += nz * .45f * (rnd() * 2 - 1); x[i] = o * .8f;
            v.ph[0] += d1; if (v.ph[0] >= 1) { v.ph[0] -= 1; if (md == 2) v.ph[1] = v.ph[0] / d1 * d2; } v.ph[1] += d2; v.ph[1] -= std::floor(v.ph[1]); v.ph[2] += d1 * .5f; v.ph[2] -= std::floor(v.ph[2]); }
    }
    void flock(Voice& v, const float* P, const float* M, float hz, float* x, float* y, int n) {
        static const float sp[7] = { 0, -1, 1, -.62f, .59f, -.23f, .27f }; const float dt2 = clampf(P[t_sdt] + M[6], 0, 1), dc = dt2 * dt2 * .75f + dt2 * .06f, an = P[t_san]; const float k = 1 - std::exp(-n * dt * 1.6f); float inc[7]; for (int j = 0; j < 7; ++j) { if (rnd() < n * dt * 2) v.drt[j] = rnd() * 2 - 1; v.dr[j] += k * (v.drt[j] - v.dr[j]); inc[j] = std::fmin(.45f, hz * dt * p2((sp[j] * dc + v.dr[j] * an * .25f + (j ? P[t_sso] : 0)) / 12)); }
        WaveRef a, b; a.set(P[t_swv], hz, sr); b.set(P[t_swv], hz * p2(P[t_sso] / 12), sr); const float sm = clampf(P[t_smx] + M[7], 0, 1), gs = .42f * sm, gm = 1 - .45f * sm, sb = P[t_ssb], nz = P[t_sns];
        for (int i = 0; i < n; ++i) { const float c = a.rd(v.ph[0]) * gm; float l = 0, r = 0; for (int j = 1; j < 7; ++j) { const float o = b.rd(v.ph[j]); if (j & 1) { l += o; r += .35f * o; } else { r += o; l += .35f * o; } } float o = c; if (sb > 0) o += sb * .6f * sn(v.ph[0]); if (nz > 0) o += nz * .4f * (rnd() * 2 - 1); x[i] = (o + l * gs) * .85f; y[i] = (o + r * gs) * .85f; for (int j = 0; j < 7; ++j) { v.ph[j] += inc[j]; v.ph[j] -= std::floor(v.ph[j]); } }
    }

    // ---------- Mischung und Effekte ----------
    bool waiting = false;
    void block(float* L, float* R, int n) {
        const float h = n * dt; seq(n); for (auto& p : pend) if (p.on && (p.at -= h) <= 0) { p.on = false; trig(p.tr, p.note, p.vel, p.len, p.nl, p.lk, false); }
        float ml[BLK] {}, mr[BLK] {}, cs[BLK] {}, dsL[BLK] {}, dsR[BLK] {}, rsL[BLK] {}, rsR[BLK] {}; int nv = 0; float tl[NT][BLK], tr[NT][BLK]; bool use[NT] {};
        for (int t = 0; t < NT; ++t) { arp(t, h); for (int i = 0; i < 3; ++i) { auto& k = T[t]; k.lph[i] += lrate(k.P, i) * h; if (k.lph[i] >= 1) { k.lph[i] -= std::floor(k.lph[i]); k.lrn[i] = rnd() * 2 - 1; } } }
        for (auto& v : V) { const bool rs = std::fabs(v.resL) + std::fabs(v.resR) > 1e-5f; if (! v.act && ! rs) continue; if (! use[v.tr]) { use[v.tr] = true; std::memset(tl[v.tr], 0, sizeof tl[0]); std::memset(tr[v.tr], 0, sizeof tr[0]); } if (v.act) { voice(v, tl[v.tr], tr[v.tr], n); ++nv; } if (rs) { const float k = std::exp(-dt * 500); for (int i = 0; i < n; ++i) { tl[v.tr][i] += v.resL; tr[v.tr][i] += v.resR; v.resL *= k; v.resR *= k; } } else v.resL = v.resR = 0; }
        for (int t = 0; t < NT; ++t) {
            auto& k = T[t]; k.meter *= std::exp(-h * 7); if (! use[t]) { if (t == sel) scopeIn(nullptr, n); continue; } std::memcpy(k.E, k.P, sizeof k.E); for (int i = 0; i < k.nl; ++i) k.E[(int) k.lk[i][0]] = k.lk[i][1]; const float* E = k.E; float* a = tl[t]; float* b = tr[t];
            float md = 0, mdl = 0, mrv = 0; for (int i = 0; i < 3; ++i) { const int g = (int) E[t_lt1 + i * 6]; if (g >= 11) { const float q = lfo((int) E[t_lw1 + i * 6], k.lph[i], k.lrn[i]) * E[t_lp1 + i * 6]; (g == 11 ? md : g == 12 ? mdl : mrv) += q; } }
            const float dv = clampf(E[t_drv] + md, 0, 1); if (dv > .001f) { const float g = 1 + dv * dv * 24, o = (1.f / std::pow(g, .62f)); for (int i = 0; i < n; ++i) { a[i] = sat(a[i] * g) * o; b[i] = sat(b[i] * g) * o; } }
            if (E[t_srr] > .001f || E[t_crs] > .001f) { const float r = p2(-E[t_srr] * 5.5f) * std::fmin(1.f, 48000 / sr), q = p2(15 - 13 * E[t_crs]), iq = 1 / q; const bool c = E[t_crs] > .001f; for (int i = 0; i < n; ++i) { k.hc += r; if (k.hc >= 1) { k.hc -= 1; k.holdL = c ? std::round(a[i] * q) * iq : a[i]; k.holdR = c ? std::round(b[i] * q) * iq : b[i]; } a[i] = k.holdL; b[i] = k.holdR; } }
            const float sd = clampf(E[t_del] + mdl, 0, 1), sv = clampf(E[t_rev] + mrv, 0, 1), sc = E[t_cho]; const float gd = sd * sd, gv = sv * sv, gc = sc * sc; float pk = 0;
            for (int i = 0; i < n; ++i) { ml[i] += a[i]; mr[i] += b[i]; cs[i] += .5f * gc * (a[i] + b[i]); dsL[i] += gd * a[i]; dsR[i] += gd * b[i]; rsL[i] += gv * a[i]; rsR[i] += gv * b[i]; pk = std::fmax(pk, std::fabs(a[i]) + std::fabs(b[i])); } k.meter = std::fmax(k.meter, pk * .5f); if (t == sel) scopeIn(a, n);
        }
        fx(ml, mr, cs, dsL, dsR, rsL, rsR, L, R, n); time += h;
        for (int t = 0; t < NT; ++t) { met[t] = T[t].meter; met[16 + t] = (float) T[t].curStep; } met[32] = (float) (pos - base); met[33] = (float) cur; met[37] = G[g_bpm]; met[38] = run; met[39] = (float) nv; met[40] = waiting; met[41] = (float) chi;
    }
    void scopeIn(const float* a, int n) { for (int i = 0; i < n; ++i) { const float x = a ? a[i] : 0; if (scSt == 0) { if (++sci > (int) (sr * .04f) || (scPrev <= 0 && x > 0)) { scSt = 1; sci = 0; } } else { scTmp[sci++] = x; if (sci >= NSCOPE) { std::memcpy(scope, scTmp, sizeof scope); sci = 0; scSt = 0; } } scPrev = x; } }
    void fx(const float* ml, const float* mr, const float* cs, const float* dsL, const float* dsR, const float* rsL, const float* rsR, float* L, float* R, int n) {
        const float bpm = clampf(G[g_bpm], 20, 400); static const float beats[] = { .125f, .25f, .375f, .33333333f, .5f, .75f, 1, 1.5f, 2 }; const float dtg = clampf(60 / bpm * beats[(int) G[g_dtm]], .002f, 2.9f) * sr; if (dtime < 0) dtime = dtg; auto lpc = [&] (float f) { return 1 - std::exp(-6.2832f * std::fmin(f, sr * .45f) * dt); };
        const float dl1 = lpc(G[g_dlp]), dh = lpc(G[g_dhp]), dfb = G[g_dfb] * 1.02f, pp = G[g_dwd]; const float rl = lpc(G[g_rdm]), rh = lpc(G[g_rhp]), sz = .35f + .65f * G[g_rsz], pd = std::fmax(1.f, G[g_rpd] * .001f * sr); static const float ln[8] = { .0311f, .0389f, .0457f, .0533f, .0619f, .0727f, .0839f, .0971f }, an[4] = { .0047f, .0071f, .0113f, .0167f }; float len[8], gn[8]; for (int i = 0; i < 8; ++i) { len[i] = ln[i] * sz * 1.5f * sr; gn[i] = std::pow(10.f, -3 * len[i] * dt / G[g_rdk]); }
        clf += G[g_crt] * n * dt; clf -= std::floor(clf); wob += .37f * n * dt; wob -= std::floor(wob); for (int i = 0; i < 8; ++i) { rlf[i] += (.11f + .037f * i) * n * dt; rlf[i] -= std::floor(rlf[i]); } const float cb = .009f * sr, cw = G[g_cdp] * .0065f * sr, c1 = cb + cw * sn(clf), c2 = cb + cw * sn(clf + .25f), c3 = cb * 1.6f + cw * sn(clf + .5f), c4 = cb * 1.6f + cw * sn(clf + .75f); 
        const float md = G[g_mdr], mg = 1 + md * md * 9, mo = 1 / std::pow(mg, .7f), ca = std::exp(-dt / .008f), cr_ = std::exp(-dt / .16f), th = .35f - .27f * G[g_cmp], rat = G[g_cmp] * .7f, mk = 1 + G[g_cmp] * .7f, le = std::pow(10.f, G[g_low] / 20) - 1, he = std::pow(10.f, G[g_hig] / 20) - 1, lc = lpc(130), hc = lpc(4500); float pl = 0, pr = 0;
        for (int i = 0; i < n; ++i) {
            // Chorus
            cl.put(cs[i]); const float q = (float) i / n, cL = smooth(cp[0], c1, q, i, n), cR = smooth(cp[1], c2, q, i, n), cA = smooth(cp[2], c3, q, i, n), cB = smooth(cp[3], c4, q, i, n); const float co = G[g_clv], chL = (cl.at(cL) + .7f * cl.at(cA)) * co, chR = (cl.at(cR) + .7f * cl.at(cB)) * co;
            // Echo
            dtime += (dtg - dtime) * 6 * dt * 4; const float w = G[g_dmo] * .0022f * sr * sn(wob + q * .37f * n * dt), da = clampf(dtime + w, 2, dl.m - 4.f), db = clampf(dtime - w * .8f, 2, dl.m - 4.f); float eL = dl.at(da), eR = dr.at(db); fz[0] += dl1 * (eL - fz[0]); fz[1] += dl1 * (eR - fz[1]); fz[2] += dh * (fz[0] - fz[2]); fz[3] += dh * (fz[1] - fz[3]); eL = fz[0] - fz[2]; eR = fz[1] - fz[3];
            const float iL = dsL[i], iR = dsR[i], mI = .5f * (iL + iR); dl.put(sat(iL + (mI * 1.3f - iL) * pp + (eL + (eR - eL) * pp) * dfb)); dr.put(sat(iR * (1 - pp) + (eR + (eL - eR) * pp) * dfb)); eL *= G[g_dlv]; eR *= G[g_dlv];
            // Hall
            float rin = .5f * (rsL[i] + rsR[i]) + G[g_dre] * .5f * (eL + eR); pre.put(rin); rin = pre.at(pd); fz[4] += rh * (rin - fz[4]); rin -= fz[4]; for (int j = 0; j < 4; ++j) { const float d = ap[j].at((int) (an[j] * sr)); const float v = rin - .62f * d; ap[j].put(v); rin = d + .62f * v; }
            float s[8]; for (int j = 0; j < 8; ++j) { const float d = fd[j].at(len[j] + 7 * sn(rlf[j] + q * .001f)); fh[j] += rl * (d - fh[j]); s[j] = fh[j] * gn[j]; } for (int st = 4; st; st >>= 1) for (int j = 0; j < 8; ++j) if (! (j & st)) { const float a = s[j], b = s[j | st]; s[j] = a + b; s[j | st] = a - b; } const float side = .35f * (rsL[i] - rsR[i]); for (int j = 0; j < 8; ++j) { fd[j].put(s[j] * .35355339f + (j & 1 ? rin - side : rin + side) * .5f + 1e-18f); }
            const float rL = (s[0] - s[2] + s[4] - s[6]) * .3f * G[g_rlv], rR = (s[1] - s[3] + s[5] - s[7]) * .3f * G[g_rlv];
            // Summe
            float a = ml[i] + chL + eL + rL, b = mr[i] + chR + eR + rR; eq[0] += lc * (a - eq[0]); eq[1] += lc * (b - eq[1]); eq[2] += hc * (a - eq[2]); eq[3] += hc * (b - eq[3]); a += le * eq[0] + he * (a - eq[2]); b += le * eq[1] + he * (b - eq[3]);
            const float pk = std::fmax(std::fabs(a), std::fabs(b)); cenv = pk > cenv ? pk + (cenv - pk) * ca : pk + (cenv - pk) * cr_; float g = 1; if (cenv > th && rat > 0) g = std::pow(cenv / th, -rat); g *= mk; a *= g; b *= g; if (md > .001f) { a = sat(a * mg) * mo; b = sat(b * mg) * mo; }
            vz += .002f * (G[g_vol] - vz); const float v = vz * vz * 1.7f; a *= v; b *= v; const float p = std::fmax(std::fabs(a), std::fabs(b)); const float need = p > .94f ? .94f / p : 1; lim = need < lim ? need : lim + (1 - lim) * 8 * dt; a *= lim; b *= lim; if (! (std::fabs(a) < 10) || ! (std::fabs(b) < 10)) { a = b = 0; bad(); }
            L[i] = a; R[i] = b; pl = std::fmax(pl, std::fabs(a)); pr = std::fmax(pr, std::fabs(b)); met[36] = g / mk;
        }
        cp[0] = c1; cp[1] = c2; cp[2] = c3; cp[3] = c4; const float dk = std::exp(-n * dt * 6); met[34] = std::fmax(met[34] * dk, pl); met[35] = std::fmax(met[35] * dk, pr);
    }
    float cp[4] {}; static float smooth(float a, float b, float q, int, int) { return a == 0 ? b : a + (b - a) * q; }
    void bad() { for (auto& f : fd) f.clear(); dl.clear(); dr.clear(); cl.clear(); pre.clear(); for (auto& f : ap) f.clear(); std::memset(fz, 0, sizeof fz); std::memset(fh, 0, sizeof fh); std::memset(eq, 0, sizeof eq); cenv = 0; lim = 1; for (auto& v : V) { v.act = false; v.resL = v.resR = 0; } }
};
}
