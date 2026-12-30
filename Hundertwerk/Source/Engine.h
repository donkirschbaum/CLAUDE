// HUNDERTWERK - sound engine: freely patchable modular system (C++17, no dependencies)
// Levels: audio about -1..1, control voltage 0..1, pitch 0.1 per octave, pulses 1 for 4 ms (length adjustable on the timing generator)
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

namespace hw {
constexpr int MaxP = 72, MaxIn = 16, MaxOut = 20, MaxMods = 64, Ctl = 16, NumSlots = 32, MaxEv = 128;
constexpr float Pi = 3.14159265f;
enum Type { CONSOLE, LOCATOR, MIXER, VCMIX, GATE, RING, TOUCH, SEQ8, SEQ16, DISTRIB, DETECT, WAVESYN, TIMING, SQUARE, HARMON, CVPROC, SINESAW, NOISE, RANDOMV, INTEGR, ATTACK, SHIFTER, REVERB, SHARPF, LOWPASS, BANDPASS, FORMANT, PHASER, EQUAL, NumTypes };

inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float sin1(float ph) { // phase in turns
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
    int id = 0, type = 0, np = 0; bool fresh = true; uint32_t conn = 0, conOut = 0; float p[MaxP] {}, s[MaxP] {}, view[4] {}; Rng rng;
    virtual ~Mod() = default;
    virtual void prep(float) {}
    virtual void ctl(const Ctx&) {}
    virtual void tick(const float* in, float* out, const Ctx&) = 0;
    virtual void sync(long) {}
    void smooth(bool snap) { for (int i = 0; i < np; ++i) s[i] = snap ? p[i] : s[i] + (p[i] - s[i]) * .12f; }
    bool has(int j) const { return (conn >> j) & 1; }
};


struct Svf { float a = 0, b = 0, lp = 0, bp = 0, hp = 0; void run(float x, float g, float k) { const float d = 1 / (1 + g * (g + k)); hp = (x - (g + k) * a - b) * d; bp = g * hp + a; lp = g * bp + b; a = g * hp + bp; b = g * bp + lp; } };
inline float warp(float hz, float sr) { const float w = Pi * clampf(hz, 12, sr * .43f) / sr; return w * (1 + w * w * (.3333f + w * w * .1333f)); }
inline float blep(float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }

// ---------------------------------------------------------------- timing
struct Timing : Mod { // 0 rate 1, 1 rate 2, 2 swing, 3 pulse length ms
    static double div(int r) { static const double d[11] = { .125, 1. / 6, .25, 1. / 3, .5, .75, 1, 2, 4, 8, 16 }; return d[r < 0 ? 0 : r > 10 ? 10 : r]; }
    long k[2] {}; int rate[2] { -1, -1 }; Pulse q[4], go; bool was = false; Trig ex;
    double at(int o, long i) const { const double d = div((int)p[o]); return (double)i * d + (d == .25 && (i & 1) ? (double)clampf(p[2], 0, .7f) * .25 : 0.0); }
    long next(int o, double beat) const { long i = (long)std::floor(beat / div((int)p[o])) - 1; while (at(o, i) < beat - 1e-7) ++i; return std::max(0L, i); }
    void jump(double beat) { for (int o = 0; o < 2; ++o) { k[o] = next(o, beat); rate[o] = (int)p[o]; } was = false; }
    void hit(Pulse& x, const Ctx& c) { x.a = 1; x.n = (int)(c.sr * clampf(p[3], 1, 60) * .001f); }
    void tick(const float* in, float* out, const Ctx& c) override {
        for (int o = 0; o < 2; ++o) if (rate[o] != (int)p[o]) { rate[o] = (int)p[o]; k[o] = next(o, c.beat); }
        if (c.run) { if (!was) go.fire(1, c.sr); if (c.beat >= at(0, k[0])) { hit(q[0], c); hit(q[1 + (k[0] & 1)], c); ++k[0]; view[0] = 1; } if (c.beat >= at(1, k[1])) { hit(q[3], c); ++k[1]; view[1] = 1; } }
        if (ex(in[0])) { hit(q[0], c); view[0] = 1; }
        was = c.run; for (int o = 0; o < 4; ++o) out[o] = q[o](); out[4] = go(); view[0] *= .9994f; view[1] *= .9996f;
    }
};
template <int N> struct Seq : Mod { // 0 stages, 1..3 row mode (0 free, 1 semitones), 4.. three rows of N voltages
    long n = -1; int pos = 0; Trig ck, rs; Pulse q; float cv[3] {};
    void sync(long k) override { n = k; }
    void tick(const float* in, float* out, const Ctx& c) override {
        const int L = (int)clampf(p[0], 1, (float)N); if (rs(in[1])) n = -1;
        if (ck(in[0])) { ++n; pos = (int)((n < 0 ? 0 : n) % L); q.fire(1, c.sr); view[0] = (float)pos; }
        for (int r = 0; r < 3; ++r) { const float v = p[4 + r * N + pos], t = p[1 + r] > .5f ? std::floor(v * 24 + .5f) / 120.f : v; cv[r] += (t - cv[r]) * .25f; out[r] = cv[r]; }
        const float h = q(); out[3] = h; for (int i = 0; i < N; ++i) out[4 + i] = i == pos ? h : 0.f;
    }
};
struct Touch : Mod { // 0 octave 1 tune (semitones)
    int hits = 0; Pulse q; bool init = false;
    void tick(const float*, float* out, const Ctx& c) override {
        if (!init) { init = true; hits = c.keyHits; } if (hits != c.keyHits) { hits = c.keyHits; q.fire(1, c.sr); }
        out[0] = c.keyTon + p[0] * .1f + p[1] / 120.f; out[1] = c.keyGate ? c.keyVel : 0.f; out[2] = c.keyGate ? 1.f : 0.f; out[3] = q(); view[0] = out[2];
    }
};
// ---------------------------------------------------------------- sources. "note" is read by the MIDI export
struct Osc : Mod { float note[2] {}; };
struct SineSaw : Osc { // per generator: note, fine, wave, fm
    float ph[2] {}; Trig t[2];
    void tick(const float* in, float* out, const Ctx& c) override {
        for (int k = 0; k < 2; ++k) { const float* q = s + k * 4; if (t[k](in[k * 3 + 2])) ph[k] = 0; note[k] = q[0] + q[1] + in[k * 3] * 120.f;
            const float d = std::min(noteHz(note[k] + in[k * 3 + 1] * q[3] * q[3] * 60.f) / c.sr, .45f); float y = sin1(ph[k]); if (q[2] > .01f) y += ((1 - ph[k] * 2 + blep(ph[k], d)) * .75f - y) * q[2];
            ph[k] += d; if (ph[k] >= 1) ph[k] -= 1; out[k] = y; }
    }
};
struct Square : Osc { // per generator: note, fine, fm, level
    float ph[2] {};
    void tick(const float* in, float* out, const Ctx& c) override {
        for (int k = 0; k < 2; ++k) { const float* q = s + k * 4; note[k] = q[0] + q[1] + in[k * 2] * 120.f; const float d = std::min(noteHz(note[k] + in[k * 2 + 1] * q[2] * q[2] * 60.f) / c.sr, .45f), z = ph[k] + .5f - (ph[k] >= .5f ? 1.f : 0.f);
            out[k] = ((ph[k] < .5f ? .6f : -.6f) + .6f * (blep(ph[k], d) - blep(z, d))) * q[3]; ph[k] += d; if (ph[k] >= 1) ph[k] -= 1; }
        out[2] = (out[0] + out[1]) * .7f;
    }
};
struct Harmon : Osc { // 0 note 1 fine 2 fm
    float ph = 0;
    void tick(const float* in, float* out, const Ctx& c) override {
        note[0] = s[0] + s[1] + in[0] * 120.f; const float d = std::min(noteHz(note[0] + in[1] * s[2] * s[2] * 60.f) / c.sr, .45f); ph += d; if (ph >= 1) ph -= 1;
        for (int i = 0; i < 10; ++i) out[i] = d * (float)(i + 1) < .45f && ((conOut >> i) & 1) ? sin1(ph * (float)(i + 1)) * .8f : 0.f;
    }
};
struct WaveSyn : Osc { // 0 note 1 fine 2 smooth 3 fm 4..19 wave
    float ph = 0, h[4] {}, dc = 0; int w = 0;
    void tick(const float* in, float* out, const Ctx& c) override {
        note[0] = s[0] + s[1] + in[0] * 120.f; const float d = std::min(noteHz(note[0] + in[1] * s[3] * s[3] * 60.f) / c.sr, .4f); float o = 0;
        for (int k = 0; k < 4; ++k) { ph += d * .25f; if (ph >= 1) ph -= 1; const float x = ph * 16; const int i = (int)x & 15; float f = x - (float)i; f = clampf((f - .5f) / std::max(.03f, s[2]) + .5f, 0, 1); const float a = s[4 + i], b = s[4 + ((i + 1) & 15)]; o += a + (b - a) * f * f * (3 - 2 * f); }
        o *= .25f; dc += (o - dc) * .0008f; h[0] += (o - dc - h[0]) * .6f; out[0] = h[0] * .8f;
    }
};
struct Noise : Mod { // 0 level
    float b0 = 0, b1 = 0, b2 = 0;
    void tick(const float*, float* out, const Ctx&) override { const float w = rng.b(); b0 = .99765f * b0 + w * .0990460f; b1 = .963f * b1 + w * .2965164f; b2 = .57f * b2 + w * 1.0526913f; out[0] = w * .8f * s[0]; out[1] = (b0 + b1 + b2 + w * .1848f) * .2f * s[0]; }
};
struct RandomV : Mod { // 0,1 range
    float v[4] { .5f, .5f, .5f, .5f }; Trig t[2];
    void tick(const float* in, float* out, const Ctx&) override { for (int k = 0; k < 2; ++k) { if (t[k](in[k])) { v[k * 2] = rng.u(); v[k * 2 + 1] = rng.u(); view[k] = v[k * 2]; } out[k * 2] = v[k * 2] * p[k]; out[k * 2 + 1] = v[k * 2 + 1] * p[k]; } }
};
// ---------------------------------------------------------------- envelopes and control voltage
struct Attack : Mod { // per channel: attack s, duration s, decay s, MIDI role
    struct E { int st = 0; float v = 0, h = 0; Trig t; Pulse e; bool hit = false; } e[2];
    void tick(const float* in, float* out, const Ctx& c) override {
        for (int k = 0; k < 2; ++k) { auto& x = e[k]; const float* q = p + k * 4; if (x.t(in[k])) { x.st = 1; x.hit = true; }
            if (x.st == 1) { x.v += 1.f / (std::max(.0004f, q[0]) * c.sr); if (x.v >= 1) { x.v = 1; x.h = 0; x.st = 2; } } else if (x.st == 2) { x.h += 1 / c.sr; if (x.h >= q[1]) x.st = 3; } else if (x.st == 3) { x.v -= 1.f / (std::max(.002f, q[2]) * c.sr); if (x.v <= 0) { x.v = 0; x.st = 0; x.e.fire(1, c.sr); } }
            out[k] = x.st == 1 ? x.v : x.v * x.v * (.4f + .6f * x.v); out[2 + k] = x.e(); view[k] = out[k]; }
    }
};
struct Integr : Mod { // per channel: rise s, fall s, mode (0 follow, 1 cycle)
    float v[2] {}; bool up[2] { true, true };
    void tick(const float* in, float* out, const Ctx& c) override { for (int k = 0; k < 2; ++k) { const float* q = p + k * 3; const float r = 1.f / (std::max(.001f, q[0]) * c.sr), f = 1.f / (std::max(.001f, q[1]) * c.sr); float& x = v[k];
        if (q[2] > .5f) { x += up[k] ? r : -f; if (x >= 1) { x = 1; up[k] = false; } if (x <= 0) { x = 0; up[k] = true; } out[k] = x * x * (3 - 2 * x); } else { x += clampf(in[k] - x, -f, r); out[k] = x; } view[k] = clampf(out[k], 0, 1); } }
};
struct CvProc : Mod { // per channel: scale x, scale y, offset
    void tick(const float* in, float* out, const Ctx&) override { for (int k = 0; k < 2; ++k) { out[k] = in[k * 2] * s[k * 3] + in[k * 2 + 1] * s[k * 3 + 1] + s[k * 3 + 2]; view[k] = clampf(std::fabs(out[k]), 0, 1); } }
};
struct Distrib : Mod { void tick(const float* in, float* out, const Ctx&) override { for (int o = 0; o < 5; ++o) { out[o] = 0; for (int i = 0; i < 4; ++i) out[o] += in[i] * s[i * 5 + o]; } } };
struct Detect : Mod { // per channel: sensitivity, decay s
    float v[2] {}; Trig t[2]; Pulse q[2];
    void tick(const float* in, float* out, const Ctx& c) override { for (int k = 0; k < 2; ++k) { const float x = clampf(std::fabs(in[k]) * s[k * 2] * 4, 0, 1); v[k] += (x - v[k]) * (x > v[k] ? .02f : 1.f / (std::max(.003f, p[k * 2 + 1]) * c.sr)); if (t[k](v[k])) q[k].fire(1, c.sr); out[k * 2] = v[k]; out[k * 2 + 1] = q[k](); view[k] = v[k]; } }
};
// ---------------------------------------------------------------- gates and mixing
struct Gate : Mod { // per channel: offset, depth. in: audio, control, accent
    float g[2] {}, sl = .05f;
    void ctl(const Ctx& c) override { sl = 1 - std::exp(-1.f / (.0006f * c.sr)); }
    void tick(const float* in, float* out, const Ctx&) override { for (int k = 0; k < 2; ++k) { const float t = clampf(s[k * 2] + in[k * 3 + 1] * s[k * 2 + 1] * (has(k * 3 + 2) ? .3f + .7f * clampf(in[k * 3 + 2], 0, 1) : 1.f), 0, 1.2f); g[k] += (t - g[k]) * sl; const float x = in[k * 3]; out[k] = x * g[k] * (1.06f - .06f * std::min(4.f, x * x)); view[k] = g[k]; } }
};
struct Ring : Mod { void tick(const float* in, float* out, const Ctx&) override { for (int k = 0; k < 2; ++k) out[k] = in[k * 2] * (1 - s[k]) + in[k * 2] * in[k * 2 + 1] * 1.7f * s[k]; } };
struct Mixer : Mod { void tick(const float* in, float* out, const Ctx&) override { float v[6]; for (int i = 0; i < 6; ++i) v[i] = in[i] * s[i] * s[i]; out[0] = v[0] + v[1] + v[2]; out[1] = v[3] + v[4] + v[5]; out[2] = out[0] + out[1]; } };
struct VcMix : Mod { // per channel: level, control depth
    float g[6] {};
    void tick(const float* in, float* out, const Ctx&) override { float o = 0; for (int i = 0; i < 6; ++i) { const float t = clampf(s[i * 2] + in[6 + i] * s[i * 2 + 1], 0, 1.1f); g[i] += (t * t - g[i]) * .01f; o += in[i] * g[i]; } out[0] = o; }
};
struct Locator : Mod { // per channel: position, control depth, level
    void tick(const float* in, float* out, const Ctx&) override { for (int k = 0; k < 2; ++k) { const float* q = s + k * 3; const float a = clampf(q[0] + (has(k * 2 + 1) ? (in[k * 2 + 1] * 2 - 1) * q[1] : 0.f), -1, 1) * .125f + .125f, x = in[k * 2] * q[2] * q[2] * 1.41f; out[k * 2] = x * sin1(.25f - a); out[k * 2 + 1] = x * sin1(a); } }
};
// ---------------------------------------------------------------- filters and treatments
struct SharpF : Mod { // 0 low cut Hz 1 its cv 2 high cut Hz 3 its cv 4 edge
    Svf h[2], l[2];
    void tick(const float* in, float* out, const Ctx& c) override {
        const float gh = warp(s[0] * exp2f_(in[1] * s[1] * 6.f), c.sr), gl = warp(s[2] * exp2f_(in[2] * s[3] * 6.f), c.sr), k = 1.f - .88f * clampf(s[4], 0, 1);
        l[0].run(in[0], gl, 1.6f); l[1].run(l[0].lp, gl, k); l[1].a = sat(l[1].a * .3f) * 3.3333f; h[0].run(l[1].lp, gh, 1.8f); h[1].run(h[0].hp, gh, .77f); out[0] = h[1].hp;
    }
};
struct LowPass : Mod { Svf f[2]; void tick(const float* in, float* out, const Ctx& c) override { for (int k = 0; k < 2; ++k) { f[k].run(in[k * 2], warp(s[k * 2] * exp2f_(in[k * 2 + 1] * s[k * 2 + 1] * 6.f), c.sr), 1.25f); out[k] = f[k].lp; } } };
struct BandPass : Mod { // four fixed ranges
    Svf f[7]; float g[6] {};
    void prep(float sr) override { static const float hz[6] = { 220, 220, 750, 750, 2600, 6800 }; for (int i = 0; i < 6; ++i) g[i] = warp(hz[i], sr); }
    void tick(const float* in, float* out, const Ctx&) override { const float x = in[0] * s[0]; f[0].run(x, g[0], 1.4f); out[0] = f[0].lp; f[1].run(x, g[1], 1.4f); f[2].run(f[1].hp, g[2], 1.4f); out[1] = f[2].lp; f[3].run(x, g[3], 1.4f); f[4].run(f[3].hp, g[4], 1.2f); out[2] = f[4].lp * 2.4f; f[5].run(x, g[5], 1.f); f[6].run(f[5].hp, g[5], 1.f); out[3] = f[6].hp * 2.3f; }
};
struct Formant : Mod { // 0..7 octave bands
    Svf f[8]; float g[8] {}; void prep(float sr) override { for (int i = 0; i < 8; ++i) g[i] = warp(100.f * (float)(1 << i), sr); }
    void tick(const float* in, float* out, const Ctx&) override { float o[2] {}; for (int i = 0; i < 8; ++i) { f[i].run(in[0], g[i], .5f); o[i & 1] += f[i].bp * s[i] * s[i]; } out[0] = o[0] + o[1]; out[1] = o[0]; out[2] = o[1]; }
};
struct Phaser : Mod { // 0 shift 1 cv 2 mix 3 feedback
    float z[8] {}, fb = 0;
    void tick(const float* in, float* out, const Ctx& c) override { const float g = warp(90.f * exp2f_(clampf(s[0] + in[1] * s[1], 0, 1) * 6.f), c.sr), a = (g - 1) / (g + 1); float y = in[0] + fb * s[3] * .75f; for (float& q : z) { const float v = a * y + q; q = y - a * v; y = v; } fb = sat(y); out[0] = in[0] * (1 - s[2] * .5f) + y * s[2] * .5f; }
};
struct Equal : Mod { // per channel: low, high, drive
    float l[2] {}, h[2] {}, a = .02f, b = .3f; void prep(float sr) override { a = 1 - std::exp(-6.283f * 160 / sr); b = 1 - std::exp(-6.283f * 3500 / sr); }
    void tick(const float* in, float* out, const Ctx&) override { for (int k = 0; k < 2; ++k) { const float* q = s + k * 3; float x = in[k]; l[k] += (x - l[k]) * a; h[k] += (x - h[k]) * b; x += l[k] * (q[0] > 0 ? q[0] * 1.5f : q[0] * .85f) + (x - h[k]) * (q[1] > 0 ? q[1] * 2.f : q[1] * .85f); const float d = q[2] * q[2] * 8; out[k] = d > .01f ? sat(x * (1 + d)) / (1 + d * .3f) : x; } }
};
struct Shifter : Mod { // 0 Hz 1 cv 2 mix
    float ph = 0, d1 = 0;
    struct A { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; float run(float x, float c) { const float y = c * (x + y2) - x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } } a[4], b[4];
    void tick(const float* in, float* out, const Ctx& c) override {
        static const float ca[4] = { .6923878f, .9360654322959f, .9882295226860f, .9987488452737f }, cb[4] = { .4021921162426f, .8561710882420f, .9722909545651f, .9952884791278f };
        float i = in[0], q = in[0]; for (int k = 0; k < 4; ++k) { i = a[k].run(i, ca[k] * ca[k]); q = b[k].run(q, cb[k] * cb[k]); } const float id = d1; d1 = i; i = id;
        ph += clampf(s[0] + in[1] * s[1] * 1000.f, -4000, 4000) / c.sr; ph -= std::floor(ph); const float co = sin1(ph + .25f), si = sin1(ph), m = s[2];
        out[0] = in[0] * (1 - m) + (i * co - q * si) * m; out[1] = in[0] * (1 - m) + (i * co + q * si) * m;
    }
};
struct Reverb : Mod { // per channel: length, colour
    struct L { std::vector<float> d; int w = 0; float z = 0, g = 0; }; struct Ch { L l[6]; float ap[20] {}, hp = 0, hz = 0; std::vector<float> df[2]; int dw[2] {}; } h[2];
    void prep(float sr) override { static const float ms[12] = { 31.3f, 37.9f, 43.1f, 53.9f, 67.3f, 79.1f, 29.9f, 39.7f, 45.7f, 56.3f, 64.1f, 81.7f }, dm[4] = { 5.1f, 9.7f, 5.9f, 8.9f };
        for (int k = 0; k < 2; ++k) { for (int i = 0; i < 6; ++i) h[k].l[i].d.assign((size_t)(sr * ms[k * 6 + i] * .001f), 0.f); for (int i = 0; i < 2; ++i) { h[k].df[i].assign((size_t)(sr * dm[k * 2 + i] * .001f), 0.f); h[k].dw[i] = 0; } for (auto& q : h[k].l) q.w = 0; } }
    void ctl(const Ctx& c) override { for (int k = 0; k < 2; ++k) { const float rt = .3f * std::pow(22.f, clampf(p[k * 2], 0, 1)); for (auto& q : h[k].l) q.g = std::pow(10.f, -3.f * (float)q.d.size() / (rt * c.sr)); } }
    void tick(const float* in, float* out, const Ctx&) override {
        for (int k = 0; k < 2; ++k) { auto& e = h[k]; float x = in[k]; e.hz += (x - e.hz) * .02f; x -= e.hz; float y = x; for (float& z : e.ap) { const float v = y - .58f * z; y = z + .58f * v; z = v; } x = x * .45f + y * .55f;
            for (int i = 0; i < 2; ++i) { float& m = e.df[i][(size_t)e.dw[i]]; const float v = x - .6f * m; x = m + .6f * v; m = v; if (++e.dw[i] >= (int)e.df[i].size()) e.dw[i] = 0; }
            float v[6], sum = 0; const float dm = .08f + s[k * 2 + 1] * s[k * 2 + 1] * .75f; for (int i = 0; i < 6; ++i) { auto& q = e.l[i]; q.z += (q.d[(size_t)q.w] - q.z) * dm; v[i] = q.z * q.g; sum += v[i]; } sum *= .33333f;
            for (int i = 0; i < 6; ++i) { auto& q = e.l[i]; q.d[(size_t)q.w] = x * .5f + v[i] - sum + 1e-18f; if (++q.w >= (int)q.d.size()) q.w = 0; } out[k] = (v[0] - v[1] + v[2] - v[3] + v[4] - v[5]) * .9f; }
    }
};
// ---------------------------------------------------------------- output console with tape machine
struct Console : Mod { // 0 volume 1 warmth 2 glue 3 tape time (16ths) 4 repeats 5 tone 6 wow 7 tape level
    std::vector<float> d; int w = 0; float t = 0, lp = 0, hp = 0, ph = 0, env = 0, dcl = 0, dcr = 0, L = 0, R = 0;
    void prep(float sr) override { d.assign((size_t)(sr * 4.2f), 0.f); w = 0; }
    float rd(float dt) const { const int n = (int)d.size(); float r = (float)w - dt; if (r < 0) r += (float)n; const int i = (int)r; const float f = r - (float)i, a = d[(size_t)(i % n)], b = d[(size_t)((i + 1) % n)]; return a + (b - a) * f; }
    void tick(const float* in, float* out, const Ctx& c) override {
        const float mx = c.sr * 4.f, tt = clampf(p[3] * 15.f / (float)c.bpm * c.sr, 64, mx); if (t < 1) t = tt; t += (tt - t) * .00012f; ph += .8f / c.sr; if (ph > 1) ph -= 1; const float wb = s[6] * s[6] * .0025f * c.sr * (1 + sin1(ph));
        const float y = rd(clampf(t + wb, 8, mx)), f = .05f + s[5] * s[5] * .6f; lp += (y - lp) * f; hp += (lp - hp) * .012f; const float q = lp - hp, y2 = rd(clampf(t * .66667f + wb, 8, mx)); d[(size_t)w] = sat(in[2] + q * clampf(s[4], 0, 1.02f)); if (++w >= (int)d.size()) w = 0;
        const float r = s[7] * s[7]; out[0] = q; float l = in[0] + (q + y2 * .25f) * r, u = in[1] + (q * .45f + y2 * .6f) * r;
        dcl += (l - dcl) * .0004f; dcr += (u - dcr) * .0004f; l -= dcl; u -= dcr; const float pk = std::max(std::fabs(l), std::fabs(u)); env += (pk - env) * (pk > env ? .003f : .00012f);
        const float ov = env > .35f ? .35f / env : 1.f, g = 1 + (std::sqrt(ov) * (1 + s[2] * .35f) - 1) * s[2], dr = 1 + s[1] * s[1] * 7, mk = 1.f / (1 + s[1] * s[1] * 2.6f), v = s[0] * s[0] * 1.6f;
        L = sat(l * g * dr) * mk * v; R = sat(u * g * dr) * mk * v; view[0] = std::max(view[0] * .9998f, std::fabs(L)); view[1] = std::max(view[1] * .9998f, std::fabs(R));
    }
};

struct Info { int in, out, par; };
inline Info info(int t) { static const Info i[NumTypes] = { { 3, 1, 8 }, { 4, 4, 6 }, { 6, 3, 6 }, { 12, 1, 12 }, { 6, 2, 4 }, { 4, 2, 2 }, { 0, 4, 2 }, { 2, 12, 28 }, { 2, 20, 52 }, { 4, 5, 20 }, { 2, 4, 4 }, { 2, 1, 20 }, { 1, 5, 4 }, { 4, 3, 8 }, { 2, 10, 3 }, { 4, 2, 6 }, { 6, 2, 8 }, { 0, 2, 1 }, { 2, 4, 2 }, { 2, 2, 6 }, { 2, 4, 8 }, { 2, 2, 3 }, { 2, 2, 4 }, { 3, 1, 5 }, { 4, 2, 4 }, { 1, 4, 1 }, { 1, 3, 8 }, { 2, 1, 4 }, { 2, 2, 6 } }; return i[t]; }
inline std::shared_ptr<Mod> make(int t) {
    std::shared_ptr<Mod> m;
    switch (t) {
#define T(e, s) case e: m = std::make_shared<s>(); break;
        T(CONSOLE, Console) T(LOCATOR, Locator) T(MIXER, Mixer) T(VCMIX, VcMix) T(GATE, Gate) T(RING, Ring) T(TOUCH, Touch) T(SEQ8, Seq<8>) T(SEQ16, Seq<16>) T(DISTRIB, Distrib) T(DETECT, Detect) T(WAVESYN, WaveSyn) T(TIMING, Timing) T(SQUARE, Square) T(HARMON, Harmon) T(CVPROC, CvProc) T(SINESAW, SineSaw) T(NOISE, Noise) T(RANDOMV, RandomV) T(INTEGR, Integr) T(ATTACK, Attack) T(SHIFTER, Shifter) T(REVERB, Reverb) T(SHARPF, SharpF) T(LOWPASS, LowPass) T(BANDPASS, BandPass) T(FORMANT, Formant) T(PHASER, Phaser) T(EQUAL, Equal)
#undef T
        default: return nullptr; }
    m->type = t; m->np = info(t).par; return m;
}
inline bool isOsc(int t) { return t == SINESAW || t == SQUARE || t == HARMON || t == WAVESYN; }

// MIDI export: every attack generator channel has a role. Drum roles give fixed notes, the others read the pitch of the generators behind the gate.
enum Role { OFF, KICK, SNARE, CLAP, HAT, OPENHAT, TOM, PERC, BASS, CHORD, LEAD, NumRoles };
inline int drumNote(int r) { static const int n[8] = { 0, 36, 38, 39, 42, 46, 45, 37 }; return r > 0 && r < 8 ? n[r] : -1; }
inline int midiChan(int r) { return r < BASS ? 10 : r - BASS + 1; }
struct Ev { double beat; float len; int off, role, n; unsigned char note[6], vel; }; // off: sample position within the block

struct Cable { int om, oj, im, ij; };
struct Assign { int mid = -1, pid = 0; float lo = 0, hi = 1; bool lg = false; // lg: logarithmic
    float at(float n) const { return lg ? lo * std::pow(hi / lo, n) : lo + (hi - lo) * n; } float norm(float v) const { return clampf(lg ? std::log(std::max(1e-9f, v / lo)) / std::log(hi / lo) : (v - lo) / (hi - lo), 0, 1); } };
struct Place { int id, type; float x, y; };
struct Graph { std::vector<std::shared_ptr<Mod>> m; std::vector<int> src; std::vector<int> start; std::vector<int> osc[MaxMods * 2]; bool cut = false; }; // src: output index mod*MaxOut+j, start: per module*MaxIn, osc: generators heard behind an attack generator channel

class Engine {
public:
    ~Engine() { delete pending.exchange(nullptr); delete trash.exchange(nullptr); delete g; }
    void prepare(float sr) { c.sr = sr; for (auto& m : live) m->prep(sr); std::fill(ov, ov + MaxMods * MaxOut, 0.f); }

