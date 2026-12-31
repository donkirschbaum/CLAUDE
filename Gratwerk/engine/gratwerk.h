// Gratwerk – Klangkern. Ein Header, keine Abhängigkeiten.
// Pro Note und Oszillator wird eine Bahn über ein Höhenfeld abgetastet, im Spektrum bandbegrenzt
// und als überblendeter Einzelzyklus gespielt. So bleibt der Klang auch in hohen Lagen aliasarm.
#pragma once
#include "gw_math.h"
#include "gw_params.h"
#include "gw_terrain.h"

namespace gw {
constexpr int PARTS = 4, VPP = 8, BLK = 32, MAXTAB = 2048, NDST = 28, KEYN = 13;
constexpr float DIV_BEATS[12] = { 4, 2, 4.0f / 3, 1.5f, 1, 2.0f / 3, 0.75f, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f };

inline float normToVal (const ParamDef& d, float n)
{ n = clampf (n, 0, 1); if (d.curve == LOG) return d.mn * exp2v (n * log2v (d.mx / d.mn)); const float v = d.mn + n * (d.mx - d.mn); return d.curve == INT ? ffloor (v + 0.5f) : v; }
inline float valToNorm (const ParamDef& d, float v)
{ v = clampf (v, d.mn, d.mx); if (d.curve == LOG) return clampf (log2v (v / d.mn) / log2v (d.mx / d.mn), 0, 1); return (v - d.mn) / (d.mx - d.mn); }

struct Env { int st = 0; float v = 0;   // 0 aus, 1 Attack, 2 Decay/Sustain, 3 Release
    void on() { st = 1; } void off() { if (st) st = 3; }
    float run (float a, float d, float s, float r, float dt)
    {
        if (st == 1) { v += (1.25f - v) * (1 - expv (-dt * 1.61f / a)); if (v >= 1) { v = 1; st = 2; } }
        else if (st == 2) v += (s - v) * (1 - expv (-dt * 4.0f / d));
        else if (st == 3) { v += (-0.001f - v) * (1 - expv (-dt * 4.6f / r)); if (v <= 0.0002f) { v = 0; st = 0; } }
        return v;
    } };

struct Frame { float t[2][MAXTAB + 1]; int size = 1024; float key[2][KEYN]; float f0 = -1; };

struct Voice
{
    bool active = false, held = false, sus = false; int note = 60; float vel = 1, pitch = 60, target = 60, rnd = 0; uint32_t age = 0;
    float offT = -1; Env e[3]; float lp[3] = {}, lv[3] = {}, lv2[3] = {}; float spin[2] = {};
    float ph[2][7] = {}, sp1 = 0, sp2 = 0; Frame fr[2]; int cur = 0, cnt = 0; bool fresh = true; float xf = 1, xfInc = 0;
    float ic[2][2][2] = {}, gLast = 0.1f, ampL = 0, ampR = 0, lvl[2] = {}, xm = 0, pk[2][3] = {}, br[2] = {}, wl[2] = {};
};

struct Fx
{
    static constexpr int DL = 192000 * 2, ML = 8192, RL = 16384;
    float d[2][DL], m[2][ML], r[8][RL], pre[RL], sh[RL];
    int dw = 0, mw = 0, rw = 0; float dt = -1, dlp[2] = {}, mph = 0, ap[2][6] = {}, afb[2] = {}, rlp[8] = {}, rph = 0, shp = 0, shlp = 0, shhp = 0, hold[2] = {}, hc = 0, dc[2] = {}, dcx[2] = {};
    float sm[6] = {};
    void clear() { __builtin_memset ((void*) this, 0, sizeof (*this)); dt = -1; }
    static float rd (const float* b, int mask, int w, float del) { const float p = (float) (w & mask) - del + (float) (mask + 1); const int i = (int) p; const float f = p - i; return lerp (b[i & mask], b[(i + 1) & mask], f); }
    static float rdN (const float* b, int n, int w, float del) { float p = (float) w - del; if (p < 0) p += n; int i = (int) p; const float f = p - i; if (i >= n) i -= n; const int j = i + 1 >= n ? 0 : i + 1; return lerp (b[i], b[j], f); }

