#pragma once
// STELLWERK - Klangkern (C++17, ohne JUCE): 8 Audio-Tracks, 4 Busse, 3 Sends, Mix, Sequencer.
#include "Fx.h"
#include "Factory.h"
#include <atomic>
namespace sw {
inline const int lfoDst[20] = { -1, TUNE, CUT, RES, VOL, PAN, START, M1, M2, M3, M4, X1A, X1B, X1M, X2A, X2B, X2M, SD1, SD2, SD3 };
inline const float lfoDiv[9] = { 32, 16, 8, 4, 2, 1, .5f, 1 / 3.f, .25f };     // Schlaege
inline const float arpDiv[7] = { 1, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f, .75f };
inline const int chordN[12][5] = { {1,0}, {2,0,12}, {3,0,7,12}, {3,0,4,7}, {3,0,3,7}, {3,0,2,7}, {3,0,5,7}, {4,0,4,7,11}, {4,0,3,7,10}, {4,0,3,10,14}, {4,0,5,10,15}, {4,0,7,15,22} };
// Wellenformen fuer Swarm: 8 Formen, 10 Oktavstufen
struct Waves
{
    static constexpr int N = 1024; float t[8][10][N + 1];
    Waves()
    {
        static float sn[N]; for (int i = 0; i < N; ++i) sn[i] = std::sin (PI2 * (float) i / N); Rng r; float dig[33]; for (float& x : dig) x = r.bi();
        for (int w = 0; w < 8; ++w) for (int m = 0; m < 10; ++m) { float* o = t[w][m]; std::fill (o, o + N + 1, 0.f); const int H = std::max (1, 400 >> m);
            for (int h = 1; h <= H; ++h) { float a = 0; const float fh = (float) h; switch (w) { case 0: a = h == 1; break; case 1: a = h & 1 ? ((h / 2) & 1 ? -1.f : 1.f) / (fh * fh) : 0; break; case 2: a = .6f / fh; break; case 3: a = h & 1 ? .8f / fh : 0; break; case 4: a = .7f * std::sin (3.14159f * fh * .2f) / fh; break;
                    case 5: a = h == 1 ? .5f : h == 2 ? .42f : h == 3 ? .3f : h == 4 ? .28f : h == 6 ? .16f : h == 8 ? .2f : h == 16 ? .08f : 0; break; case 6: a = .55f / std::sqrt (fh) * (std::exp (-.5f * std::pow ((fh - 4) / 1.6f, 2.f)) + .55f * std::exp (-.5f * std::pow ((fh - 11) / 2.f, 2.f)) + (h == 1 ? .7f : 0)); break; case 7: a = h < 33 ? .5f * dig[h] / std::pow (fh, .55f) : 0; break; }
                if (a == 0) continue; const float roll = H > 1 ? .5f + .5f * std::cos (3.14159f * fh / (float) (H + 1)) : 1; for (int i = 0; i < N; ++i) o[i] += a * roll * sn[(h * i) & (N - 1)]; }
            o[N] = o[0]; } for (auto& w : t) { float pk = .01f; for (float x : w[0]) pk = std::max (pk, std::abs (x)); for (auto& m : w) for (float& x : m) x *= .8f / pk; }
    }
};
inline const Waves& waves() { static const Waves* w = new Waves(); return *w; }

struct Voice
{
    bool on = false, rel = false; int note = 60, sub = -1; float vel = 1, target = 60, pitch = 60, bend = 0; double gate = -1, wait = 0, pos = 0; uint32_t age = 0; const Zone* z = nullptr; int dir = 1, id = -1;
    float env = 0, fe = 0; int st = 0, fst = 0; Filter f; float dec = 1, s0[6] = {}; float cut = -1; double ph[7] = {}; float dr[7] = {}, drt[7] = {}; float hold = 0;
    struct Grain { bool on = false; double pos = 0, inc = 1; float t = 0, dt = 0, l = 0, r = 0; } g[14]; float next = 0; double scan = 0;
};
struct Track { Voice v[8]; Fx fx[2]; Filter bus; float buf[2][CH] = {}, e[NPT] = {}, lk[NPT] = {}; bool lkOn[NPT] = {}; double lph[2] = {}; float lval[2] = {}, lrnd[2] = {}, lsm[2] = {}, gl = 0, gr = 0, meter = 0; int idle = 1 << 20; struct Held { int n = -1; float vel = 0; double left = -1; } held[12]; int nh = 0, arpI = -1; double arpT = 0; int arpNote = -1; };

struct Engine
{
    Project* pr; Track t[NT]; Fx dummy; float sr = 48000; Ctx cx; std::atomic<Smp*> pool[NFMAX + NUSER] = {}; Rng rng; uint32_t age = 0; float slk[NA][8][NSP] = {}; bool slkOn[NA][8][NSP] = {};
    std::atomic<bool> run { false }, rec { false }, fill { false }; std::atomic<int> want { 0 }, sel { 0 }; int pat = 0, songRow = 0; double pos = 0, patStart = 0; bool host = false, restart = false; float bend = 0, wheel = 0, sum[NT][2][CH] = {}; bool pedal = false;
    int stepNow[NLANE] = {}; float limG = 1;
    struct Pend { double wait; int16_t track; int8_t sub; uint8_t note; float vel; double gate; }; Pend pend[256]; int np = 0;
    struct Rec { int lane, step, note, vel, len; }; Rec ring[64]; std::atomic<int> rw { 0 }, rr { 0 }; struct Live { bool on = false; double at = 0; int step = 0, vel = 0, lane = 0; } live[128];
    explicit Engine (Project* p) : pr (p) { waves(); }
    ~Engine() { for (auto& s : pool) delete s.load(); }
    void prepare (float s) { sr = s; cx.sr = s; for (auto& x : t) { for (auto& f : x.fx) f.prepare (s); x.gl = x.gr = 0; x.idle = 1 << 20; } panic(); }
    void panic() { for (auto& x : t) { for (auto& v : x.v) { v.on = false; v.f.reset(); } x.nh = 0; x.arpNote = -1; x.bus.reset(); } np = 0; for (auto& l : live) l.on = false; }
    void fxClear() { for (auto& x : t) for (auto& f : x.fx) f.clear(); }
    // --- Samples: Rendern geschieht ausserhalb des Audio-Threads
    static int pickId (float v) { return std::max (0, std::min (NFMAX + NUSER - 1, (int) std::lround (v))); }
    int missing() const      // naechstes benoetigtes, noch nicht berechnetes Werks-Sample
    {
        auto need = [&] (int i) { return i < nFactory() && ! pool[i].load(); };
        for (int k = 0; k < NA; ++k) { const int m = (int) pr->p[k * NPT + MACH]; if (m == 2) { for (auto& s : pr->sp[k]) if (const int i = pickId (s[S_SMP]); need (i)) return i; } else if (m != 4) { const int i = pickId (pr->p[k * NPT + SMP]); if (need (i)) return i; } }
        return -1;
    }
    void install (int id, Smp* s) { if (id < 0 || id >= NFMAX + NUSER || pool[id].load()) { delete s; return; } pool[id] = s; }

