// Percussion groovebox DSP core. One header, no dependencies, no allocation on the audio thread.
// Used unchanged by the browser build (WebAssembly) and by the JUCE plug-in.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include "params.gen.h"

namespace gb {

constexpr float PI = 3.14159265358979f;
constexpr int BLK = 64, SEG = 16, NV = 4, MAXM = 24, FXN = 65536, DLN = 1 << 18;

static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float semis(float s) { return exp2f(s / 12.f); }
static inline float hz(float note) { return 440.f * exp2f((note - 69.f) / 12.f); }
static inline float sat(float x) { return x < -3 ? -1 : x > 3 ? 1 : x * (27 + x * x) / (27 + 9 * x * x); }
static inline uint32_t hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
static inline float hash01(uint32_t x) { return (hash(x) & 0xffffff) / 16777216.f; }

struct Rng {
  uint32_t s = 2463534242U;
  inline uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  inline float bi() { return (int32_t)u() * 4.6566129e-10f; }
  inline float uni() { return (u() >> 8) * 5.9604645e-8f; }
};

struct Svf {  // topology-preserving state variable filter
  float a = 0, b = 0, g = 0, k = 1, d = 1;
  void set(float f, float q, float sr) { g = tanf(PI * clampf(f, 20, sr * .45f) / sr); k = 1 / q; d = 1 / (1 + g * (g + k)); }
  inline void run(float x, float& lp, float& bp, float& hp) {
    hp = (x - (g + k) * a - b) * d; bp = g * hp + a; a = g * hp + bp; lp = g * bp + b; b = g * bp + lp;
  }
  inline float bpn(float x) { float l, b_, h; run(x, l, b_, h); return b_ * k; }
  void reset() { a = b = 0; }
};

// ---------------------------------------------------------------- resonator models
struct ModeDef { float ratio, gain, dec; };
// (m, zero) of Bessel functions for an ideal circular membrane, in order of frequency
static const struct { int8_t m; float z; } MEMB[24] = {{0,2.405f},{1,3.832f},{2,5.136f},{0,5.520f},{3,6.380f},{1,7.016f},{4,7.588f},{2,8.417f},{0,8.654f},{5,8.771f},{3,9.761f},{6,9.936f},{1,10.173f},{4,11.065f},{7,11.086f},{2,11.620f},{0,11.792f},{8,12.225f},{5,12.339f},{3,13.015f},{1,13.324f},{9,13.354f},{6,13.589f},{4,14.373f}};
static const ModeDef T_LOADED[] = {{1,1,1},{2.003f,.85f,1.15f},{3.01f,.6f,.85f},{4.02f,.4f,.6f},{5.04f,.25f,.42f},{6.11f,.13f,.3f},{7.3f,.08f,.2f},{8.46f,.06f,.15f},{9.7f,.04f,.12f},{11.2f,.03f,.1f}};
static const ModeDef T_BOX[] = {{1,1,1},{1.72f,.5f,.7f},{2.38f,.55f,.62f},{2.91f,.35f,.55f},{3.64f,.4f,.5f},{4.42f,.3f,.42f},{5.2f,.34f,.4f},{6.15f,.25f,.36f},{7.35f,.22f,.3f},{8.2f,.2f,.28f},{9.7f,.2f,.25f},{11.3f,.18f,.22f},{13.1f,.16f,.2f},{15.4f,.15f,.18f},{17.9f,.14f,.16f},{20.6f,.12f,.14f},{24.3f,.1f,.13f},{28.8f,.1f,.12f},{33.5f,.08f,.1f},{39.1f,.07f,.1f}};
static const ModeDef T_POT[] = {{1,1,1},{2.63f,.22f,.4f},{3.94f,.3f,.45f},{5.17f,.24f,.36f},{6.71f,.2f,.3f},{8.93f,.14f,.22f},{11.4f,.1f,.18f},{14.2f,.08f,.15f},{18.1f,.05f,.1f}};
static const ModeDef T_WOOD[] = {{1,1,1},{2.572f,.4f,.55f},{3.31f,.16f,.4f},{4.644f,.26f,.35f},{5.9f,.1f,.25f},{6.984f,.15f,.22f},{8.72f,.08f,.17f},{10.6f,.06f,.13f},{13.4f,.04f,.1f},{17.2f,.03f,.08f}};
static const ModeDef T_BAR[] = {{1,1,1},{3.93f,.34f,.38f},{9.54f,.2f,.16f},{16.7f,.1f,.08f},{2.02f,.05f,.5f},{25.6f,.05f,.05f},{6.1f,.04f,.2f}};
static const ModeDef T_TINE[] = {{1,1,1},{6.27f,.2f,.22f},{5.4f,.08f,.3f},{17.55f,.09f,.09f},{2.01f,.07f,.6f},{3.1f,.04f,.4f},{34.4f,.04f,.05f},{11.8f,.03f,.1f}};
static const ModeDef T_COWBELL[] = {{1,1,1},{1.494f,.92f,.9f},{1.903f,.22f,.62f},{2.442f,.45f,.6f},{2.971f,.3f,.5f},{3.389f,.36f,.48f},{3.94f,.22f,.42f},{4.63f,.28f,.38f},{5.21f,.2f,.33f},{5.87f,.22f,.3f},{6.74f,.16f,.27f},{7.61f,.15f,.24f},{8.83f,.12f,.2f},{9.97f,.1f,.18f},{11.4f,.09f,.16f},{13.1f,.07f,.13f},{15.2f,.05f,.11f},{17.8f,.04f,.1f}};
static const ModeDef T_AGOGO[] = {{1,1,1},{1.006f,.3f,1},{2.41f,.5f,.75f},{2.73f,.25f,.65f},{4.18f,.4f,.55f},{4.62f,.18f,.5f},{5.93f,.25f,.42f},{7.31f,.2f,.36f},{8.14f,.12f,.3f},{9.9f,.12f,.26f},{11.7f,.08f,.22f},{13.9f,.06f,.18f},{16.2f,.05f,.15f},{19.1f,.03f,.12f}};
static const ModeDef T_TRI[] = {{1,.5f,1},{1.58f,.3f,.95f},{2.306f,.62f,.95f},{3.171f,.5f,.9f},{4.16f,.7f,.88f},{5.34f,.6f,.85f},{6.02f,.45f,.8f},{6.71f,.55f,.8f},{7.49f,.4f,.72f},{8.2f,.5f,.7f},{9.33f,.4f,.64f},{10.07f,.38f,.6f},{11.1f,.36f,.55f},{12.2f,.3f,.5f},{13.04f,.28f,.45f},{14.3f,.24f,.4f},{2.33f,.25f,.95f},{4.2f,.22f,.85f},{5.39f,.2f,.8f},{6.77f,.18f,.75f},{8.28f,.15f,.65f},{15.6f,.12f,.35f}};
static const ModeDef T_PLATE[] = {{1,.4f,1},{1.47f,.5f,.96f},{1.81f,.45f,.95f},{2.12f,.6f,.92f},{2.57f,.55f,.9f},{2.89f,.6f,.88f},{3.33f,.55f,.86f},{3.71f,.6f,.82f},{4.18f,.55f,.8f},{4.49f,.5f,.78f},{5.03f,.55f,.75f},{5.62f,.5f,.72f},{6.11f,.5f,.7f},{6.47f,.45f,.66f},{7.09f,.45f,.63f},{7.83f,.4f,.6f},{8.36f,.4f,.56f},{9.14f,.36f,.52f},{9.91f,.34f,.5f},{10.8f,.3f,.46f},{11.7f,.28f,.42f},{12.9f,.25f,.38f},{14.1f,.22f,.34f},{15.6f,.18f,.3f}};
static const ModeDef T_PAN[] = {{1,1,1},{2,.8f,.85f},{3.01f,.42f,.6f},{4.02f,.34f,.5f},{2.97f,.14f,.5f},{5.05f,.2f,.38f},{6.1f,.16f,.32f},{4.56f,.09f,.3f},{7.2f,.1f,.25f},{8.3f,.09f,.22f},{9.6f,.06f,.18f},{11.1f,.05f,.15f},{13.3f,.04f,.12f},{15.8f,.03f,.1f}};

static float besselJ(int m, float x) {
  float h = x * .5f, t = 1;
  for (int i = 1; i <= m; i++) t *= h / i;
  float s = t;
  for (int k = 1; k < 26; k++) { t *= -h * h / (k * (float)(k + m)); s += t; }
  return s;
}

static int modelModes(int model, ModeDef* o) {
  const ModeDef* t = nullptr; int n = 0;
#define USE(a) t = a, n = sizeof(a) / sizeof(a[0])
  switch (model) {
    case 5: USE(T_LOADED); break; case 6: USE(T_BOX); break; case 7: USE(T_POT); break; case 8: USE(T_WOOD); break;
    case 9: USE(T_BAR); break; case 10: USE(T_TINE); break; case 11: USE(T_COWBELL); break; case 12: USE(T_AGOGO); break;
    case 13: USE(T_TRI); break; case 14: USE(T_PLATE); break; case 15: USE(T_PAN); break;
    case 16: for (int i = 0; i < 24; i++) o[i] = {i + 1.f, 1.f / (i + 1), 1 / sqrtf(i + 1.f)}; return 24;
    default: {  // membranes: the enclosed air column raises or lowers the upper modes, per drum
      const float e[5] = {1.16f, 1.07f, 1.12f, 1.0f, .95f}, ax[5] = {1.1f, .9f, .75f, .62f, .8f};
      for (int i = 0; i < 24; i++) { float r = powf(MEMB[i].z / 2.405f, e[model]); o[i] = {r, 1 / powf(r, .35f), (MEMB[i].m == 0 && i ? .7f : 1.f) / powf(r, ax[model])}; }
      return 24;
    }
  }
#undef USE
  memcpy(o, t, n * sizeof(ModeDef)); return n;
}

// ---------------------------------------------------------------- scales and grooves
static const uint16_t SCALES[19] = {0xFFF,0xAB5,0x5AD,0x6AD,0x5AB,0xAD5,0x6B5,0x56B,0x9AD,0xAAD,0x295,0x4A9,0x4E9,0x555,0x5B3,0x9B3,0x18D,0x4A3,0x18B};
static float quantize(float note, int root, int scale) {
  int base = (int)floorf(note + .5f), best = base; float bd = 99;
  for (int d = -6; d <= 6; d++) {
    int n = base + d, pc = ((n - root) % 12 + 12) % 12;
    if (SCALES[scale] >> pc & 1) { float q = fabsf(n - note); if (q < bd - 1e-4f) { bd = q; best = n; } }
  }
  return (float)best;
}
// timing offset (fraction of a 1/16) and velocity factor for each 1/16 of the bar
struct Groove { float t[16], v[16]; };
static const Groove GROOVES[12] = {
 {{0},{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}},
 {{0,.16f,0,.16f,0,.16f,0,.16f,0,.16f,0,.16f,0,.16f,0,.16f},{1,.8f,.94f,.8f,1,.8f,.94f,.8f,1,.8f,.94f,.8f,1,.8f,.94f,.8f}},
 {{0,.05f,-.04f,.08f,0,.05f,-.05f,.08f,0,.05f,-.04f,.08f,0,.05f,-.08f,-.03f},{.85f,.7f,.9f,.72f,1,.7f,.9f,.75f,.85f,.7f,.9f,.72f,1,.75f,1.1f,1.05f}},
 {{0,.2f,.08f,-.08f,0,.2f,.08f,-.08f,0,.2f,.08f,-.08f,0,.2f,.08f,-.08f},{1,.65f,.75f,1.05f,1,.65f,.75f,1.05f,1,.65f,.75f,1.05f,1,.65f,.75f,1.05f}},
 {{0,.12f,.22f,.05f,0,.12f,.22f,.05f,0,.12f,.22f,.05f,0,.12f,.22f,.05f},{1.05f,.75f,.9f,.8f,.95f,.75f,.9f,.8f,1.05f,.75f,.9f,.8f,.95f,.75f,.9f,.8f}},
 {{0,.08f,.03f,.12f,0,.06f,-.03f,.1f,0,.08f,.03f,.12f,-.03f,.06f,0,.1f},{1,.7f,.95f,.85f,.8f,.7f,1.05f,.75f,.95f,.7f,.95f,.85f,.8f,.75f,1.05f,.8f}},
 {{0,.1f,.05f,.14f,.03f,.1f,.04f,.14f,0,.1f,.05f,.14f,.03f,.1f,.04f,.14f},{.95f,.8f,1,.78f,.9f,.8f,1.05f,.8f,.95f,.8f,1,.78f,.9f,.85f,1.05f,.85f}},
 {{0,.1f,.06f,.18f,.16f,.12f,.08f,.18f,.03f,.1f,.06f,.18f,.2f,.12f,.08f,.18f},{1,.75f,.9f,.75f,1.05f,.75f,.9f,.75f,1,.75f,.9f,.75f,1.05f,.75f,.9f,.75f}},
 {{0,-.06f,-.08f,-.06f,-.05f,-.06f,-.08f,-.06f,0,-.06f,-.08f,-.06f,-.05f,-.06f,-.08f,-.1f},{1,.85f,.95f,.85f,1,.85f,.95f,.85f,1,.85f,.95f,.85f,1,.85f,1,.95f}},
 {{.02f,.22f,-.04f,.14f,.12f,.2f,.05f,.1f,-.02f,.24f,.07f,.12f,.15f,.18f,-.03f,.2f},{1,.7f,.95f,.8f,1,.75f,.85f,.8f,.95f,.7f,.95f,.75f,1,.8f,.9f,.75f}},
 {{0,.1f,.1f,-.04f,0,.1f,.1f,-.04f,0,.1f,.1f,-.04f,0,.1f,.1f,-.04f},{.9f,.75f,.8f,1.1f,.9f,.75f,.8f,1.1f,.9f,.75f,.8f,1.1f,.9f,.75f,.8f,1.1f}},
 {{0,.06f,.04f,.09f,.02f,.06f,.06f,.08f,0,.06f,.04f,.09f,.03f,.06f,.04f,.08f},{1,.7f,1,.75f,.85f,.7f,.95f,.75f,1.1f,.7f,.8f,.75f,1,.75f,.85f,.8f}}};
static const float RATE[6] = {1.f, .5f, 1.f / 3, .25f, 1.f / 6, .125f};
static const float DTIME[11] = {.125f, 1.f / 6, .25f, 1.f / 3, .375f, .5f, 2.f / 3, .75f, 1, 1.5f, 2};

// Steps are packed in 32 bits: on:1 vel:7 pitch:6(+24) chance:7 ratchet:2 stroke:2 micro:6(+32)
struct Step { bool on; float vel; int pitch; float chance; int ratchet, stroke; float micro; };
static inline Step unpack(uint32_t s) {
  return {(s & 1) != 0, (s >> 1 & 127) / 127.f, (int)(s >> 8 & 63) - 24, (s >> 14 & 127) / 100.f, (int)(s >> 21 & 3) + 1, (int)(s >> 23 & 3), ((int)(s >> 25 & 63) - 32) / 64.f};
}

struct Sample { const float* d = nullptr; int len = 0, ch = 1; float sr = 48000, root = 0; };
struct Event { int track, off, step, stroke; float vel, note; };

// ---------------------------------------------------------------- effects
struct Fx {
  float buf[2][FXN]; int w; Svf f[2][3]; float s[24]; int lastType; float ph;
  void reset() { memset((void*)this, 0, sizeof(*this)); for (auto& c : f) for (auto& x : c) x = Svf(); lastType = -1; }
  inline float rd(int c, float d) { d = clampf(d, 1, FXN - 4); float p = w - d; int i = (int)floorf(p); float fr = p - i; return mix(buf[c][i & (FXN - 1)], buf[c][(i + 1) & (FXN - 1)], fr); }
  void run(int type, float a, float b, float c, float m, float* L, float* R, int n, float sr, float bpm, Rng& rng) {
    if (type != lastType) { reset(); lastType = type; }
    if (!type) return;
    float* io[2] = {L, R};
    const float lpk[2] = {0, 0}; (void)lpk;
    auto onepole = [&](float t) { return 1 - expf(-2 * PI * 300 * powf(60, t) / sr); };
    switch (type) {
      case 1: { float g = 1 + 40 * a * a, k = onepole(b), bi = (c - .5f) * .8f, off = sat(bi), mk = 1 / sqrtf(g) * 1.3f;
        for (int h = 0; h < 2; h++) for (int i = 0; i < n; i++) { float x = io[h][i], y = (sat(x * g + bi) - off) * mix(1.f, mk * 1.4f, a); s[h] += k * (y - s[h]); io[h][i] = mix(x, s[h], m); } break; }
      case 2: { float q = exp2f(1 + a * 13), st = 1 / (1 + 40 * (1 - b) * (1 - b)), k = onepole(c);
        for (int i = 0; i < n; i++) { ph += st; bool t = ph >= 1; if (t) ph -= 1; for (int h = 0; h < 2; h++) { if (t) s[h] = floorf(io[h][i] * q + .5f) / q; s[2 + h] += k * (s[h] - s[2 + h]); io[h][i] = mix(io[h][i], s[2 + h], m); } } break; }
      case 3: { float fc = 40 * powf(400, a), q = .5f + b * b * 14; for (int h = 0; h < 2; h++) { f[h][0].set(fc, q, sr); for (int i = 0; i < n; i++) { float l, bb, hp; f[h][0].run(io[h][i], l, bb, hp); bb *= f[h][0].k; float y = c < .5f ? mix(l, bb, c * 2) : mix(bb, hp, c * 2 - 1); io[h][i] = mix(io[h][i], y, m); } } break; }
      case 4: { float gl = powf(10, (a - .5f) * 1.5f), gm = powf(10, (b - .5f) * 1.5f), gh = powf(10, (c - .5f) * 1.5f);
        for (int h = 0; h < 2; h++) { f[h][0].set(180, .7f, sr); f[h][1].set(3500, .7f, sr); for (int i = 0; i < n; i++) { float x = io[h][i], l, bb, hp, l2, b2, h2; f[h][0].run(x, l, bb, hp); f[h][1].run(x, l2, b2, h2); float md = x - l - h2; io[h][i] = mix(x, l * gl + md * gm + h2 * gh, m); } } break; }
      case 5: { float th = powf(10, -2 + a * 2), ra = 1 - 1 / (1 + b * 15), rl = expf(-1 / (sr * (.02f + c * .4f))), at = expf(-1 / (sr * .002f)), mk = powf(1 / th, ra * .5f);
        for (int i = 0; i < n; i++) { float p = fmaxf(fabsf(L[i]), fabsf(R[i])); s[0] = p > s[0] ? mix(p, s[0], at) : mix(p, s[0], rl); float g = s[0] > th ? powf(th / s[0], ra) : 1; g *= mk; L[i] *= mix(1, g, m); R[i] *= mix(1, g, m); } break; }
      case 6: { float fa = expf(-1 / (sr * .0008f)), sa = expf(-1 / (sr * .02f)), r = expf(-1 / (sr * .08f)), A = (a - .5f) * 4, S = (b - .5f) * 3, o = c * 2;
        for (int i = 0; i < n; i++) { float p = fmaxf(fabsf(L[i]), fabsf(R[i])); s[0] = p > s[0] ? mix(p, s[0], fa) : mix(p, s[0], r); s[1] = p > s[1] ? mix(p, s[1], sa) : mix(p, s[1], r); float d = (s[0] - s[1]) / (s[0] + 1e-4f), g = clampf(1 + A * d + S * (1 - d) * (s[0] > 1e-4f ? .5f : 0), 0, 6) * o; L[i] *= mix(1, g, m); R[i] *= mix(1, g, m); } break; }
      case 7: case 8: { bool ch = type == 7; float rt = .05f * powf(ch ? 100 : 60, a) / sr, base = (ch ? .012f : .0012f) * sr, dp = b * (ch ? .008f : .0045f) * sr, fb = c * (ch ? .4f : .93f);
        for (int i = 0; i < n; i++) { ph += rt; if (ph >= 1) ph -= 1; for (int h = 0; h < 2; h++) { float l = .5f + .5f * sinf(2 * PI * (ph + h * .25f)), y = rd(h, base + dp * l); buf[h][w] = io[h][i] + sat(y * fb); io[h][i] = mix(io[h][i], ch ? y * .9f + io[h][i] * .3f : (y + io[h][i]) * .7f, m); } w = (w + 1) & (FXN - 1); } break; }
      case 9: { float rt = .05f * powf(120, a) / sr, fb = c * .85f;
        for (int i = 0; i < n; i++) { ph += rt; if (ph >= 1) ph -= 1; for (int h = 0; h < 2; h++) { float l = .5f + .5f * sinf(2 * PI * (ph + h * .2f)), fc = 250 * powf(20, l * b + .15f), g = tanf(PI * fmaxf(40, fminf(fc, sr * .4f)) / sr), k = (g - 1) / (g + 1), x = io[h][i] + s[12 + h] * fb; for (int j = 0; j < 6; j++) { float& z = s[h * 6 + j]; float y = k * x + z; z = x - k * y; x = y; } s[12 + h] = sat(x); io[h][i] = mix(io[h][i], (io[h][i] + x) * .7f, m); } } break; }
      case 10: { float fr = 20 * powf(200, a), k = onepole(c); for (int i = 0; i < n; i++) { s[4] += (rng.bi() - s[4]) * .0002f; ph += fr * (1 + b * s[4] * 12) / sr; ph -= floorf(ph); float o = sinf(2 * PI * ph); for (int h = 0; h < 2; h++) { float y = io[h][i] * o; s[h] += k * (y - s[h]); io[h][i] = mix(io[h][i], s[h] * 1.3f, m); } } break; }
      case 11: { float d = DTIME[(int)(a * 10 + .5f)] * 60 / bpm * sr; while (d > FXN - 8) d *= .5f; if (s[5] < 1) s[5] = d; float k = onepole(c), fb = b * .95f;
        for (int i = 0; i < n; i++) { s[5] += (d - s[5]) * .0005f; float yl = rd(0, s[5]), yr = rd(1, s[5]); s[0] += k * (yl - s[0]); s[1] += k * (yr - s[1]); buf[0][w] = (L[i] + R[i]) * .5f + s[1] * fb; buf[1][w] = s[0] * (fb > 0 ? 1.f : 1.f); w = (w + 1) & (FXN - 1); L[i] += s[0] * m; R[i] += s[1] * m * .9f; } break; }
      case 12: { static const float T[8] = {.0297f, .0371f, .0411f, .0437f, .0253f, .0319f, .0467f, .0503f}; float sc = .25f + a * .75f, g = .6f + a * .36f, dk = 1 - onepole(1 - b * .8f), wd = c;
        // one circular buffer per side, four diffused comb taps each
        for (int i = 0; i < n; i++) { float x = (L[i] + R[i]) * .5f, o[2]; for (int h = 0; h < 2; h++) { float y = 0, e = 0; for (int j = 0; j < 4; j++) { float t = rd(h, T[(j + h * 4) & 7] * sc * sr); y += t; e += (j & 1) ? -t : t; } s[h] = mix(y * .25f, s[h], dk); buf[h][w] = x + s[h] * g * .85f + s[h ^ 1] * g * .13f; o[h] = e * .6f + y * .25f; } w = (w + 1) & (FXN - 1); float md = (o[0] + o[1]) * .5f, sd = (o[0] - o[1]) * .5f * wd * 1.6f; L[i] = L[i] * (1 - m * .4f) + (md + sd) * m * .8f; R[i] = R[i] * (1 - m * .4f) + (md - sd) * m * .8f; } break; }
      case 13: { float d = sr / hz(36 + floorf(a * 48 + .5f)), fb = .5f + b * .492f, k = onepole(1 - c * .8f);
        for (int i = 0; i < n; i++) { for (int h = 0; h < 2; h++) { float y = rd(h, d * (h ? 1.003f : 1) - .5f); s[h] += k * (y - s[h]); buf[h][w] = io[h][i] * .5f + s[h] * fb; io[h][i] = mix(io[h][i], sat(y), m); } w = (w + 1) & (FXN - 1); } break; }
      case 14: { float rt = .1f * powf(200, a) / sr; for (int i = 0; i < n; i++) { ph += rt; if (ph >= 1) ph -= 1; float o = sinf(2 * PI * ph); o = mix(o, sat(o * 8), c); float g = b * m; L[i] *= 1 - g * (.5f + .5f * o); R[i] *= 1 - g * (.5f - .5f * o); } break; }
      case 15: { float k = onepole(.35f + c * .65f), g = 1 + b * 5; for (int i = 0; i < n; i++) { ph += .7f / sr; if (ph >= 1) ph -= 1; s[6] += (rng.bi() - s[6]) * .0008f; float d = .004f * sr * (1 + a * (.35f * sinf(2 * PI * ph) + .12f * sinf(2 * PI * ph * 9) + s[6] * 4)); for (int h = 0; h < 2; h++) { buf[h][w] = io[h][i]; float y = sat(rd(h, fmaxf(d, 2)) * g) / sqrtf(g); s[h] += k * (y - s[h]); io[h][i] = mix(io[h][i], s[h], m); } w = (w + 1) & (FXN - 1); } break; }
    }
  }
};

// ---------------------------------------------------------------- voice
struct Voice {
  bool on = false; int t = 0; uint32_t id = 0;
  float p[NT];                 // parameter snapshot taken at the hit
  float vel, rnd, stepRamp, strokeV; int stroke;
  float note, f0;
  // exciter
  int pulseN; float pulseG, xnE, xnD; Svf xf;
  // modes
  int nm; float mx[MAXM], my[MAXM], mc[MAXM], ms[MAXM], mr[MAXM], mg[MAXM], ml[MAXM], mrr[MAXM], mf[MAXM]; float lastShift;
  Svf bd[3]; float bg[3];
  float op, fp, oE, oD, cl[6];
  float nE, nD, nA, pe, gE; Svf nf[4]; int clapN; float clapT, scr, wire;
  double sp; float srate, sE; int sStage; float sTime;
  Svf fl[2]; float fE, fD, aE, aD, aA, chk, chkD, me, meD, lp; float peak;
};

struct Track {
  Voice v[NV]; Fx fx[3]; Sample smp; float dcL, dcR; float gl, gr, gs, gd; float L[BLK], R[BLK]; Rng rng; int curStep; float meter; float follow;
};

struct Core {
  float P[NP];
  uint32_t S[TRACKS][STEPS];
  Track tr[TRACKS];
  float sr = 48000; double ppq = 0; bool playing = false; uint32_t ids = 0;
  Event ev[256]; int nev = 0;
  struct Trig { int track, stroke; float vel, pitch; bool absNote; } q[64]; int nq = 0;
  float dl[2][DLN]; int dw = 0; float dlt = 0, dt[2]{};
  float rv[8][16384]; int rw = 0; float rz[8]{}, ap[4][4096]; float pre[16384];
  float cenv = 0, lim = 1, mg = 0; float dh[2]{}, dhx[2]{};


