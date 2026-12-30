// KABELBAUM - Klangkern: frei verkabelbares Modularsystem (C++17, ohne Abhaengigkeiten)
// Pegel: Audio etwa -1..1, Steuerspannung 0..1, Tonhoehe 0.1 pro Oktave, Pulse 0.4..1 fuer 4 ms
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace kb {
constexpr int MaxP = 72, MaxIn = 16, MaxOut = 8, MaxMods = 64, Ctl = 16, NumSlots = 32;
constexpr float Pi = 3.14159265f;
enum Type { TAKT, STUFEN, RINGE, KOMPLEX, DOPPEL, TOR, KURVEN, ZUFALL, RESO, BANK, SCHIEBER, ZEIT, FEDER, SPANN, RASTER, WEICHE, TAST, SUMME, NumTypes };

inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; } // NaN-sicher genug: Eingaben werden vorher geprueft
inline float sin1(float ph) { // Phase in Umdrehungen
    ph -= .25f; ph -= std::floor(ph); float x = ph < .5f ? ph * 4 - 1 : 3 - ph * 4;
    const float a = x * (Pi / 2), b = a * a; return -a * (1.f - b * (.16666667f - b * (.00833333f - b * .000198f))) ;
}
inline float exp2f_(float x) { x = clampf(x, -30.f, 30.f); const float f = std::floor(x), r = x - f; union { uint32_t i; float f; } u; u.i = (uint32_t)((int)f + 127) << 23; return u.f * (1.f + r * (.6931472f + r * (.2402265f + r * (.0555041f + r * .0096181f + r * r * .0013333f)))); }
inline float sat(float x) { x = clampf(x, -3.f, 3.f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float noteHz(float n) { return 440.f * exp2f_((n - 69.f) / 12.f); }

struct Rng { uint32_t s = 1; uint32_t n() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float u() { return (float)(n() >> 8) * (1.f / 16777216.f); } float b() { return u() * 2 - 1; } };
struct Trig { bool hi = false; bool operator()(float v) { if (!hi && v > .25f) { hi = true; return true; } if (hi && v < .1f) hi = false; return false; } };
struct Pulse { int n = 0; float a = 0; void fire(float h, float sr) { a = h; n = (int)(sr * .004f); } float operator()() { return n > 0 ? (--n, a) : 0.f; } };

struct Ctx { float sr = 48000; double beat = 0, bpm = 124; bool run = false; float keyTon = 0, keyVel = 0; bool keyGate = false; int keyHits = 0; };

struct Mod {
    int id = 0, type = 0, np = 0; bool fresh = true; uint32_t conn = 0; float p[MaxP] {}, s[MaxP] {}, view[4] {}; Rng rng;
    virtual ~Mod() = default;
    virtual void prep(float) {}
    virtual void ctl(const Ctx&) {}
    virtual void tick(const float* in, float* out, const Ctx&) = 0;
    virtual void sync(long) {}
    void smooth(bool snap) { for (int i = 0; i < np; ++i) s[i] = snap ? p[i] : s[i] + (p[i] - s[i]) * .12f; }
    bool has(int j) const { return (conn >> j) & 1; }
};

// ---------------------------------------------------------------- Zeit
inline double tickDiv(int o) { static const double d[6] = { .25, .5, 1, 4, 1.0 / 6, 16 }; return d[o]; }
struct Takt : Mod { // 0 Swing
    long k[6] {}; Pulse q[7]; bool was = false;
    double at(int o, long i) const { return (double)i * tickDiv(o) + (o == 0 && (i & 1) ? (double)clampf(p[0], 0, .7f) * .25 : 0.0); }
    long next(int o, double beat) const { long i = (long)std::floor(beat / tickDiv(o)) - 1; while (at(o, i) < beat - 1e-7) ++i; return std::max(0L, i); }
    void jump(double beat) { for (int o = 0; o < 6; ++o) k[o] = next(o, beat); was = false; }
    void tick(const float*, float* out, const Ctx& c) override {
        if (c.run) { if (!was) q[6].fire(1, c.sr); for (int o = 0; o < 6; ++o) if (c.beat >= at(o, k[o])) { q[o].fire(1, c.sr); ++k[o]; if (o == 2) view[0] = 1; } }
        was = c.run; for (int o = 0; o < 7; ++o) out[o] = q[o](); out[7] = c.run ? 1.f : 0.f; view[0] *= .9997f;
    }
};
struct Stufen : Mod { // 0 Laenge 1 Umfang A (Okt) 2 Umfang B 3 Gleiten 4 Richtung 5..20 A 21..36 B 37..52 Pulse
    long n = -1; int pos = 0; Trig ck, rs; Pulse a, b, all, end; float cv = 0, g = 1;
    void sync(long k) override { n = k; }
    void ctl(const Ctx& c) override { g = p[3] < .002f ? 1.f : 1.f - std::exp(-1.f / (p[3] * .25f * c.sr)); }
    void tick(const float* in, float* out, const Ctx& c) override {
        const int L = (int)clampf(p[0], 1, 16); if (rs(in[1])) n = -1;
        if (ck(in[0])) { ++n; const long m = n < 0 ? 0 : n; const int d = (int)p[4];
            if (d == 1) pos = L - 1 - (int)(m % L); else if (d == 2 && L > 1) { const int w = (int)(m % (2 * L - 2)); pos = w < L ? w : 2 * L - 2 - w; } else if (d == 3) pos = (int)(rng.n() % (uint32_t)L); else pos = (int)(m % L);
            const int f = (int)p[37 + pos]; if (f & 1) a.fire(1, c.sr); if (f & 2) b.fire(1, c.sr); all.fire(1, c.sr); if (m % L == L - 1) end.fire(1, c.sr); view[0] = (float)pos; }
        cv += (p[5 + pos] * p[1] * .1f - cv) * g; out[0] = cv; out[1] = p[21 + pos] * p[2]; out[2] = a(); out[3] = b(); out[4] = all(); out[5] = end();
    }
};
struct Ringe : Mod { // 0..63 Schritte (0/1/2) 64..67 Laenge 68 Akzent
    long n = -1; Trig ck, rs; Pulse q[4];
    void sync(long k) override { n = k; }
    void tick(const float* in, float* out, const Ctx& c) override {
        if (rs(in[1])) n = -1;
        if (ck(in[0])) { ++n; const long m = n < 0 ? 0 : n; for (int r = 0; r < 4; ++r) { const int st = (int)(m % (long)clampf(p[64 + r], 1, 16)); view[r] = (float)st; const int v = (int)p[r * 16 + st]; if (v) q[r].fire(v > 1 ? 1.f : 1.f - clampf(p[68], 0, 1) * .6f, c.sr); } }
        for (int r = 0; r < 4; ++r) out[r] = q[r]();
    }
};
struct Weiche : Mod { // je Weg: Chance, Wiederholungen, Abstand ms, Teiler
    struct W { Trig t; Pulse a, b; int left = 0, cnt = 0, wait = 0, i = 0; float h = 0; } w[2];
    void sync(long) override { w[0].cnt = w[1].cnt = 0; }
    void tick(const float* in, float* out, const Ctx& c) override {
        for (int k = 0; k < 2; ++k) { auto& x = w[k]; const float* q = p + k * 4;
            if (x.t(in[k]) && x.cnt++ % (int)clampf(q[3], 1, 16) == 0) { if (rng.u() < q[0]) { x.h = in[k]; x.a.fire(x.h, c.sr); x.left = (int)clampf(q[1], 1, 8) - 1; x.wait = (int)(clampf(q[2], 5, 400) * .001f * c.sr); view[k] = 1; } else x.b.fire(in[k], c.sr); }
            if (x.left > 0 && --x.wait <= 0) { --x.left; x.h *= .93f; x.a.fire(std::max(.3f, x.h), c.sr); x.wait = (int)(clampf(q[2], 5, 400) * .001f * c.sr); }
            out[k * 2] = x.a(); out[k * 2 + 1] = x.b(); view[k] *= .9997f; }
    }
};
// ---------------------------------------------------------------- Klangquellen
struct Komplex : Mod { // 0 Ton 1 Fein 2 Verhaeltnis 3 Mod-Form 4 FM 5 FM-CV 6 AM 7 Falten 8 Falten-CV 9 Symmetrie
    float a = 0, b = 0, h[12] {}, dc = 0, fz = 0; int w = 0; Trig t;
    void tick(const float* in, float* out, const Ctx& c) override {
        if (t(in[3])) a = b = 0;
        const float f = std::min(noteHz(s[0] + s[1] + in[0] * 120.f), c.sr * .4f), dt = f / c.sr * .25f, dm = std::min(.12f, dt * s[2]);
        const float fm = clampf(s[4] + in[1] * s[5], 0, 1.5f), fold = clampf(s[7] + in[2] * s[8], 0, 1.5f), g = 1.f + fold * fold * 7.f; fz += (fm - fz) * .05f; const float ix = fz * fz * 1.2f; float m = 0, y = 0;
        for (int i = 0; i < 4; ++i) {
            b += dm; if (b >= 1) b -= 1; m = sin1(b); if (s[3] > .01f) m += (sat(m * 5.f) - m) * s[3]; m += in[4];
            a += dt; if (a >= 1) a -= 1; y = sin1(a + ix * m); const float am = 1.f - s[6] * (.5f + .5f * m);
            const float drive = y * g + s[9] * fold * 1.5f; y += (sin1(drive * .25f) - y) * std::min(1.f, fold * 6.f);
            h[w] = y * am; w = w == 11 ? 0 : w + 1;
        }
        static const float k[12] = { .0075f, .0275f, .0625f, .105f, .1375f, .16f, .16f, .1375f, .105f, .0625f, .0275f, .0075f };
        float o = 0; for (int i = 0; i < 12; ++i) o += h[(w + i) % 12] * k[i];
        dc += (o - dc) * .0006f; out[0] = o - dc; out[1] = sin1(a); out[2] = m;
    }
};
struct Doppel : Mod { // je Welle: Ton, Fein, Form, Hub, Pegel
    struct O { float ph = 0; Trig t; } o[2];
    static float blep(float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
    void tick(const float* in, float* out, const Ctx& c) override {
        out[2] = 0;
        for (int k = 0; k < 2; ++k) { auto& x = o[k]; const float* q = s + k * 5; if (x.t(in[k * 3 + 2])) x.ph = 0;
            const float d = std::min(noteHz(q[0] + q[1] + in[k * 3] * 120.f + in[k * 3 + 1] * q[3] * 60.f) / c.sr, .45f); const float f = q[2]; float y;
            const float saw = f > .01f ? x.ph * 2 - 1 - blep(x.ph, d) : 0.f;
            if (f <= .5f) { y = sin1(x.ph); if (f > .01f) y += (-saw * .8f - y) * f * 2; }
            else { const float z = x.ph + .5f - (x.ph >= .5f ? 1.f : 0.f), pu = (x.ph < .5f ? .7f : -.7f) + .7f * (blep(x.ph, d) - blep(z, d)); y = -saw * .8f + (pu + saw * .8f) * (f - .5f) * 2; }
            x.ph += d; if (x.ph >= 1) x.ph -= 1; out[k] = y * q[4]; out[2] += out[k] * .6f; }
    }
};
struct Zufall : Mod { // 0 Tempo Hz 1 Stufen 2 Streuung 3 Chance
    float b0 = 0, b1 = 0, b2 = 0, dk = 0, x0 = .5f, x1 = .5f, ph = 0, qv = .5f, sv = .5f; Trig a, b; Pulse m;
    void tick(const float* in, float* out, const Ctx& c) override {
        const float w = rng.b(); b0 = .99765f * b0 + w * .0990460f; b1 = .963f * b1 + w * .2965164f; b2 = .57f * b2 + w * 1.0526913f; dk += (w - dk) * .012f;
        ph += clampf(s[0], .01f, 60) / c.sr; if (ph >= 1) { ph -= 1; x0 = x1; x1 = rng.u(); }
        const bool ta = a(in[0]), tb = b(in[1]) || (ta && !has(1));
        if (ta) { const int n = (int)clampf(p[1], 2, 12); qv = (float)(rng.n() % (uint32_t)n) / (float)(n - 1); if (rng.u() < p[3]) m.fire(1, c.sr); }
        if (tb) { const float u = rng.u(), z = (rng.u() + rng.u() + rng.u()) / 3; sv = z + (u - z) * clampf(p[2], 0, 1); view[1] = sv; }
        out[0] = w * .6f; out[1] = (b0 + b1 + b2 + w * .1848f) * .18f; out[2] = dk * 5.f; out[3] = x0 + (x1 - x0) * (.5f - .5f * sin1(ph * .5f + .25f)); out[4] = qv; out[5] = sv; out[6] = m(); view[0] = out[3];
    }
};
struct Tast : Mod { // 0 Oktave 1 Gleiten
    float t = 0; int hits = 0; Pulse q; bool init = false;
    void tick(const float*, float* out, const Ctx& c) override {
        if (!init) { init = true; hits = c.keyHits; }
        if (hits != c.keyHits) { hits = c.keyHits; q.fire(.4f + .6f * c.keyVel, c.sr); }
        const float g = p[1] < .002f ? 1.f : 1.f / (1.f + p[1] * .3f * c.sr); t += (c.keyTon + p[0] * .1f - t) * g; out[0] = t; out[1] = c.keyGate ? 1.f : 0.f; out[2] = c.keyVel; out[3] = q(); view[0] = out[1];
    }
};
// ---------------------------------------------------------------- Formen
struct Tor : Mod { // je Kanal: Offen, CV, Nachklang, Modus (0 Filter, 1 beides, 2 Pegel)
    struct K { float v = 0, z1 = 0, z2 = 0; } k[4]; float up = 0, dn[4] {};
    void ctl(const Ctx& c) override { up = 1 - std::exp(-1.f / (.0008f * c.sr)); for (int i = 0; i < 4; ++i) dn[i] = 1.f / ((.004f * std::pow(300.f, clampf(p[i * 4 + 2], 0, 1))) * c.sr); }
    void tick(const float* in, float* out, const Ctx& c) override {
        float mix = 0;
        for (int i = 0; i < 4; ++i) { auto& x = k[i]; const float* q = s + i * 4; const float t = clampf(q[0] + in[4 + i] * q[1], 0, 1);
            x.v += t > x.v ? (t - x.v) * up : (t - x.v) * std::min(1.f, dn[i] / (.35f + .9f * (1 - x.v))); // Fotowiderstand: erst schnell, dann traege
            const int m = (int)p[i * 4 + 3]; float y = in[i];
            if (m < 2) { const float f = std::min(18.f * exp2f_(x.v * 10.f) / c.sr, .3f), g = f * 6.2831853f / (1 + f * 6.2831853f); x.z1 += (y - x.z1) * g; x.z2 += (x.z1 - x.z2) * g; y = x.z2; }
            if (m > 0) y *= m == 2 ? x.v * x.v : x.v; view[i] = x.v; out[i] = y; mix += y; }
        out[4] = mix * .6f;
    }
};
struct Kurven : Mod { // je Kanal: Anstieg s, Abfall s, Modus (0 einmal, 1 halten, 2 zyklisch); 12 Biegung
    struct E { int st = 0; float v = 0, a = 1; Trig t; Pulse e; } e[4];
    void tick(const float* in, float* out, const Ctx& c) override {
        const float cu = clampf(s[12], 0, 1) * 3;
        for (int i = 0; i < 4; ++i) { auto& x = e[i]; const float* q = p + i * 3; const int m = (int)q[2];
            if (x.t(in[i])) { x.st = 1; x.a = in[i]; } if (m == 2 && !x.st) { x.st = 1; if (!has(i)) x.a = 1; }
            if (x.st == 1) { x.v += 1.f / (std::max(.0005f, q[0]) * c.sr); if (x.v >= 1) { x.v = 1; x.st = m == 1 && in[i] > .1f ? 3 : 2; } }
            else if (x.st == 3) { if (in[i] < .1f) x.st = 2; }
            else if (x.st == 2) { x.v -= 1.f / (std::max(.002f, q[1]) * c.sr); if (x.v <= 0) { x.v = 0; x.st = 0; x.e.fire(1, c.sr); } }
            const float r = x.v; out[i] = x.a * (r + ((cu <= 1 ? r + (r * r - r) * cu : cu <= 2 ? r * r + (r * r * r - r * r) * (cu - 1) : r * r * r + (r * r * r * r - r * r * r) * (cu - 2)) - r)); view[i] = out[i]; out[4 + i] = x.e(); }
    }
};
struct Reso : Mod { // je Filter: Hz, Resonanz, Modus (TP/BP/HP), CV, Druck
    struct F { float a = 0, b = 0; } f[2];
    void tick(const float* in, float* out, const Ctx& c) override {
        for (int i = 0; i < 2; ++i) { auto& x = f[i]; const float* q = s + i * 5; const float hz = clampf(q[0] * exp2f_(in[i * 2 + 1] * q[3] * 5.f), 16, c.sr * .42f), w = Pi * hz / c.sr;
            const float g = w * (1 + w * w * (.3333f + w * w * .1333f)) , k = 2.f - clampf(q[1], 0, 1) * 1.985f, u = q[4] > .01f ? sat(in[i * 2] * (1 + q[4] * 6)) * (1 - q[4] * .4f) : in[i * 2];
            const float d = 1 / (1 + g * (g + k)), hp = (u - (g + k) * x.a - x.b) * d, bp = g * hp + x.a, lp = g * bp + x.b; x.a = sat((g * hp + bp) * .25f) * 4; x.b = g * bp + lp;
            const int m = (int)p[i * 5 + 2]; out[i] = m == 0 ? lp : m == 1 ? bp * (.5f + .5f * k) : hp; }
    }
};
struct Bank : Mod { // 0..9 Baender 10 Kipp-CV
    struct F { float a = 0, b = 0, g = 0; } f[10]; float gn[10] {};
    void prep(float sr) override { for (int i = 0; i < 10; ++i) f[i].g = std::tan(Pi * std::min(95.f * std::pow(1.68f, (float)i), sr * .4f) / sr); }
    void tick(const float* in, float* out, const Ctx&) override {
        float o[2] {}; const float k = .42f;
        for (int i = 0; i < 10; ++i) { auto& x = f[i]; const float d = 1 / (1 + x.g * (x.g + k)), hp = (in[0] - (x.g + k) * x.a - x.b) * d, bp = x.g * hp + x.a, lp = x.g * bp + x.b; x.a = x.g * hp + bp; x.b = x.g * bp + lp;
            const float t = clampf(s[i] + in[1] * s[10] * (((float)i - 4.5f) / 4.5f), 0, 1.2f); o[i & 1] += bp * k * t * t * 2.2f; }
        out[0] = o[0] + o[1]; out[1] = o[1]; out[2] = o[0];
    }
};
struct Schieber : Mod { // 0 Hz 1 CV 2 Anteil
    float ph = 0, d1 = 0;
    struct A { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; float run(float x, float c) { const float y = c * (x + y2) - x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } } a[4], b[4];
    void tick(const float* in, float* out, const Ctx& c) override {
        static const float ca[4] = { .6923878f, .9360654322959f, .9882295226860f, .9987488452737f }, cb[4] = { .4021921162426f, .8561710882420f, .9722909545651f, .9952884791278f };
        float i = in[0], q = in[0]; for (int k = 0; k < 4; ++k) { i = a[k].run(i, ca[k] * ca[k]); q = b[k].run(q, cb[k] * cb[k]); } const float id = d1; d1 = i; i = id;
        ph += clampf(s[0] + in[1] * s[1] * 1000.f, -4000, 4000) / c.sr; ph -= std::floor(ph); const float co = sin1(ph + .25f), si = sin1(ph), m = s[2];
        out[0] = in[0] * (1 - m) + (i * co - q * si) * m; out[1] = in[0] * (1 - m) + (i * co + q * si) * m; out[2] = in[0] * (1 - m) + in[0] * si * m;
    }
};
struct Zeit : Mod { // 0 Zeit in 16teln 1 Rueckkopplung 2 Ton 3 Wobbel 4 Versatz B
    std::vector<float> d; int w = 0; float t = 0, lp = 0, hp = 0, ph = 0;
    void prep(float sr) override { d.assign((size_t)(sr * 4.2f), 0.f); }
    float rd(float dt) const { const int n = (int)d.size(); float r = (float)w - dt; if (r < 0) r += (float)n; const int i = (int)r; const float f = r - (float)i; const float a = d[(size_t)(i % n)], b = d[(size_t)((i + 1) % n)]; return a + (b - a) * f; }
    void tick(const float* in, float* out, const Ctx& c) override {
        const float mx = c.sr * 4.f, tt = clampf(p[0] * (1 + in[1] * .5f) * 15.f / (float)c.bpm * c.sr, 32, mx); if (t < 1) t = tt; t += (tt - t) * .00012f;
        ph += .7f / c.sr; if (ph > 1) ph -= 1; const float wb = s[3] * s[3] * .0025f * c.sr * (1 + sin1(ph)); const float y = rd(clampf(t + wb, 8, mx));
        const float f = .04f + s[2] * s[2] * .6f; lp += (y - lp) * f; hp += (lp - hp) * .012f; const float q = lp - hp;
        d[(size_t)w] = sat(in[0] + q * clampf(s[1], 0, 1.02f)); if (++w >= (int)d.size()) w = 0; out[0] = q; out[1] = rd(clampf(t * (1.f - .5f * s[4]) + wb, 8, mx)) * .8f;
    }
};
struct Feder : Mod { // 0 Laenge 1 Farbe 2 Vorlauf ms 3 Feder
    struct L { std::vector<float> d; int w = 0; float z = 0; } l[8]; std::vector<float> pre; int pw = 0; float ap[2][24] {}, hp = 0, g[8] {}; struct D { std::vector<float> d; int w = 0; } df[3]; float ph = 0;
    void prep(float sr) override { static const float ms[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 61.9f, 71.3f, 79.9f }, dm[3] = { 4.7f, 7.9f, 12.3f }; for (int i = 0; i < 8; ++i) l[i].d.assign((size_t)(sr * ms[i] * .001f), 0.f); for (int i = 0; i < 3; ++i) df[i].d.assign((size_t)(sr * dm[i] * .001f), 0.f); pre.assign((size_t)(sr * .25f), 0.f); }
    void ctl(const Ctx& c) override { const float rt = .25f * std::pow(32.f, clampf(p[0], 0, 1)); for (int i = 0; i < 8; ++i) g[i] = std::pow(10.f, -3.f * (float)l[i].d.size() / (rt * c.sr)); }
    void tick(const float* in, float* out, const Ctx& c) override {
        pre[(size_t)pw] = in[0]; int r = pw - (int)(clampf(p[2], 0, 240) * .001f * c.sr); if (r < 0) r += (int)pre.size(); if (++pw >= (int)pre.size()) pw = 0; float x = pre[(size_t)r];
        hp += (x - hp) * .018f; x -= hp;
        if (s[3] > .01f) { float y = x; for (int i = 0; i < 24; ++i) { const float v = y - .6f * ap[0][i]; y = ap[0][i] + .6f * v; ap[0][i] = v; } x += (y - x) * s[3]; }
        for (auto& q : df) { float& m = q.d[(size_t)q.w]; const float v = x - .62f * m, y = m + .62f * v; m = v; x = y; if (++q.w >= (int)q.d.size()) q.w = 0; }
        float v[8], sum = 0; const float dmp = .06f + s[1] * s[1] * .8f; for (int i = 0; i < 8; ++i) { auto& q = l[i]; const float y = q.d[(size_t)q.w]; q.z += (y - q.z) * dmp; v[i] = q.z * g[i]; sum += v[i]; } sum *= .25f;
        for (int i = 0; i < 8; ++i) { auto& q = l[i]; q.d[(size_t)q.w] = x * .5f + v[i] - sum + 1e-18f; if (++q.w >= (int)q.d.size()) q.w = 0; }
        out[0] = (v[0] - v[2] + v[4] - v[6]) * .9f; out[1] = (v[1] - v[3] + v[5] - v[7]) * .9f;
    }
};
// ---------------------------------------------------------------- Steuerspannung
struct Spann : Mod { // je Kanal: Faktor, Versatz
    void tick(const float* in, float* out, const Ctx&) override { float m = 0; for (int i = 0; i < 4; ++i) { out[i] = in[i] * s[i * 2] + s[i * 2 + 1]; m += out[i]; view[i] = clampf(out[i], 0, 1); } out[4] = m; }
};
struct Raster : Mod { // 0 Skala 1 Grundton 2 Umfang 3 Oktave
    float q = 0, held = 0; Trig t; Pulse c1; int last = 999;
    static int mask(int i) { static const int m[10] = { 0xFFF, 0x5AD, 0x6AD, 0x4A9, 0x295, 0xAB5, 0x5AB, 0x489, 0x481, 0x001 }; return m[std::clamp(i, 0, 9)]; } // chrom, moll, dorisch, moll-penta, dur-penta, dur, phrygisch, mollakkord, quinte+sept, grundton
    void tick(const float* in, float* out, const Ctx& c) override {
        const bool tr = t(in[2]); if (!has(2) || tr) held = in[0];
        const int mk = mask((int)p[0]); const float v = held * 120.f * p[2] + .02f; int n = (int)std::floor(v + .5f), best = n; float bd = 99; for (int k = n - 6; k <= n + 6; ++k) if ((mk >> (((k % 12) + 12) % 12)) & 1) { const float dd = std::fabs((float)k - v); if (dd < bd) { bd = dd; best = k; } }
        if (best != last) { last = best; c1.fire(1, c.sr); } out[0] = ((float)best + std::floor(p[1] + .5f) + p[3] * 12.f) / 120.f + in[1]; out[1] = c1();
    }
};
struct Summe : Mod { // 0..31 je Kanal: Pegel, Lage, Echo, Hall; 32/33 Rueckwege 34 Ducken 35 Saettigung 36 Lautstaerke 37 Verdichten
    float d = 0, env = 0, gl[8] {}, gr[8] {}, dcl = 0, dcr = 0;
    void ctl(const Ctx&) override { for (int i = 0; i < 8; ++i) { const float l = s[i * 4] * s[i * 4], a = clampf(s[i * 4 + 1], -1, 1); gl[i] = l * std::sqrt(.5f - .5f * a) * 1.41421f; gr[i] = l * std::sqrt(.5f + .5f * a) * 1.41421f; } }
    void tick(const float* in, float* out, const Ctx& c) override {
        d = std::max(clampf(in[8], 0, 1), d - 7.f / c.sr); const float du = 1.f - clampf(s[34], 0, 1) * std::min(1.f, d * 1.3f); float L = 0, R = 0, a = 0, b = 0;
        for (int i = 0; i < 8; ++i) { const float x = in[i], g = i ? du : 1.f; L += x * gl[i] * g; R += x * gr[i] * g; const float l = s[i * 4] * s[i * 4] * x; a += l * s[i * 4 + 2] * s[i * 4 + 2]; b += l * s[i * 4 + 3] * s[i * 4 + 3]; }
        const float r1 = s[32] * s[32] * du, r2 = s[33] * s[33] * du; L += in[9] * r1 + in[11] * r2; R += (has(10) ? in[10] : in[9]) * r1 + (has(12) ? in[12] : in[11]) * r2;
        dcl += (L - dcl) * .0004f; dcr += (R - dcr) * .0004f; L -= dcl; R -= dcr; const float pk = std::max(std::fabs(L), std::fabs(R)); env += (pk - env) * (pk > env ? .003f : .00012f); const float over = env > .35f ? .35f / env : 1.f, cg = 1 + (std::sqrt(over) * (1 + s[37] * .35f) - 1) * s[37]; const float dr = 1 + s[35] * s[35] * 7, mk = 1.f / (1 + s[35] * s[35] * 2.6f);
        L = sat(L * cg * dr) * mk; R = sat(R * cg * dr) * mk; const float v = s[36] * s[36] * 1.6f; out[0] = a; out[1] = b; out[2] = L * v; out[3] = R * v; view[0] = std::max(view[0] * .9998f, std::max(std::fabs(out[2]), std::fabs(out[3])));
    }
};

struct Info { int in, out, par; };
inline Info info(int t) { static const Info i[NumTypes] = { { 0, 8, 1 }, { 2, 6, 53 }, { 2, 4, 69 }, { 5, 3, 10 }, { 6, 3, 10 }, { 8, 5, 16 }, { 4, 8, 13 }, { 2, 7, 4 }, { 4, 2, 10 }, { 2, 3, 11 }, { 2, 3, 3 }, { 2, 2, 5 }, { 1, 2, 4 }, { 4, 5, 8 }, { 3, 2, 4 }, { 2, 4, 8 }, { 0, 4, 2 }, { 13, 4, 38 } }; return i[t]; }
inline std::shared_ptr<Mod> make(int t) {
    std::shared_ptr<Mod> m;
    switch (t) { case TAKT: m = std::make_shared<Takt>(); break; case STUFEN: m = std::make_shared<Stufen>(); break; case RINGE: m = std::make_shared<Ringe>(); break; case KOMPLEX: m = std::make_shared<Komplex>(); break; case DOPPEL: m = std::make_shared<Doppel>(); break; case TOR: m = std::make_shared<Tor>(); break; case KURVEN: m = std::make_shared<Kurven>(); break; case ZUFALL: m = std::make_shared<Zufall>(); break; case RESO: m = std::make_shared<Reso>(); break; case BANK: m = std::make_shared<Bank>(); break; case SCHIEBER: m = std::make_shared<Schieber>(); break; case ZEIT: m = std::make_shared<Zeit>(); break; case FEDER: m = std::make_shared<Feder>(); break; case SPANN: m = std::make_shared<Spann>(); break; case RASTER: m = std::make_shared<Raster>(); break; case WEICHE: m = std::make_shared<Weiche>(); break; case TAST: m = std::make_shared<Tast>(); break; case SUMME: m = std::make_shared<Summe>(); break; default: return nullptr; }
    m->type = t; m->np = info(t).par; return m;
}

struct Cable { int om, oj, im, ij; };
struct Assign { int mid = -1, pid = 0; float lo = 0, hi = 1; bool lg = false; // lg: logarithmisch
    float at(float n) const { return lg ? lo * std::pow(hi / lo, n) : lo + (hi - lo) * n; } float norm(float v) const { return clampf(lg ? std::log(std::max(1e-9f, v / lo)) / std::log(hi / lo) : (v - lo) / (hi - lo), 0, 1); } };
struct Place { int id, type; float x, y; };
struct Graph { std::vector<std::shared_ptr<Mod>> m; std::vector<int> src; std::vector<int> start; bool cut = false; }; // src: Ausgangsindex mod*MaxOut+j, start: je Modul*MaxIn

class Engine {
public:
    ~Engine() { delete pending.exchange(nullptr); delete trash.exchange(nullptr); delete g; }
    void prepare(float sr) { c.sr = sr; for (auto& m : live) m->prep(sr); std::fill(ov, ov + MaxMods * MaxOut, 0.f); }

    // ---- Nachrichten-Thread
    // Format: "KB1 bpm" / "m id typ x y p.." / "c om oj im ij" / "a slot mid pid lo hi log", je Zeile. keep: gleiche Module klingen weiter.
    bool load(const std::string& t, bool keep) {
        delete trash.exchange(nullptr); const char* q = t.c_str(); const char* e = q + t.size(); if (t.size() < 4 || t.compare(0, 3, "KB1")) return false; q += 3;
        double b = 0; if (!num(q, e, b) || !(b >= 40 && b <= 220)) return false;
        std::vector<std::shared_ptr<Mod>> nm; std::vector<Place> np; std::vector<Cable> nc; Assign na[NumSlots];
        while (nextLine(q, e)) { const char k = *q; if (k != 'm' && k != 'c' && k != 'a') continue; ++q; double v[6]; for (double& x : v) x = 0;
            const int need = k == 'm' ? 4 : k == 'c' ? 4 : 5; bool ok = true; for (int i = 0; i < need && ok; ++i) ok = num(q, e, v[i]) && std::fabs(v[i]) < 1e6; if (!ok) return false; if (k == 'a') num(q, e, v[5]);
            if (k == 'm') { const int id = (int)v[0], ty = (int)v[1]; if (ty < 0 || ty >= NumTypes || id < 0 || (int)nm.size() >= MaxMods) return false; for (auto& o : nm) if (o->id == id) return false;
                std::shared_ptr<Mod> m; if (keep) for (auto& o : live) if (o->id == id && o->type == ty) m = o; const bool neu = !m; if (neu) { m = make(ty); m->id = id; m->rng.s = (uint32_t)(id + 1) * 2654435761u | 1u; m->prep(c.sr); }
                for (int i = 0; i < m->np; ++i) { double x; if (num(q, e, x) && std::fabs(x) < 1e6) m->p[i] = (float)x; } if (neu) m->smooth(true); nm.push_back(m); np.push_back({ id, ty, (float)v[2], (float)v[3] }); }
            else if (k == 'c') nc.push_back({ (int)v[0], (int)v[1], (int)v[2], (int)v[3] });
            else if (v[0] >= 0 && v[0] < NumSlots && v[4] > v[3] && (v[5] < .5 || v[3] > 0)) na[(int)v[0]] = { (int)v[1], (int)v[2], (float)v[3], (float)v[4], v[5] > .5 }; }
        auto* n = new Graph(); n->m = nm; n->cut = !keep; std::vector<std::vector<int>> in(nm.size() * MaxIn); std::vector<Cable> good;
        for (auto& x : nc) { int o = -1, i = -1; for (size_t k = 0; k < nm.size(); ++k) { if (nm[k]->id == x.om) o = (int)k; if (nm[k]->id == x.im) i = (int)k; } if (o < 0 || i < 0 || x.oj < 0 || x.ij < 0 || x.oj >= info(nm[(size_t)o]->type).out || x.ij >= info(nm[(size_t)i]->type).in) continue; in[(size_t)(i * MaxIn + x.ij)].push_back(o * MaxOut + x.oj); good.push_back(x); }
        for (auto& l : in) { n->start.push_back((int)n->src.size()); n->src.insert(n->src.end(), l.begin(), l.end()); } n->start.push_back((int)n->src.size());
        live = nm; places = np; cables = good; for (int i = 0; i < NumSlots; ++i) assign[i] = na[i]; tempo = (float)b; delete pending.exchange(n); return true;
    }
    std::string save() const {
        std::string r = "KB1 " + str(tempo); for (size_t i = 0; i < live.size(); ++i) { r += "\nm " + std::to_string(places[i].id) + " " + std::to_string(places[i].type) + " " + str(places[i].x) + " " + str(places[i].y); for (int k = 0; k < live[i]->np; ++k) r += " " + str(live[i]->p[k]); }
        for (auto& x : cables) r += "\nc " + std::to_string(x.om) + " " + std::to_string(x.oj) + " " + std::to_string(x.im) + " " + std::to_string(x.ij);
        for (int i = 0; i < NumSlots; ++i) if (assign[i].mid >= 0) r += "\na " + std::to_string(i) + " " + std::to_string(assign[i].mid) + " " + std::to_string(assign[i].pid) + " " + str(assign[i].lo) + " " + str(assign[i].hi) + (assign[i].lg ? " 1" : " 0"); return r;
    }
    void set(int mid, int pid, float v) { if (!(std::fabs(v) < 1e6f)) return; for (auto& m : live) if (m->id == mid && pid >= 0 && pid < m->np) m->p[pid] = v; }
    float get(int mid, int pid) const { for (auto& m : live) if (m->id == mid && pid >= 0 && pid < m->np) return m->p[pid]; return 0; }

    // ---- Audio-Thread
    void note(int n, float v) { if (v > 0) { held[nh < 16 ? nh++ : 15] = n; c.keyTon = (float)(n - 60) / 120.f; c.keyVel = v; c.keyGate = true; ++c.keyHits; } else { int w = 0; for (int i = 0; i < nh; ++i) if (held[i] != n) held[w++] = held[i]; nh = w; c.keyGate = nh > 0; if (nh) c.keyTon = (float)(held[nh - 1] - 60) / 120.f; } }
    void notesOff() { nh = 0; c.keyGate = false; }
    void transport(bool run, double beat, bool host) { if (host) { if (run && (!c.run || std::fabs(beat - c.beat) > .02)) resync = true; if (run) c.beat = beat; } else if (run && !c.run) { c.beat = 0; resync = true; } c.run = run; }
    void process(float* L, float* R, int n) {
        if (pending.load() && !trash.load()) { auto* x = pending.exchange(nullptr); if (x) { if (x->cut) { tailL = lastL; tailR = lastR; fade = 0; } float nv[MaxMods * MaxOut] {}; if (g && !x->cut) for (size_t i = 0; i < x->m.size(); ++i) for (size_t k = 0; k < g->m.size(); ++k) if (g->m[k] == x->m[i]) std::copy(ov + k * MaxOut, ov + (k + 1) * MaxOut, nv + i * MaxOut); std::copy(nv, nv + MaxMods * MaxOut, ov);
                for (size_t i = 0; i < x->m.size(); ++i) { x->m[i]->conn = 0; for (int j = 0; j < MaxIn; ++j) if (x->start[i * MaxIn + (size_t)j] != x->start[i * MaxIn + (size_t)j + 1]) x->m[i]->conn |= 1u << j; } trash.store(g); g = x; bool any = false; for (auto& m : g->m) any |= m->fresh; if (any) align(false); } }
        if (resync) { resync = false; align(true); }
        const double inc = c.bpm / 60.0 / c.sr; float pk = 0;
        for (int i = 0; i < n; ++i) {
            float l = 0, r = 0;
            if (g) { const size_t nm = g->m.size(); if (--cc <= 0) { cc = Ctl; for (auto& m : g->m) { m->smooth(false); m->ctl(c); } } const int* src = g->src.data(); const int* st = g->start.data(); float in[MaxIn];
                for (size_t k = 0; k < nm; ++k) { Mod& m = *g->m[k]; const int ni = info(m.type).in; for (int j = 0; j < ni; ++j) { float v = 0; for (int a = st[j]; a < st[j + 1]; ++a) v += ov[src[a]]; in[j] = v; } st += MaxIn; float* o = ov + k * MaxOut; m.tick(in, o, c); for (int j = 0; j < MaxOut; ++j) if (!(std::fabs(o[j]) < 64.f)) o[j] = 0; if (m.type == SUMME) { l += o[2]; r += o[3]; } } }
            if (fade < 1) fade = std::min(1.f, fade + 1.f / (.004f * c.sr)); tailL *= .995f; tailR *= .995f; l = l * fade + tailL; r = r * fade + tailR; lastL = L[i] = lim(l); lastR = R[i] = lim(r); pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i]))); if (c.run) c.beat += inc;
        }
        peak = std::max(pk, peak * .9f);
    }
    Ctx c; std::vector<std::shared_ptr<Mod>> live; std::vector<Place> places; std::vector<Cable> cables; Assign assign[NumSlots]; float tempo = 124; float peak = 0;