    // --- Stimmen
    void start (int k, int note, float vel, double gate, double wait, int sub)
    {
        Track& T = t[k]; float* e = T.e; const int mach = (int) e[MACH]; Voice* v = nullptr; const bool kit = mach == 2, mono = ! kit && e[POLY] > .5f; bool legato = false; float from = -1;
        if (kit) { if (sub < 0) sub = (note - 36) & 7; v = &T.v[sub]; const int ck = (int) sval (k, sub, S_CHOKE); if (ck > 0) for (int i = 0; i < 8; ++i) if (i != sub && T.v[i].on && (int) pr->sp[k][i][S_CHOKE] == ck) T.v[i].rel = true; }
        else if (mono) { v = &T.v[0]; if (v->on) { from = v->pitch; legato = e[POLY] > 1.5f && ! v->rel; } for (int i = 1; i < 8; ++i) if (T.v[i].on) T.v[i].rel = true; }
        else { for (auto& x : T.v) if (! x.on) { v = &x; break; } if (! v) { v = &T.v[0]; float best = -1e9f; for (auto& x : T.v) { const float sc = (x.rel ? 1e6f : 0) + (float) (age - x.age); if (sc > best) { best = sc; v = &x; } } } if (e[GLIDE] > .001f) { uint32_t la = 0; for (auto& x : T.v) if (x.on && x.age > la) { la = x.age; from = x.target; } } }
        const Zone* z = nullptr; int id = -1; if (mach != 4) { id = pickId (kit ? sval (k, sub, S_SMP) : e[SMP]); Smp* s = pool[id].load(); if (! s || s->nz < 1) { if (! legato) v->on = false; return; } const float want = kit || mach != 1 ? 60 : (float) note; int bi = 0; for (int i = 1; i < s->nz; ++i) if (std::abs ((float) s->z[i].root - want) < std::abs ((float) s->z[bi].root - want)) bi = i; z = &s->z[bi]; }
        v->age = ++age; v->note = note; v->target = (float) note; v->vel = vel; v->gate = gate; v->sub = kit ? sub : -1; v->rel = false; if (legato) { v->pitch = from; return; }
        const float tail = v->on ? v->env : 0; v->on = true; v->wait = wait; v->pitch = from >= 0 && e[GLIDE] > .001f ? from : (float) note; v->z = z; v->id = id; v->st = 0; v->fst = 0; v->fe = 0; v->env = mono && e[EA] > .02f ? tail : 0; v->bend = 1; v->dec = 1; v->cut = -1; v->hold = 0; for (float& x : v->s0) x = 0; if (tail <= 0) v->f.reset(); for (auto& g : v->g) g.on = false; v->next = 0; v->scan = 0;
        const bool back = ! kit && (int) e[LOOP] == 3; v->dir = back ? -1 : 1;
        if (z) { const double n = (double) z->frames(); v->pos = kit ? sval (k, sub, S_START) * n : back ? std::max (1.0, (double) e[STOP] * n - 2) : e[START] * n; if (mach == 0 || mach == 1) if (! back && e[STOP] < e[START]) v->pos = e[STOP] * n; }
        if (mach == 4) for (int i = 0; i < 7; ++i) { v->ph[i] = i ? rng.uni() : 0; v->dr[i] = rng.bi(); v->drt[i] = rng.bi(); }
        T.idle = 0; if (k == 0 && (! kit || sub == 0)) duckAt = wait;
    }
    double duckAt = -1;
    float sval (int k, int s, int p) const { return slkOn[k][s][p] ? slk[k][s][p] : pr->sp[k][s][p]; }
    void voice (int k, int note, float vel, double gate, double wait) { const auto* c = chordN[(int) t[k].e[CHORD]]; if ((int) t[k].e[MACH] == 2) { start (k, note, vel, gate, wait, -1); return; } for (int i = 0; i < c[0]; ++i) if (note + c[i + 1] < 128) start (k, note + c[i + 1], vel, gate, wait, -1); }
    void trackOn (int k, int note, float vel, double gate, double wait)
    {
        Track& T = t[k]; if (T.e[ARP] < .5f || (int) T.e[MACH] == 2) { voice (k, note, vel, gate, wait); return; }
        for (int i = 0; i < T.nh; ++i) if (T.held[i].n == note) { T.held[i].left = gate; T.held[i].vel = vel; return; }
        if (T.nh == 0) { T.arpT = wait; T.arpI = -1; } if (T.nh < 12) T.held[T.nh++] = { note, vel, gate };
    }
    void trackOff (int k, int note) { Track& T = t[k]; for (int i = 0; i < T.nh; ++i) if (T.held[i].n == note && T.held[i].left < 0) { for (int j = i; j < T.nh - 1; ++j) T.held[j] = T.held[j + 1]; --T.nh; --i; } if ((int) T.e[MACH] == 2) return; const auto* c = chordN[(int) T.e[CHORD]]; for (int i = 0; i < c[0]; ++i) for (auto& v : T.v) if (v.on && v.gate < 0 && v.note == note + c[i + 1]) v.rel = true; }
    void noteOn (int k, int note, float vel)
    {
        if (k < 0 || k >= NA) return; evalTrack (k, 0); trackOn (k, note, vel, -1, 0);
        if (rec && run) { const bool kit = (int) pr->at (k, MACH) == 2; const int l = kit ? 16 + k * 8 + ((note - 36) & 7) : k; const Lane& L = pr->lane[pat][l]; const double x = (pos - patStart) * rates[L.rate]; live[note & 127] = { true, x, (int) (std::llround (x) % L.len), std::max (1, (int) (vel * 127)), l }; }
    }
    void noteOff (int k, int note)
    {
        if (k < 0 || k >= NA) return; trackOff (k, note); auto& q = live[note & 127];
        if (q.on) { q.on = false; const Lane& L = pr->lane[pat][q.lane]; const double x = (pos - patStart) * rates[L.rate]; if (rw - rr < 64) { ring[rw & 63] = { q.lane, q.step, q.lane >= 16 ? 60 : note, q.vel, std::max (1, std::min (255, (int) std::lround ((x - q.at) * 2))) }; ++rw; } }
    }
    void allOff() { for (auto& x : t) { x.nh = 0; for (auto& v : x.v) if (v.on) v.rel = true; } np = 0; }