  void init(float rate) {
    sr = rate; ppq = 0; playing = false; nq = 0; nev = 0;
    for (int t = 0; t < TRACKS; t++) for (int i = 0; i < NT; i++) P[t * NT + i] = TPI[i].def;
    for (int i = 0; i < NG; i++) P[TRACKS * NT + i] = GPI[i].def;
    uint32_t blank = (100u << 1) | (24u << 8) | (100u << 14) | (32u << 25);
    for (auto& r : S) for (auto& s : r) s = blank;
    reset();
  }
  void reset() {
    for (int t = 0; t < TRACKS; t++) { auto& k = tr[t]; for (auto& v : k.v) v.on = false; for (auto& f : k.fx) f.reset(); k.dcL = k.dcR = 0; k.gl = k.gr = k.gs = k.gd = 0; k.rng.s = hash(t + 77) | 1; k.curStep = -1; k.meter = k.follow = 0; }
    memset(dl, 0, sizeof dl); memset(rv, 0, sizeof rv); memset(ap, 0, sizeof ap); memset(pre, 0, sizeof pre); memset(rz, 0, sizeof rz);
    cenv = 0; lim = 1; mg = G(G_master);
  }
  inline float& TPr(int t, int i) { return P[t * NT + i]; }
  inline float& G(int i) { return P[TRACKS * NT + i]; }
  void trigger(int track, float vel, float pitch, int stroke, bool absNote = false) { if (nq < 64) q[nq++] = {track, stroke, vel, pitch, absNote}; }
  bool busy() { for (auto& k : tr) for (auto& v : k.v) if (v.on) return true; return false; }

