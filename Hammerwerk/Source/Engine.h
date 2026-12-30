#pragma once
// HAMMERWERK - Klangkern (C++17, ohne JUCE). Dieselbe Datei laeuft im Plugin und als WebAssembly im Browser.
#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include "Params.h"
#include "Samples.h"
namespace hw {
constexpr int Tick = 16, MaxSteps = 64, MaxLocks = 768, NumPat = 16;
inline float fsin (float c) { c -= std::floor (c + .5f); const float y = c * (8.f - 16.f * std::abs (c)); return y * (.775f + .225f * std::abs (y)); }   // Phase in Umdrehungen
inline float clampf (float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float semi (float s) { return std::exp2 (s / 12.f); }
inline float expr (float a, float b, float x) { return a * std::pow (b / a, x); }

// Schritt: 2 Bit Art (0 leer, 1 Trig, 2 nur Lock), 7 Anschlag, 6 Note (+32), 5 Bedingung, 3 Retrig, 2 Retrig-Verlauf, 6 Mikro-Timing (+32), 1 Slide
struct Step { int kind = 0, vel = 100, note = 0, cond = 0, rtg = 0, curve = 0, micro = 0; bool slide = false; };
inline Step unpack (uint32_t x) { Step s; s.kind = (int) (x & 3); s.vel = (int) (x >> 2 & 127); s.note = (int) (x >> 9 & 63) - 32; s.cond = (int) (x >> 15 & 31); s.rtg = (int) (x >> 20 & 7); s.curve = (int) (x >> 23 & 3); s.micro = (int) (x >> 25 & 63) - 32; s.slide = (x >> 31) != 0; return s; }
inline uint32_t pack (const Step& s) { return (uint32_t) s.kind | (uint32_t) s.vel << 2 | (uint32_t) (s.note + 32) << 9 | (uint32_t) s.cond << 15 | (uint32_t) s.rtg << 20 | (uint32_t) s.curve << 23 | (uint32_t) (s.micro + 32) << 25 | (s.slide ? 0x80000000u : 0u); }
struct Lock { uint16_t loc = 0, par = 0; float val = 0; };          // loc = Spur * 64 + Schritt, Spur 12 = FX
struct Pattern
{
    uint32_t st[13][MaxSteps] {}; uint8_t len[13], spd[13]; int mlen = 0, nl = 0; Lock lk[MaxLocks];
    Pattern() { for (int i = 0; i < 13; ++i) { len[i] = 16; spd[i] = 4; } }
    int length() const { if (mlen) return mlen; static const double q[7] = { .125, .25, .5, .75, 1, 1.5, 2 }; double m = 16; bool any = false; for (int t = 0; t < 13; ++t) { bool u = false; for (int i = 0; i < len[t]; ++i) u = u || (st[t][i] & 3); if (u) { m = any ? std::max (m, len[t] / q[spd[t]]) : len[t] / q[spd[t]]; any = true; } } return std::max (1, (int) std::lround (m)); }
};
struct MacroSlot { int par = -1; float val = 0; };
struct Perform { MacroSlot scene[12][24], perf[12][24]; };

struct Svf
{
    float l = 0, b = 0, g = .1f, k = 1, a1 = 1, a2 = 0, a3 = 0;
    void set (float f, float q, float sr) { g = std::tan (3.14159265f * clampf (f, 10, sr * .46f) / sr); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void run (float x, float& lo, float& bp, float& hi) { const float v3 = x - l, v1 = a1 * b + a2 * v3, v2 = l + a2 * b + a3 * v3; b = 2 * v1 - b; l = 2 * v2 - l; lo = v2; bp = v1; hi = x - k * v1 - v2; }
    float bp (float x) { float lo, bn, hi; run (x, lo, bn, hi); return bn * k; }
    float hp (float x) { float lo, bn, hi; run (x, lo, bn, hi); return hi; }
    float lp (float x) { float lo, bn, hi; run (x, lo, bn, hi); return lo; }
    void clear() { l = b = 0; }
};
struct Rng { uint32_t s = 22222; float n() { s = s * 1664525u + 1013904223u; return (float) (int32_t) s * (1.f / 2147483648.f); } float u() { return n() * .5f + .5f; } };

struct Voice
{
    float v[NT] {}, was[NT] {}, lockVal[NT] {}; bool locked[NT] {};
    Rng r; Svf f1, f2, f3, flt; float ph[8] {}, e[4] {}, amp = 0, t = 0, sr = 48000, vel = 1, note = 0, drift = 0, fbk = 0, hold = 0, lp = 0, last = 0, tail = 0, dcx = 0, dcy = 0, adx = 0, adF = 0, one = 0;
    float slidePos = 1, slideInc = 0, noteFrom = 0; bool on = false, synOn = false, smpOn = false, killed = false; float kill = 1; double sp = 0; SampleRef user; const Sample* cur = nullptr;
    float lfoPh = 0, lfoFade = 0, lfoHold = 0, lfoVal = 0, lfoDrift = 0; float aenv = 0, astage = 0, fenv = 0, ft = 0; float out = 0, level = 0; float shn = 0, shc = 0; int mach = 0; float gate = 0;
    struct Co { float f = 100, k0 = 1, k1 = 1, k2 = 1, k3 = 1, a = 0, b = 0, c = 0, d = 0, e = 0, x = 0, y = 0, z = 0; } c;
    float drvG = 1, drvC = 1, bitQ = 0, bitR = 1, sInc = 0, glide = 0; int ftype = 0; float lpK = 0, dk = 0, ak = 1, pl = 1, pr = 1;
    static float dk60 (float sec, float sr) { return std::exp (-6.9078f / (std::max (.0005f, sec) * sr)); }

    void trigger (float velocity, float n, bool slide, float slideSec, bool lfoTrig)
    {
        tail = last; noteFrom = note; note = n; slidePos = slide ? 0.f : 1.f; slideInc = slide ? Tick / (slideSec * sr) : 0;
        if (slide) std::memcpy (was, v, sizeof v);
        vel = velocity; t = 0; on = true; killed = false; kill = 1; drift = r.n() * .025f; synOn = true; smpOn = true;
        std::fill (std::begin (ph), std::end (ph), 0.f); e[0] = e[1] = e[2] = e[3] = 1; amp = 1; fbk = 0; lp = 0; hold = 0; f1.clear(); f2.clear(); f3.clear(); shc = 1; gate = 0;
        aenv = 0; astage = 0; fenv = 0; ft = 0; sp = -1; fresh = true;
        lfoNew = lfoTrig;
    }
    bool fresh = false, lfoNew = false;
    float lfoWave (float p) { p -= std::floor (p); switch ((int) v[LWV]) { case 0: return fsin (p); case 1: return 1 - 4 * std::abs (p - .5f); case 2: return 1 - 2 * p; case 3: return p < .5f ? 1.f : -1.f; case 4: return lfoRnd; case 5: return 2 * p - 1; default: return lfoDrift; } }
    float lfoRnd = 0;

    // Steuerraten-Update alle 16 Samples: Parameterziele -> LFO -> Koeffizienten
    void control (const float* base, float beatInc, bool)
    {
        if (slidePos < 1) slidePos = std::min (1.f, slidePos + slideInc);
        for (int k = 0; k < NT; ++k) { const float x = locked[k] ? lockVal[k] : base[k]; v[k] = slidePos < 1 && tdefs[k].kind == 'f' ? was[k] + (x - was[k]) * slidePos : x; }
        if (lfoNew) { lfoNew = false; lfoFade = 0; const int m = (int) v[LMD]; if (m == 1 || m >= 3) lfoPh = 0; if (m == 2) lfoHold = lfoWave (lfoPh); }
        const int lm = (int) v[LMD], ld = (int) v[LDS]; static const float div[13] = { 32, 16, 8, 4, 2, 1, 2 / 3.f, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f, .0625f };
        const float old = lfoPh; lfoPh += beatInc / div[(int) v[LRT]]; if (std::floor (lfoPh) != std::floor (old)) lfoRnd = r.n(); lfoDrift += .02f * (r.n() - lfoDrift * .15f); lfoDrift = clampf (lfoDrift, -1, 1);
        float L = lm == 2 ? lfoHold : lm == 3 ? (lfoPh < 1 ? lfoWave (lfoPh) : 0) : lm == 4 ? (lfoPh < .5f ? lfoWave (lfoPh) : lfoWave (.4999f)) : lfoWave (lfoPh);
        const float fd = v[LFD]; if (fd != 0) { lfoFade = std::min (1.f, lfoFade + beatInc / (std::abs (fd) * 8 + .02f)); L *= fd > 0 ? lfoFade : 1 - lfoFade; }
        lfoVal = L; if (ld > 0) { const int k = lfoTo[ld]; const auto& d = tdefs[k]; v[k] = clampf (v[k] + L * v[LDP] * (k == PAN ? 1.f : (d.hi - d.lo) * .5f), d.lo, d.hi); }
        if (! on) return;
        setup();
        // Filter und Huellkurven
        const float fa = v[FAT] * v[FAT] * 2; if (ft < fa) fenv = fa > 0 ? ft / fa : 1; else fenv = std::exp (-(ft - fa) * 6.9f / expr (.02f, 8, v[FDC])); ft += Tick / sr;
        const float fc = 20 * std::exp2 (v[CUT] * 9.97f + v[FEN] * fenv * 8); ftype = (int) v[FTY]; flt.set (clampf (fc, 16, 20000), .55f + 14 * v[RES] * v[RES], sr); lpK = 1 - std::exp (-6.2832f * clampf (fc, 16, 20000) / sr);
        const float dv = v[DRV]; drvG = 1 + dv * dv * 40; drvC = 1 / std::pow (drvG, .62f); bitR = 1 / (1 + v[SBR] * v[SBR] * 40); bitQ = v[SBR] > .01f ? std::exp2 (14 - 11 * v[SBR]) : 0;
        ak = v[AAT] < .003f ? 1 : 1 / (v[AAT] * v[AAT] * 2 * sr); dk = v[ADC] > .995f ? 1 : dk60 (expr (.015f, 12, v[ADC]), sr);
        const float pn = v[PAN] * .7854f + .7854f, g = v[VOL] * v[VOL] * 1.55f; pl = std::cos (pn) * g; pr = std::sin (pn) * g;
        const int si = (int) v[SMP]; const Sample* q = si == 0 ? nullptr : si == 1 ? user.get() : bank().s[(size_t) std::min (si, NumSamples - 1)].get(); if (q != cur) { cur = q; if (! fresh) sp = -1; }
        if (cur && ! cur->d.empty()) { const float s0 = v[SST], s1 = v[SEN]; sInc = (float) (cur->sr / sr) * semi (v[SPT] + pitch()) * (s1 < s0 ? -1.f : 1.f); if (sp < 0) sp = s0 * (double) (cur->d.size() - 1); } else smpOn = false;
        if (v[SLV] < .004f) synOn = false; if (v[SML] < .004f) smpOn = false; fresh = false;
    }
    float pitch() const { return slidePos < 1 ? noteFrom + (note - noteFrom) * slidePos : note; }
    static float saw (float p, float dt) { float x = 2 * p - 1; if (p < dt) { const float q = p / dt; x -= q + q - q * q - 1; } else if (p > 1 - dt) { const float q = (p - 1) / dt; x -= q * q + q + q + 1; } return x; }
    static float pulse (float p, float w, float dt) { float q = p + 1 - w; q -= std::floor (q); return saw (p, dt) - saw (q, dt) + 2 * w - 1; }
    float adv (int i, float hz) { ph[i] += hz / sr; if (ph[i] >= 1) ph[i] -= std::floor (ph[i]); return ph[i]; }

    void setup()
    {
        mach = (int) v[MACH]; const float A = v[MA], B = v[MB], C = v[MC], D = v[MD], E = v[ME], dc = v[DEC];
        static const float root[NumMach] = { 49,46,48,50,47,52,56, 182,178,190,205,196,186, 1150,2300,480,455,820, 92,130,205, 1,1,1,1,1,1,1,1, 1,1, 1,1,1, 65.41f,130.81f,65.41f,65.41f,261.63f,130.81f };
        static const float lo[NumMach] = { .08f,.12f,.08f,.08f,.12f,.06f,.08f, .05f,.05f,.05f,.05f,.06f,.05f, .06f,.03f,.02f,.02f,.03f, .08f,.08f,.06f, .02f,.02f,.02f,.08f,.08f,.2f,.2f,.2f, .04f,.05f, .02f,.01f,.03f, .05f,.05f,.05f,.04f,.1f,.08f };
        static const float hi[NumMach] = { 1.8f,4,1.8f,1.6f,3,1.4f,1, .9f,.9f,1,.8f,1,.9f, 1.4f,.8f,.35f,.3f,.7f, 2.4f,2,1.2f, .3f,.35f,.4f,1.8f,2,5,6,6, 1.4f,3, 5,.5f,.6f, 4,3,4,2,7,5 };
        c.f = root[mach] * semi (v[TUNE] + pitch() + drift); c.x = expr (lo[mach], hi[mach], dc); c.k0 = dk60 (c.x, sr); c.a = A; c.b = B; c.c = C; c.d = D; c.e = E;
        switch (mach)
        {
            case 0: case 1: case 3: case 4: case 5: c.k1 = dk60 (expr (.012f, .5f, B), sr); c.k2 = dk60 (.012f, sr); c.y = A * (mach == 1 ? 24.f : mach == 5 ? 60.f : 44.f); if (mach == 4) { f1.set (3500, .7f, sr); c.k2 = dk60 (expr (.02f, .4f, E), sr); } else if (mach == 1) f1.set (2200, .8f, sr); break;
            case 2: c.k1 = dk60 (.05f + .1f * dc, sr); c.k2 = dk60 (expr (.01f, .8f, D), sr); c.y = A * 40; c.z = expr (.5f, 9, B); break;
            case 6: c.k1 = dk60 (.03f, sr); c.k2 = dk60 (.02f, sr); c.k3 = dk60 (c.x * .5f, sr); f1.set (1800 + 3000 * A, 1.2f, sr); f2.set (c.f * 6, 1.5f, sr); break;
            case 7: case 8: case 12: c.k1 = dk60 (.03f, sr); c.k2 = dk60 (expr (.03f, .9f, C), sr); c.k3 = dk60 (.012f, sr); f1.set (expr (900, 8000, D), .7f, sr); f2.set (expr (5000, 14000, D), .7f, sr); break;
            case 9: c.k1 = dk60 (expr (.01f, .4f, E), sr); c.k2 = dk60 (expr (.03f, .9f, D), sr); c.z = expr (.5f, 7, B); f1.set (2500, .7f, sr); break;
            case 10: case 11: c.k1 = dk60 (c.x * .45f, sr); c.k2 = dk60 (mach == 10 ? expr (.04f, .7f, C) : .06f + .5f * A * A, sr); c.k3 = dk60 (.008f, sr); f1.set (expr (1500, 7000, D), .8f, sr); f2.set (c.f * (mach == 10 ? 2.4f + B * 2 : 3.7f), 12, sr); c.z = dk60 (.1f + C, sr); break;
            case 13: f1.set (c.f, .8f + D * 6, sr); f2.set (c.f * 2.3f, 1.2f, sr); c.x = 2 + std::floor (A * 4.99f); c.y = .005f + B * .022f; c.k1 = dk60 (c.y * 1.6f, sr); c.k2 = dk60 (.1f + C, sr); break;
            case 14: f1.set (c.f * expr (.4f, 2.4f, A), 1.5f + D * 10, sr); c.k1 = dk60 (.02f + .05f * (1 - B), sr); c.k2 = dk60 (.05f + C * .8f, sr); break;
            case 15: case 16: case 17: c.k1 = dk60 (.006f, sr); c.k2 = dk60 (c.x * .5f, sr); c.z = mach == 17 ? 1.4f + B * 0 + A * 2.2f : 1.5f + B * 3.2f; f1.set (c.f * (mach == 17 ? 1.f + D * 3 : 3.5f), 3 + D * 8, sr); break;
            case 18: case 19: c.k1 = dk60 (expr (.02f, .5f, B), sr); c.k2 = dk60 (c.x * .35f, sr); c.k3 = dk60 (.008f, sr); c.y = A * 24; f1.set (mach == 18 ? 1800.f : expr (500, 6000, D), .8f, sr); break;
            case 20: c.k1 = dk60 (.04f, sr); c.k2 = dk60 (.03f, sr); c.k3 = dk60 (c.x * .4f, sr); f1.set (c.f * (4 + 6 * D), 2, sr); break;
            case 21: case 23: case 24: case 26: case 28: c.f = semi (v[TUNE] + pitch()); f1.set (expr (3500, 13000, B), 1.1f, sr); f2.set (expr (2500, 10500, B), .75f, sr); f3.set (expr (2200, 6000, B), 1.8f, sr); c.k1 = dk60 (.006f, sr); c.k2 = dk60 (c.x * .3f, sr); c.k3 = dk60 (.05f, sr); break;
            case 22: case 25: case 27: c.f = 2700 * semi (v[TUNE] + pitch()); c.z = expr (.6f, 5, B); f2.set (expr (1200, 10000, D), .75f, sr); c.k1 = dk60 (.006f, sr); c.k2 = dk60 (c.x * .4f, sr); break;
            case 29: c.f = 540 * semi (v[TUNE] + pitch()); f1.set (expr (400, 3500, B), 1.6f, sr); c.k1 = dk60 (.015f, sr); c.k2 = dk60 (.05f + E * 1.5f, sr); break;
            case 30: c.f = 620 * semi (v[TUNE] + pitch()); c.z = expr (.7f, 6, B); c.k1 = dk60 (.012f, sr); c.k2 = dk60 (.05f + E * 2, sr); break;
            case 31: c.k1 = dk60 (c.x * .7f, sr); c.y = expr (1, .02f, A); break;
            case 32: f1.set (expr (80, 12000, A) * semi (v[TUNE] + pitch()), .7f + B * 24, sr); c.x = 1 + std::floor (C * 7.99f); c.y = .004f + D * .06f; break;
            case 33: f1.set (expr (2500, 13000, B) * semi (v[TUNE] + pitch()), .8f + D * 5, sr); c.y = expr (1, .08f, C); c.z = .002f + A * .06f; break;
            case 34: case 36: c.k1 = dk60 (.08f, sr); f1.set (6000, .7f, sr); break;
            case 35: c.k1 = dk60 (.03f, sr); break;
            case 37: c.k1 = dk60 (expr (.02f, 1.2f, B), sr); c.z = expr (.5f, 8, D); break;
            case 38: c.k1 = dk60 (c.x * expr (.05f, 1, C), sr); c.z = std::floor (1 + B * 13.99f) * .5f; break;
            case 39: c.k1 = dk60 (c.x * .5f, sr); break;
        }
        if (mach == 31) f1.set (clampf (expr (120, 14000, B) * semi (v[TUNE] + pitch() + (D - .5f) * 72 * e[1]), 30, 18000), .6f + C * 14, sr);
        if (mach == 39) f1.set (expr (300, 9000, E) * (1 + 2.5f * e[1]), 1.1f, sr);
    }
    float metal6 (float det, float ring)
    {
        static const float q[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.f, 800.f }; float x = 0, prev = 0;
        for (int i = 0; i < 6; ++i) { const float p = adv (i, q[i] * 1.52f * c.f * (1 + det * (i & 1 ? .37f : -.21f) * (float) (i + 1) * .2f)); const float s = p < .5f ? 1.f : -1.f; x += s + ring * s * prev * 1.5f; prev = s; }
        return x * .22f;
    }
    float synth()
    {
        const float A = c.a, B = c.b, C = c.c, D = c.d, E = c.e; float o = 0;
        auto body = [&] (float f) { amp *= c.k0; return fsin (adv (0, f)); };
        switch (mach)
        {
            case 0: { if (t < E * .25f) amp = 1; else amp *= c.k0; e[1] *= c.k1; e[2] *= c.k2; const float x = fsin (adv (0, c.f * semi (c.y * e[1]))) * amp; const float g = 1 + D * 7; o = std::tanh (x * g) / std::tanh (g) * (1 - .15f * D) + C * e[2] * (.6f * r.n() + .7f * (t < .0012f)); break; }
            case 1: { e[1] *= c.k1; e[2] *= c.k2; const float x = body (c.f * semi (c.y * e[1] + 14 * E * e[2])) * amp; const float g = 1 + D * 4; o = std::tanh (x * g) / std::tanh (g) + C * f1.bp ((t < .001f ? 6.f : 0.f) + r.n() * e[2] * .4f); break; }
            case 2: { e[1] *= c.k1; e[2] *= c.k2; const float f = c.f * semi (c.y * e[1]); fbk = fsin (adv (1, f * c.z) + E * .35f * fbk); o = fsin (adv (0, f) + C * 1.6f * e[2] * fbk) * (amp *= c.k0); break; }
            case 3: { e[1] *= c.k1; e[2] *= c.k2; const float p = adv (0, c.f * semi (c.y * e[1] + E * 24 * e[2] * e[2])); const float tr = 1 - 4 * std::abs (p < .75f ? p - .25f : p - 1.25f); const float x = tr * (1 + D * 3); o = fsin (x * .25f) * (amp *= c.k0) + C * e[2] * fsin (t * 1900); break; }
            case 4: { e[1] *= c.k1; e[2] *= c.k2; const float x = body (c.f * semi (c.y * .6f * e[1])); lp += .08f * (r.n() - lp); o = std::tanh (x * (1 + D * 2)) * amp * .95f + C * .55f * f1.lp (r.n()) * e[2] + E * lp * amp; break; }
            case 5: { e[1] *= c.k1; e[2] *= c.k2; const float x = body (c.f * semi (c.y * e[1])); const float g = 1 + D * 5 * (E * amp + (1 - E) * e[1]); o = (fsin (x * g * .25f) * (1 - E * .3f) + E * .35f * fsin (ph[0] * 3)) * amp + C * e[2] * (t < .002f ? 1.f : r.n() * .5f); break; }
            case 6: { e[1] *= c.k1; e[2] *= c.k2; e[3] *= c.k3; const float bend = semi (E * 14 * e[1]); o = body (c.f * bend) * amp + B * .5f * fsin (adv (1, c.f * 1.59f * bend)) * e[3] + C * .4f * fsin (adv (2, c.f * 2.65f)) * e[3] * e[3] + (.3f + A) * f1.bp (r.n()) * e[2] + D * .5f * f2.bp (r.n()) * e[3]; break; }
            case 7: { e[1] *= c.k1; e[2] *= c.k2; const float bd = semi (A * 18 * e[1]); const float x = body (c.f * bd) * (1 - E * .4f) + E * fsin (adv (1, c.f * 1.62f * bd)); o = std::tanh (x * 1.8f) * amp * .75f + B * 1.3f * f1.hp (r.n()) * e[2] * .7f; break; }
            case 8: { e[2] *= c.k2; amp *= c.k0; const float x = (1 - A) * fsin (adv (0, c.f)) + (.25f + A) * fsin (adv (1, c.f * (1.83f + E * .4f))) * amp; o = x * amp * .8f + B * f1.hp (r.n()) * e[2] * .85f; break; }
            case 9: { e[1] *= c.k1; e[2] *= c.k2; o = fsin (adv (0, c.f) + A * 2 * e[1] * fsin (adv (1, c.f * c.z))) * (amp *= c.k0) + C * f1.hp (r.n()) * e[2]; break; }
            case 10: { e[1] *= c.k1; e[2] *= c.k2; e[3] *= c.k3; const float x = body (c.f * semi (B * 5 * e[1])) * amp + (.5f * fsin (adv (1, c.f * 1.59f)) + .3f * fsin (adv (2, c.f * 2.14f)) + .2f * fsin (adv (3, c.f * 2.65f))) * e[1]; o = x * .65f + A * f1.hp (r.n()) * e[2] * (.45f + std::abs (x)) + E * r.n() * e[3]; break; }
            case 11: { e[1] *= c.k1; e[2] *= c.k2; e[3] *= c.k3; amp *= c.k0; shn = shn * c.z + (t < .001f ? .02f : 0); const float nz = r.n(); o = (.7f * fsin (adv (0, c.f * semi (4 * e[3]))) + .4f * fsin (adv (1, c.f * 1.51f)) * e[1]) * amp + (.25f + A) * f1.hp (nz) * e[2] + B * .5f * f2.bp (nz) * amp + C * f3lp (nz) * shn * 3 + E * nz * e[3]; break; }
            case 12: { e[1] *= c.k1; e[2] *= c.k2; e[3] *= c.k3; const float bd = semi (A * 14 * e[1]); const float x = body (c.f * bd) + .7f * fsin (adv (1, c.f * 1.79f * bd)); const float nz = r.n(); o = x * amp * .55f + B * (f2.lp (nz) * e[2] * .55f + E * f1.hp (nz) * e[3] * 1.4f); break; }
            case 13: { const float sp2 = c.y * (1 + E * .5f * shn); if (gate < c.x - 1 && hold >= sp2) { hold = 0; ++gate; shn = r.n(); e[1] = 1; } hold += 1 / sr; e[1] *= c.k1; const bool lastOne = gate >= c.x - 1; if (lastOne) { amp *= c.k0; e[2] *= c.k2; } const float nz = r.n(); o = (f1.bp (nz) * 1.5f + .5f * f2.bp (nz)) * (lastOne ? amp * .75f + C * e[2] * .4f + .3f * e[1] : e[1]) * 1.5f; break; }
            case 14: { if (E > .02f && gate < 1 && t > .012f + E * .03f) { gate = 1; e[1] = 1; } e[1] *= c.k1; e[2] *= c.k2; amp *= c.k0; const float nz = r.n(); o = f1.bp (nz) * (e[1] * 2.2f + C * .5f * e[2]) + fsin (adv (0, c.f * .8f)) * e[1] * e[1] * .6f * B; break; }
            case 15: { e[1] *= c.k1; e[2] *= c.k2; amp *= c.k0; const float x = fsin (adv (0, c.f)) * amp + .8f * fsin (adv (1, c.f * c.z * (1 + D * .11f))) * e[2]; o = std::tanh (x * (1 + A * 7)) * .8f * std::max (amp, e[1]) + C * r.n() * e[1] + E * .6f * fsin (adv (2, c.f * .5f)) * amp; break; }
            case 16: { e[1] *= c.k1; e[2] *= c.k2; amp *= c.k0; const float a = fsin (adv (0, c.f)), b = fsin (adv (1, c.f * c.z)); o = ((1 - A) * a + A * b) * (1 - D) * amp + D * a * b * 1.5f * e[2] + C * f1.bp (r.n()) * e[1] * 1.5f + E * .5f * fsin (adv (2, c.f * .5f)) * amp; break; }
            case 17: { e[1] *= c.k1; e[2] *= c.k2; amp *= c.k0; const float bd = semi (E * 12 * e[1]); const float x = fsin (adv (0, c.f * bd)) * amp + .55f * A * fsin (adv (1, c.f * c.z * bd)) * e[2]; o = std::tanh (x * (1 + B * 5)) * .85f * (1 - D * .5f) + f1.bp (C * r.n() * e[1] * 2 + D * x); break; }
            case 18: { e[1] *= c.k1; e[2] *= c.k2; e[3] *= c.k3; const float x = body (c.f * semi (c.y * e[1])); const float g = 1 + D * 5; o = std::tanh (x * g) / std::tanh (g) * amp + C * .6f * f1.lp (r.n()) * e[2] + E * r.n() * e[3]; break; }
            case 19: { e[1] *= c.k1; e[2] *= c.k2; const float s = semi (c.y * .6f * e[1]); o = (body (c.f * s) + E * .5f * fsin (adv (1, c.f * 1.51f * s))) * amp + C * .7f * f1.bp (r.n()) * e[2]; break; }
            case 20: { e[1] *= c.k1; e[2] *= c.k2; e[3] *= c.k3; const float s = semi (C * 7 * e[1]); o = body (c.f * s) * amp + A * (.5f * fsin (adv (1, c.f * 1.52f * s)) + .3f * fsin (adv (2, c.f * 2.17f * s))) * e[3] + B * 1.4f * f1.bp (r.n()) * e[2] + E * .5f * r.n() * e[1] * e[2]; break; }
            case 21: case 24: { e[1] *= c.k1; amp *= c.k0; const float x = metal6 (D, E) * (1 - A) + A * r.n() * 1.1f; o = f2.hp (f1.bp (x) * 1.6f) * 1.6f * amp + C * f3.hp (r.n()) * e[1] * .8f; break; }
            case 22: case 25: case 27: { e[1] *= c.k1; e[2] *= c.k2; amp *= c.k0; const float m = fsin (adv (1, c.f * c.z)); fbk = fsin (adv (2, c.f * 1.4471f) + A * m * .9f); const float x = fsin (adv (0, c.f) + A * 1.4f * fbk) * (1 - E) + E * r.n(); o = f2.hp (x) * (mach == 27 ? .65f * amp + .35f * e[2] : amp) * 1.1f + C * r.n() * e[1]; break; }
            case 23: { amp *= c.k0; float x = 0; for (int i = 0; i < 6; ++i) { const float p = adv (i, 410 * c.f * std::pow (1.f + A * 1.3f, (float) i * .9f) * (1 + .013f * (float) i)); const float s = p < .08f + C * .42f ? 1.f : -.4f; x = D > .5f && i ? x * s * 1.2f + s * .4f : x + s * (1 + D * lp); lp = s; } o = f2.hp (x * .24f * (1 - E) + E * r.n()) * amp * 1.5f; break; }
            case 26: case 28: { e[1] *= c.k1; e[2] *= c.k2; amp *= c.k0; const float x = metal6 (D, .2f) * (1 - E * .8f) + E * r.n(); const float hi = f2.hp (x), lo = f3.bp (x); if (mach == 26) o = ((1 - A) * lo * 1.2f * amp + A * hi * (.5f * amp + .5f * e[2])) * 1.9f + C * hi * e[1] * 2; else o = (hi * amp * .8f + A * .8f * (fsin (adv (6, 1240 * c.f)) + .6f * fsin (adv (7, 1893 * c.f))) * e[2] * .5f + lo * .5f * amp) + C * r.n() * e[1]; break; }
            case 29: { e[1] *= c.k1; e[2] *= c.k2; amp *= c.k0; const float a = pulse (adv (0, c.f), .5f, c.f / sr), b = pulse (adv (1, c.f * (1.481f + D * .25f)), .5f, c.f * 1.6f / sr); const float env = .55f * amp + .45f * e[1] + E * .25f * e[2]; o = f1.bp ((1 - A) * a + A * b + .35f * (a + b)) * env * 1.4f + C * r.n() * e[1] * .6f; break; }
            case 30: { e[1] *= c.k1; e[2] *= c.k2; amp *= c.k0; const float m = fsin (adv (1, c.f * c.z)); o = (fsin (adv (0, c.f) + A * 1.2f * m * amp) + .6f * fsin (adv (2, c.f * (1.503f + D * .3f)) + A * .6f * m)) * (.5f * amp + .3f * E * e[2]) + C * r.n() * e[1] * .7f; break; }
            case 31: { e[1] *= c.k1; amp *= c.k0; shc += c.y; if (shc >= 1) { shc -= 1; shn = r.n(); } float x = shn; if (E > .01f) { const float dn = E * E; x = x * (1 - E) + (r.u() < .0006f + .01f * (1 - dn) ? r.n() * 5 * E : 0); } o = f1.bp (x) * amp * 1.5f; break; }
            case 32: { if (gate < c.x && t >= gate * c.y) { ++gate; hold = 1 - gate / (c.x + 1); e[1] = 1; } const float im = e[1] > .5f ? (e[1] = 0, 14.f * (.35f + hold)) : 0.f; o = std::tanh (f1.bp (im) * (1 + E * 5)) + E * .4f * (im > 0); amp *= c.k0; if (gate >= c.x) amp *= .9997f; break; }
            case 33: { shc += c.y; if (shc >= 1) { shc -= 1; shn = r.n(); } if (E > .02f && gate < 1 && t > .05f + E * .12f) { gate = 1; hold = t; } const float q = t - hold; if (q < c.z) amp = q / c.z; else amp *= c.k0; o = f1.bp (shn) * amp * 2.f * (gate > 0 ? .6f : 1.f); break; }
            case 34: { e[1] *= c.k1; amp *= c.k0; const float f = c.f * semi ((D * 36) * e[1]), iv = std::floor (B * 24.99f); auto os = [&] (float p, float q) { const float dt = q / sr; if (A < .5f) return (1 - 2 * A) * (1 - 4 * std::abs (p - .5f)) + 2 * A * saw (p, dt); return (2 - 2 * A) * saw (p, dt) + (2 * A - 1) * pulse (p, .5f, dt); }; const float f2q = f * semi (iv + C * .35f); o = (os (adv (0, f), f) * (1 - E) + os (adv (1, f2q), f2q) * E + (C > .02f ? .4f * os (adv (2, f * semi (-C * .3f)), f) : 0)) * amp * .8f; break; }
            case 35: { static const float ar[6][3] = { { 0, 0, 0 }, { 0, 12, 0 }, { 0, 7, 12 }, { 0, 3, 7 }, { 0, 4, 7 }, { 0, 5, 10 } }; amp *= c.k0; const int k = (int) (t / expr (.12f, .008f, C)) % 3; const float f = c.f * semi (ar[std::min (5, (int) (B * 5.99f))][k] + D * .7f * fsin (t * 6.2f)); const float x = pulse (adv (0, f), .5f - A * .42f, f / sr); shc += f * 8 / sr; if (shc >= 1) { shc -= 1; shn = r.n() > 0 ? 1.f : -1.f; } o = (x * (1 - E) + shn * E) * amp * .7f; break; }
            case 36: { e[1] *= c.k1; amp *= c.k0; const float f = c.f * semi ((D * 48) * e[1]), dt = f / sr, p = adv (0, f); float x = (1 - A) * saw (p, dt) + A * pulse (p, .5f - .3f * A * (1 - A) * 4 * amp * .3f, dt) + B * 1.1f * fsin (adv (1, f * .5f)) + C * .6f * r.n(); if (E > .01f) x = x * (1 - E) + E * fsin (x * (.3f + E * .9f)); o = x * amp * .7f; break; }
            case 37: { e[1] *= c.k1; amp *= c.k0; const float f = std::min (sr * .45f, c.f * semi (12 + (A * 84) * e[1])); o = (fsin (adv (0, f) + C * fsin (adv (1, f * c.z))) * (1 - E) + E * r.n() * e[1]) * amp; break; }
            case 38: { e[1] *= c.k1; amp *= c.k0; const float m = fsin (adv (1, c.f * c.z) + D * .4f * fbk); fbk = m; o = (fsin (adv (0, c.f) + A * 1.2f * e[1] * m) + E * fsin (adv (2, c.f * (1 + .01f * E)) + A * .8f * e[1] * m)) * amp / (1 + E * .7f); break; }
            case 39: { static const float ch[10][4] = { { 0,12,0,12 },{ 0,7,12,19 },{ 0,3,7,12 },{ 0,4,7,12 },{ 0,3,7,10 },{ 0,4,7,11 },{ 0,3,10,14 },{ 0,5,7,12 },{ 0,4,10,14 },{ 0,3,6,9 } }; e[1] *= c.k1; amp *= c.k0; const float* q = ch[std::min (9, (int) (A * 9.99f))]; const int inv = (int) (B * 3.99f); float x = 0;
                for (int i = 0; i < 4; ++i) { const float fq = c.f * pw[i]; if (t < 1.5f / sr) pw[i] = semi (q[i] + (i < inv ? 12.f : 0.f)); for (int j = 0; j < 2; ++j) { const float f = fq * (1 + (j ? D * .012f : -D * .011f)); const float p = adv (i * 2 + j, f); x += C < .5f ? (1 - 2 * C) * fsin (p) + 2 * C * saw (p, f / sr) : (2 - 2 * C) * saw (p, f / sr) + (2 * C - 1) * pulse (p, .5f, f / sr); } } o = f1.lp (x * .19f) * amp; break; }
        }
        if (amp < 5e-5f && e[2] < 3e-4f) synOn = false; if (t > .3f && amp < 5e-5f && (mach < 7 || mach > 14)) synOn = false; if (t > 14) synOn = false;
        return o;
    }
    float pw[4] { 1, 1, 1, 1 };
    float f3lp (float x) { one += .22f * (x - one); return one; }
    static float adaa (float x) { const float a = std::abs (x); return a + std::log1p (std::exp (-2 * a)) - .693147f; }   // log cosh
    // ein Sample; liefert mono vor dem Panorama
    float render()
    {
        if (! on) { tail *= .985f; return last = tail; }
        float x = 0; if (synOn) x = synth() * v[SLV] * mgain[mach];
        if (smpOn && cur) { const auto& d = cur->d; const int n = (int) d.size(), i = (int) sp; const float lo = std::min (v[SST], v[SEN]) * (float) (n - 1), hi = std::max (v[SST], v[SEN]) * (float) (n - 1); if (i >= 0 && i < n) { const float q = (float) (sp - i), s0 = d[(size_t) i], s1 = d[(size_t) std::min (n - 1, i + 1)]; float s = s0 + (s1 - s0) * q; const float edge = sInc > 0 ? hi - (float) sp : (float) sp - lo; if (v[SLP] < .5f && edge < 96) s *= std::max (0.f, edge / 96); if (bitQ > 0) { holdC += bitR; if (holdC >= 1) { holdC -= 1; holdV = std::floor (s * bitQ + .5f) / bitQ; } s = holdV; } x += s * v[SML] * .95f; }
            sp += sInc; if (hi - lo < 4 || sp < lo || sp >= hi) { if (v[SLP] > .5f && hi - lo > 32) sp = sInc > 0 ? lo : hi - 1; else if (sp < lo || sp >= hi) smpOn = false; } }
        t += 1 / sr; const float vg = .12f + .88f * vel * vel; x *= vg;
        if (drvG > 1.001f) { x = x * drvG; const float F = adaa (x), dx = x - adx; const float y = std::abs (dx) > 1e-3f ? (F - adF) / dx : std::tanh (.5f * (x + adx)); adx = x; adF = F; x = y * drvC * 1.05f; }
        else { adx = x; adF = adaa (x); }
        float lo, bp, hi; if (ftype == 1) { lp1 += lpK * (x - lp1); x = lp1; } else if (ftype == 3) { lp1 += lpK * (x - lp1); x -= lp1; } else if (! (ftype == 0 && v[CUT] > .998f && v[FEN] >= 0 && v[RES] < .2f)) { flt.run (x, lo, bp, hi); x = ftype == 0 ? lo : ftype == 2 ? bp * flt.k * 1.2f : ftype == 4 ? hi : ftype == 5 ? lo + hi : x + bp * (.4f + 1.2f * v[RES]); if (std::abs (flt.b) > 4) flt.b *= .98f; }
        if (astage == 0) { aenv += ak; if (aenv >= 1) { aenv = 1; astage = 1; hold2 = v[AHO] * v[AHO] * 3 * sr; } } else if (hold2 > 0) hold2 -= 1; else { aenv *= dk; if (aenv < 5e-5f) on = false; }
        x *= aenv; if (killed) { kill *= .985f; x *= kill; if (kill < .001f) on = false; }
        dcy = x - dcx + .9993f * dcy; dcx = x; x = dcy;
        if (! synOn && ! smpOn) { idle += 1; if (idle > sr * .08f && std::abs (x) < 1e-4f) on = false; } else idle = 0;
        tail *= .97f; x += tail; return last = x;
    }
    float holdC = 1, holdV = 0, hold2 = 0, lp1 = 0, idle = 0;
};

struct Reverb
{
    static constexpr int N = 8; std::vector<float> b[N], pre; int L[N] {}, w = 0, pw = 0; float lp[N] {}, hpl = 0, hpr = 0, ph = 0, sr = 48000, il = 0, ir = 0;
    std::vector<float> ap[4]; int an[4] {}, aw[4] {};
    void prepare (float s) { sr = s; static const int q[N] = { 1423, 1777, 2137, 2521, 2953, 3407, 3889, 4391 }, a[4] = { 211, 347, 463, 613 }; for (int i = 0; i < N; ++i) { L[i] = (int) (q[i] * s / 44100); b[i].assign (8192 * (s > 50000 ? (s > 100000 ? 4 : 2) : 1), 0.f); lp[i] = 0; } for (int i = 0; i < 4; ++i) { an[i] = (int) (a[i] * s / 44100); ap[i].assign ((size_t) an[i], 0.f); aw[i] = 0; } pre.assign ((size_t) (s * .26f) * 2, 0.f); pw = 0; w = 0; }
    float all (int i, float x) { auto& m = ap[i][(size_t) aw[i]]; const float y = m - .6f * x; m = x + .6f * y; if (++aw[i] >= an[i]) aw[i] = 0; return y; }
    void run (float& l, float& r, float pd, float damp, float hp)
    {
        const int pn = (int) pre.size() / 2; pre[(size_t) pw * 2] = l; pre[(size_t) pw * 2 + 1] = r; int rd = pw - (int) (pd * .25f * sr); if (rd < 0) rd += pn; if (++pw >= pn) pw = 0; float x = pre[(size_t) rd * 2], y = pre[(size_t) rd * 2 + 1];
        hpl += hp * (x - hpl); hpr += hp * (y - hpr); x -= hpl; y -= hpr; x = all (1, all (0, x)); y = all (3, all (2, y)); const int M = (int) b[0].size() - 1; ph += .31f / sr; if (ph > 1) ph -= 1; float d[N], s = 0;
        for (int i = 0; i < N; ++i) { const float mo = (i & 1 ? 9.f : 7.f) * (1 + fsin (ph + (float) i * .125f)); const float pos = (float) L[i] + mo; const int k = (int) pos; const float f = pos - (float) k; const auto& q = b[i]; const float v = q[(size_t) ((w - k) & M)] * (1 - f) + q[(size_t) ((w - k - 1) & M)] * f; lp[i] += damp * (v - lp[i]); d[i] = lp[i]; s += d[i]; }
        s *= -2.f / N; for (int i = 0; i < N; ++i) b[i][(size_t) w] = (d[i] + s) * gc[i] + (i & 1 ? y : x) * .5f; w = (w + 1) & M;
        l = (d[0] + d[2] - d[4] + d[6]) * .5f; r = (d[1] - d[3] + d[5] + d[7]) * .5f;
    }
    float gc[N] {};
};

struct Engine
{
    float p[NP], eff[NP], sr = 48000; Voice v[12]; std::array<Pattern, NumPat> pat; Perform perf; Reverb rv; Rng rng;
    std::atomic<bool> run { false }, rec { false }, restart { false }, hostPlay { false }, waitHost { false }; std::atomic<int> want { 0 }, curPat { 0 }, solo { 0 }, chainN { 0 }; std::atomic<uint8_t> chain[32]; double beat = 0; float bpm = 125; bool hostTempo = false;
    std::atomic<int> curStep[13]; std::atomic<uint32_t> hits[12]; float level[12] {}; std::atomic<uint32_t> ring[64]; std::atomic<int> ringW { 0 }, ringR { 0 };
    struct Seq { int count = -1; bool cond = true; double next = 0, gap = 0, end = 0; int left = 0, total = 0, curve = 0; float vel = 1, note = 0; } sq[13];
    float fxLock[NM] {}; bool fxOn[NM] {}; bool relocate = true, silentStart = false; double patStart = 0; int chainAt = 0; float stem[12][Tick] {}; float* aux[12] {};
    std::vector<float> dl[2]; int dw = 0; float dlen = 1000, dhp[2] {}, dlp[2] {}, dlast[2] {}, comp = 0, chp[2] {}, xph = 0, xrnd = 0, gr = 0, peak = 0, lim = 1, dcx[2] {}, dcy[2] {};
    Engine() { for (int i = 0; i < NP; ++i) p[i] = eff[i] = defOf (i); for (auto& c : chain) c = 0; for (auto& c : curStep) c = -1; for (auto& h : hits) h = 0; for (int i = 0; i < 12; ++i) { v[i].r.s = 1234567u * (uint32_t) (i + 1); p[i * NT + MACH] = 0; } }
    void prepare (float s) { sr = s; bank(); for (auto& x : v) { x.sr = s; x.on = false; x.last = x.tail = 0; } rv.prepare (s); for (auto& d : dl) d.assign ((size_t) (s * 4), 0.f); dw = 0; lim = 1; comp = 0; }
    float m (int k) const { return eff[Base + k]; }
    void panic() { for (auto& x : v) { x.on = false; x.last = x.tail = 0; } for (auto& d : dl) std::fill (d.begin(), d.end(), 0.f); const float s = sr; rv.prepare (s); dlast[0] = dlast[1] = 0; }

    void effective()
    {
        std::memcpy (eff, p, sizeof p); const int sc = (int) p[Base + SCN];
        if (sc > 0 && sc <= 12) for (auto& s : perf.scene[sc - 1]) if (s.par >= 0 && s.par < NP) eff[s.par] = clampf (s.val, loOf (s.par), hiOf (s.par));
        for (int i = 0; i < 12; ++i) { const float a = p[Base + PF1 + i]; if (a > .0005f) for (auto& s : perf.perf[i]) if (s.par >= 0 && s.par < NP) { const float lo = loOf (s.par), hi = hiOf (s.par); eff[s.par] = clampf (eff[s.par] + a * s.val * (hi - lo), lo, hi); } }
        for (int k = 0; k < NM; ++k) if (fxOn[k]) eff[Base + k] = fxLock[k];
        if (const int d = (int) m (XDS); d > 0) { static const int to[8] = { 0, DFB, DLV, RDC, RLV, DST, CTH, MVL }; const float x = lfoShape ((int) m (XWV), xph) * m (XDP) * .5f; eff[Base + to[d]] = clampf (eff[Base + to[d]] + x, 0, 1); }
    }
    float lfoShape (int w, float q) { switch (w) { case 0: return fsin (q); case 1: return 1 - 4 * std::abs (q - .5f); case 2: return 1 - 2 * q; case 3: return q < .5f ? 1.f : -1.f; case 5: return 2 * q - 1; default: return xrnd; } }

    // Anschlag. step < 0: von Hand / MIDI
    void hit (int t, float vel, float note, int step, bool slide, double stepSec, const Pattern* P, bool retrig = false)
    {
        auto& x = v[t]; if (! retrig) { std::fill (std::begin (x.locked), std::end (x.locked), false); if (P) locks (*P, t, step); }
        const bool quiet = eff[t * NT + MUT] > .5f || (solo && ! ((solo >> t) & 1)); if (quiet && step >= 0) return;
        const int g = (int) eff[t * NT + CHK]; if (g > 0) for (int i = 0; i < 12; ++i) if (i != t && (int) eff[i * NT + CHK] == g && v[i].on) v[i].killed = true;
        x.trigger (vel, note, slide, (float) stepSec, ! retrig); ++hits[t];
    }
    void locks (const Pattern& P, int t, int step) { const int loc = t * MaxSteps + step; for (int i = 0; i < P.nl; ++i) if (P.lk[i].loc == loc) { const int k = P.lk[i].par; if (t < 12) { if (k < NT) { v[t].locked[k] = true; v[t].lockVal[k] = P.lk[i].val; } } else if (k < NM) { fxOn[k] = true; fxLock[k] = P.lk[i].val; } } }
    void play (int t, float vel, float note)      // Pad oder MIDI
    {
        if (t < 0 || t > 11) return; hit (t, vel, note, -1, false, 0, nullptr);
        if (rec && run) { auto& P = pat[(size_t) curPat]; const double q = rate (P.spd[t]), pos = (beat * 4 - patStart) * q; const int n = (int) std::floor (pos + .5), L = P.len[t]; const int i = ((n % L) + L) % L; Step s = unpack (P.st[t][i]); if (s.kind != 1) s = Step(); s.kind = 1; s.vel = (int) clampf (vel * 127, 1, 127); s.note = (int) clampf (note, -24, 24); P.st[t][i] = pack (s); ring[(size_t) (ringW & 63)] = (uint32_t) (t | i << 4 | s.vel << 10 | (s.note + 32) << 17 | (int) curPat << 24); ++ringW; }
    }
    static double rate (int s) { static const double q[7] = { .125, .25, .5, .75, 1, 1.5, 2 }; return q[s < 0 ? 0 : s > 6 ? 6 : s]; }
    bool condition (int t, int c, int count)
    {
        static const int ab[16][2] = { {1,2},{2,2},{1,3},{2,3},{3,3},{1,4},{2,4},{3,4},{4,4},{1,6},{6,6},{1,8},{3,8},{5,8},{7,8},{8,8} }; static const float pr[7] = { .1f, .25f, .33f, .5f, .66f, .75f, .9f };
        if (c == 0) return true; if (c < 8) return rng.u() < pr[c - 1]; const bool f = m (FIL) > .5f;
        switch (c) { case 8: return f; case 9: return ! f; case 10: return sq[t].cond; case 11: return ! sq[t].cond; case 12: return t > 0 && sq[t - 1].cond; case 13: return ! (t > 0 && sq[t - 1].cond); case 14: return count == 0; case 15: return count != 0; default: { const auto& a = ab[c - 16]; return count % a[1] == a[0] - 1; } }
    }
    void locate (double pos)
    {
        patStart = 0; chainAt = 0; if (chainN > 0) { double tot = 0; for (int i = 0; i < chainN; ++i) tot += pat[(size_t) (chain[i] & 15)].length(); const double c0 = std::floor (pos / tot) * tot; double a = c0; for (int i = 0; i < chainN; ++i) { const int L = pat[(size_t) (chain[i] & 15)].length(); if (pos < a + L) { chainAt = i; patStart = a; break; } a += L; } curPat = chain[chainAt] & 15; } else curPat = (int) want;
        for (auto& s : sq) { s.left = 0; s.cond = true; } std::fill (std::begin (fxOn), std::end (fxOn), false); relocate = true;
    }
    void sequence (double p0, double p1)          // Positionen in Sechzehnteln
    {
        if (restart.exchange (false)) { locate (p0); }
        for (int guard = 0; guard < 4; ++guard)     // Patternwechsel
        {
            const Pattern& P = pat[(size_t) curPat]; const int L = P.length(); const double cyc = std::floor ((p1 - patStart) / L), edge = patStart + cyc * L; if (cyc < 1 || edge <= p0 - 1e-9) break;
            int nx = curPat; if (chainN > 0) { chainAt = (chainAt + 1) % std::max (1, (int) chainN); nx = chain[chainAt] & 15; } else nx = want; if (nx == curPat && chainN == 0) break;
            patStart = edge; curPat = nx; relocate = true; for (int t = 0; t < 13; ++t) if (t == 12) std::fill (std::begin (fxOn), std::end (fxOn), false); break;
        }
        const Pattern& P = pat[(size_t) curPat]; const float sw = m (SWG) * .5f; const double sixteenth = 60. / bpm / 4;
        for (int t = 0; t < 13; ++t)
        {
            const double q = rate (P.spd[t]), a = (p0 - patStart) * q, b = (p1 - patStart) * q; const int L = std::max (1, (int) P.len[t]); const double reset = P.mlen ? P.mlen * q : 0; const int n0 = (int) std::floor (a) - 1;
            for (int n = std::max (0, n0); n <= n0 + 3; ++n)
            {
                double in = n; int cycle = 0; if (reset > 0) { cycle = (int) std::floor (n / reset + 1e-9); in = n - cycle * reset; } const int i = (int) std::floor (in + 1e-6) % L; const uint32_t raw = P.st[t][i]; const Step s = unpack (raw); const double tn = n + (s.kind ? s.micro / 48. : 0) + (n & 1 ? sw : 0);
                const bool now = tn >= a && tn < b, late = relocate && tn < a && n >= std::ceil (a - 1e-6); if (n >= a && n < b) curStep[t] = i; if (! s.kind || (! now && ! late)) continue;
                const int count = reset > 0 ? cycle : n / L; const bool ok = condition (t, s.cond, count); if (s.cond) sq[t].cond = ok; if (! ok) continue;
                if (t == 12) { std::fill (std::begin (fxOn), std::end (fxOn), false); locks (P, 12, i); continue; }
                if (s.kind == 2) { std::fill (std::begin (v[t].locked), std::end (v[t].locked), false); locks (P, t, i); continue; }
                const double stepSec = sixteenth / q; hit (t, (float) s.vel / 127.f, (float) s.note, i, s.slide, stepSec, &P);
                static const int div[8] = { 0, 2, 3, 4, 6, 8, 12, 16 }; auto& k = sq[t]; k.left = 0; if (s.rtg) { const int d = div[s.rtg]; k.total = d; k.left = d - 1; k.gap = 1. / q / d; k.next = std::max (p0, patStart + tn / q) + k.gap; k.curve = s.curve; k.vel = (float) s.vel / 127.f; k.note = (float) s.note; if (s.curve == 1) v[t].vel = k.vel * .3f; }
            }
            if (t < 12) { auto& k = sq[t]; while (k.left > 0 && k.next < p1) { const float x = 1 - (float) k.left / (float) k.total; const float g = k.curve == 1 ? .3f + .7f * x : k.curve == 2 ? 1 - .8f * x : 1; hit (t, k.vel * g, k.note, 0, false, 0, nullptr, true); --k.left; k.next += k.gap; } }
        }
        relocate = false;
    }
    void process (float* L, float* R, int n)
    {
        for (int at = 0; at < n;) { const int k = std::min (Tick, n - at); tick (L + at, R + at, k, at); at += k; }
    }
    void tick (float* L, float* R, int n, int at)
    {
        if (! hostTempo) bpm = p[Base + BPM]; effective(); const double inc = n * bpm / 60. / sr; const bool go = run || (hostPlay && p[Base + HST] > .5f);
        if (go) { sequence (beat * 4, (beat + inc) * 4); beat += inc; } else { for (auto& c : curStep) c = -1; for (auto& s : sq) s.left = 0; std::fill (std::begin (fxOn), std::end (fxOn), false); if (chainN == 0) curPat = (int) want; relocate = true; }
        static const float div[13] = { 32, 16, 8, 4, 2, 1, 2 / 3.f, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f, .0625f }; xph += (float) inc / div[(int) m (XRT)]; if (xph >= 1) { xph -= std::floor (xph); xrnd = rng.n(); }
        float dsL[Tick] {}, dsR[Tick] {}, rsL[Tick] {}, rsR[Tick] {}, mL[Tick] {}, mR[Tick] {};
        for (int t = 0; t < 12; ++t)
        {
            auto& x = v[t]; x.control (eff + t * NT, (float) inc, false); if (! x.on && std::abs (x.tail) < 1e-6f) { x.tail = x.last = 0; level[t] *= .9f; if (aux[t]) for (int i = 0; i < n; ++i) aux[t][(at + i) * 2] = aux[t][(at + i) * 2 + 1] = 0; continue; }
            const float ds = x.v[DLY] * x.v[DLY], rs = x.v[REV] * x.v[REV]; float pk = 0;
            for (int i = 0; i < n; ++i) { const float o = x.render(), l = o * x.pl, r = o * x.pr; mL[i] += l; mR[i] += r; dsL[i] += l * ds; dsR[i] += r * ds; rsL[i] += l * rs; rsR[i] += r * rs; pk = std::max (pk, std::abs (o)); if (aux[t]) { aux[t][(at + i) * 2] = l; aux[t][(at + i) * 2 + 1] = r; } }
            level[t] = std::max (level[t] * .96f, pk * x.v[VOL]);
        }
        static const float dt[10] = { .125f, 1 / 6.f, .25f, 1 / 3.f, .375f, .5f, 2 / 3.f, .75f, 1, 2 }; const float target = std::min (sr * 3.9f, dt[(int) m (DTM)] * 60 / bpm * sr); const int DN = (int) dl[0].size(); const float fb = m (DFB) * 1.08f, hk = 1 - std::exp (-6.2832f * expr (20, 2500, m (DHP)) / sr), lk = 1 - std::exp (-6.2832f * expr (400, 18000, m (DLP)) / sr), wd = m (DWD), dlv = m (DLV) * 1.2f, dtr = m (DTR);
        const float rg = std::pow (.001f, (float) rv.L[7] / sr / expr (.25f, 14, m (RDC))), rlp = 1 - std::exp (-6.2832f * expr (700, 16000, m (RLP)) / sr), rhp = 1 - std::exp (-6.2832f * expr (20, 1200, m (RHP)) / sr), rl = m (RLV) * 1.3f; for (int i = 0; i < 8; ++i) rv.gc[i] = std::pow (rg, (float) rv.L[i] / (float) rv.L[7]);
        const float dg = 1 + m (DST) * m (DST) * 24, sy = m (DSY) * .6f, dc0 = std::tanh (sy), dn = 1 / std::pow (dg, .72f), dmix = std::min (1.f, m (DST) * 6), thr = expr (1, .03f, m (CTH)), ca = 1 - std::exp (-1 / (expr (.0002f, .08f, m (CAT)) * sr)), cr = 1 - std::exp (-1 / (expr (.03f, 1.2f, m (CRL)) * sr)), slope = 1 - 1 / expr (1.2f, 20, m (CRT)), mk = expr (1, 8, m (CMU)), sck = 1 - std::exp (-6.2832f * expr (15, 500, m (CSC)) / sr), cmx = m (CMX), mv = m (MVL) * m (MVL) * 1.75f; const float lrel = 1 - std::exp (-1 / (.08f * sr));
        for (int i = 0; i < n; ++i)
        {
            dlen += .0006f * (target - dlen); float rd = (float) dw - dlen; if (rd < 0) rd += (float) DN; const int k = (int) rd, k2 = k + 1 >= DN ? 0 : k + 1; const float f = rd - (float) k; float y[2]; for (int c = 0; c < 2; ++c) { float x = dl[c][(size_t) std::min (k, DN - 1)] * (1 - f) + dl[c][(size_t) k2] * f; dlp[c] += lk * (x - dlp[c]); x = dlp[c]; dhp[c] += hk * (x - dhp[c]); y[c] = x - dhp[c]; }
            const float mono = (dsL[i] + dsR[i]) * .7f, inL = dsL[i] * (1 - wd) + mono * wd, inR = dsR[i] * (1 - wd); dl[0][(size_t) dw] = std::tanh (inL + fb * (y[0] * (1 - wd) + y[1] * wd)); dl[1][(size_t) dw] = std::tanh (inR + fb * (y[1] * (1 - wd) + y[0] * wd)); if (++dw >= DN) dw = 0;
            float a = rsL[i] + y[0] * dtr, b = rsR[i] + y[1] * dtr; rv.run (a, b, m (RPD), rlp, rhp);
            float l = mL[i] + y[0] * dlv + a * rl, r = mR[i] + y[1] * dlv + b * rl;
            if (dmix > .001f) { const float dl1 = (std::tanh (l * dg + sy) - dc0) * dn, dr1 = (std::tanh (r * dg + sy) - dc0) * dn; l += dmix * (dl1 - l); r += dmix * (dr1 - r); }
            chp[0] += sck * (l - chp[0]); chp[1] += sck * (r - chp[1]); const float det = std::max (std::abs (l - chp[0]), std::abs (r - chp[1])); comp += (det > comp ? ca : cr) * (det - comp); float g = 1; if (comp > thr) g = std::pow (thr / comp, slope); gr = g; g = (1 - cmx) + cmx * g * mk; l *= g; r *= g;
            l *= mv; r *= mv; const float hl = l - dcx[0] + .9995f * dcy[0], hr = r - dcx[1] + .9995f * dcy[1]; dcx[0] = l; dcx[1] = r; dcy[0] = hl; dcy[1] = hr; l = hl; r = hr; const float pk = std::max (std::abs (l), std::abs (r)); if (pk * lim > .97f) lim = .97f / pk; else lim += lrel * (1 - lim); l *= lim; r *= lim; peak = std::max (peak * .9998f, std::abs (l)); L[i] = l; R[i] = r;
        }
    }
};
} // namespace hw