    void run (float* L, float* R, int n, const float* p, float sr, float bpm)
    {
        const float srk = fmin2 (sr, 192000.0f);
        const float tgt[6] = { p[FX_DRV], p[FX_BIT], p[MO_MIX], p[D_MIX], p[R_MIX], p[R_SHIM] };
        // 1) Verzerrung + Bitreduktion
        for (int i = 0; i < 6; ++i) sm[i] += (tgt[i] - sm[i]) * 0.15f;
        if (sm[0] > 0.001f) { const float g = 1 + sm[0] * sm[0] * 30, c = 1 / (1 + sm[0] * 1.6f), mix = fmin2 (1, sm[0] * 8);
            for (int i = 0; i < n; ++i) { L[i] = lerp (L[i], tanhv (L[i] * g + 0.12f * sm[0]) * c, mix); R[i] = lerp (R[i], tanhv (R[i] * g + 0.12f * sm[0]) * c, mix); } }
        if (sm[1] > 0.001f) { const float q = exp2v (14 - 11 * sm[1]), step = exp2v (sm[1] * 5) * srk / 48000, mix = fmin2 (1, sm[1] * 8);
            for (int i = 0; i < n; ++i) { hc += 1; if (hc >= step) { hc -= step; hold[0] = ffloor (L[i] * q + 0.5f) / q; hold[1] = ffloor (R[i] * q + 0.5f) / q; } L[i] = lerp (L[i], hold[0], mix); R[i] = lerp (R[i], hold[1], mix); } }
        for (int i = 0; i < n; ++i) { const float a = 1 - 30.0f / srk; float y = L[i] - dcx[0] + a * dc[0]; dcx[0] = L[i]; L[i] = dc[0] = y; y = R[i] - dcx[1] + a * dc[1]; dcx[1] = R[i]; R[i] = dc[1] = y; }
        // 2) Chorus / Flanger / Phaser
        { const int typ = (int) p[MO_TYP]; const float inc = p[MO_RATE] / sr, dep = p[MO_DEP], mix = sm[2]; const float ms = srk * 0.001f;
          for (int i = 0; i < n; ++i) {
            m[0][mw] = L[i]; m[1][mw] = R[i]; mph += inc; if (mph >= 1) mph -= 1;
            if (mix > 0.001f) {
              const float a = sinT (mph), b = sinT (mph + 0.25f); float wl, wr;
              if (typ == 0) { wl = 0.5f * (rd (m[0], ML - 1, mw, ms * (12 + 7 * dep * a)) + rd (m[1], ML - 1, mw, ms * (17 + 8 * dep * b))); wr = 0.5f * (rd (m[1], ML - 1, mw, ms * (13 - 7 * dep * a)) + rd (m[0], ML - 1, mw, ms * (19 - 8 * dep * b))); wl *= 1.3f; wr *= 1.3f; L[i] = L[i] * (1 - 0.5f * mix) + wl * mix * 0.7f; R[i] = R[i] * (1 - 0.5f * mix) + wr * mix * 0.7f; }
              else if (typ == 1) { wl = rd (m[0], ML - 1, mw, ms * (2.6f + 2.3f * dep * a)); wr = rd (m[1], ML - 1, mw, ms * (2.6f + 2.3f * dep * b)); m[0][mw] = L[i] + wl * 0.65f; m[1][mw] = R[i] + wr * 0.65f; L[i] = (L[i] + wl * mix) * (1 - 0.35f * mix); R[i] = (R[i] + wr * mix) * (1 - 0.35f * mix); }
              else { const float mr = typ == 3 ? sinT (mph + 0.5f) : a; float io[2] = { L[i], R[i] };
                for (int c = 0; c < 2; ++c) { const float md = c ? mr : a; const float f = 700 * exp2v (md * dep * 2.2f) / srk; const float g = clampf (PI * f, 0, 0.9f); const float k = (g - 1) / (g + 1); float x = io[c] + afb[c] * 0.5f;
                  for (int s = 0; s < 6; ++s) { const float y = k * x + ap[c][s]; ap[c][s] = x - k * y; x = y; } afb[c] = x; io[c] = (io[c] + x * mix) * (1 - 0.3f * mix); }
                L[i] = io[0]; R[i] = io[1]; }
            }
            mw = (mw + 1) & (ML - 1); } }
        // 3) Delay
        { const int sy = (int) p[D_SYNC]; float tm = sy ? DIV_BEATS[sy - 1] * 60 / bpm : p[D_TIME]; while (tm > 1.95f) tm *= 0.5f; const float want = clampf (tm * srk, 32, DL - 4); if (dt < 0) dt = want;
          const float lp = 0.08f + 0.9f * p[D_TONE] * p[D_TONE], fb = p[D_FB], mix = sm[3]; const bool pp = p[D_PP] > 0.5f; const float sl = 6.0f / srk;
          for (int i = 0; i < n; ++i) { dt += (want - dt) * sl; const float a = rdN (d[0], DL, dw, dt), b = rdN (d[1], DL, dw, dt); dlp[0] += (a - dlp[0]) * lp; dlp[1] += (b - dlp[1]) * lp;
            if (pp) { d[0][dw] = 0.5f * (L[i] + R[i]) + tanhv (dlp[1] * fb); d[1][dw] = dlp[0]; } else { d[0][dw] = L[i] + tanhv (dlp[0] * fb); d[1][dw] = R[i] + tanhv (dlp[1] * fb); }
            if (++dw >= DL) dw = 0; L[i] += dlp[0] * mix * 0.9f; R[i] += dlp[1] * mix * 0.9f; } }
        // 4) Hall: 8 Leitungen, Hadamard-Matrix, Oktav-Schimmer
        { static const float base[8] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.0531f, 0.0613f, 0.0677f, 0.0731f }; const float sz = (0.25f + 1.15f * p[R_SIZE]) * fmin2 (srk, 96000.0f); float len[8], g[8];
          for (int k = 0; k < 8; ++k) { len[k] = base[k] * sz; g[k] = exp2v (-9.9658f * len[k] / srk / p[R_DEC]); }
          const float damp = 1 - 0.92f * p[R_DAMP], pd = fmin2 (0.018f * srk, RL - 8.0f), mix = sm[4], shm = sm[5] * fmin2 (0.55f, (1 - g[3]) * 6.0f); const float win = 0.055f * fmin2 (srk, 96000.0f) * 2; const int M = RL - 1;
          if (mix > 0.0005f || tgt[4] > 0) for (int i = 0; i < n; ++i) {
            shp += 1.0f / win; if (shp >= 1) shp -= 1; const float s2 = shp < 0.5f ? shp + 0.5f : shp - 0.5f;
            // Verzögerung schrumpft um 1 Sample pro Sample -> eine Oktave höher
            const float w1 = 1 - fabsv (2 * shp - 1), w2 = 1 - w1; const float sh1 = rd (sh, M, rw, 2 + (1 - shp) * win) * w1 + rd (sh, M, rw, 2 + (1 - s2) * win) * w2;
            shlp += (sh1 - shhp - shlp) * 0.35f; shhp += (sh1 - shhp) * 0.03f;   // Hochpass: Gleichanteil bleibt beim Oktavieren stehen und würde sich aufschaukeln
            pre[rw] = 0.5f * (L[i] + R[i]); const float in = rd (pre, M, rw, pd) * 0.42f + shlp * shm; const float sd = (L[i] - R[i]) * 0.15f;
            rph += 0.37f / srk; if (rph >= 1) rph -= 1; float x[8];
            for (int k = 0; k < 8; ++k) { const float md = k < 2 ? sinT (rph + k * 0.37f) * 9 : 0; const float o = rd (r[k], M, rw, len[k] + md + 10); rlp[k] += (o - rlp[k]) * damp; x[k] = rlp[k] * g[k]; }
            const float oL = x[0] + x[2] - x[4] + x[6], oR = x[1] + x[3] - x[5] + x[7]; sh[rw] = tanhv (0.4f * (oL + oR));
            for (int s = 1; s < 8; s <<= 1) for (int k = 0; k < 8; ++k) if (! (k & s)) { const float a = x[k], b = x[k | s]; x[k] = a + b; x[k | s] = a - b; }
            for (int k = 0; k < 8; ++k) r[k][rw] = clampf (x[k] * 0.35355339f + in + (k & 1 ? -sd : sd), -8, 8) + 1e-18f;
            rw = (rw + 1) & M; const float dry = 1 - 0.45f * mix; L[i] = L[i] * dry + oL * mix * 0.95f; R[i] = R[i] * dry + oR * mix * 0.95f; } }
    }
};