    // --- Sequencer
    static bool condOk (int c, int loop, bool fil, Rng& r) { switch (c) { case 0: return true; case 1: return loop % 2 == 0; case 2: return loop % 2 == 1; case 3: return loop % 3 == 0; case 4: return loop % 3 == 1; case 5: return loop % 3 == 2; case 6: return loop % 4 == 0; case 7: return loop % 4 == 1; case 8: return loop % 4 == 2; case 9: return loop % 4 == 3; case 10: return loop == 0; case 11: return fil; case 12: return ! fil; } return r.uni() < .5f; }
    void trig (int l, int idx, int loop, double wait, double stepS)
    {
        stepNow[l] = idx; const Step& s = pr->st[pat][l][idx]; if (! s.on) return; if (s.chance < 100 && rng.uni() * 100 >= (float) s.chance) return; if (! condOk (s.cond, loop, fill || pr->g (FILL) > .5f, rng)) return;
        if (l < 16) { Track& T = t[l]; if (s.on & 3) { std::fill (T.lkOn, T.lkOn + NPT, false); for (int i = 0; i < s.nl; ++i) if (const int p = s.lock[i].p; p < NPT) { const auto& d = defs[p]; float v = d.lo + (d.hi - d.lo) * (float) s.lock[i].v / 255.f; if (d.kind != K_FLOAT) v = std::round (v); T.lkOn[p] = true; T.lk[p] = v; } } if (l < NA) evalTrack (l, 0); }
        else { const int k = (l - 16) / 8, u = (l - 16) & 7; std::fill (slkOn[k][u], slkOn[k][u] + NSP, false); for (int i = 0; i < s.nl; ++i) if (const int p = s.lock[i].p; p < NSP) { const auto& d = sdefs[p]; float v = d.lo + (d.hi - d.lo) * (float) s.lock[i].v / 255.f; if (d.kind != K_FLOAT) v = std::round (v); slkOn[k][u][p] = true; slk[k][u][p] = v; } }
        if (! (s.on & 1) || (l >= NA && l < 16)) return;
        const bool kit = l >= 16; const int k = kit ? (l - 16) / 8 : l; if (((int) pr->at (k, MACH) == 2) != kit) return; const double gate = stepS * s.len * .5 - sr * .001; const float vel = (float) s.vel / 127.f;
        for (int r = 0; r < s.ret; ++r) { const double w = wait + stepS * r / s.ret; const float ve = vel * (r ? .55f + .45f * (float) r / (float) s.ret : 1); const double gt = s.ret > 1 ? std::min (gate, stepS / s.ret * .9) : gate; for (int i = 0; i < std::max (1, (int) s.nn); ++i) if (np < 256) pend[np++] = { w, (int16_t) k, (int8_t) (kit ? (l & 7) : -1), s.nn ? s.note[i] : (uint8_t) 60, ve, gt }; }
    }
    void span (double a, double b, double off, double perStep)      // Positionen in Sechzehnteln relativ zum Patternstart
    {
        const float sw = (pr->g (SWING) - 50) / 50;
        for (int l = 0; l < NLANE; ++l)
        {
            const Lane L = pr->lane[pat][l]; if (l >= 16 && (int) pr->p[(l - 16) / 8 * NPT + MACH] != 2) continue; const double r = rates[L.rate], xa = a * r, xb = b * r;
            for (long k = (long) std::floor (xa - 1); k <= (long) std::floor (xb + .5); ++k)
            {
                if (k < 0) continue; const int n = L.len, loop = (int) (k / n); int i = (int) (k % n); if (L.dir == 1) i = n - 1 - i; else if (L.dir == 2 && n > 1) { i = (int) (k % (2 * n - 2)); if (i >= n) i = 2 * n - 2 - i; } else if (L.dir == 3) i = (int) (((uint32_t) k * 2654435761u >> 13) % (uint32_t) n);
                const double tk = (double) k + ((k & 1) ? sw : 0) + pr->st[pat][l][i].micro * .01; if (tk < xa || tk >= xb) continue; trig (l, i, loop, off + (tk - xa) / r * perStep, perStep / r);
            }
        }
    }
    void advance (double a, double b, double off, double perStep)
    {
        for (int guard = 0; guard < 8 && b > a; ++guard)
        {
            const bool song = pr->g (SONG) > .5f; double end;
            if (song) { const int rows = pr->song[0]; if (songRow >= rows) { songRow = 0; } pat = pr->song[2 + songRow * 2]; end = patStart + (double) pr->plen[pat] * pr->song[3 + songRow * 2]; if (a >= end - 1e-9) { patStart = end; songRow = (songRow + 1) % rows; continue; } }
            else { const int w = want; end = 1e18; if (w != pat) { const double pl = pr->plen[pat], q = patStart + std::ceil ((a - patStart) / pl - 1e-9) * pl; if (a >= q - 1e-9) { pat = w; patStart = q; continue; } end = q; } }
            const double e = std::min (b, end); span (a - patStart, e - patStart, off, perStep); off += (e - a) * perStep; a = e;
        }
    }
    void locate (double p) { pos = p; patStart = 0; np = 0; songRow = 0; for (auto& x : t) std::fill (x.lkOn, x.lkOn + NPT, false); std::memset (slkOn, 0, sizeof slkOn); if (pr->g (SONG) > .5f) { double tot = 0; const int rows = pr->song[0]; for (int i = 0; i < rows; ++i) tot += (double) pr->plen[pr->song[2 + i * 2]] * pr->song[3 + i * 2]; patStart = std::floor (p / tot) * tot; for (int i = 0; i < rows; ++i) { const double d = (double) pr->plen[pr->song[2 + i * 2]] * pr->song[3 + i * 2]; if (p < patStart + d) { songRow = i; break; } patStart += d; } } else pat = want; }