    // ---- message thread
    // Format: "HW1 bpm" / "m id type x y p.." / "c om oj im ij" / "a slot mid pid lo hi log", one per line. keep: modules that stay keep sounding.
    bool load(const std::string& t, bool keep) {
        delete trash.exchange(nullptr); const char* q = t.c_str(); const char* e = q + t.size(); if (t.size() < 4 || t.compare(0, 3, "HW1")) return false; q += 3;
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
        trace(*n); live = nm; places = np; cables = good; for (int i = 0; i < NumSlots; ++i) assign[i] = na[i]; tempo = (float)b; delete pending.exchange(n); return true;
    }
    std::string save() const {
        std::string r = "HW1 " + str(tempo); for (size_t i = 0; i < live.size(); ++i) { r += "\nm " + std::to_string(places[i].id) + " " + std::to_string(places[i].type) + " " + str(places[i].x) + " " + str(places[i].y); for (int k = 0; k < live[i]->np; ++k) r += " " + str(live[i]->p[k]); }
        for (auto& x : cables) r += "\nc " + std::to_string(x.om) + " " + std::to_string(x.oj) + " " + std::to_string(x.im) + " " + std::to_string(x.ij);
        for (int i = 0; i < NumSlots; ++i) if (assign[i].mid >= 0) r += "\na " + std::to_string(i) + " " + std::to_string(assign[i].mid) + " " + std::to_string(assign[i].pid) + " " + str(assign[i].lo) + " " + str(assign[i].hi) + (assign[i].lg ? " 1" : " 0"); return r;
    }
    void set(int mid, int pid, float v) { if (!(std::fabs(v) < 1e6f)) return; for (auto& m : live) if (m->id == mid && pid >= 0 && pid < m->np) m->p[pid] = v; }
    float get(int mid, int pid) const { for (auto& m : live) if (m->id == mid && pid >= 0 && pid < m->np) return m->p[pid]; return 0; }