struct Part
{
    float p[NP]; Voice v[VPP]; Fx fx; uint8_t hn[32], hv[32]; bool hd[32]; int nh = 0; bool sustain = false;
    float bend = 0, mod = 0, at = 0, lph[3] = {}; float last = 60; bool lastSet = false;
    float clk = 0; int step = 0; bool running = false; float seqMod = 0; int seqP = 0; int arpI = 0; float quiet = 0; bool asleep = true;
    float snap[2][KEYN] = {}; float snapOn = 0, level = 0; int curStep = -1;
};

struct Engine
{
    Tables* T; float sr = 48000, inv = 1.0f / 48000; Part part[PARTS]; float g[NG]; uint32_t age = 0; Rng rng; float re[2048], im[2048], nr[2048], ni[2048]; float limG = 1;

    void init (Tables* t, float rate)
    {
        T = t; T->init(); sr = rate; inv = 1 / rate; rng.s = 0x1234567;
        for (int i = 0; i < NG; ++i) g[i] = GLOBALS[i].def;
        for (int k = 0; k < PARTS; ++k) { for (int i = 0; i < NP; ++i) part[k].p[i] = PARAMS[i].def; part[k].p[ON] = k == 0; }
        reset();
    }
    void reset()
    {
        limG = 1;
        for (auto& q : part) { q.fx.clear(); q.nh = 0; q.running = false; q.sustain = false; q.asleep = true; q.quiet = 0; q.seqMod = 0; q.seqP = 0; q.bend = q.mod = q.at = 0; q.lastSet = false; q.curStep = -1; q.level = 0; q.snapOn = 0; for (int i = 0; i < 3; ++i) q.lph[i] = 0;
            for (auto& v : q.v) { v.active = v.held = v.sus = false; v.offT = -1; v.ampL = v.ampR = 0; for (auto& e : v.e) { e.st = 0; e.v = 0; } } }
    }
    void setParam (int k, int i, float val) { if (k >= 0 && k < PARTS && i >= 0 && i < NP) { val = clampf (val, PARAMS[i].mn, PARAMS[i].mx); if (part[k].p[i] == val) return; part[k].p[i] = val; if (i == C_HOLD && val < 0.5f) releaseLatched (part[k]); if (i == ON && val < 0.5f) allOff (part[k]); if (i == VMODE || i == A_MODE || i == Q_ON) allOff (part[k]); } }
    void setGlobal (int i, float val) { if (i >= 0 && i < NG) g[i] = clampf (val, GLOBALS[i].mn, GLOBALS[i].mx); }

    static bool clocked (const Part& q) { return q.p[A_MODE] > 0.5f || q.p[Q_ON] > 0.5f; }
    void allOff (Part& q) { q.nh = 0; q.running = false; q.curStep = -1; q.sustain = false; for (auto& v : q.v) { v.held = v.sus = false; v.offT = -1; for (auto& e : v.e) e.off(); } }
    void panic() { for (auto& q : part) allOff (q); }
    void releaseLatched (Part& q) { int j = 0; for (int i = 0; i < q.nh; ++i) if (q.hd[i]) { q.hn[j] = q.hn[i]; q.hv[j] = q.hv[i]; q.hd[j++] = true; } q.nh = j; if (! j) { q.running = false; q.curStep = -1; } }