    // --- Modulation: Grundwert, Lock, LFO
    void evalTrack (int k, int n)
    {
        Track& T = t[k]; const float* q = pr->p + k * NPT; for (int i = 0; i < NPT; ++i) T.e[i] = T.lkOn[i] ? T.lk[i] : q[i];
        for (int j = 0; j < 2; ++j)
        {
            const int o = L1W + j * 5; const float* e = T.e + o; const int ds = lfoDst[(int) e[3]]; if (ds < 0 || e[2] == 0) continue; double& p = T.lph[j]; const double was = p;
            if (n > 0) { if (e[4] > .5f) { const double d = lfoDiv[(int) (clampf (e[1], 0, 1) * 8.99f)]; if (cx.run) { p = pos / 4 / d; p -= std::floor (p); } else { p += n * cx.bpm / 60 / d / sr; p -= std::floor (p); } } else { p += n * .02 * std::exp2 (e[1] * 10.0) / sr; p -= std::floor (p); } if (p < was) T.lrnd[j] = rng.bi(); }
            float v = 0; const float f = (float) p; switch ((int) e[0]) { case 0: v = std::sin (PI2 * f); break; case 1: v = 1 - 4 * std::abs (f - .5f); break; case 2: v = 1 - 2 * f; break; case 3: v = f < .5f ? 1.f : -1.f; break; case 4: v = T.lrnd[j]; break; case 5: T.lsm[j] += (T.lrnd[j] - T.lsm[j]) * .02f; v = T.lsm[j]; break; case 6: v = 2 * f - 1; break; }
            T.lval[j] = v; float d = e[2]; const auto& df = defs[ds]; if (ds == TUNE) d *= std::abs (d); T.e[ds] = clampf (T.e[ds] + v * d * .5f * (df.hi - df.lo), df.lo, df.hi);
        }
        if (k < NA && wheel > 0) T.e[CUT] = clampf (T.e[CUT] + wheel * .5f, 0, 1);
    }
    static float tm (float v) { return .0008f + v * v * v * 9.f; }

