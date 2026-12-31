#pragma once
// R1000 - drum voice: 48 synthesized models that all run on one generic oscillator/noise/string kernel
#include "Params.h"
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <vector>
namespace r1 {
constexpr float Pi = 3.14159265f;
inline float fsin (float x) { x -= std::floor (x); x = x * 2 - 1; const float y = 4 * x * (1 - std::abs (x)); return -(.225f * (y * std::abs (y) - y) + y); } // x in cycles
inline float ftanh (float x) { if (x > 3) return 1; if (x < -3) return -1; const float q = x * x; return x * (27 + q) / (27 + 9 * q); }
inline float st (float s) { return std::exp2 (s / 12); }
struct Rng { uint32_t s = 0x9e3779b9; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (float) (u() >> 8) / 16777216.f; } float b() { return f() * 2 - 1; } };
inline uint32_t hash (uint32_t a, uint32_t b, uint32_t c) { uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15; return h; }
struct Svf { float a = 0, b = 0, g = 0, k = 1, n = 1; void set (float f, float q, float sr) { g = std::tan (Pi * lim (f / sr, .0004f, .46f)); k = 1 / q; n = 1 / (1 + g * (g + k)); }
    float lp = 0, bp = 0, hp = 0; void run (float x) { const float h = (x - (g + k) * a - b) * n; hp = h; bp = g * h + a; a = g * h + bp; lp = g * bp + b; b = g * bp + lp; } void clear() { a = b = lp = bp = hp = 0; } };