    void removeHeld (Part& q, int i) { for (; i < q.nh - 1; ++i) { q.hn[i] = q.hn[i + 1]; q.hv[i] = q.hv[i + 1]; q.hd[i] = q.hd[i + 1]; } --q.nh; }
    void noteOn (int ch, int note, float vel)
    {
        if (vel <= 0) { noteOff (ch, note); return; }
        for (auto& q : part) {
            const int pc = (int) q.p[CHAN]; if (q.p[ON] < 0.5f || (ch && pc && pc != ch) || note < q.p[KLO] || note > q.p[KHI]) continue;
            const bool ck = clocked (q);
            if (ck && q.p[C_HOLD] > 0.5f) { bool any = false; for (int i = 0; i < q.nh; ++i) any |= q.hd[i]; if (! any) q.nh = 0; }
            for (int i = 0; i < q.nh; ++i) if (q.hn[i] == note) { removeHeld (q, i); break; }
            if (q.nh == 32) removeHeld (q, 0);
            q.hn[q.nh] = (uint8_t) note; q.hv[q.nh] = (uint8_t) (vel * 127); q.hd[q.nh++] = true;
            if (ck) { if (! q.running) { q.running = true; q.clk = 0; q.step = 0; q.arpI = 0; } } else start (q, note, vel, -1);
        }
    }
    void noteOff (int, int note)
    {
        for (auto& q : part) {
            const bool ck = clocked (q); bool had = false;
            for (int i = 0; i < q.nh; ++i) if (q.hn[i] == note) { had = true; if (ck && (q.p[C_HOLD] > 0.5f || q.sustain)) q.hd[i] = false; else removeHeld (q, i); break; }
            if (ck) { if (! q.nh) { q.running = false; q.curStep = -1; } continue; }
            if (q.p[VMODE] > 0.5f && had && q.nh) { if (q.v[0].held && q.v[0].note == note) { const int b = q.hn[q.nh - 1]; q.v[0].note = b; q.v[0].target = (float) b; if (q.p[VMODE] < 1.5f) for (auto& e : q.v[0].e) e.on(); } continue; }
            for (auto& v : q.v) if (v.held && v.note == note) { if (q.sustain) v.sus = true; else { v.held = false; for (auto& e : v.e) e.off(); } }
        }
    }
    void control (int ch, int type, float val)   // 0 Pitchbend −1..1, 1 Modrad, 2 Aftertouch, 3 Haltepedal
    {
        for (auto& q : part) { const int pc = (int) q.p[CHAN]; if (ch && pc && pc != ch) continue;
            if (type == 0) q.bend = val; else if (type == 1) q.mod = val; else if (type == 2) q.at = val;
            else if (type == 3) { q.sustain = val > 0.5f; if (! q.sustain) { for (auto& v : q.v) if (v.sus) { v.sus = v.held = false; for (auto& e : v.e) e.off(); } if (clocked (q) && q.p[C_HOLD] < 0.5f) releaseLatched (q); } } }
    }
    void start (Part& q, int note, float vel, float gateSec)
    {
        const bool mono = q.p[VMODE] > 0.5f; Voice* b = nullptr; q.asleep = false; q.quiet = 0;
        if (mono) b = &q.v[0];
        else { for (auto& v : q.v) if (v.active && v.note == note && ! v.held) b = &v;
               if (! b) for (auto& v : q.v) if (! v.active) { b = &v; break; }
               if (! b) for (auto& v : q.v) if (! v.held && (! b || v.age < b->age)) b = &v;
               if (! b) { b = &q.v[0]; for (auto& v : q.v) if (v.age < b->age) b = &v; } }
        Voice& v = *b; const bool legato = q.p[VMODE] > 1.5f && v.active && v.held; const bool was = v.active;
        v.note = note; v.target = (float) note; v.vel = vel; v.age = ++age; v.held = true; v.sus = false; v.offT = gateSec; v.active = true;
        if (! was) { v.fresh = true; v.cnt = 0; v.ampL = v.ampR = 0; v.gLast = -1; v.xm = 0; for (int o = 0; o < 2; ++o) { v.spin[o] = 0; v.lvl[o] = -1; for (int u = 0; u < 7; ++u) v.ph[o][u] = u ? rng.uni() : 0; } v.sp1 = v.sp2 = 0; __builtin_memset (v.ic, 0, sizeof (v.ic)); for (auto& e : v.e) { e.v = 0; e.st = 0; } }
        v.pitch = (q.lastSet && q.p[GLIDE] > 0.001f) ? (was && mono ? v.pitch : q.last) : v.target; q.last = v.target; q.lastSet = true;
        if (! legato) { v.rnd = rng.bi(); for (auto& e : v.e) e.on(); for (int i = 0; i < 3; ++i) { const float* l = q.p + L1 + 4 * i; if (l[3] > 0.5f || ! was) { v.lp[i] = l[3] > 0.5f ? 0 : q.lph[i]; v.lv[i] = rng.bi(); v.lv2[i] = rng.bi(); } } }
    }
    static float lfoVal (int sh, float ph, float a, float b)
    { switch (sh) { case 0: return sinT (ph); case 1: return Tables::tri (ph); case 2: return 2 * ph - 1; case 3: return 1 - 2 * ph; case 4: return ph < 0.5f ? 1.0f : -1.0f; case 5: return b; default: return lerp (a, b, smooth (ph)); } }