    static inline float herm (const float* d, int ch, int c, int i, float f, int n) { auto at = [&] (int k) { return k < 0 || k >= n ? 0.f : d[k * ch + c]; }; const float a = at (i - 1), b = at (i), e = at (i + 1), g = at (i + 2); const float c1 = .5f * (e - a), c2 = a - 2.5f * b + 2 * e - .5f * g, c3 = .5f * (g - a) + 1.5f * (b - e); return ((c3 * f + c2) * f + c1) * f + b; }
    void render (int k, Voice& v, float* L, float* R, int n)
    {
        Track& T = t[k]; const float* e = T.e; const int mach = (int) e[MACH]; int i0 = 0; if (v.wait >= 1) { if (v.wait >= n) { v.wait -= n; return; } i0 = (int) v.wait; v.wait = 0; }
        float a[CH] = {}, b[CH] = {}; const int m = n; if (v.gate >= 0) { v.gate -= n - i0; if (v.gate <= 0) { v.gate = -1; if (mach != 2) v.rel = true; } }
        const float gc = 1 - std::exp (-(float) n / (sr * (.002f + e[GLIDE] * e[GLIDE] * .8f))); v.pitch += (v.target - v.pitch) * gc; v.bend *= std::exp (-(float) n / (sr * (.004f + e[M2] * e[M2] * .7f))); float pit = v.pitch + e[TUNE] + bend * 2;
        if (mach == 2)      // Kit: ein Sample je Subtrack
        {
            const int s = v.sub; auto sv = [&] (int p) { return sval (k, s, p); }; const Zone& z = *v.z; const int nf = z.frames(); const double inc = std::exp2 ((sv (S_TUNE) + e[TUNE] + bend * 2 + v.pitch - 60) / 12) * z.sr / sr; const float dc = sv (S_DEC) * (.35f + e[M2] * 1.3f), dk = sv (S_DEC) >= .995f && e[M2] > .45f ? 1 : std::exp (-1 / (sr * (.006f + dc * dc * dc * 1.6f))), rk = std::exp (-1 / (sr * .012f)); const float vg = (1 - e[VELS] + e[VELS] * v.vel) * sv (S_VOL) * sv (S_VOL) * 1.7f * (sv (S_MUTE) > .5f ? 0 : 1);
            const float pn = sv (S_PAN), gl = vg * std::min (1.f, 1 - pn), gr = vg * std::min (1.f, 1 + pn), drv = std::min (1.f, sv (S_DRV) + e[M1] * .8f), dg = std::exp2 (drv * 5), dq = std::pow (dg, -.55f);
            for (int i = i0; i < m; ++i) { const int p = (int) v.pos; if (p >= nf) { v.on = false; break; } const float f = (float) (v.pos - p); float x = herm (z.d.data(), z.ch, 0, p, f, nf), y = z.ch > 1 ? herm (z.d.data(), 2, 1, p, f, nf) : x; if (drv > .001f) { x = sat (x * dg) * dq * 1.2f; y = sat (y * dg) * dq * 1.2f; } v.dec *= dk; if (v.rel) v.dec *= rk; v.env += (v.dec - v.env) * .5f; a[i] = x * v.env; b[i] = y * v.env; v.pos += inc; }
            if (v.dec < 1e-4f) v.on = false; const float ct = sv (S_CUT); if (std::abs (ct) > .01f) v.f.run (ct < 0 ? 2 : 4, ct < 0 ? hz (1 + ct * .8f) : hz (ct * .85f), .15f, sr, a, b, n);
            const float s1 = sv (S_SD1), s2 = sv (S_SD2); for (int i = 0; i < n; ++i) { a[i] *= gl; b[i] *= gr; L[i] += a[i]; R[i] += b[i]; } if (s1 > 0) for (int i = 0; i < n; ++i) { sum[12][0][i] += a[i] * s1 * T.gl; sum[12][1][i] += b[i] * s1 * T.gr; } if (s2 > 0) for (int i = 0; i < n; ++i) { sum[13][0][i] += a[i] * s2 * T.gl; sum[13][1][i] += b[i] * s2 * T.gr; } return;
        }
        // Huellkurven
        const float at = tm (e[EA]), dt = tm (e[ED]), rt = tm (e[ER]) + .003f, su = e[ES] * e[ES]; const float ai = 1 / (at * sr), dcf = std::exp (-3.5f / (dt * sr)), rcf = std::exp (-4.6f / (rt * sr)); float env[CH] = {};
        for (int i = i0; i < m; ++i) { if (v.rel) { v.env *= rcf; if (v.env < 1e-4f) { v.on = false; break; } } else if (v.st == 0) { v.env += ai; if (v.env >= 1) { v.env = 1; v.st = 1; } } else v.env = su + (v.env - su) * dcf; env[i] = v.env; } if (v.st && ! v.rel && v.env < 1e-4f) v.on = false;
        if (e[FENV] != 0) { const float fn = (float) (n - i0); if (v.rel) v.fe *= std::exp (-4 * fn / (tm (e[FR]) * sr)); else if (v.fst == 0) { v.fe += fn / (tm (e[FA]) * sr); if (v.fe >= 1) { v.fe = 1; v.fst = 1; } } else v.fe = e[FS] + (v.fe - e[FS]) * std::exp (-3.5f * fn / (tm (e[FD]) * sr)); }
        if (mach <= 1 && v.z)      // Single / Multi. Macro: 1 Unison, 2 Bend-Zeit, 3 Bend, 4 Air
        {
            const Zone& z = *v.z; const int nf = z.frames(), lm = (int) e[LOOP]; pit += e[M3] * v.bend * 24; const double inc = std::exp2 ((pit - z.root) / 12) * z.sr / sr; double en = std::max (8.0, (double) e[STOP] * nf), be = std::min (en - 4, (double) e[START] * nf); const bool rev = lm == 3, pp = lm == 2; bool lp = lm == 1 || pp; double ls = be; if (lm == 0 && z.le > 0 && e[STOP] > .99f) { lp = true; ls = z.ls; en = z.le; } const int un = e[M1] > .01f ? 3 : 1; const float dt1 = e[M1] * .35f;
            if (rev) lp = false; const float xf = (float) std::min (256.0, (en - ls) * .25);
            const double r1 = std::exp2 (dt1 / 12) - 1, r2 = std::exp2 (-dt1 * 1.1f / 12) - 1;
            for (int i = i0; i < m; ++i)
            {
                if (rev ? v.pos < be : v.pos >= en) { if (lp) { if (pp) { v.dir = -1; v.pos = en - 1; } else { v.pos = ls + std::fmod (v.pos - ls, std::max (4.0, en - ls)); v.ph[1] = v.ph[1] * .0; v.ph[2] = 0; } } else { v.on = false; break; } } if (pp && v.dir < 0 && v.pos <= ls) { v.dir = 1; v.pos = ls; }
                float x = 0, y = 0; for (int u = 0; u < un; ++u) { double q = v.pos + (u ? v.ph[u] : 0); if (q < 0) q = 0; const int p = (int) q; const float f = (float) (q - p); float s = herm (z.d.data(), z.ch, 0, p, f, nf), s2 = z.ch > 1 ? herm (z.d.data(), 2, 1, p, f, nf) : s; if (lp && ! pp && lm != 0 && q > en - xf && en - ls > 64) { const float w = (float) (en - q) / xf; const double q2 = ls - (en - q); if (q2 >= 0) { const int p2 = (int) q2; const float g2 = (float) (q2 - p2); s = s * w + herm (z.d.data(), z.ch, 0, p2, g2, nf) * (1 - w); s2 = z.ch > 1 ? s2 * w + herm (z.d.data(), 2, 1, p2, g2, nf) * (1 - w) : s; } else { s *= w; s2 *= w; } } if (un == 1) { x += s; y += s2; } else if (u == 0) { x += s * .6f; y += s2 * .6f; } else if (u == 1) { x += s * .65f; y += s2 * .2f; } else { x += s * .2f; y += s2 * .65f; } }
                if (e[M4] > .01f) { const float st = std::exp2 (-e[M4] * 5.5f); v.hold += st; if (v.hold >= 1) { v.hold -= 1; v.s0[0] = x; v.s0[1] = y; } x = v.s0[0]; y = v.s0[1]; }
                a[i] = x * env[i]; b[i] = y * env[i]; v.pos += inc * v.dir; if (un > 1) { v.ph[1] += inc * r1; v.ph[2] += inc * r2; }
            }
        }
        else if (mach == 3 && v.z)      // Grain. Macro: 1 Groesse, 2 Dichte, 3 Streuung, 4 Scan
        {
            const Zone& z = *v.z; const int nf = z.frames(); const float sz = .012f * std::exp2 (e[M1] * 5.6f), rate = (1.2f + e[M2] * 7) / sz, dt1 = 1 / (sz * sr); const double inc = std::exp2 ((pit - z.root) / 12) * z.sr / sr; const float ng = clampf (1.25f / std::sqrt (1.2f + e[M2] * 7), .3f, 1);
            v.scan += (double) n / sr * (e[M4] * e[M4] * 1.5) * z.sr / nf;
            for (int i = i0; i < m; ++i)
            {
                v.next -= rate / sr; if (v.next <= 0) { v.next += 1 * (1 + e[M3] * .6f * rng.bi()); for (auto& g : v.g) if (! g.on) { double p = e[START] + v.scan + rng.bi() * e[M3] * .25; const double lo = 0, hi = std::max (.02f, e[STOP]); p = lo + std::fmod (std::fmod (p - lo, hi - lo) + (hi - lo), hi - lo); g.on = true; g.pos = p * (nf - 8); g.inc = inc * std::exp2 (rng.bi() * e[M3] * .04f); if ((int) e[LOOP] == 3 || ((int) e[LOOP] == 2 && rng.uni() < .5f)) g.inc = -g.inc; g.t = 0; g.dt = dt1; const float pn = rng.bi() * (.2f + e[M3] * .8f); g.l = std::min (1.f, 1 - pn) * ng; g.r = std::min (1.f, 1 + pn) * ng; break; } }
                float x = 0, y = 0; for (auto& g : v.g) if (g.on) { const float w = 4 * g.t * (1 - g.t); const int p = (int) g.pos; if (p < 0 || p >= nf - 2) { g.on = false; continue; } const float f = (float) (g.pos - p); const float* d = z.d.data() + p * z.ch; const float s = d[0] + (d[z.ch] - d[0]) * f, s2 = z.ch > 1 ? d[1] + (d[3] - d[1]) * f : s; x += s * w * g.l; y += s2 * w * g.r; g.pos += g.inc; g.t += g.dt; if (g.t >= 1) g.on = false; }
                a[i] = x * env[i]; b[i] = y * env[i];
            }
        }
        else if (mach == 4)      // Swarm. Macro: 1 Welle, 2 Verstimmung, 3 Dichte, 4 Bewegung
        {
            const auto& W = waves(); static const float dv[7] = { 0, -.11f, .1f, -.27f, .29f, -.46f, .43f }, pn[7] = { 0, -.5f, .5f, .8f, -.8f, -.3f, .3f }; const float sp = e[M2] * e[M2] * 1.6f + e[M2] * .05f;
            for (int u = 0; u < 7; ++u)
            {
                const float lv = u ? clampf (e[M3] * 7.5f - (float) u + .5f, 0, 1) * .62f : 1; if (lv <= 0) continue; if (rng.uni() < .004f) v.drt[u] = rng.bi(); v.dr[u] += (v.drt[u] - v.dr[u]) * .01f;
                const float f = 440 * std::exp2 ((pit + dv[u] * sp + v.dr[u] * e[M4] * .35f - 69) / 12), inc = f / sr; const int mi = std::max (0, std::min (9, (int) std::ceil (std::log2 (std::max (1e-6f, inc * 800))))); const float mp = clampf (e[M1] * 7 + v.dr[u] * e[M4] * 1.4f, 0, 6.999f); const int w0 = (int) mp; const float wf = mp - (float) w0; const float* A = W.t[w0][mi]; const float* B = W.t[w0 + 1][mi]; const float nr = 1 / std::sqrt (1 + e[M3] * 2.6f), gl = lv * nr * std::min (1.f, 1 - pn[u]), gr = lv * nr * std::min (1.f, 1 + pn[u]); double p = v.ph[u];
                for (int i = i0; i < m; ++i) { const float q = (float) p * Waves::N; const int j = (int) q; const float fr = q - (float) j; const float s = (A[j] + (A[j + 1] - A[j]) * fr) * (1 - wf) + (B[j] + (B[j + 1] - B[j]) * fr) * wf; a[i] += s * gl; b[i] += s * gr; p += inc; if (p >= 1) p -= std::floor (p); } v.ph[u] = p;
            }
            for (int i = 0; i < n; ++i) { a[i] *= env[i] * .8f; b[i] *= env[i] * .8f; }
        }
        else if (mach == 5 && v.z)      // Stretch: Loop im Tempo. Macro: 1 Laenge, 2 Korn, 3 Versatz, 4 Stottern
        {
            static const float bt[6] = { 1, 2, 4, 8, 16, 32 }; const Zone& z = *v.z; const int nf = z.frames(); const double beats = bt[std::min (5, (int) (e[M1] * 5.99f))], src = nf / (beats * 60 / cx.bpm * sr); const float gs = sr * (.03f + e[M2] * .11f); const double inc = std::exp2 ((pit - 60) / 12) * z.sr / sr, reg = std::max (.02f, e[STOP] - e[START]);
            for (int i = i0; i < m; ++i)
            {
                v.next -= 1; if (v.next <= 0) { v.next += gs * .5f; double p = v.scan; const int sl = (int) (p / nf * 16); if (e[M4] > 0) { const uint32_t h = ((uint32_t) sl * 2654435761u + (uint32_t) (v.age * 7919u)) >> 8; if ((float) (h & 1023) / 1023 < e[M4]) p -= (h >> 10 & 3) * nf / 16.0 + 0; } p = p / nf + e[M3]; p = e[START] + std::fmod (std::fmod (p, reg) + reg, reg); if ((int) e[LOOP] == 3) p = 1 - p; for (auto& g : v.g) if (! g.on) { g.on = true; g.pos = p * nf; g.inc = inc; g.t = 0; g.dt = 1 / gs; g.l = g.r = 1; break; } }
                float x = 0, y = 0; for (auto& g : v.g) if (g.on) { const float w = std::min (1.f, 2.2f * std::min (g.t, 1 - g.t)); int p = (int) g.pos; const float f = (float) (g.pos - p); if (p >= nf) p -= nf; if (p < 0) p = 0; const float* d = z.d.data() + p * z.ch; const float s = d[0] + (d[z.ch] - d[0]) * f, s2 = z.ch > 1 ? d[1] + (d[3] - d[1]) * f : s; x += s * w; y += s2 * w; g.pos += g.inc; g.t += g.dt; if (g.t >= 1) g.on = false; }
                a[i] = x * env[i] * .92f; b[i] = y * env[i] * .92f; v.scan += src; if (v.scan >= nf) v.scan -= nf;
            }
        }
        else { v.on = false; return; }
        if (const int ft = (int) e[FTYPE]) { const float c = clampf (e[CUT] + e[FENV] * v.fe * .7f + e[KEYT] * (v.pitch - 60) / 121.f + e[VELS] * (v.vel - .8f) * .12f, 0, 1); if (v.cut < 0) v.cut = c; v.cut += (c - v.cut) * .6f; v.f.run (ft, hz (v.cut), e[RES], sr, a, b, n); }
        const float vg = 1 - e[VELS] + e[VELS] * v.vel; for (int i = 0; i < n; ++i) { L[i] += a[i] * vg; R[i] += b[i] * vg; }
    }
    void out (int k, float* L, float* R, int n, bool mute, float* dl, float* dr)
    {
        Track& T = t[k]; const float* e = T.e; const float g = mute ? 0 : e[VOL] * e[VOL] * 1.6f, gl = g * std::min (1.f, 1 - e[PAN]), gr = g * std::min (1.f, 1 + e[PAN]); float a = T.gl, b = T.gr; const float da = (gl - a) / (float) n, db = (gr - b) / (float) n; float pk = 0;
        for (int i = 0; i < n; ++i) { a += da; b += db; L[i] *= a; R[i] *= b; pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i]))); } T.gl = gl; T.gr = gr; T.meter = std::max (pk, T.meter * std::exp (-(float) n / (sr * .12f)));
        if (dl) for (int i = 0; i < n; ++i) { dl[i] += L[i]; dr[i] += R[i]; }
        for (int s = 0; s < 3; ++s) { const int d = 12 + s; if (d <= k && k >= 12) continue; if (! (defs[SD1 + s].use & cls (k)) || e[SD1 + s] <= 0) continue; const float q = e[SD1 + s] * e[SD1 + s]; for (int i = 0; i < n; ++i) { sum[d][0][i] += L[i] * q; sum[d][1][i] += R[i] * q; } }
    }
    void chunk (float* oL, float* oR, int n)
    {
        cx.bpm = pr->g (BPM); if (host || hostTempo) cx.bpm = hostBpm; const double perStep = sr * 60 / cx.bpm / 4; cx.pos = pos; cx.run = run;
        if (restart) { restart = false; locate (host ? pos : 0); }
        for (int k = 0; k < NT; ++k) evalTrack (k, n);
        const bool r = run; if (r) { const double b = pos + (host ? hostInc * n : n / perStep); advance (pos, b, 0, perStep); pos = b; }
        for (int i = 0; i < np;) { if (pend[i].wait < n) { const Pend q = pend[i]; pend[i] = pend[--np]; if (q.sub >= 0) start (q.track, q.note, q.vel, q.gate, std::max (0.0, q.wait), q.sub); else trackOn (q.track, q.note, q.vel, q.gate, std::max (0.0, q.wait)); } else pend[i++].wait -= n; }
        cx.duck += (float) n / sr; if (duckAt >= 0) { cx.duck = 0; duckAt = -1; }
        std::memset (sum, 0, sizeof sum); bool solo = false; for (int k = 0; k < NA; ++k) solo |= pr->at (k, SOLO) > .5f;
        for (int k = 0; k < NA; ++k)
        {
            Track& T = t[k]; if (T.nh) arp (k, n); float* L = T.buf[0]; float* R = T.buf[1]; std::memset (T.buf, 0, sizeof T.buf); bool any = false; for (auto& v : T.v) if (v.on) { any = true; render (k, v, L, R, n); } if (any) T.idle = 0; else if (T.idle > (int) (sr * 9)) { T.meter = 0; continue; } else T.idle += n;
            if ((int) T.e[MACH] == 2) T.bus.run ((int) T.e[FTYPE], hz (T.e[CUT]), T.e[RES], sr, L, R, n); fxs (k, L, R, n); const int rt = (int) T.e[ROUTE]; const int d = rt ? 7 + rt : 15; out (k, L, R, n, T.e[MUTE] > .5f || (solo && pr->at (k, SOLO) < .5f), sum[d][0], sum[d][1]);
        }
        for (int k = 8; k < 15; ++k) { Track& T = t[k]; T.bus.run ((int) T.e[FTYPE], hz (T.e[CUT]), T.e[RES], sr, sum[k][0], sum[k][1], n); fxs (k, sum[k][0], sum[k][1], n); out (k, sum[k][0], sum[k][1], n, T.e[MUTE] > .5f, sum[15][0], sum[15][1]); }
        Track& M = t[15]; float* L = sum[15][0]; float* R = sum[15][1]; M.bus.run ((int) M.e[FTYPE], hz (M.e[CUT]), M.e[RES], sr, L, R, n); fxs (15, L, R, n); out (15, L, R, n, false, nullptr, nullptr);
        const float mg = pr->g (MASTER) * pr->g (MASTER) * 1.78f; const float re = 1 - std::exp (-1 / (sr * .12f)); for (int i = 0; i < n; ++i) { float a = L[i] * mg, b = R[i] * mg; const float pk = std::max (std::abs (a), std::abs (b)) * limG; if (pk > .92f) limG += (.92f / (pk / limG) - limG) * .35f; else limG += (1 - limG) * re; a *= limG; b *= limG; oL[i] = softc (a); oR[i] = softc (b); }
    }
    static float softc (float x) { const float s = x < 0 ? -1.f : 1.f, q = std::abs (x); if (q < .85f) return x; return s * (.85f + .14f * std::tanh ((q - .85f) / .14f)); }
    void fxs (int k, float* L, float* R, int n) { Track& T = t[k]; for (int j = 0; j < 2; ++j) { const float* e = T.e + X1T + j * 4; T.fx[j].run ((int) e[0], e[1], e[2], e[3], L, R, n, cx); } }
    void arp (int k, int n)
    {
        Track& T = t[k]; const double per = arpDiv[(int) T.e[ARPR]] * 60 / cx.bpm * sr; if (T.e[ARP] < .5f) { T.nh = 0; return; }
        while (T.nh && T.arpT < n) { const int oc = (int) T.e[ARPO], tot = T.nh * oc, md = (int) T.e[ARP]; ++T.arpI; int ix; if (md == 4) ix = (int) (rng.next() % (uint32_t) tot); else if (md == 3 && tot > 2) { ix = T.arpI % (2 * tot - 2); if (ix >= tot) ix = 2 * tot - 2 - ix; } else ix = T.arpI % tot; if (md == 2) ix = tot - 1 - ix; int o[12]; for (int i = 0; i < T.nh; ++i) o[i] = i; if (md != 5) std::sort (o, o + T.nh, [&] (int a, int b) { return T.held[a].n < T.held[b].n; }); const auto& h = T.held[o[ix % T.nh]]; const int nt = h.n + 12 * (ix / T.nh); if (nt < 128) voice (k, nt, h.vel, per * .55, std::max (0.0, T.arpT)); T.arpT += per; } T.arpT -= n;
        for (int i = 0; i < T.nh; ++i) if (T.held[i].left >= 0) { T.held[i].left -= n; if (T.held[i].left <= 0) { for (int j = i; j < T.nh - 1; ++j) T.held[j] = T.held[j + 1]; --T.nh; --i; } }
    }
    float hostBpm = 120; double hostInc = 0; bool hostTempo = false;
    // Host-Position in Sechzehnteln am Blockanfang; kleine Abweichungen werden im Block ausgeglichen
    void hostSync (bool playing, double p, float bpm, int n) { hostBpm = bpm; const double inc = bpm / 60 * 4 / sr; if (playing) { if (! host || ! run || std::abs (p - pos) > .05) { host = true; run = true; restart = false; locate (p); hostInc = inc; } else hostInc = std::max (0.0, (p + inc * n - pos) / n); } else if (host) { host = false; run = false; allOff(); } }
    void process (float* L, float* R, int n) { while (n > 0) { const int m = std::min (n, CH); chunk (L, R, m); L += m; R += m; n -= m; } }
};
}