  float modAt(const Voice& v, int dst, bool live) {
    float s = 0;
    for (int i = 0; i < 3; i++) {
      int src = (int)v.p[P_q1s + i * 3]; if (!src || (int)v.p[P_q1d + i * 3] != dst) continue;
      float x = 0;
      switch (src) { case 1: x = v.vel * 2 - 1; break; case 2: x = v.rnd; break; case 3: x = live ? v.lp : 0; break; case 4: x = live ? v.me : 1; break; case 5: x = v.stepRamp * 2 - 1; break; case 6: x = v.stroke / 1.5f - 1; break; }
      s += x * v.p[P_q1a + i * 3];
    }
    return s;
  }

  float targetNote(int t, float pitch, bool absNote) {
    float* p = &P[t * NT]; float n = absNote ? pitch : p[P_tune] + pitch;
    if (G(G_keyon) > .5f && p[P_key] > .5f) n = quantize(n, (int)G(G_root), (int)G(G_scale));
    return n + p[P_fine] * .01f + G(G_gtune);
  }

  void start(int t, float vel, float pitch, int stroke, int stepIdx, bool absNote) {
    Track& k = tr[t]; Rng& r = k.rng;
    int pick = 0; uint32_t old = 0xffffffff;
    for (int i = 0; i < NV; i++) { if (!k.v[i].on) { pick = i; old = 0; break; } if (k.v[i].id < old) { old = k.v[i].id; pick = i; } }
    float ck = P[t * NT + P_a_choke];
    for (auto& o : k.v) if (o.on) { o.chkD = ck < .01f ? 1 : expf(-float(SEG) / (sr * mix(1.2f, .004f, sqrtf(ck)))); }
    Voice& v = k.v[pick];
    memcpy(v.p, &P[t * NT], sizeof v.p);
    float* p = v.p;
    float hum = p[P_a_human];
    v.on = true; v.t = 0; v.id = ++ids; v.vel = clampf(vel * (1 + hum * .22f * r.bi()), .02f, 1); v.rnd = r.bi(); v.stroke = stroke;
    int len = (int)p[P_len]; v.stepRamp = len > 1 && stepIdx >= 0 ? stepIdx / float(len - 1) : 0;
    v.lp = 0; v.me = 1; v.meD = expf(-float(SEG) / (sr * p[P_menv] * .35f)); v.peak = 1;
    v.chk = 1; v.chkD = 1;
    // strokes: how the hand or stick meets the instrument
    float sDec = 1, sHard = 0, sNoise = 1, sPos = 0, sBright = 0, sLow = 1, sLev = 1;
    if (stroke == 1) { sDec = .62f; sHard = .42f; sNoise = 3.2f; sPos = .3f; sBright = .95f; sLow = .35f; sLev = 1.7f; }
    if (stroke == 2) { sDec = .13f; sHard = -.12f; sNoise = 1.4f; sPos = .05f; sBright = -.15f; sLow = .8f; sLev = .8f; }
    if (stroke == 3) { sDec = .75f; sHard = -.28f; sNoise = .7f; sPos = -.4f; sBright = -.6f; sLow = 1.5f; }
    v.note = targetNote(t, pitch, absNote) + modAt(v, 0, false) * 0 + hum * .12f * r.bi() - (stroke == 3 ? 1.5f : 0);
    v.f0 = hz(v.note);
    float vAmp = mix(1.f, powf(v.vel, 1.5f), p[P_a_vel]) * sLev;
    float hard = clampf(p[P_x_hard] + sHard + (v.vel - .6f) * .45f * p[P_a_vel] + modAt(v, 4, false) + hum * .06f * r.bi(), 0, 1);
    float pos = clampf(p[P_m_pos] + sPos + modAt(v, 2, false) + hum * .08f * r.bi(), .02f, .98f);
    if (stroke == 1) { p[P_m_damp] *= .5f; }
    float dec = p[P_m_decay] * sDec * exp2f(modAt(v, 1, false) * 3);
    // exciter: a raised-cosine contact force (shorter when harder) plus band-passed contact noise
    static const float CT[6] = {2.6f, 1.7f, .55f, 3.4f, 1.4f, 1.0f}, CN[6] = {1, .7f, .35f, .3f, 2.2f, .8f};
    int xt = (int)p[P_x_type]; float ms = CT[xt] * powf(7, .5f - hard);
    v.pulseN = p[P_x_on] > .5f ? (int)fmaxf(3, ms * .001f * sr) : 0; v.pulseG = v.pulseN ? vAmp * 2 / v.pulseN : 0;
    v.xnE = p[P_x_on] > .5f ? vAmp * p[P_x_noise] * CN[xt] * sNoise : 0; v.xnD = expf(-1 / (sr * .001f * p[P_x_ndec] * (xt == 4 ? 2.5f : 1)));
    v.xf.reset(); v.xf.set(p[P_x_ncol] * exp2f((hard - .5f) * 1.6f), .8f, sr);
    // resonator
    v.nm = 0; v.lastShift = -99;
    if (p[P_m_on] > .5f) {
      ModeDef d[MAXM]; int n = modelModes((int)p[P_m_model], d); int lim_ = (int)p[P_m_modes]; if (n > lim_) n = lim_;
      int mdl = (int)p[P_m_model]; float br = p[P_m_bright] + sBright + modAt(v, 3, false) + (v.vel - .7f) * .6f + (mdl < 7 ? .35f : 0), sum = 0;
      for (int i = 0; i < n; i++) {
        float ra = powf(d[i].ratio, p[P_m_stretch]); ra *= 1 + p[P_m_spread] * .012f * (hash01(i * 31 + t * 7) - .5f) * (i ? 1 : 0);
        float f = v.f0 * ra; if (f > sr * .46f) continue;
        float pg;
        if (mdl < 5) { float nrm = MEMB[i].m ? .56f : 1.f; pg = besselJ(MEMB[i].m, MEMB[i].z * pos * .92f) / nrm; pg = fabsf(pg) + .03f; }
        else pg = .25f + .75f * fabsf(sinf((i + 1) * PI * (pos * .5f + .08f)));
        float g = d[i].gain * pg * powf(ra, br) * (i == 0 ? sLow : 1);
        float T = dec * d[i].dec / (1 + p[P_m_damp] * p[P_m_damp] * 1.6f * (ra - 1)); T *= 1 + .06f * hum * r.bi();
        T = fmaxf(T, .004f);
        int j = v.nm++; v.mf[j] = f; v.mr[j] = expf(-6.9f / (T * sr)); v.mg[j] = g; sum += g * g; v.mx[j] = v.my[j] = 0;
        float pn = (i & 1 ? 1 : -1) * p[P_a_width] * (i ? .55f : .08f) * (.5f + .5f * hash01(i + 5)); v.ml[j] = sqrtf(.5f * (1 - pn)) * 1.414f; v.mrr[j] = sqrtf(.5f * (1 + pn)) * 1.414f;
      }
      float nrm = .9f / sqrtf(sum + 1e-6f); for (int j = 0; j < v.nm; j++) v.mg[j] *= nrm;
    }
    // body: three cavity formants per shell type
    static const float BR[5][3] = {{1, 2.35f, 4.4f}, {1, 2.9f, 6.2f}, {1, 1.52f, 5.1f}, {1, 2.76f, 5.4f}, {1, 1.9f, 3.3f}}, BG[5][3] = {{1, .4f, .2f}, {1, .5f, .28f}, {1, .6f, .12f}, {.8f, .7f, .5f}, {1, .7f, .4f}};
    int bt = (int)p[P_b_type]; for (int i = 0; i < 3; i++) { v.bd[i].reset(); v.bd[i].set(p[P_b_freq] * BR[bt][i], (1 + p[P_b_res] * p[P_b_res] * 28) * (i ? .7f : 1), sr); v.bg[i] = BG[bt][i] * (i == 0 ? sLow : 1); }
    // oscillator
    v.op = 0; v.fp = 0; v.oE = p[P_o_on] > .5f ? vAmp : 0; v.oD = expf(-float(1) / (sr * p[P_o_decay] * .2f * mix(1, sDec, .7f)));
    for (int i = 0; i < 6; i++) v.cl[i] = r.uni();
    // noise and particles
    v.nE = p[P_n_on] > .5f ? vAmp : 0; v.nA = 0; v.nD = expf(-1 / (sr * p[P_n_dec] * .3f * (stroke == 2 ? .35f : 1))); v.pe = 1; v.gE = 0; v.clapN = 0; v.clapT = 0; v.scr = 0; v.wire = 0;
    int nt = (int)p[P_n_type]; static const float JR[4] = {1, 1.37f, 1.83f, .74f};
    for (int i = 0; i < 4; i++) { v.nf[i].reset(); float q = .6f + p[P_n_res] * p[P_n_res] * (nt == 2 ? 110 : 18); v.nf[i].set(p[P_n_tone] * (nt == 2 || nt == 1 ? mix(1, JR[i], nt == 2 ? 1 : .6f) : 1) * (1 + hum * .08f * r.bi()) * (stroke == 1 ? 1.12f : stroke == 3 ? .8f : 1), q, sr); }
    // sampler
    v.sStage = -1;
    const Sample& sm = k.smp;
    if (p[P_s_on] > .5f && sm.d && sm.len > 8) {
      float sh = p[P_s_tune] + (absNote ? pitch - 60 : pitch);
      if (G(G_keyon) > .5f && p[P_s_key] > .5f && sm.root > 0) {
        int pc = ((int)floorf(sm.root + .5f)) % 12; int d = (((int)G(G_root) - pc) % 12 + 12) % 12; if (d > 6) d -= 12;
        sh = quantize(floorf(sm.root + .5f) + d + sh, (int)G(G_root), (int)G(G_scale)) - sm.root;  // also corrects the sample's own detune
      }
      sh += G(G_gtune) + hum * .1f * r.bi();
      v.srate = semis(sh) * sm.sr / sr; float a = p[P_s_start] + modAt(v, 11, false) * .5f; a = clampf(a, 0, .99f); float b = fmaxf(p[P_s_end], a + .0005f);
      p[P_s_start] = a; p[P_s_end] = fminf(b, 1); bool rev = p[P_s_rev] > .5f; v.sp = (rev ? p[P_s_end] : a) * (sm.len - 1); if (rev) v.srate = -v.srate;
      v.sStage = 0; v.sE = 0; v.sTime = 0; v.lastShift = -99; p[P_s_gain] = powf(10, p[P_s_gain] / 20) * vAmp;
    }
    v.fl[0].reset(); v.fl[1].reset(); v.fE = 1; v.fD = expf(-float(SEG) / (sr * p[P_f_dec] * .35f));
    v.aE = 1; v.aA = p[P_a_att] < .1f ? 1 : 0; v.aD = expf(-6.9f / (sr * p[P_a_dec]));
    if (nev < 256) ev[nev++] = {t, 0, stepIdx, stroke, v.vel, v.note};
  }