    void fft (float* a, float* b, int n)   // vorwärts, in-place
    {
        for (int i = 1, j = 0; i < n; ++i) { int bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { float t = a[i]; a[i] = a[j]; a[j] = t; t = b[i]; b[i] = b[j]; b[j] = t; } }
        for (int len = 2; len <= n; len <<= 1) { const int h = len / 2, st = 2048 / len; const float* tw = T->tw;
            for (int k = 0; k < h; ++k) { const float wr = tw[2 * k * st], wi = -tw[2 * k * st + 1];
                for (int i = k; i < n; i += len) { const float xr = a[i + h] * wr - b[i + h] * wi, xi = a[i + h] * wi + b[i + h] * wr; a[i + h] = a[i] - xr; b[i + h] = b[i] - xi; a[i] += xr; b[i] += xi; } } }
    }
    void scan (const float* k, float* out, int n)
    {
        const int ta = (int) k[0], tb = (int) k[1], pa = (int) k[3], pb = (int) k[4]; const float tm = k[2], pm = k[5], sz = k[6], cx = k[7], cy = k[8], c = cosT (k[9]) * sz, s = sinT (k[9]) * sz, sy = k[10], w = k[12];
        const float mid = clampf (0.5f + 0.46f * k[11], 0.02f, 0.98f); const float* ax = T->px[pa]; const float* ay = T->py[pa]; const float* bx = T->px[pb]; const float* by = T->py[pb];
        for (int i = 0; i < n; ++i) {
            float t = (float) i / n; const float t0 = t; t = t < mid ? 0.5f * t / mid : 0.5f + 0.5f * (t - mid) / (1 - mid); t *= sy; t -= ffloor (t);
            const float f = t * PN; int j = (int) f; if (j >= PN) j = PN - 1; const float u = f - j;
            float x = lerp (ax[j], ax[j + 1], u), y = lerp (ay[j], ay[j + 1], u);
            if (pm > 0.0005f) { x = lerp (x, lerp (bx[j], bx[j + 1], u), pm); y = lerp (y, lerp (by[j], by[j + 1], u), pm); }
            const float X = cx + x * c - y * s, Y = cy + x * s + y * c;
            float h = tm < 0.9995f ? T->at (ta, X, Y) : 0; if (tm > 0.0005f) h = lerp (h, T->at (tb, X, Y), tm);
            if (w > 0) { const float q = sinT (t0 * 0.5f); h *= 1 - w + w * q * q; }
            out[i] = h; }
    }
    void makeFrame (Voice& v, float key[2][KEYN], float f0, const bool* use)
    {
        Frame& c = v.fr[v.cur];
        if (! v.fresh) { bool same = fabsv (f0 - c.f0) < 0.004f * f0; for (int o = 0; o < 2 && same; ++o) if (use[o]) for (int i = 0; i < KEYN; ++i) if (key[o][i] != c.key[o][i]) { same = false; break; } if (same) { v.xf = 1; v.xfInc = 0; return; } }
        const int n = f0 < 92 ? 1024 : 512, m = 2 * n; Frame& d = v.fr[v.cur ^ 1];
        for (int o = 0; o < 2; ++o) { float* dst = o ? im : re; if (use[o]) scan (key[o], dst, n); else for (int i = 0; i < n; ++i) dst[i] = 0; for (int i = 0; i < KEYN; ++i) d.key[o][i] = key[o][i]; }
        fft (re, im, n);
        const float kf = fmin2 (0.46f * sr / f0, n / 2 - 1.0f); const int kmax = (int) kf; float pw[2] = { 1e-9f, 1e-9f };
        for (int i = 0; i < m; ++i) nr[i] = ni[i] = 0;
        const int k0 = (int) (kmax * 0.8f);
        for (int k = 1; k <= kmax; ++k) { const float ar = 0.5f * (re[k] + re[n - k]), ai = 0.5f * (im[k] - im[n - k]), br = 0.5f * (im[k] + im[n - k]), bi = 0.5f * (re[n - k] - re[k]);
            const float w = k > k0 ? 1 - 0.8f * (float) (k - k0) / (float) (kmax - k0 + 1) : 1; pw[0] += (ar * ar + ai * ai) * w * w; pw[1] += (br * br + bi * bi) * w * w;
            nr[k] = ar * w; ni[k] = ai * w; nr[m - k] = br * w; ni[m - k] = bi * w; }
        const float ga = 0.32f / fmax2 (fsqrt (2 * pw[0]) / n, 0.03f) / n, gb = 0.32f / fmax2 (fsqrt (2 * pw[1]) / n, 0.03f) / n;
        for (int k = 1; k <= kmax; ++k) { const float ar = nr[k] * ga, ai = ni[k] * ga, br = nr[m - k] * gb, bi = ni[m - k] * gb;   // Z = A + iB; inverse über konjugierte FFT
            nr[k] = ar - bi; ni[k] = -(ai + br); nr[m - k] = ar + bi; ni[m - k] = -(-ai + br); }
        fft (nr, ni, m);
        for (int i = 0; i < m; ++i) { d.t[0][i] = nr[i]; d.t[1][i] = -ni[i]; } d.t[0][m] = d.t[0][0]; d.t[1][m] = d.t[1][0]; d.size = m; d.f0 = f0;
        v.cur ^= 1; if (v.fresh) { v.fresh = false; v.xf = 1; v.xfInc = 0; } else { v.xf = 0; v.xfInc = 1.0f / (8 * BLK); }
    }
    static inline float rt (const float* t, int size, float ph) { const float f = ph * size; const int i = (int) f; return t[i & (size - 1)] + (t[(i & (size - 1)) + 1] - t[i & (size - 1)]) * (f - i); }