    // ---- audio thread
    void note(int n, float v) { if (v > 0) { held[nh < 16 ? nh++ : 15] = n; c.keyTon = (float)(n - 60) / 120.f; c.keyVel = v; c.keyGate = true; ++c.keyHits; } else { int w = 0; for (int i = 0; i < nh; ++i) if (held[i] != n) held[w++] = held[i]; nh = w; c.keyGate = nh > 0; if (nh) c.keyTon = (float)(held[nh - 1] - 60) / 120.f; } }
    void notesOff() { nh = 0; c.keyGate = false; }
    void transport(bool run, double beat, bool host) { if (host) { if (run && (!c.run || std::fabs(beat - c.beat) > .02)) resync = true; if (run) c.beat = beat; } else if (run && !c.run) { c.beat = 0; resync = true; } c.run = run; }
    void follow(double beat, float bpm) { // outside clock arriving in uneven steps: steer the tempo gently, jump only when far off
        bpm = clampf(bpm, 20, 400); const double d = beat - c.beat; if (!c.run || std::fabs(d) > .2) { c.beat = beat; c.run = true; resync = true; c.bpm = bpm; } else c.bpm = bpm * (1 + (double)clampf((float)d * .8f, -.06f, .06f)); }
    void process(float* L, float* R, int n) {
        if (pending.load() && !trash.load()) { auto* x = pending.exchange(nullptr); if (x) { if (x->cut) { tailL = lastL; tailR = lastR; fade = 0; } float nv[MaxMods * MaxOut] {}; if (g && !x->cut) for (size_t i = 0; i < x->m.size(); ++i) for (size_t k = 0; k < g->m.size(); ++k) if (g->m[k] == x->m[i]) std::copy(ov + k * MaxOut, ov + (k + 1) * MaxOut, nv + i * MaxOut); std::copy(nv, nv + MaxMods * MaxOut, ov);
                for (auto& m : x->m) m->conOut = 0; for (int s : x->src) x->m[(size_t)(s / MaxOut)]->conOut |= 1u << (s % MaxOut);
                for (size_t i = 0; i < x->m.size(); ++i) { x->m[i]->conn = 0; for (int j = 0; j < MaxIn; ++j) if (x->start[i * MaxIn + (size_t)j] != x->start[i * MaxIn + (size_t)j + 1]) x->m[i]->conn |= 1u << j; } trash.store(g); g = x; bool any = false; for (auto& m : g->m) any |= m->fresh; if (any) align(false); } }
        if (resync) { resync = false; align(true); }
        const double inc = c.bpm / 60.0 / c.sr; float pk = 0; nev = 0;
        for (int i = 0; i < n; ++i) {
            float l = 0, r = 0;
            if (g) { const size_t nm = g->m.size(); if (--cc <= 0) { cc = Ctl; for (auto& m : g->m) { m->smooth(false); m->ctl(c); } } const int* src = g->src.data(); const int* st = g->start.data(); float in[MaxIn];
                for (size_t k = 0; k < nm; ++k) { Mod& m = *g->m[k]; const int ni = info(m.type).in; for (int j = 0; j < ni; ++j) { float v = 0; for (int a = st[j]; a < st[j + 1]; ++a) v += ov[src[a]]; in[j] = v; } st += MaxIn; float* o = ov + k * MaxOut; m.tick(in, o, c); for (int j = 0, no = info(m.type).out; j < no; ++j) if (!(std::fabs(o[j]) < 64.f)) o[j] = 0; if (m.type == CONSOLE) { auto& q = static_cast<Console&>(m); if (!(std::fabs(q.L) + std::fabs(q.R) < 64.f)) q.L = q.R = 0; l += q.L; r += q.R; } else if (m.type == ATTACK) { auto& q = static_cast<Attack&>(m); for (int e = 0; e < 2; ++e) if (q.e[e].hit) { q.e[e].hit = false; wait[k * 2 + (size_t)e] = 40; } } } }
            if (g) for (size_t k = 0; k < g->m.size() * 2; ++k) if (wait[k] > 0 && --wait[k] == 0) report(k, i); // the pitch has settled by now
            if (fade < 1) fade = std::min(1.f, fade + 1.f / (.004f * c.sr)); tailL *= .995f; tailR *= .995f; l = l * fade + tailL; r = r * fade + tailR; lastL = L[i] = lim(l); lastR = R[i] = lim(r); pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i]))); if (c.run) c.beat += inc;
        }
        peak = std::max(pk, peak * .9f);
    }
    Ctx c; std::vector<std::shared_ptr<Mod>> live; std::vector<Place> places; std::vector<Cable> cables; Assign assign[NumSlots]; float tempo = 124; float peak = 0; Ev ev[MaxEv]; int nev = 0; // events of the last process() call
