// SCHLAGFERTIG - Klangsynthese der Werkssounds: alles wird zur Laufzeit berechnet, keine fremden Aufnahmen
#pragma once
#include "Engine.h"
#include <functional>

namespace sf {
namespace syn {
constexpr float SR = 44100;
inline float mtof (float m) { return 440 * std::pow (2.f, (m - 69) / 12); }
inline void alloc (Sample& s, double sec, bool stereo) { s.frames = (int) (sec * SR); s.l.assign ((size_t) s.frames, 0.f); s.r.assign (stereo ? (size_t) s.frames : 0, 0.f); s.sr = SR; }
inline void finish (Sample& s, float peak = .92f, bool dc = true) {
    for (auto* v : { &s.l, &s.r }) if (dc && ! v->empty()) { float z = 0, k = .003f; for (auto& x : *v) { z += k * (x - z); x -= z; } }
    float m = 1e-6f; for (auto x : s.l) m = std::max (m, std::fabs (x)); for (auto x : s.r) m = std::max (m, std::fabs (x)); for (auto& x : s.l) x *= peak / m; for (auto& x : s.r) x *= peak / m;
}
inline void tailFade (Sample& s, int n = 400) { for (auto* v : { &s.l, &s.r }) if (! v->empty()) for (int i = 0; i < n && i < s.frames; ++i) (*v)[(size_t) (s.frames - 1 - i)] *= (float) i / n; }
inline float ex (float t, float d) { return std::exp (-t / d); }
struct Osc { double p = 0; float saw (double hz) { const double dt = hz / SR; p += dt; if (p >= 1) p -= 1; double x = 2 * p - 1; if (p < dt) { const double q = p / dt; x -= q + q - q * q - 1; } else if (p > 1 - dt) { const double q = (p - 1) / dt; x -= q * q + q + q + 1; } return (float) x; }
    float sin (double hz) { p += hz / SR; if (p >= 1) p -= 1; return (float) std::sin (2 * kPi * p); } };
struct Pulse { Osc a, b; bool init = false; float tick (double hz, float w) { if (! init) { b.p = w; init = true; } return (a.saw (hz) - b.saw (hz)) * .5f; } };
struct Filt { Svf f; float operator() (float x, float hz, float res, int type) { return f.tick (0, x, std::tan ((float) kPi * std::min (.45f, hz / SR)), 1.95f - 1.85f * res, type); } };

inline void kick (Sample& s, float f0, float amt, float pd, float dec, float click, float drv, float noise) {
    alloc (s, dec * 5 + .05, false); double ph = 0; Rng r; Filt lp;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR, hz = f0 * (1 + amt * ex (t, pd) + amt * .35f * ex (t, pd * .2f)); ph += hz / SR; float x = (float) std::sin (2 * kPi * ph) * ex (t, dec) * std::min (1.f, t * 900 + .1f); x += click * lp (r.b(), 3800, .3f, 0) * ex (t, .004f) + noise * r.b() * ex (t, .035f) * .3f; s.l[(size_t) i] = std::tanh (x * (1 + drv * 6)) ; }
    tailFade (s); finish (s, .95f, false);
}
inline void snare (Sample& s, float f, float dec, float tone, float hz, float snap, uint32_t seed) {
    alloc (s, dec * 6 + .05, false); Osc a, b; Rng r; r.s = seed * 7919 + 1; Filt bp, hp;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR, n = r.b(); const float b1 = a.sin (f * (1 + .6f * ex (t, .012f))) * ex (t, dec * .5f) + .6f * b.sin (f * 1.62f) * ex (t, dec * .3f); s.l[(size_t) i] = std::tanh (1.6f * (b1 * tone + (bp (n, hz, .25f, 2) * .9f + hp (n, hz * 1.8f, .1f, 1) * .5f) * ex (t, dec) + snap * n * ex (t, .003f))); }
    tailFade (s); finish (s);
}
inline void clap (Sample& s, float hz, float dec, float gap, int hits, uint32_t seed) {
    alloc (s, dec * 6 + .1, true); Rng r; r.s = seed * 104729 + 3; Filt a, b, c, d;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR; float e = 0; for (int h = 0; h < hits; ++h) { const float q = t - h * gap; if (q >= 0) e = std::max (e, ex (q, h == hits - 1 ? dec : .005f)); } const float m = r.b(); s.l[(size_t) i] = c (a (m * .7f + r.b() * .3f, hz, .45f, 2), 500, 0, 1) * e; s.r[(size_t) i] = d (b (m * .7f + r.b() * .3f, hz * 1.04f, .45f, 2), 500, 0, 1) * e; }
    tailFade (s); finish (s);
}
inline void hat (Sample& s, float base, float dec, float metal, float hpHz, uint32_t seed) {
    alloc (s, dec * 6 + .02, false); Rng r; r.s = seed * 31337 + 5; static const float ra[6] = {1, 1.342f, 1.231f, 1.652f, 1.935f, 2.283f}; Pulse o[6]; Filt h1, h2;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR; float m = 0; for (int k = 0; k < 6; ++k) m += o[k].tick (base * ra[k], .5f); const float x = m * .3f * metal + r.b() * (1 - metal * .75f); s.l[(size_t) i] = h2 (h1 (x, hpHz, .2f, 1), hpHz * .8f, .1f, 1) * (ex (t, dec) + .5f * ex (t, .004f)); }
    tailFade (s, 200); finish (s, .8f);
}
inline void perc (Sample& s, int kind, float f, float dec, uint32_t seed) {
    alloc (s, dec * 6 + .05, false); Rng r; r.s = seed * 6151 + 9; Osc o[6]; Filt a, b; Pulse p1, p2;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR; float x = 0;
        switch (kind) {
        case 0: x = o[0].sin (f * (1 + .5f * ex (t, .02f))) * ex (t, dec) + .25f * o[1].sin (f * 1.51f) * ex (t, dec * .4f) + .3f * a (r.b(), f * 6, .4f, 2) * ex (t, .008f); break;        // Fell
        case 1: x = o[0].sin (f) * ex (t, dec) + .8f * o[1].sin (f * 1.48f) * ex (t, dec * .5f) + .4f * r.b() * ex (t, .0015f); break;                                                   // Holz
        case 2: x = a (p1.tick (f, .5f) + p2.tick (f * 1.4815f, .5f), f * 3, .4f, 2) * (.6f * ex (t, dec) + .6f * ex (t, .02f)); break;                                                  // Glocke
        case 3: x = a (r.b(), f, .3f, 1) * std::min (1.f, t / (dec * .5f)) * ex (t, dec * .6f); break;                                                                                   // Shaker
        case 4: { static const float q[6] = {1, 2.76f, 5.4f, 8.93f, 1.51f, 3.4f}; for (int k = 0; k < 6; ++k) x += o[k].sin (f * q[k]) * ex (t, dec / (1 + k * .7f)) / (1 + k * .5f); break; } // Metall
        case 5: x = std::tanh (3 * (o[0].sin (f * (1 + 3 * ex (t, .03f))) * ex (t, dec) + .3f * b (r.b(), 2500, .5f, 2) * ex (t, .02f))); break;                                       // Zap
        default: x = (o[0].sin (f * (1 + .1f * std::sin (t * 40))) * .7f + a (r.b(), f * 4, .7f, 2) * .5f) * ex (t, dec) * std::min (1.f, t * 200); break;                               // Tierisch
        } s.l[(size_t) i] = x; }
    tailFade (s); finish (s, .88f);
}
inline void bass (Sample& s, int kind, float note, float dec, float bright, float res) {
    alloc (s, std::min (3.0f, dec * 4 + .15f), false); const float f = mtof (note); Osc a, b, c, d; Pulse p; Filt l1, l2;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR, e = ex (t, dec), fe = ex (t, dec * .35f); float x = 0;
        switch (kind) {
        case 0: x = a.sin (f) + .15f * b.sin (2 * f) * fe; break;                                                                                                                            // Sub
        case 1: x = l2 (l1 (a.saw (f), 90 + 4500 * bright * fe * fe, res, 0), 200 + 5000 * bright * fe, .2f, 0); x = std::tanh (x * 2.2f); break;                                             // Saeure
        case 2: x = l1 (p.tick (f, .5f) + .6f * c.sin (f * .5f), 120 + 3000 * bright * fe, res, 0); break;                                                                                  // Rechteck
        case 3: x = l1 (a.saw (f) + b.saw (f * 1.009f) + c.saw (f * .992f), 160 + 2600 * bright * (.4f + .6f * fe), res, 0); break;                                                       // Reese
        case 4: { const float m = b.sin (f * 2) * (2 + 5 * bright) * fe; a.p += f / SR; if (a.p >= 1) a.p -= 1; x = (float) std::sin (2 * kPi * a.p + m); break; }                       // FM
        case 5: x = std::tanh ((a.sin (f * (1 + .8f * ex (t, .02f))) ) * (1.5f + 6 * bright)); break;                                                                                         // 808-artig, verzerrt
        default: { const float m = std::sin (2 * (float) kPi * t * 5.f) * .5f + .5f; x = std::tanh (3 * l1 (a.saw (f) + b.saw (f * 1.5f) * .5f + p.tick (f * .5f, .3f), 200 + 3200 * bright * m, .7f, 0)); break; } // Growl
        } s.l[(size_t) i] = x * e * std::min (1.f, t * 500); }
    tailFade (s, 800); finish (s, .9f);
}
struct Chord { const char* name; int n; int iv[5]; };
inline const Chord* chords() { static const Chord c[8] = {{"Moll7",4,{0,3,7,10,0}},{"Dur7",4,{0,4,7,11,0}},{"Moll9",5,{0,3,7,10,14}},{"Moll",3,{0,3,7,0,0}},{"Sus",4,{0,5,7,12,0}},{"Dom9",5,{0,4,7,10,14}},{"Quint",3,{0,7,12,0,0}},{"Moll11",5,{0,3,7,14,17}}}; return c; }
inline void chord (Sample& s, int ci, int kind, float dec, float bright) {
    alloc (s, std::min (4.f, dec * 4.5f + .1f), true); const auto& C = chords()[ci]; std::vector<Osc> o ((size_t) C.n * 4); Filt fl, fr, gl, gr; Pulse pu[5];
    for (int k = 0; k < C.n * 4; ++k) o[(size_t) k].p = hash01 (k, ci + 3);
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR; float L = 0, R = 0;
        for (int k = 0; k < C.n; ++k) { const float f = mtof (60.f + C.iv[k]), pan = k & 1 ? .3f : .7f; Osc* q = &o[(size_t) k * 4]; float x = 0;
            switch (kind) { case 0: { const float a = q[0].saw (f * .997), b = q[1].saw (f * 1.003), c = q[2].saw (f * .5) * .4f; L += a + c; R += b + c; continue; }
                case 1: { q[1].p += f * 2 / SR; const float m = (float) std::sin (2 * kPi * q[1].p) * 1.6f * ex (t, dec * .4f); q[0].p += f / SR; x = (float) std::sin (2 * kPi * q[0].p + m) + .12f * q[2].sin (f * 14) * ex (t, .05f); break; }   // E-Piano
                case 2: x = q[0].sin (f) + .6f * q[1].sin (f * 2) + .35f * q[2].sin (f * 3) + .2f * q[3].sin (f * 6); break;                                                              // Orgel
                default: x = pu[k].tick (f, .5f + .35f * std::sin (t * 3 + k)); break; }
            L += x * pan; R += x * (1 - pan); }
        const float fe = ex (t, dec * .5f), hz = 220 + 7000 * bright * fe, e = ex (t, dec) * std::min (1.f, t * 400); s.l[(size_t) i] = gl (fl (L, hz, .35f, 0), hz * 1.3f, .1f, 0) * e; s.r[(size_t) i] = gr (fr (R, hz, .35f, 0), hz * 1.3f, .1f, 0) * e; }
    tailFade (s, 1500); finish (s, .85f);
}
// Nahtlos geloopte Flaeche: alle Teiltoene haben ganzzahlige Perioden in der Laenge
inline void pad (Sample& s, int ci, int kind, float bright, uint32_t seed) {
    const double sec = 4; alloc (s, sec, true); const auto& C = chords()[ci]; Rng r; r.s = seed * 7907 + 11; constexpr int TB = 4096; static std::vector<float> sn; if (sn.empty()) { sn.resize (TB); for (int i = 0; i < TB; ++i) sn[(size_t) i] = (float) std::sin (2 * kPi * i / TB); }
    for (int k = 0; k < C.n; ++k) for (int u = 0; u < 3; ++u) { const double f = mtof (60.f + C.iv[k]) * (1 + (u - 1) * .004);
        for (int h = 1; h <= 14; ++h) { if (kind == 1 && h % 2 == 0) continue; if (f * h > 9000) break; float a = std::pow ((float) h, kind == 2 ? -.6f : -1.25f) * std::exp (-h * (1 - bright) * .5f); if (kind == 2) a *= r.f() * r.f() * 2;
            const uint32_t cyc = (uint32_t) std::floor (f * h * sec + .5); const float pan = r.f(), lf = (float) (1 + r.u() % 3), lp = r.f(), dp = .75f * r.f(); double p = r.f() * TB; const double inc = (double) cyc * TB / s.frames, li = lf * TB / s.frames; double q = lp * TB;
            for (int i = 0; i < s.frames; ++i) { const float x = sn[(size_t) ((int) p & (TB - 1))] * a * (1 - dp * .5f + dp * .5f * sn[(size_t) ((int) q & (TB - 1))]); p += inc; q += li; s.l[(size_t) i] += x * pan; s.r[(size_t) i] += x * (1 - pan); } } }
    finish (s, .75f, false); s.bpm = 120;
}
inline void lead (Sample& s, int kind, float dec, float bright) {
    alloc (s, std::min (3.f, dec * 5 + .05f), false); const float f = mtof (60); Osc a, b, c; Pulse p; Filt l; std::vector<float> ks ((size_t) (SR / f)); Rng r; r.s = 4242u + (uint32_t) (bright * 100); for (auto& x : ks) x = r.b(); size_t ki = 0; float kz = 0;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR; float x = 0;
        switch (kind) { case 0: x = l (a.saw (f) + b.saw (f * 1.006f), 300 + 9000 * bright * ex (t, dec * .5f), .5f, 0); break;
            case 1: { b.p += f * 3.5 / SR; a.p += f / SR; x = (float) std::sin (2 * kPi * a.p + 3 * bright * ex (t, dec * .4f) * std::sin (2 * kPi * b.p)); break; }     // Glocke
            case 2: { const float o = ks[ki]; kz = .5f * (o + kz) ; ks[ki] = kz * .5f + o * .5f * (.985f + .012f * bright); ks[ki] *= .998f; if (++ki >= ks.size()) ki = 0; x = o; break; }   // Saite
            case 3: x = p.tick (f, .25f) * (std::fmod (t, .06f) < .03f ? 1.f : .7f); break;                                                                                                 // Chip
            default: x = std::tanh (4 * (a.saw (f) + b.saw (f * 1.5f) * .7f + c.saw (f * 2.01f) * .5f)); x = l (x, 800 + 6000 * bright * ex (t, dec), .3f, 0); break; }
        s.l[(size_t) i] = x * ex (t, dec) * std::min (1.f, t * 700); }
    tailFade (s, 600); finish (s, .85f);
}
inline void vox (Sample& s, int va, int vb, float note, float dec, bool noisy, uint32_t seed) {
    static const float F[5][3] = {{730,1090,2440},{530,1840,2480},{270,2290,3010},{570,840,2410},{300,870,2240}}; alloc (s, dec * 3.5 + .1, true); Rng r; r.s = seed * 911 + 7; Osc a, b; Filt f[6]; const float hz = mtof (note);
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR, m = std::min (1.f, t / (dec * .8f)), v = 1 + .006f * std::sin (t * 34) * m; float src = noisy ? r.b() * .8f : a.saw (hz * v) + r.b() * .06f, sr2 = noisy ? r.b() * .8f : b.saw (hz * v * 1.007f) + r.b() * .06f, x = 0, y = 0;
        for (int k = 0; k < 3; ++k) { const float q = F[va][k] + (F[vb][k] - F[va][k]) * m; const float g = k == 0 ? 1.f : k == 1 ? .7f : .35f; x += f[k] (src, q, .93f, 2) * g; y += f[3 + k] (sr2, q, .93f, 2) * g; }
        const float e = std::min (1.f, t * 60) * ex (std::max (0.f, t - dec * .5f), dec * .6f); s.l[(size_t) i] = x * e; s.r[(size_t) i] = y * e; }
    tailFade (s, 1500); finish (s, .85f);
}
inline void fxs (Sample& s, int kind, float sec, uint32_t seed) {
    alloc (s, sec, true); Rng r; r.s = seed * 50021 + 13; Filt a, b, c; Osc o, o2; float h = 0, hz = 400;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR, q = t / sec; float x = 0, y = 0;
        switch (kind) { case 0: x = a (r.b(), 200 * std::pow (50.f, q), .6f, 2) * q * q; y = b (r.b(), 220 * std::pow (50.f, q), .6f, 2) * q * q; break;                 // Anstieg
            case 1: x = a (r.b(), 12000 * std::pow (.01f, q), .4f, 0) * (1 - q) * (1 - q); y = b (r.b(), 11000 * std::pow (.01f, q), .4f, 0) * (1 - q) * (1 - q); break;       // Fall
            case 2: x = std::tanh (3 * o.sin (45 + 120 * ex (t, .15f)) * ex (t, sec * .25f)) + a (r.b(), 900 * ex (t, .5f) + 80, .2f, 0) * ex (t, sec * .2f); y = x * .8f + b (r.b(), 700, .2f, 0) * .3f * ex (t, sec * .2f); break;  // Einschlag
            case 3: if (i % 2205 == 0) { h = r.f(); hz = 200 * std::pow (30.f, h); } x = (float) (o.sin (hz) > 0 ? .7 : -.7) * (h > .35f ? 1.f : 0.f); y = o2.sin (hz * 1.5f) * (h < .8f ? 1.f : 0.f); x *= 1 - q; y *= 1 - q; break;    // Datenfunk
            case 4: x = o.sin (300 + 5000 * q * q) * (.5f + .5f * std::sin (t * t * 90)); y = o2.sin (303 + 5030 * q * q) * (.5f + .5f * std::sin (t * t * 90 + 1)); x *= 1 - q * .3f; y *= 1 - q * .3f; break;                               // Sirene
            default: x = c (o.saw (55 * std::pow (8.f, q)) + o2.saw (55.6f * std::pow (8.f, q)), 300 + 8000 * q, .5f, 0); y = x * (.7f + .3f * std::sin (t * 30)); x *= .7f + .3f * std::cos (t * 30); break; }
        s.l[(size_t) i] = x; s.r[(size_t) i] = y; }
    tailFade (s, 1000); finish (s, .85f);
}
inline void texture (Sample& s, int kind, uint32_t seed) {
    const float sec = 4; alloc (s, sec, true); Rng r; r.s = seed * 7 + 99991; Filt a, b, c, d; float pl = 0, pr = 0, el = 0, er = 0;
    for (int i = 0; i < s.frames; ++i) { const float t = i / SR; float x = 0, y = 0, lf = .5f + .5f * std::sin (2 * (float) kPi * t / sec);
        switch (kind) { case 0: if (r.f() < .0006f) pl = r.b(); if (r.f() < .0006f) pr = r.b(); pl *= .72f; pr *= .72f; x = pl + a (r.b(), 3000, .1f, 2) * .03f; y = pr + b (r.b(), 3000, .1f, 2) * .03f; break;   // Knistern
            case 1: if (r.f() < .012f) el = .2f + r.f() * .5f; if (r.f() < .012f) er = .2f + r.f() * .5f; el *= .985f; er *= .985f; x = a (r.b(), 5200, .4f, 2) * (el + .12f); y = b (r.b(), 4700, .4f, 2) * (er + .12f); break;   // Regen
            case 2: x = a (r.b(), 180 + 500 * lf, .75f, 2); y = b (r.b(), 200 + 650 * (1 - lf), .75f, 2); break;                                                                 // Wind
            case 3: x = std::tanh (4 * a (r.b(), 110, .97f, 2)) + .3f * c (r.b(), 437, .97f, 2); y = std::tanh (4 * b (r.b(), 110.5f, .97f, 2)) + .3f * d (r.b(), 555, .97f, 2); break;     // Maschinenraum
            default: x = a (r.b(), 1200 + 900 * lf, .95f, 2) + .7f * c (r.b(), 330, .96f, 2); y = b (r.b(), 1800 - 700 * lf, .95f, 2) + .7f * d (r.b(), 392, .96f, 2); break; }
        s.l[(size_t) i] = x; s.r[(size_t) i] = y; }
    const int xf = 8000; for (auto* v : { &s.l, &s.r }) { for (int i = 0; i < xf; ++i) { const float q = (float) i / xf; (*v)[(size_t) i] = (*v)[(size_t) i] * std::sqrt (q) + (*v)[(size_t) (s.frames - xf + i)] * std::sqrt (1 - q); } v->resize ((size_t) (s.frames - xf)); }
    s.frames -= xf; finish (s, .7f); s.bpm = 120;
}
} // namespace syn

} // namespace sf