    void voiceBlock (Part& q, Voice& v, float* L, float* R, int n, bool snap)
    {
        const float* p = q.p; const float dt = n * inv; float M[NDST] = {}, S[15];
        if (v.offT >= 0) { v.offT -= dt; if (v.offT < 0) { v.offT = -1; v.held = false; for (auto& e : v.e) e.off(); } }
        const float a1 = v.e[0].run (p[E1_A], p[E1_A + 1], p[E1_A + 2], p[E1_A + 3], dt); if (! v.e[0].st && v.ampL + v.ampR < 1e-5f) { v.active = false; v.held = false; return; }
        const float a2 = v.e[1].run (p[E2_A], p[E2_A + 1], p[E2_A + 2], p[E2_A + 3], dt), a3 = v.e[2].run (p[E3_A], p[E3_A + 1], p[E3_A + 2], p[E3_A + 3], dt);
        S[0] = 0; S[1] = a2; S[2] = a3; S[6] = v.vel; S[7] = (v.target - 60) / 48; S[8] = q.mod; S[9] = q.at; S[10] = v.rnd; S[11] = q.seqMod; S[12] = p[MAC1]; S[13] = p[MAC2]; S[14] = a1;
        for (int i = 0; i < 3; ++i) { const float* l = p + L1 + 4 * i; const int sy = (int) l[2]; const float rate = sy == 0 ? l[1] : g[1] / 60 / (sy < 4 ? (float) (64 >> sy) : DIV_BEATS[sy - 4]);
            S[3 + i] = lfoVal ((int) l[0], v.lp[i], v.lv[i], v.lv2[i]); v.lp[i] += rate * dt; if (v.lp[i] >= 1) { v.lp[i] -= ffloor (v.lp[i]); v.lv[i] = v.lv2[i]; v.lv2[i] = rng.bi(); } }
        for (int i = 0; i < 8; ++i) { const float* m = p + M1 + 3 * i; if (m[2] != 0) M[(int) m[1]] += S[(int) m[0]] * m[2]; }
        if (p[GLIDE] > 0.001f) v.pitch += (v.target - v.pitch) * (1 - expv (-dt * 4.0f / p[GLIDE])); else v.pitch = v.target;
        const float pit = v.pitch + p[TRANS] + q.bend * p[BEND] + M[1] * 24;
        float key[2][KEYN], f0[2]; bool use[2];
        for (int o = 0; o < 2; ++o) { const float* c = p + 18 * o; const float* m = M + 2 + 9 * o; v.spin[o] += c[O1_SPIN] * fabsv (c[O1_SPIN]) * dt; v.spin[o] -= ffloor (v.spin[o]);
            key[o][0] = c[0]; key[o][1] = c[1]; key[o][2] = clampf (c[2] + m[0], 0, 1); key[o][3] = c[3]; key[o][4] = c[4]; key[o][5] = clampf (c[5] + m[1], 0, 1); key[o][6] = clampf (c[6] + m[2], 0.01f, 2); key[o][7] = c[7] + m[3]; key[o][8] = c[8] + m[4];
            key[o][9] = frac (c[9] + v.spin[o] + m[5]); key[o][10] = clampf (c[O1_SYNC] + m[6] * 7, 1, 12); key[o][11] = clampf (c[O1_PD] + m[7], -1, 1); key[o][12] = c[O1_WIN];
            const float nt = pit + c[O1_OCT] * 12 + c[O1_SEMI] + c[O1_FINE] * 0.01f; f0[o] = fmin2 (g[2] * exp2v ((nt - 69) / 12), 0.45f * sr); }
        const float l1 = clampf (p[O1_LVL] + M[10], 0, 1), l2 = clampf (p[18 + O1_LVL] + M[19], 0, 1), xm = clampf (p[XMOD] + M[20], 0, 1), rg = clampf (p[RING] + M[21], 0, 1), nl = clampf (p[NLVL] + M[22], 0, 1);
        use[0] = l1 > 0 || rg > 0 || p[O1_LVL] > 0; use[1] = l2 > 0 || rg > 0 || xm > 0 || p[18 + O1_LVL] > 0;
        const int U = (int) p[UNI]; const float det = clampf (p[UDET] + M[27], 0, 1); const float dc = det * det * 0.9f + det * 0.1f;
        if (v.cnt <= 0) { makeFrame (v, key, fmax2 (f0[0], f0[1]) * (1 + dc * 0.06f), use); v.cnt = v.xfInc == 0 && v.age % 8 ? 4 + (int) (v.age % 5) : 8; } --v.cnt;
        if (snap) for (int o = 0; o < 2; ++o) for (int i = 0; i < KEYN; ++i) q.snap[o][i] = key[o][i];
        float inc[2][7], pL[7], pR[7]; const float un = 1 / fsqrt ((float) U);
        for (int u = 0; u < U; ++u) { const float d = U > 1 ? 2.0f * u / (U - 1) - 1 : 0; const float r = exp2v (d * dc / 12); inc[0][u] = f0[0] * r * inv; inc[1][u] = f0[1] * exp2v (-d * dc * 0.93f / 12) * inv; const float w = d * p[USPR] * (u & 1 ? -1.0f : 1.0f); pL[u] = un * fsqrt (0.5f * (1 - w) ) * 1.41421f; pR[u] = un * fsqrt (0.5f * (1 + w)) * 1.41421f; }
        const Frame& A = v.fr[v.cur ^ 1]; const Frame& B = v.fr[v.cur];
        const float sub = g[2] * exp2v ((pit - 81) / 12) * inv; const int nt = (int) p[NTYP];
        if (v.lvl[0] < 0) { v.lvl[0] = l1; v.lvl[1] = l2; v.xm = xm; } const float dn = 1.0f / n; const float il1 = (l1 - v.lvl[0]) * dn, il2 = (l2 - v.lvl[1]) * dn, ixm = (xm - v.xm) * dn;
        // Filter
        const int ft = (int) p[F_TYP]; const float fc = clampf (p[F_CUT] * exp2v (p[F_ENV] * a2 * 7 + p[F_KEY] * (v.pitch - 60) / 12 + M[23] * 6), 16, fmin2 (0.45f * sr, 21000)); const float wa = fc * inv * 0.5f; const float gT = sinT (wa) / cosT (wa); if (v.gLast < 0) v.gLast = gT; const float ig = (gT - v.gLast) * dn;
        const float res = clampf (p[F_RES] + M[24], 0, 1); const float k2 = 2 - 1.96f * fsqrt (res) * (0.6f + 0.4f * res), k1 = ft == 0 || ft == 4 ? 1.8f - 0.5f * res : k2; const float dr = 1 + p[F_DRV] * p[F_DRV] * 9, drc = 1 / fsqrt (dr); const bool two = ft == 0 || ft == 3 || ft == 4;
        const float bg = ft == 2 || ft == 3 ? 0.5f + 0.5f * k2 : 1 - 0.35f * res;
        const float vg = lerp (1, v.vel * v.vel * 0.7f + v.vel * 0.3f, p[VELO]) * a1 * clampf (1 + M[25], 0, 2); const float pn = clampf (M[26], -1, 1); const float tL = vg * fsqrt (0.5f * (1 - pn)) * 1.41421f, tR = vg * fsqrt (0.5f * (1 + pn)) * 1.41421f; const float iL = (tL - v.ampL) * dn, iR = (tR - v.ampR) * dn;
        const float s1 = p[SUB1] * 0.42f, s2 = p[SUB2] * 0.42f;
        for (int i = 0; i < n; ++i) {
            float x[2] = { 0, 0 }; v.lvl[0] += il1; v.lvl[1] += il2; v.xm += ixm; v.gLast += ig; v.ampL += iL; v.ampR += iR; const float xf = v.xf; if (v.xf < 1) v.xf = fmin2 (1, v.xf + v.xfInc);
            for (int u = 0; u < U; ++u) {
                float o2 = 0, o1 = 0;
                if (use[1]) { float& ph = v.ph[1][u]; o2 = rt (B.t[1], B.size, ph); if (xf < 1) o2 = lerp (rt (A.t[1], A.size, ph), o2, xf); ph += inc[1][u]; if (ph >= 1) ph -= 1; }
                if (use[0]) { float& ph = v.ph[0][u]; float q1 = ph; if (v.xm > 0) { q1 += o2 * v.xm * v.xm * 1.6f; q1 -= ffloor (q1); if (q1 >= 1) q1 = 0; } o1 = rt (B.t[0], B.size, q1); if (xf < 1) o1 = lerp (rt (A.t[0], A.size, q1), o1, xf); ph += inc[0][u]; if (ph >= 1) ph -= 1; }
                const float s = o1 * v.lvl[0] + o2 * v.lvl[1] + (rg > 0 ? o1 * o2 * rg * 2.4f : 0); x[0] += s * pL[u]; x[1] += s * pR[u]; }
            if (s1 + s2 > 0) { v.sp1 += sub; if (v.sp1 >= 1) v.sp1 -= 1; v.sp2 += sub * 0.5f; if (v.sp2 >= 1) v.sp2 -= 1; const float s = sinT (v.sp1) * s1 + tanhv (1.8f * sinT (v.sp2)) * s2; x[0] += s; x[1] += s; }
            if (nl > 0) for (int c = 0; c < 2; ++c) { const float w = rng.bi(); float o; if (nt == 0) o = w * 0.4f; else if (nt == 3) { v.br[c] = v.br[c] * 0.985f + w * 0.12f; o = v.br[c] * 0.8f; }
                else { float* k = v.pk[c]; k[0] = 0.99765f * k[0] + w * 0.0990460f; k[1] = 0.963f * k[1] + w * 0.2965164f; k[2] = 0.57f * k[2] + w * 1.0526913f; const float pkv = (k[0] + k[1] + k[2] + w * 0.1848f) * 0.16f; if (nt == 1) o = pkv; else { o = (w - v.wl[c]) * 0.3f; v.wl[c] = w; } } x[c] += o * nl; }
            const float gg = v.gLast, d1 = 1 / (1 + gg * (gg + k1)), d2 = 1 / (1 + gg * (gg + k2));
            for (int c = 0; c < 2; ++c) { float s = tanhv (x[c] * dr) * drc + 1e-18f; auto& a = v.ic[c][0]; auto& b = v.ic[c][1];
                float hp, bp, lp;
                #define GW_SVF(z,k,d) { hp = (s - (gg + k) * z[0] - z[1]) * d; bp = gg * hp + z[0]; z[0] = gg * hp + bp; lp = gg * bp + z[1]; z[1] = gg * bp + lp; }
                if (two) { GW_SVF (a, k1, d1); s = ft == 0 ? lp : ft == 3 ? bp * k1 * 1.2f : hp; }
                GW_SVF (b, k2, d2); a[0] = clampf (a[0], -12, 12); b[0] = 6 * tanhv (b[0] * 0.1666667f);
                const float y = (ft < 2 ? lp : ft < 4 ? bp : ft == 4 ? hp : hp + lp) * bg;
                (c ? R : L)[i] += y * (c ? v.ampR : v.ampL); }
        }
    }
    static uint32_t rnd32 (uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    void tick (Part& q)
    {
        const float* p = q.p; const float beat = DIV_BEATS[(int) p[C_RATE]] * 60 / g[1]; const float sw = p[C_SWING] * 0.5f; const float len = beat * (q.step & 1 ? 1 - sw : 1 + sw); q.clk += len;
        const bool sq = p[Q_ON] > 0.5f; const int si = q.step % (int) p[Q_LEN]; bool rest = false; q.curStep = si; if (sq) { const int sp = (int) p[S1 + 2 * si]; rest = sp < -24; if (! rest) q.seqP = sp; q.seqMod = p[S1 + 2 * si + 1]; } else { q.seqP = 0; q.seqMod = 0; }
        ++q.step; if (rest || ! q.nh) return; const float gate = fmax2 (0.01f, len * p[C_GATE] * (p[C_GATE] > 0.99f ? 1.02f : 1));
        const int am = (int) p[A_MODE]; const int N = q.nh;
        if (am == 0 || am == 6) { for (int i = 0; i < N; ++i) start (q, clampN (q.hn[i] + q.seqP), q.hv[i] / 127.0f, gate); return; }
        int ix[32]; for (int i = 0; i < N; ++i) ix[i] = i; if (am != 5) for (int i = 1; i < N; ++i) for (int j = i; j > 0 && q.hn[ix[j]] < q.hn[ix[j - 1]]; --j) { const int t = ix[j]; ix[j] = ix[j - 1]; ix[j - 1] = t; }
        const int tot = N * (int) p[A_OCT]; int k; if (am == 4) k = (int) (rnd32 (rng.s) % (uint32_t) tot); else if (am == 2) k = tot - 1 - q.arpI % tot; else if (am == 3 && tot > 1) { const int c = q.arpI % (2 * tot - 2); k = c < tot ? c : 2 * tot - 2 - c; } else k = q.arpI % tot; ++q.arpI;
        start (q, clampN (q.hn[ix[k % N]] + 12 * (k / N) + q.seqP), q.hv[ix[k % N]] / 127.0f, gate);
    }
    static int clampN (int n) { while (n > 127) n -= 12; while (n < 0) n += 12; return n; }

    void render (float* L, float* R, int total)
    {
        float bl[BLK], br[BLK];
        for (int pos = 0; pos < total; ) {
            const int n = total - pos < BLK ? total - pos : BLK; float* oL = L + pos; float* oR = R + pos; for (int i = 0; i < n; ++i) oL[i] = oR[i] = 0;
            for (auto& q : part) {
                const float dt = n * inv; for (int i = 0; i < 3; ++i) { const float* l = q.p + L1 + 4 * i; const int sy = (int) l[2]; q.lph[i] = frac (q.lph[i] + dt * (sy == 0 ? l[1] : g[1] / 60 / (sy < 4 ? (float) (64 >> sy) : DIV_BEATS[sy - 4]))); }
                if (q.running) { if (! clocked (q)) q.running = false; else { while (q.clk <= 0) tick (q); q.clk -= dt; } }
                if (q.asleep) { q.level = 0; q.snapOn = 0; continue; }
                for (int i = 0; i < n; ++i) bl[i] = br[i] = 0;
                Voice* nv = nullptr; for (auto& v : q.v) if (v.active && (! nv || v.age > nv->age)) nv = &v;
                for (auto& v : q.v) if (v.active) voiceBlock (q, v, bl, br, n, &v == nv);
                q.snapOn = nv ? 1.0f : 0.0f; q.fx.run (bl, br, n, q.p, sr, g[1]);
                float pk = 0; const float gl = q.p[VOL] * fsqrt (0.5f * (1 - q.p[PAN])) * 1.41421f, gr = q.p[VOL] * fsqrt (0.5f * (1 + q.p[PAN])) * 1.41421f;
                for (int i = 0; i < n; ++i) { oL[i] += bl[i] * gl; oR[i] += br[i] * gr; pk = fmax2 (pk, fmax2 (fabsv (bl[i]), fabsv (br[i]))); }
                q.level = fmax2 (pk, q.level * 0.99f); if (! nv && pk < 3e-5f) { q.quiet += dt; if (q.quiet > 2.2f) { q.asleep = true; } } else q.quiet = 0;
            }
            // Gesamtpegel mit sanftem Begrenzer
            float pk = 0; for (int i = 0; i < n; ++i) { oL[i] *= g[0]; oR[i] *= g[0]; pk = fmax2 (pk, fmax2 (fabsv (oL[i]), fabsv (oR[i]))); }
            const float want = pk > 0.85f ? 0.85f / pk : 1; const float s = limG; limG = want < limG ? want : limG + (want - limG) * fmin2 (1, n * inv * 6);
            for (int i = 0; i < n; ++i) { const float a = lerp (s, limG, (i + 1.0f) / n); oL[i] = clampf (oL[i] * a, -0.99f, 0.99f); oR[i] = clampf (oR[i] * a, -0.99f, 0.99f); }
            pos += n;
        }
    }
};
}