private:
    static float lim(float x) { const float a = std::fabs(x); if (a <= .8f) return x; const float y = .8f + .19f * std::tanh((a - .8f) / .19f); return x < 0 ? -y : y; }
    void align(bool all) { // Sequencer auf die Taktposition setzen
        for (size_t i = 0; i < g->m.size(); ++i) { Mod& m = *g->m[i]; if (!all && !m.fresh) continue; m.fresh = false; if (m.type == TAKT) static_cast<Takt&>(m).jump(c.beat); long k = -1;
            if (m.type == STUFEN || m.type == RINGE) { const int a = g->start[i * MaxIn], b = g->start[i * MaxIn + 1]; if (b > a) { const Mod& s = *g->m[(size_t)(g->src[(size_t)a] / MaxOut)]; const int o = g->src[(size_t)a] % MaxOut; if (s.type == TAKT && o < 6) k = static_cast<const Takt&>(s).next(o, c.beat) - 1; } } m.sync(k); }
    }
    static bool nextLine(const char*& q, const char* e) { while (q < e && *q != '\n') ++q; if (q < e) ++q; return q < e; }
    static bool num(const char*& q, const char* e, double& v) { while (q < e && *q == ' ') ++q; bool neg = false, any = false; if (q < e && *q == '-') { neg = true; ++q; } double r = 0, f = .1; while (q < e && *q >= '0' && *q <= '9') { r = r * 10 + (*q++ - '0'); any = true; } if (q < e && *q == '.') { ++q; while (q < e && *q >= '0' && *q <= '9') { r += f * (*q++ - '0'); f *= .1; any = true; } } v = neg ? -r : r; return any; }
    static std::string str(float v) { char b[48]; std::snprintf(b, sizeof b, "%.5f", (double)v); for (char* p = b; *p; ++p) if (*p == ',') *p = '.'; std::string s(b); while (!s.empty() && s.back() == '0') s.pop_back(); if (!s.empty() && s.back() == '.') s.pop_back(); return s == "-0" ? "0" : s; }
    std::atomic<Graph*> pending { nullptr }, trash { nullptr }; Graph* g = nullptr; float ov[MaxMods * MaxOut] {}; int cc = 0, held[16] {}, nh = 0; bool resync = true; float lastL = 0, lastR = 0, tailL = 0, tailR = 0, fade = 1;
};
} // namespace kb