enum Wave { Sin, Tri, Sqr, Saw };
struct Cfg {
    int n = 0; Wave wave = Sin; float f[6] {}, a[6] {}, d[6] {};      // partials: Hz, gain, decay in seconds
    float pe = 0, pt = .03f, pe2 = 0, pt2 = .1f;                       // two pitch envelopes in semitones / seconds
    float fm = 0, fr = 1, fd = .1f, fb = 0;                            // FM index, ratio, index decay, feedback
    float ringT = 0;                                                  // > 0: partials through a band/high pass (metal)
    float shape = 0;                                                  // saturation inside the voice
    float ng = 0, nd = .1f, nf = 4000, nq = .8f; int nt = 2;           // noise: gain, decay, filter freq / Q / 0 lp 1 bp 2 hp
    float nHp = 0; float nSweep = 0;                                  // extra high pass, filter sweep in semitones
    int bursts = 0; float gap = .01f;                                 // clap bursts
    float grit = 0;                                                   // sample-and-hold noise
    float ck = 0, cf = 2000;                                          // click gain and tone
    float lp = 0, le = 0, ld = .1f, lq = .8f;                          // voice low pass: Hz, envelope semitones, decay, Q
    float ks = 0, kd = .5f, kb = .5f;                                  // plucked string: Hz, decay, brightness
    float vow = -1;                                                   // formants
    float hold = 0, atk = 0, out = 1;
};
inline Cfg build (int m, float A, float B, float C, float D, float dc, float t) // t = pitch ratio
{
    Cfg c; const float d = .02f * std::pow (100.f, dc); // 20 ms .. 2 s
    auto part = [&] (std::initializer_list<float> f, std::initializer_list<float> a, std::initializer_list<float> dd) { c.n = 0; auto x = a.begin(), y = dd.begin(); for (float v : f) { c.f[c.n] = v * t; c.a[c.n] = *x++; c.d[c.n] = *y++; ++c.n; } };
    auto metal = [&] (float base, float spread, float g, float dd, float hp) { static const float r[6] = { 1, 1.3421f, 1.6177f, 1.9265f, 2.5028f, 2.6637f }; c.wave = Sqr; c.n = 6; for (int i = 0; i < 6; ++i) { c.f[i] = base * t * (1 + (r[i] - 1) * (.6f + spread)); c.a[i] = g; c.d[i] = dd * (1 - .06f * (float) i); } c.ringT = hp; };
    switch (m)
    {
    case 0: part ({ 48 }, { 1 }, { d * 1.3f }); c.pe = 8 + 26 * A; c.pt = .008f + .05f * B; c.pe2 = 3; c.pt2 = .12f; c.ck = C * .7f; c.cf = 1500 + 2500 * C; c.shape = D * .8f; break;
    case 1: part ({ 52, 104 }, { 1, .15f * D }, { d * .8f, d * .3f }); c.wave = Tri; c.lp = 900 + 5000 * D; c.pe = 16 + 30 * A; c.pt = .012f + .04f * B; c.pe2 = 5; c.pt2 = .07f; c.ck = .2f + C; c.cf = 3200; c.ng = .25f * C; c.nd = .012f; c.nf = 1800; c.shape = .25f + .4f * D; break;
    case 2: part ({ 50 }, { 1 }, { d }); c.pe = 20 + 34 * A; c.pt = .015f + .06f * B; c.pe2 = 6; c.pt2 = .12f; c.ck = C; c.cf = 2600; c.shape = 1.2f + 7 * D; break;
    case 3: part ({ 49 }, { 1 }, { d }); c.pe = 14 + 24 * A; c.pt = .025f; c.fm = .2f + 5 * C; c.fr = .5f + std::floor (D * 7) * .5f; c.fd = .01f + .15f * B; c.shape = .3f; break;
    case 4: part ({ 40 }, { 1 }, { d * 2.4f }); c.pe = 4 + 16 * A; c.pt = .02f + .08f * B; c.ck = .4f * C; c.cf = 900; c.shape = .1f + 2.2f * D; c.hold = d * .25f; break;
    case 5: part ({ 58, 91 }, { 1, .3f }, { d * .6f, d * .3f }); c.pe = 10 + 20 * A; c.pt = .018f; c.ng = .1f + .7f * B; c.nd = .03f + d * .15f; c.nf = 500 + 2600 * C; c.nt = 1; c.nq = .7f; c.shape = .5f + 2 * D; c.grit = .5f; break;
    case 6: part ({ 180, 330 }, { .8f * (1 - .6f * B), .5f * (1 - .4f * B) }, { d * .35f, d * .22f }); c.pe = 2 + 8 * A; c.pt = .012f; c.ng = .3f + .8f * B; c.nd = d * .5f; c.nf = 1200 + 5500 * C; c.nHp = 500; c.ck = D * .7f; c.cf = 3500; break;
    case 7: part ({ 190, 286 }, { .9f, .45f }, { .035f + d * .22f, .03f + d * .15f }); c.wave = Tri; c.pe = 5 + 16 * A; c.pt = .015f; c.ng = .4f + .8f * B; c.nd = d * .6f; c.nf = 2500 + 6000 * C; c.nt = 0; c.nq = .7f; c.nHp = 700; c.ck = .2f + .7f * D; c.cf = 4500; c.shape = .4f + D; break;
    case 8: part ({ 205 }, { .25f * A }, { d * .3f }); c.ng = .8f; c.nd = d * .7f; c.nf = 2200 + 6000 * C; c.nt = 1; c.nq = .5f + D; c.nHp = 900; c.atk = .001f + .03f * B; break;
    case 9: part ({ 210 }, { .9f }, { d * .4f }); c.pe = 12 * A; c.pt = .02f; c.fm = 1 + 7 * B; c.fr = 1.41f + 2 * D; c.fd = d * .4f; c.ng = .2f + .7f * C; c.nd = d * .45f; c.nf = 4200; break;
    case 10: part ({ 185, 312 }, { .7f, .4f }, { .08f, .06f }); c.pe = 4 + 8 * A; c.pt = .02f; c.ng = .7f; c.nd = .05f; c.nf = 1500 + 5000 * C; c.nt = 0; c.nHp = 350; c.hold = .03f + d * .5f; c.shape = .4f + 3 * D; c.ck = .7f * B; c.cf = 4000; break;
    case 11: part ({ 172, 254, 391 }, { .6f, .4f, .25f }, { d * .3f, d * .35f, d * .2f }); c.pe = 3 + 6 * A; c.pt = .01f; c.ng = .3f + .6f * B; c.nd = d * .55f; c.nf = 3800; c.nHp = 800; c.grit = .2f + .8f * C; c.ck = .3f; c.shape = D * 2; break;
    case 12: part ({ 100, 158 }, { 1, .16f * D }, { d * .9f, d * .4f }); c.pe = 2 + 12 * A; c.pt = .015f + .07f * B; c.ck = C * .5f; c.cf = 1400; break;
    case 13: part ({ 118, 201 }, { 1, .3f * D }, { d * .55f, d * .25f }); c.wave = Tri; c.lp = 2600; c.pe = 6 + 16 * A; c.pt = .012f + .05f * B; c.ck = .2f + C * .7f; c.cf = 2600; c.ng = .2f * D; c.nd = .03f; c.nf = 1500; c.shape = .3f; break;
    case 14: part ({ 220, 452, 671 }, { 1, .25f * D, .12f * D }, { d * .5f, d * .2f, d * .12f }); c.pe = 1 + 7 * A; c.pt = .008f + .03f * B; c.ck = C * .7f; c.cf = 2200; break;
    case 15: part ({ 92, 147, 211, 268 }, { .9f, .5f, .28f, .2f * D }, { d * .7f, d * .45f, d * .35f, d * .3f }); c.pe = 1 + 5 * A; c.pt = .03f; c.ng = .15f + .5f * C; c.nd = .02f + .08f * B; c.nf = 900 + 1800 * C; c.nt = 1; break;
    case 16: part ({ 110 }, { 1 }, { d * .7f }); c.pe = 18 + 40 * A; c.pt = .03f + .14f * B; c.fm = 3 * C; c.fr = 2; c.fd = .1f; c.shape = 2 * D; break;
    case 17: part ({ 460, 1690, 2370 }, { .5f, .7f, .3f * D }, { .008f + d * .06f, .006f + d * .05f, .005f + d * .04f }); c.wave = Tri; c.pe = 8 * A; c.pt = .004f; c.ck = .4f + .6f * B; c.cf = 2500 + 3000 * C; c.shape = .8f; break;
    case 18: part ({ 340, 812, 1130 }, { .7f, .5f, .35f }, { d * .12f, d * .08f, d * .07f }); c.pe = 5 * A; c.pt = .005f; c.ng = .4f * B; c.nd = .01f + .03f * D; c.nf = 1800 + 3000 * C; c.nt = 1; c.ck = .5f; c.cf = 1900; break;
    case 19: part ({ 2480, 3710 }, { 1, .15f + .4f * A }, { d * .14f, d * .06f }); c.ck = B * .5f; c.cf = 5000; c.fm = C; c.fr = 1.5f; c.fd = .02f; c.shape = D; break;
    case 20: part ({ 720, 1130 * (1 + .3f * A), 1840 }, { .9f, .6f, .3f * D }, { d * .16f, d * .12f, d * .06f }); c.pe = 4 * B; c.pt = .006f; c.ck = C * .7f; c.cf = 2700; break;
    case 21: c.ng = 1; c.nd = d * .65f; c.nf = 900 + 1500 * A; c.nt = 1; c.nq = .8f + 1.6f * D; c.nHp = 500; c.bursts = 3; c.gap = .006f + .012f * B; c.shape = .5f + 1.5f * C; break;
    case 22: c.ng = 1; c.nd = d * .25f; c.nf = 1300 + 2200 * A; c.nt = 1; c.nq = 1 + 1.5f * D; c.nHp = 700; c.bursts = 2; c.gap = .003f + .01f * B; c.shape = 1 + 2 * C; break;
    case 23: part ({ 1650 + 900 * A }, { .35f }, { .012f + d * .05f }); c.ng = .9f; c.nd = d * .12f; c.nf = 1900 + 1700 * A; c.nt = 1; c.nq = 2 + 3 * D; c.bursts = 1; c.gap = .006f + .02f * B; c.ck = .4f * C; break;
    case 24: metal (205 + 160 * A, B, .3f, d * .32f, 5200 + 4200 * C); c.ng = .5f * D; c.nd = d * .25f; c.nf = 8000; break;
    case 25: c.ng = .9f; c.nd = d * .3f; c.nf = 4500 + 7000 * A; c.nq = .7f + 2.5f * B; c.nHp = 3000 + 3000 * C; c.grit = D * .5f; break;
    case 26: part ({ 3100 }, { .8f }, { d * .26f }); c.fm = 2 + 9 * A; c.fr = 1.37f + 2 * B; c.fd = d * .5f; c.fb = .3f; c.ringT = 4000 + 4000 * C; c.ng = .5f * D; c.nd = d * .2f; c.nf = 9000; break;
    case 27: part ({ 3170, 4433, 5791, 7219, 8641 }, { .35f, .33f, .3f, .28f, .25f }, { d * .4f, d * .35f, d * .3f, d * .25f, d * .22f }); for (int i = 0; i < 5; ++i) c.f[i] *= 1 + .12f * B * (float) (i & 1); c.fm = 4 * A; c.fr = .73f; c.fd = d * .4f; c.ng = .15f + .5f * D; c.nd = d * .2f; c.nf = 7000 + 3000 * C; break;
    case 28: metal (260 + 190 * A, .4f + B, .2f, d * 1.3f, 3200 + 3600 * C); c.ng = .4f + .5f * D; c.nd = d * 1.1f; c.nf = 5200; c.ck = .2f; break;
    case 29: metal (318 + 120 * A, .2f + B, .2f, d * 1.1f, 4200 + 3000 * C); c.ck = .3f + .4f * D; c.cf = 5200; c.ng = .15f; c.nd = d * .3f; c.nf = 7500; break;
    case 30: part ({ 812, 1378, 2016, 2731, 3870 }, { .5f, .45f, .3f, .2f + .2f * A, .25f * A }, { d, d * .9f, d * .7f, d * .6f, d * .5f }); c.fm = 1.2f * B; c.fr = 1.53f; c.fd = d; c.ck = .3f + .4f * C; c.cf = 4500; c.ng = .3f * D; c.nd = d * .3f; c.nf = 8000; break;
    case 31: metal (390 + 240 * A, .9f + B, .24f, d * .5f, 3600 + 3500 * C); c.ng = .3f + .5f * D; c.nd = d * .4f; c.nf = 6000; c.nSweep = -8; break;
    case 32: c.wave = Sqr; part ({ 542, 800 * (.9f + .2f * A) }, { .5f, .5f }, { d * .35f, d * .35f }); c.lp = 1800 + 5000 * C; c.ringT = 420; c.ck = .5f * B; c.cf = 2600; c.shape = D * 2; break;
    case 33: c.ng = .9f; c.nd = d * .25f; c.nf = 5200 + 4500 * A; c.nt = 1; c.nq = .8f + 2 * C; c.atk = .004f + .05f * B; c.grit = .35f * D; break;
    case 34: c.ng = .9f; c.nd = .008f + d * .08f; c.nf = 4800 + 4500 * A; c.nHp = 2500 + 3000 * C; c.atk = .001f + .015f * B; c.bursts = D > .6f ? 1 : 0; c.gap = .02f; break;
    case 35: part ({ 6120, 7480, 8830, 10240 }, { .2f, .2f, .18f, .15f }, { d * .3f, d * .26f, d * .24f, d * .2f }); c.ng = .5f; c.nd = d * .28f; c.nf = 6500 + 3000 * A; c.bursts = B > .3f ? 2 : 0; c.gap = .012f + .02f * B; c.grit = .7f * C; c.nHp = 3500; c.ck = .3f * D; break;
    case 36: part ({ 1180, 2790, 4405, 6070 }, { .3f + .3f * A, .4f, .3f, .22f }, { d * 1.6f, d * 1.4f, d * 1.1f, d * .7f }); c.ck = .25f * C; c.cf = 6000; c.fm = .5f * B; c.fr = 2.31f; c.fd = d; c.shape = .5f * D; break;
    case 37: part ({ 905, 1362 * (1 + .1f * A), 2540 }, { .8f, .45f, .25f * D }, { d * .5f, d * .4f, d * .25f }); c.ck = .5f * C; c.cf = 3800; c.fm = B; c.fr = 1.5f; c.fd = .06f; break;
    case 38: part ({ 390, 730, 1040 }, { 1, .25f * D, .12f }, { d * .28f, d * .13f, d * .1f }); c.pe = 1 + 6 * A; c.pt = .006f + .02f * B; c.ck = .2f + .6f * C; c.cf = 3000; break;
    case 39: c.wave = Saw; part ({ 55, 55 * (1 + .012f * D), 27.5f }, { .5f, .5f * D, .3f }, { d * 1.2f, d * 1.2f, d * 1.2f }); c.lp = 70 * std::pow (60.f, A); c.le = 60 * B; c.ld = .03f + d * .5f; c.lq = .7f + 9 * C; c.hold = d * .2f; break;
    case 40: part ({ 55, 110 }, { 1, .3f * A }, { d * 1.4f, d }); c.shape = .1f + 3 * B; c.ck = .4f * C; c.cf = 1200; c.pe = 12 * D; c.pt = .02f; c.hold = d * .4f; break;
    case 41: part ({ 440, 440 * 2.01f }, { .7f, .3f * D }, { d * 1.2f, d * .8f }); c.fm = 6 * A; c.fr = 1 + std::floor (B * 12) * .5f; c.fd = .03f + d * C; break;
    case 42: { c.wave = A > .5f ? Sqr : Saw; const float th = B < .33f ? 3 : B < .66f ? 4 : 5; part ({ 220, 220 * st (th), 220 * st (7), 220 * st (B > .5f ? 10.f : 12.f), 220.9f }, { .3f, .28f, .28f, .24f, .25f }, { d, d, d, d, d }); c.lp = 250 * std::pow (30.f, C); c.le = 30 * D; c.ld = d * .5f; c.lq = 1.6f; break; }
    case 43: c.ks = 110 * t; c.kd = dc; c.kb = A; c.ck = .3f * B; c.cf = 3000; c.shape = 1.5f * C; c.ng = .3f * D; c.nd = .01f; break;
    case 44: part ({ 160 }, { 1 }, { d * .5f }); c.pe = 24 + 50 * A; c.pt = .02f + .1f * B; c.fm = 4 * C; c.fr = 3; c.fd = .08f; c.shape = 3 * D; break;
    case 45: c.ng = .8f; c.nd = d * 1.5f; c.nf = 300 * std::pow (30.f, A); c.nt = D > .5f ? 0 : 1; c.nq = 1 + 7 * C; c.nSweep = (B - .5f) * 96; c.atk = .003f; break;
    case 46: c.wave = A > .66f ? Sqr : A > .33f ? Tri : Sin; part ({ 880, 880 * (B < .5f ? 1.5f : 2.f) }, { .7f, .3f * C }, { d * .25f, d * .18f }); c.fm = 2 * D; c.fr = 2; c.fd = .03f; c.hold = d * .06f; break;
    default: c.wave = Saw; part ({ 130, 131 }, { .6f, .4f * B }, { d, d }); c.vow = A * 4; c.pe = 10 * (C - .3f); c.pt = .06f; c.ng = .3f * D; c.nd = .05f; c.nf = 5000; c.atk = .004f; break;
    }
    return c;
}
struct Voice {
    Cfg c; float sr = 48000; float ph[6] {}, en[6] {}, dk[6] {}, w[6] {}; float mph = 0, fm = 0, fdk = 0, last = 0, pe = 0, pdk = 0, pe2 = 0, pdk2 = 0;
    float ne = 0, ndk = 0, hv = 0; int hc = 0; Svf nf, nh, mf, lf, vf[3], cf; float le = 0, ldk = 0, ck = 0, at = 1, ainc = 1, g = 0; int hold = 0, burst = 0, bt = 0, blen = 0, age = 0; bool on = false; Rng r;
    std::vector<float> str; int sp = 0, sl = 0; float kf = 0, kg = 0; float tail = 0; int fadeN = 0; float lastOut = 0, sw = 0; float quiet = 0;
    void prepare (float s) { sr = s; str.assign ((size_t) (s / 12) + 8, 0); on = false; lastOut = 0; tail = 0; }
    float co (float sec) const { return std::exp (-1 / (std::max (.0008f, sec) * .43f * sr)); }
    void hit (int m, float A, float B, float C, float D, float dc, float semis, float vel, uint32_t seed)
    {
        tail = lastOut; r.s = seed | 1; c = build (m, A, B, C, D, dc, st (semis)); for (int i = 0; i < c.n; ++i) { ph[i] = c.wave == Sin || c.wave == Tri ? .5f : r.f(); en[i] = c.a[i]; dk[i] = co (c.d[i]); w[i] = c.f[i] / sr; }
        if (c.ringT > 0) for (int i = 0; i < c.n; ++i) ph[i] = (float) i * .137f; mph = 0; last = 0; fm = c.fm * (.6f + .4f * vel); fdk = co (c.fd); pe = c.pe; pdk = co (c.pt); pe2 = c.pe2; pdk2 = co (c.pt2);
        ne = c.ng; ndk = co (c.nd); nf.clear(); nh.clear(); mf.clear(); lf.clear(); cf.clear(); nf.set (c.nf, c.nq, sr); nh.set (std::max (20.f, c.nHp), .7f, sr); if (c.ringT > 0) mf.set (c.ringT, .8f, sr); cf.set (c.cf, .9f, sr); hv = 0; hc = 0;
        le = c.le; ldk = co (c.ld); ck = c.ck * (.5f + .5f * vel); hold = (int) (c.hold * sr); burst = c.bursts; blen = (int) (c.gap * sr); bt = 0; at = c.atk > 0 ? 0.f : 1.f; ainc = c.atk > 0 ? 1 / (c.atk * sr) : 1; g = 1; age = 0; on = true; quiet = 0; sw = c.nSweep;
        if (c.vow >= 0) { static const float F[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } }; const int i = std::min (3, (int) c.vow); const float x = c.vow - (float) i; for (int k = 0; k < 3; ++k) { vf[k].clear(); vf[k].set (F[i][k] + (F[i + 1][k] - F[i][k]) * x, 9, sr); } }
        if (c.ks > 0) { sl = (int) lim (sr / c.ks, 8, (float) str.size() - 2); sp = 0; float z = 0; for (int i = 0; i < sl; ++i) { z += (.15f + .85f * c.kb) * (r.b() - z); str[(size_t) i] = z; } kf = 0; kg = std::pow (.001f, 1 / (std::max (30.f, c.ks) * (.08f + 3 * c.kd * c.kd))); }
    }
    void stop() { if (on) { tail = lastOut; on = false; } }
    static float blep (float p, float w) { if (p < w) { p /= w; return p + p - p * p - 1; } if (p > 1 - w) { p = (p - 1) / w; return p * p + p + p + 1; } return 0; }
    void run (float* o, int n, float bend)
    {
        const float bw = bend == 0 ? 1.f : st (bend);
        if (on && c.lp > 0) lf.set (lim (c.lp * st (le), 30, 18000), c.lq, sr); if (on && sw != 0) { nf.set (lim (c.nf * st (sw * (1 - std::exp (-(float) age / (c.nd * sr)))), 40, 16000), c.nq, sr); }
        for (int i = 0; i < n; ++i)
        {
            float y = 0;
            if (on)
            {
                const bool held = hold > 0; if (held) --hold; float pr = bw; if (c.pe != 0 || c.pe2 != 0) { pr *= std::exp2 ((pe + pe2) * (1 / 12.f)); pe *= pdk; pe2 *= pdk2; }
                float mod = 0; if (c.fm > 0) { mph += w[0] * c.fr * pr; mph -= std::floor (mph); mod = fsin (mph + c.fb * last) * fm * .16f; if (! held) fm *= fdk; }
                float s = 0, m = 0;
                for (int k = 0; k < c.n; ++k)
                {
                    const float dw = std::min (.49f, w[k] * pr); ph[k] += dw; if (ph[k] >= 1) ph[k] -= 1; float p = ph[k] + mod; p -= std::floor (p); float v;
                    if (c.wave == Sin) v = fsin (p); else if (c.wave == Tri) v = p < .25f ? -4 * p : p < .75f ? 4 * p - 2 : 4 - 4 * p; else if (c.wave == Sqr) { float q = p + .5f; if (q >= 1) q -= 1; v = (p < .5f ? 1.f : -1.f) + blep (p, dw) - blep (q, dw); } else v = 2 * p - 1 - blep (p, dw);
                    s += v * en[k]; m = std::max (m, en[k]); if (! held) en[k] *= dk[k];
                }
                last = s; if (c.ringT > 0) { mf.run (s); s = mf.hp; }
                if (c.vow >= 0) { float q = 0; for (int k = 0; k < 3; ++k) { vf[k].run (s); q += vf[k].bp * (k == 0 ? .5f : .3f); } s = q; }
                if (c.ks > 0) { const int nx = sp + 1 >= sl ? 0 : sp + 1; const float q = str[(size_t) sp]; const float a = .5f * (q + str[(size_t) nx]); str[(size_t) sp] = (a + (q - a) * c.kb * .6f) * kg; sp = nx; s += q; kf += .001f * (std::abs (q) - kf); m = std::max (m, age < 4000 ? 1.f : kf); }
                if (ne > 1e-5f) { float x = r.b(); if (c.grit > 0) { if (--hc <= 0) { hv = r.b(); hc = 1 + (int) (c.grit * 9 * r.f()); } x += (hv - x) * std::min (1.f, c.grit * 1.4f); } nf.run (x); x = c.nt == 0 ? nf.lp : c.nt == 1 ? nf.bp : nf.hp; if (c.nHp > 0) { nh.run (x); x = nh.hp; }
                    float e = ne; if (burst > 0) { e *= 1 - .8f * (float) bt / (float) std::max (1, blen); if (++bt >= blen) { bt = 0; --burst; } } else if (! held) ne *= ndk; s += x * e * (c.nt == 1 ? 1.6f : 1.f); m = std::max (m, ne); }
                if (ck > 1e-4f) { cf.run (age == 0 ? 6.f : 0.f); s += (cf.bp * 2.2f + (age < 40 ? .3f * (1 - (float) age / 40) : 0)) * ck; if (age > 2400) ck = 0; m = std::max (m, ck); }
                if (c.lp > 0) { lf.run (s); s = lf.lp; if (! held) le *= ldk; } if (c.shape > 0) s = ftanh (s * (1 + c.shape)) * (1 / (1 + c.shape * .25f));
                if (at < 1) { s *= at; at += ainc; m = 1; } y = s; ++age; if (m < 1e-4f && at >= 1) { on = false; tail = y; }
            }
            if (std::abs (tail) > 1e-6f) { y += tail; tail *= .985f; } else tail = 0; // no click when a hit cuts the previous one
            lastOut = y; o[i] = y;
        }
    }
};
}