  void renderVoice(Track& k, Voice& v, float* L, float* R, int n) {
    float* p = v.p; Rng& r = k.rng;
    // control rate
    float tsec = v.t / sr; v.lp = sinf(2 * PI * p[P_lfo] * tsec);
    float bend = p[P_m_bend] * v.vel * expf(-tsec * 1000 / p[P_m_btime]), pm = modAt(v, 0, true) * 12;
    float shift = bend + pm;
    if (v.nm && fabsf(shift - v.lastShift) > .004f) { float m = semis(shift); for (int i = 0; i < v.nm; i++) { float w = 2 * PI * fminf(v.mf[i] * m, sr * .47f) / sr; v.mc[i] = cosf(w) * v.mr[i]; v.ms[i] = sinf(w) * v.mr[i]; } v.lastShift = shift; }
    bool oOn = v.oE > 1e-5f, mOn = v.nm > 0, bOn = p[P_b_on] > .5f, nOn = v.nE > 1e-5f, fOn = p[P_f_on] > .5f;
    float of = v.f0 * semis(p[P_o_tune] + pm + p[P_o_penv] * expf(-tsec * 1000 / p[P_o_ptime])) / sr; of = fminf(of, .45f);
    int wv = (int)p[P_o_wave]; float fmA = clampf(p[P_o_fm] + modAt(v, 5, true), 0, 1); fmA = fmA * fmA * 6 * mix(.25f, 1.f, v.oE);
    float nl = p[P_n_level] * clampf(1 + modAt(v, 6, true) * 2, 0, 3); int nt = (int)p[P_n_type];
    float nAtk = 1 / (sr * .001f * p[P_n_att]);
    float lev = clampf(1 + modAt(v, 10, true), 0, 2) * powf(10, p[P_a_gain] / 20), drv = clampf(p[P_a_drive] + modAt(v, 9, true), 0, 1), dg = 1 + drv * drv * 14, dm = 1 / powf(dg, .55f);
    float pan = clampf(modAt(v, 8, true), -1, 1), pl = fminf(1, 1 - pan), pr = fminf(1, 1 + pan);
    if (fOn) { float c = p[P_f_cut] * exp2f(p[P_f_env] * 5 * v.fE + modAt(v, 7, true) * 4); for (auto& f : v.fl) f.set(c, .55f + p[P_f_res] * p[P_f_res] * 16, sr); }
    int ft = (int)p[P_f_type]; float chk0 = v.chk, chk1 = v.chk * v.chkD, pk = 0;
    float xl = p[P_x_level], ml = p[P_m_level], ol = p[P_o_level], bm = p[P_b_mix], nd = p[P_n_dens];
    const float wl = 1 - p[P_a_width] * .35f;
    const Sample& sm = k.smp; bool sOn = v.sStage >= 0 && sm.d; float sAtk = 1 / (sr * .001f * p[P_s_att]), sDk = expf(-1 / (sr * p[P_s_dec] * .25f)), sRl = expf(-1 / (sr * p[P_s_rel] * .25f));
    float s0 = p[P_s_start] * (sm.len - 1), s1 = p[P_s_end] * (sm.len - 1);
    for (int i = 0; i < n; i++) {
      float ex = 0, xn = 0, l = 0, rr = 0; int tt = v.t + i;
      if (tt < v.pulseN) ex = v.pulseG * (.5f - .5f * cosf(2 * PI * (tt + .5f) / v.pulseN));
      if (v.xnE > 1e-5f) { xn = v.xf.bpn(r.bi()) * v.xnE; v.xnE *= v.xnD; }
      float in = ex * 1.0f + xn * .035f, mono = 0;
      if (mOn) {
        for (int m = 0; m < v.nm; m++) { float x = v.mx[m], y = v.my[m]; v.mx[m] = x * v.mc[m] - y * v.ms[m] + in * v.mg[m]; float yy = x * v.ms[m] + y * v.mc[m]; v.my[m] = yy; l += yy * v.ml[m]; rr += yy * v.mrr[m]; }
        l *= ml; rr *= ml; mono = (l + rr) * .5f;
      }
      float dir = (ex * v.pulseN * .12f + xn * .9f) * xl; l += dir; rr += dir; mono += dir;
      if (oOn) {
        v.op += of; if (v.op >= 1) v.op -= 1; float o;
        if (wv == 4) { static const float CR[6] = {1, 1.342f, 1.2312f, 1.6532f, 1.9523f, 2.1523f}; o = 0; for (int j = 0; j < 6; j++) { float fr = fminf(of * CR[j] * (1 + fmA * .1f * j), .45f); v.cl[j] += fr; if (v.cl[j] >= 1) v.cl[j] -= 1; o += v.cl[j] < .5f ? 1.f : -1.f; } o *= .22f; }
        else {
          v.fp += fminf(of * p[P_o_ratio], .45f); if (v.fp >= 1) v.fp -= 1; float ph = v.op + (fmA > .001f ? sinf(2 * PI * v.fp) * fmA * .159f : 0); ph -= floorf(ph);
          if (wv == 0) o = sinf(2 * PI * ph); else if (wv == 1) o = 1 - 4 * fabsf(ph - .5f);
          else { auto blep = [&](float x) { if (x < of) { x /= of; return x + x - x * x - 1; } if (x > 1 - of) { x = (x - 1) / of; return x * x + x + x + 1; } return 0.f; }; if (wv == 2) { float p2 = ph + .5f; p2 -= floorf(p2); o = ((ph < .5f ? 1.f : -1.f) + blep(ph) - blep(p2)) * .6f; } else o = (2 * ph - 1 - blep(ph)) * .6f; }
        }
        o *= v.oE * ol * fminf(1, tt * .02f); v.oE *= v.oD; l += o; rr += o; mono += o;
      }
      if (nOn) {
        float a = v.nA < 1 ? (v.nA += nAtk) : 1; if (a > 1) a = 1; if (v.nA >= 1) v.nE *= v.nD; float e = v.nE * a, y = 0, y2 = 0;
        switch (nt) {
          case 0: { float w1 = r.bi(), w2 = r.bi(); y = v.nf[0].bpn(w1) * e; y2 = v.nf[1].bpn(w1 * .5f + w2 * .7f) * e; break; }
          case 1: case 2: {  // particles: random collisions, each a short burst into a few resonances
            float rate = (nt == 1 ? 300 + nd * nd * 9000 : 60 + nd * nd * 900) / sr; if (r.uni() < rate) v.gE += e * (.3f + .7f * r.uni()) * (nt == 1 ? 1.1f / (1 + nd * 1.6f) : 2.6f);
            float x = r.bi() * v.gE; v.gE *= nt == 1 ? .965f : .9f; y = v.nf[0].bpn(x) + v.nf[2].bpn(x); y2 = v.nf[1].bpn(x) + v.nf[3].bpn(x); y *= nt == 2 ? 3.2f : 2.4f; y2 *= nt == 2 ? 3.2f : 2.4f; break; }
          case 3: {  // wires rattle against the head: gated by the drum's own movement
            float am = fabsf(mono); v.wire = am > v.wire ? mix(v.wire, am, .2f) : v.wire * .9992f; float w1 = r.bi(), w2 = r.bi(), g = e * (.35f + nd * .65f * fminf(1, v.wire * 5)); y = v.nf[0].bpn(w1) * .8f + w1 * .12f; y2 = v.nf[1].bpn(w2 * .7f + w1 * .7f) * .8f + w2 * .12f; y *= g * 1.5f; y2 *= g * 1.5f; break; }
          case 4: {  // several hands, slightly apart
            float gap = (.006f + nd * .012f) * sr; v.clapT -= 1; if (v.clapT <= 0 && v.clapN < 4) { v.clapT = gap * (.75f + .5f * r.uni()); v.clapN++; v.gE = v.clapN == 4 ? 0 : 1; if (v.clapN == 4) v.nA = 1; }
            float c = v.clapN < 4 ? v.gE * v.vel : 0; v.gE *= 1 - 1 / (.0035f * sr); if (v.clapN < 4) v.nE = fmaxf(v.nE, 1e-3f) / v.nD; else c = v.nE; y = v.nf[0].bpn(r.bi()) * c * 2.2f; y2 = v.nf[1].bpn(r.bi()) * c * 2.2f; break; }
          case 5: {  // scrape: ridge after ridge, speeding up slightly
            v.scr += (25 + nd * 140) * (1 + tsec * 1.5f) / sr; if (v.scr >= 1) { v.scr -= 1; v.gE = e * (.6f + .5f * r.uni()); } float x = v.gE * (r.bi() * .8f + .4f); v.gE *= 1 - 1 / (.0016f * sr); y = (v.nf[0].bpn(x) + v.nf[2].bpn(x) * .4f) * 3; y2 = (v.nf[1].bpn(x) + v.nf[3].bpn(x) * .4f) * 3; break; }
        }
        float md = (y + y2) * .5f; y = mix(md, y, wl < 1 ? 1 : .0f) * nl; y2 = mix(md, y2, wl < 1 ? 1 : .0f) * nl; l += y; rr += y2; mono += md * nl;
      }
      if (sOn) {
        double ps = v.sp; int ip = (int)ps; float fr = (float)(ps - ip);
        auto at = [&](int c, int x) { x = x < 0 ? 0 : x >= sm.len ? sm.len - 1 : x; return sm.d[(sm.ch > 1 ? c : 0) * sm.len + x]; };
        auto her = [&](int c) { float a = at(c, ip - 1), b = at(c, ip), d = at(c, ip + 1), e = at(c, ip + 2), c1 = .5f * (d - a), c2 = a - 2.5f * b + 2 * d - .5f * e, c3 = .5f * (e - a) + 1.5f * (b - d); return ((c3 * fr + c2) * fr + c1) * fr + b; };
        if (v.sStage == 0) { v.sE += sAtk; if (v.sE >= 1) { v.sE = 1; v.sStage = 1; } } else if (v.sStage == 1) v.sE = p[P_s_sus] + (v.sE - p[P_s_sus]) * sDk; else v.sE *= sRl;
        v.sTime += 1 / sr; if (v.sStage < 2 && v.sTime > p[P_s_gate]) v.sStage = 2;
        float g = v.sE * p[P_s_gain]; float edge = v.srate > 0 ? (s1 - (float)ps) : ((float)ps - s0); if (p[P_s_loop] < .5f) g *= clampf(edge / (fabsf(v.srate) * .003f * sr), 0, 1);
        float a = her(0) * g, b = her(1) * g; l += a; rr += b; mono += (a + b) * .5f; v.sp += v.srate * (pm ? semis(pm) : 1);
        if (v.sp >= s1 || v.sp < s0) { if (p[P_s_loop] > .5f) v.sp = v.srate > 0 ? s0 : s1; else { v.sStage = -1; sOn = false; } } else if (v.sStage == 2 && v.sE < 1e-4f) { v.sStage = -1; sOn = false; }
      }
      if (bOn) { float b = v.bd[0].bpn(mono) * v.bg[0] + v.bd[1].bpn(mono) * v.bg[1] + v.bd[2].bpn(mono) * v.bg[2]; b *= bm * 1.8f; float d = 1 - bm * .45f; l = l * d + b; rr = rr * d + b; }
      if (v.aA < 1) { v.aA += 1 / (sr * .001f * p[P_a_att]); if (v.aA > 1) v.aA = 1; } v.aE *= v.aD;
      float g = lev * v.aA * v.aE;
      l = sat(l * dg) * dm; rr = sat(rr * dg) * dm;
      if (fOn) { float a, b, h; v.fl[0].run(l, a, b, h); l = ft == 0 ? a : ft == 1 ? b * v.fl[0].k * 1.4f : h; v.fl[1].run(rr, a, b, h); rr = ft == 0 ? a : ft == 1 ? b * v.fl[1].k * 1.4f : h; }
      g *= mix(chk0, chk1, (i + 1.f) / n); l *= g * pl; rr *= g * pr; L[i] += l; R[i] += rr; pk = fmaxf(pk, fabsf(l) + fabsf(rr));
    }
    v.t += n; v.chk = chk1; v.fE *= v.fD; v.me *= v.meD; v.peak = fmaxf(pk, v.peak * .97f);
    if ((v.peak < 2e-5f && v.t > sr * .05f && v.sStage < 0) || v.chk < 1e-4f || v.aE < 1e-5f) v.on = false;
    if (v.t > sr * 30) v.on = false;
  }