private:
    static float lim(float x) { const float a = std::fabs(x); if (a <= .8f) return x; const float y = .8f + .19f * std::tanh((a - .8f) / .19f); return x < 0 ? -y : y; }
    void align(bool all) { // put the sequencers where the song position says
        for (size_t i = 0; i < g->m.size(); ++i) { Mod& m = *g->m[i]; if (!all && !m.fresh) continue; if (m.type == TIMING) static_cast<Timing&>(m).jump(c.beat); }
        for (size_t i = 0; i < g->m.size(); ++i) { Mod& m = *g->m[i]; if (!all && !m.fresh) continue; m.fresh = false; long k = -1;
            if (m.type == SEQ8 || m.type == SEQ16) { const int a = g->start[i * MaxIn], b = g->start[i * MaxIn + 1]; if (b > a) { const Mod& s = *g->m[(size_t)(g->src[(size_t)a] / MaxOut)]; const int o = g->src[(size_t)a] % MaxOut; if (s.type == TIMING && o < 4) { k = static_cast<const Timing&>(s).next(o == 3 ? 1 : 0, c.beat); k = o == 1 ? (k + 1) / 2 - 1 : o == 2 ? k / 2 - 1 : k - 1; } } } m.sync(k); }
    }
    static void trace(Graph& n) { // which generators does each attack generator channel open a gate for?
        auto in = [&n](size_t m, int j) { return std::pair<int, int> { n.start[m * MaxIn + (size_t)j], n.start[m * MaxIn + (size_t)j + 1] }; };
        for (size_t a = 0; a < n.m.size(); ++a) if (n.m[a]->type == ATTACK) for (int e = 0; e < 2; ++e) for (size_t g = 0; g < n.m.size(); ++g) if (n.m[g]->type == GATE) for (int h = 0; h < 2; ++h) { bool hit = false; const auto r = in(g, h * 3 + 1); for (int s = r.first; s < r.second; ++s) hit |= n.src[(size_t)s] == (int)a * MaxOut + e; if (!hit) continue;
            std::vector<int> todo; std::vector<bool> seen(n.m.size() * MaxOut, false); const auto u = in(g, h * 3); for (int s = u.first; s < u.second; ++s) todo.push_back(n.src[(size_t)s]); auto& out = n.osc[a * 2 + (size_t)e];
            while (!todo.empty()) { const int s = todo.back(); todo.pop_back(); if (seen[(size_t)s]) continue; seen[(size_t)s] = true; const size_t m = (size_t)(s / MaxOut); const int t = n.m[m]->type, j = s % MaxOut; auto put = [&out, m](int c) { const int v = (int)m * 2 + c; if (std::find(out.begin(), out.end(), v) == out.end()) out.push_back(v); };
                if (isOsc(t)) { if (t == SQUARE && j == 2) { put(0); put(1); } else put(t == SINESAW || t == SQUARE ? j : 0); continue; }
                int lo = 0, hi = 0, st = 1; switch (t) { case MIXER: lo = j == 1 ? 3 : 0; hi = j == 0 ? 3 : 6; break; case VCMIX: hi = 6; break; case GATE: lo = j * 3; hi = lo + 1; break; case RING: lo = j * 2; hi = lo + 1; break; case LOWPASS: lo = j * 2; hi = lo + 1; break; case EQUAL: case REVERB: lo = j; hi = j + 1; break; case SHIFTER: case SHARPF: case BANDPASS: case FORMANT: case PHASER: hi = 1; break; case DISTRIB: hi = 4; break; case LOCATOR: lo = j / 2 * 2; hi = lo + 1; break; default: break; }
                for (int q = lo; q < hi; q += st) { const auto w = in(m, q); for (int x = w.first; x < w.second; ++x) todo.push_back(n.src[(size_t)x]); } } }
    }
    void report(size_t k, int at) {
        const Mod& a = *g->m[k / 2]; if (a.type != ATTACK) return; const float* p = a.p + (k & 1) * 4; const int r = (int)p[3]; if (r <= 0 || r >= NumRoles || nev >= MaxEv) return; Ev e; e.beat = c.beat - 40 * c.bpm / 60.0 / c.sr; e.off = at; e.role = r; e.n = 0; e.len = (float)((p[0] + p[1] + p[2] * .55f) * c.bpm / 60.0);
        if (const int d = drumNote(r); d > 0) e.note[e.n++] = (unsigned char)d; else for (int o : g->osc[k]) { if (e.n >= 6) break; const int v = (int)std::floor(static_cast<const Osc&>(*g->m[(size_t)(o / 2)]).note[o & 1] + .5f); bool dup = v < 0 || v > 127; for (int i = 0; i < e.n; ++i) dup |= e.note[i] == v; if (!dup) e.note[e.n++] = (unsigned char)v; }
        if (!e.n) return; float ac = .8f; for (size_t m = 0; m < g->m.size(); ++m) if (g->m[m]->type == GATE) for (int h = 0; h < 2; ++h) { const size_t i = m * MaxIn + (size_t)h * 3; bool hit = false; for (int s = g->start[i + 1]; s < g->start[i + 2]; ++s) hit |= g->src[(size_t)s] == (int)(k / 2) * MaxOut + (int)(k & 1); if (hit && g->start[i + 3] > g->start[i + 2]) { float v = 0; for (int s = g->start[i + 2]; s < g->start[i + 3]; ++s) v += ov[g->src[(size_t)s]]; ac = .45f + .5f * clampf(v, 0, 1); } }
        e.vel = (unsigned char)(ac * 127); ev[nev++] = e;
    }
    static bool nextLine(const char*& q, const char* e) { while (q < e && *q != '\n') ++q; if (q < e) ++q; return q < e; }
    static bool num(const char*& q, const char* e, double& v) { while (q < e && *q == ' ') ++q; bool neg = false, any = false; if (q < e && *q == '-') { neg = true; ++q; } double r = 0, f = .1; while (q < e && *q >= '0' && *q <= '9') { r = r * 10 + (*q++ - '0'); any = true; } if (q < e && *q == '.') { ++q; while (q < e && *q >= '0' && *q <= '9') { r += f * (*q++ - '0'); f *= .1; any = true; } } v = neg ? -r : r; return any; }
    static std::string str(float v) { char b[48]; std::snprintf(b, sizeof b, "%.5f", (double)v); for (char* p = b; *p; ++p) if (*p == ',') *p = '.'; std::string s(b); while (!s.empty() && s.back() == '0') s.pop_back(); if (!s.empty() && s.back() == '.') s.pop_back(); return s == "-0" ? "0" : s; }
    std::atomic<Graph*> pending { nullptr }, trash { nullptr }; Graph* g = nullptr; float ov[MaxMods * MaxOut] {}; int wait[MaxMods * 2] {}, cc = 0, held[16] {}, nh = 0; bool resync = true; float lastL = 0, lastR = 0, tailL = 0, tailR = 0, fade = 1;
};
} // namespace hw