  struct Due { int off, track, stroke, step; float vel, pitch; bool absNote; };

  // p0/p1: position range in quarter notes covered by this block
  int collect(Due* due, int cap, double p0, double p1, int n) {
    int c = 0; float bpm = G(G_bpm); int gt = (int)G(G_gtype); float ga = G(G_gamt), sw = G(G_swing);
    for (int t = 0; t < TRACKS; t++) {
      float* p = &P[t * NT]; double d = RATE[(int)p[P_rate]]; int len = (int)p[P_len]; int rt = (int)p[P_rate], dir = (int)p[P_dir]; float ta = p[P_groove];
      long k0 = (long)floor(p0 / d) - 1, k1 = (long)floor(p1 / d) + 1; if (k0 < 0) k0 = 0;
      for (long kk = k0; kk <= k1; kk++) {
        int s; if (dir == 0) s = kk % len; else if (dir == 1) s = len - 1 - kk % len; else if (dir == 2) { int pd = len > 1 ? 2 * len - 2 : 1; s = kk % pd; if (s >= len) s = pd - s; } else s = hash(kk * 131 + t * 977 + 5) % len;
        double base = kk * d; if (base >= p0 && base < p1) tr[t].curStep = s;
        Step st = unpack(S[t][s]); if (!st.on) continue;
        if (st.chance < .995f && hash01(kk * 7919 + t * 104729 + 13) >= st.chance) continue;
        double off = st.micro * d; int g16 = (int)(fmod(base + 1e-6, 4.0) * 4); const Groove& g = GROOVES[gt];
        off += g.t[g16 & 15] * ga * ta * .25 * (d / .25 < 1 ? d / .25 : 1); if (rt != 2 && rt != 4 && rt != 0 && (kk & 1)) off += sw * ta * .5 * d;
        off += p[P_a_human] * .006 * (hash01(kk * 31 + t * 17 + 3) - .3f) * bpm / 60;
        float vel = st.vel * mix(1, g.v[g16 & 15], ga * ta);
        for (int q_ = 0; q_ < st.ratchet; q_++) {
          double at = base + off + q_ * d / st.ratchet; if (at < 0) at = 0;
          if (at >= p0 && at < p1 && c < cap) { int o = (int)((at - p0) / (p1 - p0) * n); due[c++] = {o < n ? o : n - 1, t, st.stroke, s, clampf(vel * (1 - q_ * .12f), 0, 1), (float)st.pitch, false}; }
        }
      }
    }
    return c;
  }

  // Renders n samples. bus: main L/R, or with stems 14 channels: main, 6 tracks, and the reverb/delay return in slot 7.
  // For host sync the caller sets ppq and G_bpm before each call.
  void process(float* mL, float* mR, float** stems, int n) {
    nev = 0; int done = 0;
    while (done < n) { int b = n - done < BLK ? n - done : BLK; float* s2[14]; if (stems) for (int i = 0; i < 14; i++) s2[i] = stems[i] ? stems[i] + done : nullptr; block(mL + done, mR + done, stems ? s2 : nullptr, b, done); done += b; }
  }

  void block(float* mL, float* mR, float** stems, int n, int base) {
    Due due[96]; int nd = 0;
    for (int i = 0; i < nq; i++) due[nd++] = {0, q[i].track, q[i].stroke, -1, q[i].vel, q[i].pitch, q[i].absNote}; nq = 0;
    if (playing) { double adv = n * (double)G(G_bpm) / 60 / sr; nd += collect(due + nd, 96 - nd, ppq, ppq + adv, n); ppq += adv; }
    bool anySolo = false; for (int t = 0; t < TRACKS; t++) anySolo |= P[t * NT + P_solo] > .5f;
    float rin[BLK] = {0}, din[2][BLK] = {{0}, {0}}; float bl[BLK] = {0}, br[BLK] = {0}; float bpm = G(G_bpm);
    for (int t = 0; t < TRACKS; t++) {
      Track& k = tr[t]; float* p = &P[t * NT]; memset(k.L, 0, sizeof k.L); memset(k.R, 0, sizeof k.R);
      int pos = 0;
      while (pos < n) {
        int next = n;
        for (int i = 0; i < nd; i++) if (due[i].track == t && due[i].off >= 0) { if (due[i].off <= pos) { int e = nev; start(t, due[i].vel, due[i].pitch, due[i].stroke, due[i].step, due[i].absNote); if (e < nev) ev[e].off = base + pos; due[i].off = -1; } else if (due[i].off < next) next = due[i].off; }
        int s = next - pos; if (s > SEG) s = SEG;
        for (auto& v : k.v) if (v.on) renderVoice(k, v, k.L + pos, k.R + pos, s);
        pos += s;
      }
      for (int f = 0; f < 3; f++) { int b = P_e1t + f * 5; k.fx[f].run((int)p[b], p[b + 1], p[b + 2], p[b + 3], p[b + 4], k.L, k.R, n, sr, bpm, k.rng); }
      bool off = p[P_mute] > .5f || (anySolo && p[P_solo] < .5f);
      float lv = off ? 0 : p[P_level] * p[P_level] * 1.35f, pa = (p[P_pan] + 1) * PI / 4, tl = lv * cosf(pa) * 1.414f, trr = lv * sinf(pa) * 1.414f, ts = lv * p[P_srev] * p[P_srev] * 1.6f, td = lv * p[P_sdly] * p[P_sdly] * 1.6f, me = 0;
      for (int i = 0; i < n; i++) {
        k.gl += (tl - k.gl) * .004f; k.gr += (trr - k.gr) * .004f; k.gs += (ts - k.gs) * .004f; k.gd += (td - k.gd) * .004f;
        float l = k.L[i], r = k.R[i]; rin[i] += (l + r) * .5f * k.gs; din[0][i] += l * k.gd; din[1][i] += r * k.gd; l *= k.gl; r *= k.gr; bl[i] += l; br[i] += r; me = fmaxf(me, fmaxf(fabsf(l), fabsf(r)));
        if (stems) { if (stems[t * 2]) stems[t * 2][i] = l; if (stems[t * 2 + 1]) stems[t * 2 + 1][i] = r; }
      }
      k.meter = fmaxf(me, k.meter * .93f);
    }
    // delay
    float rl[BLK], rr[BLK]; { float d = DTIME[(int)G(G_dtime)] * 60 / bpm * sr; while (d > DLN - 8) d *= .5f; if (dlt < 1) dlt = d; float fb = G(G_dfb), k = 1 - expf(-2 * PI * 500 * powf(30, G(G_dtone)) / sr), lv = G(G_dlev) * 1.4f;
      for (int i = 0; i < n; i++) { dlt += (d - dlt) * .0004f; float y[2]; for (int c = 0; c < 2; c++) { float p = dw - dlt; int ip = (int)floorf(p); float f = p - ip; y[c] = mix(dl[c][ip & (DLN - 1)], dl[c][(ip + 1) & (DLN - 1)], f); dt[c] += k * (y[c] - dt[c]); } dl[0][dw] = (din[0][i] + din[1][i]) * .5f + sat(dt[1]) * fb + 1e-18f; dl[1][dw] = sat(dt[0]); dw = (dw + 1) & (DLN - 1); rl[i] = y[0] * lv; rr[i] = y[1] * lv; rin[i] += (y[0] + y[1]) * .12f; } }
    // reverb: 8-line feedback delay network behind two all-passes
    { static const float LEN[8] = {.0311f, .0373f, .0419f, .0457f, .0523f, .0587f, .0641f, .0709f}; static const float APL[4] = {.0047f, .0036f, .0127f, .0093f}; float sz = .35f + G(G_rsize) * .9f, rt = .25f + G(G_rsize) * G(G_rsize) * 5.5f, dk = G(G_rdamp) * .8f, lv = G(G_rlev) * .9f; float gg[8]; int dd[8]; for (int j = 0; j < 8; j++) { float s = LEN[j] * sz; dd[j] = (int)clampf(s * sr, 8, 16380); gg[j] = powf(.001f, s / rt); } int pd = (int)clampf(G(G_rpre) * .001f * sr, 1, 16380); int ad[4]; for (int j = 0; j < 4; j++) ad[j] = (int)clampf(APL[j] * sr, 4, 4090);
      for (int i = 0; i < n; i++) { pre[rw & 16383] = rin[i] + 1e-18f; float x = pre[(rw - pd) & 16383]; for (int j = 0; j < 4; j++) { float z = ap[j][(rw - ad[j]) & 4095], y = z - x * .62f; ap[j][rw & 4095] = x + y * .62f; x = y; } float o[8], sum = 0; for (int j = 0; j < 8; j++) { float y = rv[j][(rw - dd[j]) & 16383]; rz[j] = mix(y, rz[j], dk); o[j] = rz[j] * gg[j]; sum += o[j]; } sum *= .25f; for (int j = 0; j < 8; j++) rv[j][rw & 16383] = x * ((j & 1) ? -.5f : .5f) + o[j] - sum; rw++; float a = (o[0] + o[2] - o[4] + o[6]) * lv, b = (o[1] - o[3] + o[5] + o[7]) * lv; rl[i] += a; rr[i] += b; } }
    if (stems && stems[12]) { memcpy(stems[12], rl, n * 4); memcpy(stems[13], rr, n * 4); }
    // master: DC blocker, glue compressor, saturation, limiter
    float gm = G(G_glue), st = G(G_sat), sg = 1 + st * st * 5, sm = 1 / sqrtf(sg), th = mix(1.f, .22f, gm), ra = .62f * gm, mk = powf(1 / th, ra * .45f), at = expf(-1 / (sr * .008f)), re = expf(-1 / (sr * .12f)), lrel = 1 - expf(-1 / (sr * .08f)), mt = G(G_master) * G(G_master) * 1.5f, hp = 1 - 2 * PI * 18 / sr;
    for (int i = 0; i < n; i++) { float c[2] = {bl[i] + rl[i], br[i] + rr[i]}; for (int h = 0; h < 2; h++) { float y = c[h] - dhx[h] + hp * dh[h]; dhx[h] = c[h]; dh[h] = y; c[h] = y; }
      float pk = fmaxf(fabsf(c[0]), fabsf(c[1])); cenv = pk > cenv ? mix(pk, cenv, at) : mix(pk, cenv, re); float g = (cenv > th ? powf(th / cenv, ra) : 1) * mk; mg += (mt - mg) * .002f; g *= mg; float a = c[0] * g, b = c[1] * g; if (st > .001f) { a = mix(a, sat(a * sg) * sm, st); b = mix(b, sat(b * sg) * sm, st); }
      float p = fmaxf(fabsf(a), fabsf(b)) * lim; if (p > .95f) lim *= .95f / p; else lim += (1 - lim) * lrel; mL[i] = clampf(a * lim, -.96f, .96f); mR[i] = clampf(b * lim, -.96f, .96f); }
  }
};
}  // namespace gb
