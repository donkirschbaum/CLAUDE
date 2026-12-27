// KERNSCHLAG - 8-Spur-Drum-Klangkern mit Sequencer. Ohne Abhängigkeiten (Plugin und WebAssembly).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "Params.h"

namespace ks {

constexpr int NTRK = 8, NPAT = 8, NSTEP = 64;
enum { S_on, S_vel, S_prob, S_micro, S_ratch, S_cond, S_lpit, S_ldec, S_ltone, NSF };
constexpr int NP = NG + NTRK * NT;
constexpr int NSTEPS = NPAT * NTRK * NSTEP * NSF;
constexpr int SAMPLEMAX = 48000 * 4;
constexpr float TAU = 6.28318530718f;

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float softclip(float x) { x = clampf(x, -3.f, 3.f); return x * (27.f + x * x) / (27.f + 9.f * x * x); }

struct Rng { uint32_t s = 0x2545F491u;
  float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.f / 16777216.f); }
  float bi() { return uni() * 2.f - 1.f; } };

struct SVF { float a = 0, b = 0; float lp = 0, bp = 0, hp = 0;
  void run(float x, float f, float q) { // trapezförmiger State-Variable-Filter
    const float g = tanf(3.14159265f * f), k = q, a1 = 1.f / (1.f + g * (g + k));
    const float v3 = x - b, v1 = a1 * a + g * a1 * v3, v2 = b + g * v1;
    a = 2 * v1 - a; b = 2 * v2 - b; if (fabsf(a) < 1e-15f) a = 0; if (fabsf(b) < 1e-15f) b = 0; lp = v2; bp = v1; hp = x - k * v1 - v2; }
  void reset() { a = b = 0; } };

struct Voice {
  bool on = false; double t = 0; float vel = 1, ph[6] = {0}, env = 0, penv = 0, nenv = 0, amp = 0;
  float lpit = -1, ldec = -1, ltone = -1; SVF f1, out; float spos = 0, hold = 0; int hc = 0;
  float ks[2048]; int kw = 0; float klp = 0, lfoHold = 0; };

struct Engine {
  float sr = 48000, P[NP], B[NTRK * NT], steps[NSTEPS];
  float sample[NTRK][SAMPLEMAX]; int slen[NTRK]; float srate[NTRK];
  Voice v[NTRK]; Rng rng;
  // Transport
  bool playing = false; double pos = 0; long long next[NTRK];
  struct Hit { double at; float vel, lp, ld, lt; bool used; } queue[NTRK][8];
  int curStep[NTRK]; int curPat = 0; float meter[NTRK];
  // Effekte
  static constexpr int DLEN = 1 << 19; float dl[DLEN], dr[DLEN]; int dw = 0; float dlpL = 0, dlpR = 0;
  float comb[8][8192]; int cw[8]; float clp[8]; float ap[4][2048]; int aw[4];
  float cenv = 0; SVF djL, djR; float djSm = .5f, lfoPh[NTRK];

  static float stepDefault(int f) { return f == S_vel ? .8f : f == S_prob || f == S_ratch ? 1.f : f >= S_lpit ? -1.f : 0.f; }
  float& G(int i) { return P[i]; }
  float& T(int tr, int i) { return P[NG + tr * NT + i]; }
  float* step(int pat, int tr, int s) { return steps + ((pat * NTRK + tr) * NSTEP + s) * NSF; }

  void prepare(float rate) {
    sr = rate;
    for (int i = 0; i < NG; ++i) P[i] = GINFO[i].def;
    for (int t = 0; t < NTRK; ++t) { for (int i = 0; i < NT; ++i) T(t, i) = B[t * NT + i] = TINFO[i].def; slen[t] = 0; srate[t] = sr; }
    for (int i = 0; i < NSTEPS; ++i) steps[i] = stepDefault(i % NSF);
    reset();
  }
  void reset() {
    for (int t = 0; t < NTRK; ++t) { v[t] = Voice(); memset(v[t].ks, 0, sizeof v[t].ks); next[t] = 0; curStep[t] = -1; meter[t] = 0; lfoPh[t] = 0; for (auto& h : queue[t]) h.used = false; }
    memset(dl, 0, sizeof dl); memset(dr, 0, sizeof dr); memset(comb, 0, sizeof comb); memset(ap, 0, sizeof ap);
    memset(cw, 0, sizeof cw); memset(clp, 0, sizeof clp); memset(aw, 0, sizeof aw);
    djL.reset(); djR.reset(); cenv = 0; dlpL = dlpR = 0; dw = 0;
  }
  void seek(double stepPos) { pos = stepPos; for (int t = 0; t < NTRK; ++t) { next[t] = (long long) ceil(stepPos - 1e-6); if (next[t] < 0) next[t] = 0; for (auto& h : queue[t]) h.used = false; } }
  void start(double stepPos = 0) { playing = true; seek(stepPos); }
  void stop() { playing = false; for (int t = 0; t < NTRK; ++t) { curStep[t] = -1; for (auto& h : queue[t]) h.used = false; } }

  // Morph: stufenlose Klangparameter gleiten von Szene A (P) nach Szene B
  float val(int tr, int i) {
    float a = T(tr, i); if (i == T_type || i == T_mode || i == T_ftype || i == T_ldest || i >= T_len) return a;
    return a + (B[tr * NT + i] - a) * G(G_morph); }

  void trigger(int tr, float vel, float lp = -1, float ld = -1, float lt = -1) {
    Voice& x = v[tr]; const int type = (int) T(tr, T_type);
    x.on = true; x.t = 0; x.vel = vel; x.env = 1; x.penv = 1; x.nenv = 1; x.lpit = lp; x.ldec = ld; x.ltone = lt; x.spos = 0;
    for (int i = 0; i < 6; ++i) x.ph[i] = (i < 2) ? 0.f : rng.uni();
    x.lfoHold = rng.bi();
    if (type == 12) { // Karplus-Strong anregen
      const float p = lp >= 0 ? lp : val(tr, T_pitch);
      const int n = (int) clampf(sr / (40.f * powf(2.f, p * 5.f)), 8.f, 2047.f);
      for (int i = 0; i < n; ++i) x.ks[(x.kw - n + i + 2048) & 2047] = rng.bi();
    }
    if (tr == 3 || tr == 2) { // Hi-Hat-Choke zwischen Spur 3 und 4
      const int o = tr == 3 ? 2 : 3; if (type == 3 && (int) T(o, T_type) == 3) v[o].env *= .05f; }
  }

  int stepIndex(int tr, long long k) {
    const int len = (int) T(tr, T_len); const int m = (int) T(tr, T_pmode);
    if (m == 1) return len - 1 - (int) (k % len);
    if (m == 2 && len > 1) { const int c = (int) (k % (2 * len - 2)); return c < len ? c : 2 * len - 2 - c; }
    if (m == 3) { uint32_t h = (uint32_t) k * 2654435761u ^ (uint32_t) (tr * 40503); h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (int) (h % (uint32_t) len); }
    return (int) (k % len);
  }
  int patternAt(long long k) {
    const int chain = (int) G(G_chain); if (!chain) return (int) G(G_pattern);
    int list[NPAT], n = 0; for (int i = 0; i < NPAT; ++i) if (chain >> i & 1) list[n++] = i;
    return list[(k / 16) % n];
  }
  double stepTime(int tr, long long k) {
    const float* s = step(patternAt(k), tr, stepIndex(tr, k));
    return (double) k + s[S_micro] * .49 + ((k & 1) ? G(G_swing) * .45 : 0);
  }
  void schedule(int tr, long long k, double at) {
    const int pat = patternAt(k), idx = stepIndex(tr, k); curPat = pat; curStep[tr] = idx;
    const float* s = step(pat, tr, idx); if (s[S_on] < .5f) return;
    const int len = (int) T(tr, T_len); const long long cyc = k / len; const bool fill = G(G_fill) > .5f;
    bool ok = true;
    switch ((int) s[S_cond]) { case 1: ok = fill; break; case 2: ok = !fill; break;
      case 3: ok = cyc % 2 == 0; break; case 4: ok = cyc % 2 == 1; break;
      case 5: ok = cyc % 4 == 0; break; case 6: ok = cyc % 4 == 3; break; default: break; }
    if (!ok || rng.uni() > s[S_prob]) return;
    const int r = (int) clampf(s[S_ratch], 1, 4);
    for (int i = 0; i < r; ++i)
      for (auto& h : queue[tr]) if (!h.used) { h = { at + (double) i / r, s[S_vel] * (1.f - .12f * i), s[S_lpit], s[S_ldec], s[S_ltone], true }; break; }
  }
  bool audible(int tr) {
    if (T(tr, T_mute) > .5f) return false;
    for (int i = 0; i < NTRK; ++i) if (T(i, T_solo) > .5f) return T(tr, T_solo) > .5f;
    return true;
  }

  struct Cfg { int type, mode, ftype, ldest; float hz, dk, tone, shape, fm, noise, sweep, swk, atk, cut, q, drive, crush, gain, gl, gr, sdly, srev, lrate, ldep; };
  Cfg config(int tr) {
    Cfg c; Voice& x = v[tr];
    c.type = (int) T(tr, T_type); c.mode = (int) T(tr, T_mode); c.ftype = (int) T(tr, T_ftype); c.ldest = (int) T(tr, T_ldest);
    const float p = x.lpit >= 0 ? x.lpit : val(tr, T_pitch);
    float d = x.ldec >= 0 ? x.ldec : val(tr, T_decay); d = clampf(d + (G(G_pdec) - .5f) * .7f, 0, 1);
    c.tone = x.ltone >= 0 ? x.ltone : val(tr, T_tone);
    c.shape = val(tr, T_shape); c.fm = val(tr, T_fm); c.noise = val(tr, T_noise); c.sweep = val(tr, T_sweep);
    static const float base[16] = { 27, 100, 55, 250, 300, 600, 200, 280, 100, 60, 500, 27, 40, 150, 40, 1 };
    c.hz = c.type == 15 ? powf(2.f, (p - .5f) * 4.f) : base[c.type] * powf(2.f, p * (c.type == 12 ? 5.f : 3.f));
    const float secs = .015f * powf(200.f, d);
    c.dk = expf(-6.9f / (secs * sr));
    c.swk = expf(-6.9f / ((.004f * powf(100.f, val(tr, T_swt))) * sr));
    c.atk = val(tr, T_atk) * .08f * sr;
    c.cut = val(tr, T_cut); c.q = 2.f - 1.9f * val(tr, T_res);
    c.drive = val(tr, T_drive); c.crush = val(tr, T_crush);
    c.sdly = val(tr, T_sdly); c.srev = val(tr, T_srev);
    c.lrate = .1f * powf(300.f, val(tr, T_lrate)); c.ldep = val(tr, T_ldep);
    const float lv = val(tr, T_level), pan = val(tr, T_pan);
    c.gain = audible(tr) ? lv * lv * 1.2f : 0.f;
    c.gl = cosf(pan * 1.5707963f) * 1.41f; c.gr = sinf(pan * 1.5707963f) * 1.41f;
    return c;
  }

  static float wave(float ph, float shape) { // Sinus -> Dreieck -> Rechteck
    const float s = sinf(ph * TAU), tri = 4.f * fabsf(ph - .5f) - 1.f;
    if (shape < .5f) return s + (tri - s) * shape * 2.f;
    return tri + (softclip(s * 8.f) - tri) * (shape - .5f) * 2.f; }
  void adv(float& ph, float hz) { ph += clampf(hz / sr, -.49f, .49f); ph -= floorf(ph); }
  float metal(Voice& x, float base, float spread) {
    static const float r[6] = { 1.f, 1.483f, 1.801f, 2.546f, 2.634f, 3.9f }; float s = 0;
    for (int i = 0; i < 6; ++i) { adv(x.ph[i], base * (1.f + (r[i] - 1.f) * spread)); s += x.ph[i] < .5f ? 1.f : -1.f; }
    return s / 6.f; }

  float voice(int tr, const Cfg& c, float lfo) {
    Voice& x = v[tr]; if (!x.on) return 0;
    const float ts = (float) (x.t / sr);
    float hz = c.hz * (c.ldest == 0 ? powf(2.f, lfo * c.ldep * 2.f) : 1.f);
    const float tone = clampf(c.tone + (c.ldest == 1 ? lfo * c.ldep : 0), 0, 1);
    const float fmA = clampf(c.fm + (c.ldest == 2 ? lfo * c.ldep : 0), 0, 1);
    const float n = rng.bi(); float s = 0;
    const float sw = 1.f + x.penv * c.sweep * 7.f; const float m = (float) c.mode;
    float mod = 0; if (fmA > 0.001f) { adv(x.ph[5], hz * sw * (1.41f + m * .77f)); mod = sinf(x.ph[5] * TAU) * fmA * (.3f + .7f * x.env) * 3.f; }
    auto osc = [&](int i, float f, float sh) { adv(x.ph[i], f); float p = x.ph[i] + mod * .25f; p -= floorf(p); return wave(p, sh); };
    switch (c.type) {
      case 0: { // Kick: Sinus mit Pitch-Sweep, Sub-Oszillator und Klick
        s = osc(0, hz * sw, c.shape) + .35f * tone * osc(1, hz * sw * (c.mode == 3 ? 1.5f : 2.f), c.shape);
        if (c.mode >= 1) s = softclip(s * (1.f + m * .9f));
        s += n * c.noise * x.nenv; if (ts < .003f) s += tone * .6f * (c.mode == 2 ? n : 1.f); break; }
      case 1: { // Snare: zwei Körper + gefiltertes Rauschen
        const float body = .6f * (osc(0, hz * (1 + x.penv * c.sweep), c.shape) + .6f * osc(1, hz * (1.59f + m * .12f), c.shape));
        x.f1.run(n, clampf((1500.f + tone * 6000.f) / sr, .001f, .45f), .9f);
        s = body * (1.f - c.noise * .7f) * x.nenv + (x.f1.bp + x.f1.hp * .5f) * (.35f + c.noise); break; }
      case 2: s = osc(0, hz * (1.f + x.penv * c.sweep * 2.f), c.shape) + .25f * tone * osc(1, hz * (1.5f + m * .25f), c.shape) + n * c.noise * x.nenv; break;
      case 3: case 4: { // Hi-Hat / Becken: sechs Rechtecke
        float src = metal(x, hz * (c.type == 4 ? .72f : 1.f), .6f + m * .3f + fmA);
        src += (n - src) * c.noise;
        x.f1.run(src, clampf((c.type == 3 ? 5000.f + tone * 7000.f : 2500.f + tone * 6000.f) / sr, .001f, .45f), .7f);
        s = x.f1.hp * 1.6f; if (c.type == 4) s += x.f1.bp * .8f; break; }
      case 5: { // Clap: Rauschimpulse
        x.f1.run(n, clampf((600.f + hz * .5f + tone * 2000.f) / sr, .001f, .45f), .55f);
        const float gap = .008f + m * .003f; float g = 1.f;
        if (ts < gap * 3) { float ph = ts / gap; ph -= floorf(ph); g = 1.f - ph; }
        s = x.f1.bp * 1.6f * g + x.f1.hp * c.noise * .4f; break; }
      case 6: { s = osc(0, hz * (4.f + m), c.shape) * expf(-ts * 120.f) + osc(1, hz * (7.3f + tone * 4.f), 0) * .5f * expf(-ts * 200.f) + n * c.noise * expf(-ts * 300.f); break; }
      case 7: { const float a = osc(0, hz * 1.93f, .6f + c.shape * .4f), b = osc(1, hz * (2.86f + m * .2f), .6f + c.shape * .4f);
        x.f1.run(a + b, clampf((700.f + tone * 3000.f) / sr, .001f, .45f), .6f); s = x.f1.bp + n * c.noise * x.nenv * .5f; break; }
      case 8: s = osc(0, hz * (1.f + x.penv * x.penv * (4.f + c.sweep * 40.f + m * 8.f)), c.shape) + .4f * tone * osc(1, hz * .5f * sw, 1.f); break;
      case 9: { // FM-Perkussion
        static const float rat[4] = { 1.41f, 2.76f, 3.53f, 7.11f };
        adv(x.ph[1], hz * sw * rat[c.mode]); const float md = sinf(x.ph[1] * TAU) * (.2f + tone * 3.f + fmA * 3.f) * (.2f + .8f * x.penv + .3f * x.env);
        adv(x.ph[0], hz * sw); s = sinf(x.ph[0] * TAU + md) + n * c.noise * x.nenv; break; }
      case 10: { x.f1.run(n, clampf(hz * (.5f + tone * 8.f) * (1 + x.penv * c.sweep * 3) / sr, .001f, .45f), .25f + .5f * c.noise);
        s = c.mode == 0 ? x.f1.bp : c.mode == 1 ? x.f1.lp : c.mode == 2 ? x.f1.hp : (n > .85f - c.noise ? n : 0.f); break; }
      case 11: { // Bass: zwei verstimmte Oszillatoren
        const float sh = .5f + c.shape * .5f; s = .6f * (osc(0, hz * sw, sh) + osc(1, hz * sw * (c.mode == 1 ? .5f : c.mode == 2 ? 1.5f : c.mode == 3 ? 2.f : 1.006f), sh));
        x.f1.run(s, clampf((80.f + tone * tone * 6000.f * (.2f + .8f * x.env)) / sr, .001f, .45f), .4f); s = x.f1.lp; break; }
      case 12: { const float len = clampf(sr / hz, 8.f, 2046.f); float rp = (float) x.kw - len; if (rp < 0) rp += 2048.f;
        const int i = (int) rp; const float fr = rp - i; const float y = x.ks[i & 2047] * (1 - fr) + x.ks[(i + 1) & 2047] * fr;
        x.klp += (y - x.klp) * (.25f + .74f * tone); x.ks[x.kw] = x.klp * .996f; x.kw = (x.kw + 1) & 2047; s = y + n * c.noise * x.nenv; break; }
      case 13: { static const float md[4][4] = { {1, 2.76f, 5.4f, 8.93f}, {1, 2, 3, 4.2f}, {1, 1.59f, 2.14f, 2.3f}, {1, 3.93f, 9.54f, 16.f} };
        for (int i = 0; i < 4; ++i) { adv(x.ph[i], hz * md[c.mode][i]); s += sinf(x.ph[i] * TAU + mod) * (i ? tone / (float) i : 1.f); }
        s *= .6f; s += n * c.noise * x.nenv; break; }
      case 14: { // Glitch: gehaltene Zufallswerte und XOR-Rechtecke
        if (--x.hc <= 0) { x.hc = 1 + (int) (sr / clampf(hz * (4.f + 60.f * tone), 20.f, sr)); x.hold = rng.bi(); }
        adv(x.ph[0], hz * sw * 3.f); adv(x.ph[1], hz * (5.3f + m * 2.1f));
        const float q = ((x.ph[0] < .5f) != (x.ph[1] < .5f)) ? .7f : -.7f; s = q + (x.hold - q) * c.noise; break; }
      case 15: { const int len = slen[tr]; if (len < 2) break;
        float rate = c.hz * srate[tr] / sr * (1.f + x.penv * c.sweep); if (c.mode == 1) rate = -rate;
        float start = c.mode == 1 ? (len - 2) - tone * 0 : (len - 2) * (c.tone - .5f > 0 ? (c.tone - .5f) * 1.6f : 0);
        float p = start + x.spos;
        if (c.mode == 2) { const float loop = (len - 2) * (.02f + .2f * c.shape); p = start + fmodf(x.spos, loop < 2 ? 2 : loop); }
        if (c.mode == 3) rate *= 2.f;
        if (p >= 0 && p < len - 1) { const int i = (int) p; const float fr = p - i; s = sample[tr][i] * (1 - fr) + sample[tr][i + 1] * fr; }
        x.spos += rate; if (c.tone < .5f) { x.klp += (s - x.klp) * (.05f + .95f * c.tone * 2.f); s = x.klp; }
        s += n * c.noise * x.nenv * .5f; break; }
    }
    float a = x.env; if (c.atk > 0 && x.t < c.atk) a *= (float) (x.t / c.atk);
    x.amp += (a * x.vel - x.amp) * .3f; // glättet Sprünge beim Neuanschlag
    s *= x.amp;
    x.t += 1; x.env *= c.dk; x.penv *= c.swk; x.nenv *= c.dk * .9992f;
    if (x.env < 1e-4f && x.amp < 2e-4f) x.on = false;
    return s;
  }

  // L/R: Summe; solo[t]: trockene Einzelausgänge (dürfen nullptr sein)
  void process(float* L, float* R, float** solo, int n) {
    Cfg c[NTRK]; const double inc = G(G_bpm) / 60.0 * 4.0 / sr;
    for (int t = 0; t < NTRK; ++t) { c[t] = config(t); meter[t] *= .8f; }
    const float dsamp = clampf(G(G_dtime) * sr * 15.f / G(G_bpm), 1.f, (float) DLEN - 2);
    const float dfb = G(G_dfb), dcol = .08f + .9f * G(G_dtone), rfb = .7f + .28f * G(G_rsize), rdmp = .1f + .8f * G(G_rdamp);
    const float drv = 1.f + G(G_mdrive) * 5.f, comp = G(G_comp), master = G(G_master) * G(G_master) * 1.2f;
    for (int i = 0; i < n; ++i) {
      if (playing) {
        for (int t = 0; t < NTRK; ++t) {
          for (int guard = 0; guard < 4; ++guard) { const double at = stepTime(t, next[t]); if (pos < at) break; schedule(t, next[t], at); ++next[t]; }
          for (auto& h : queue[t]) if (h.used && pos >= h.at) { h.used = false; trigger(t, h.vel, h.lp, h.ld, h.lt); c[t] = config(t); }
        }
        pos += inc;
      }
      float ml = 0, mr = 0, dsl = 0, dsr = 0, rv = 0;
      for (int t = 0; t < NTRK; ++t) {
        const Cfg& k = c[t];
        lfoPh[t] += k.lrate / sr; if (lfoPh[t] >= 1) lfoPh[t] -= 1;
        const float lfo = sinf(lfoPh[t] * TAU);
        Voice& x = v[t];
        float s = voice(t, k, lfo);
        const float cut = clampf(k.cut + (k.ldest == 3 ? lfo * k.ldep * .5f : 0), 0, 1);
        if (cut < .995f || k.ftype != 0 || k.q < 1.6f) {
          x.out.run(s, clampf(30.f * powf(600.f, cut) / sr, .0005f, .47f), k.q);
          s = k.ftype == 0 ? x.out.lp : k.ftype == 1 ? x.out.bp * 1.4f : x.out.hp; }
        if (k.drive > 0) s = softclip(s * (1.f + k.drive * 12.f)) / (1.f + k.drive * 1.2f);
        if (k.crush > 0) { const float q = powf(2.f, 12.f - 10.f * k.crush); s = floorf(s * q + .5f) / q; }
        s *= k.gain * (k.ldest == 4 ? 1.f - k.ldep * (.5f + .5f * lfo) : 1.f) * .6f;
        if (solo && solo[t]) solo[t][i] = s;
        const float a = fabsf(s); if (a > meter[t]) meter[t] = a;
        const float l = s * k.gl, r = s * k.gr;
        ml += l; mr += r; dsl += l * k.sdly; dsr += r * k.sdly; rv += s * k.srev;
      }
      // Ping-Pong-Delay
      float rp = dw - dsamp; if (rp < 0) rp += DLEN;
      const int ri = (int) rp; const float fr = rp - ri;
      const float yl = dl[ri] * (1 - fr) + dl[(ri + 1) & (DLEN - 1)] * fr, yr = dr[ri] * (1 - fr) + dr[(ri + 1) & (DLEN - 1)] * fr;
      dlpL += (yl - dlpL) * dcol; dlpR += (yr - dlpR) * dcol;
      dl[dw] = (dsl + dsr) * .7f + dlpR * dfb + 1e-18f; dr[dw] = dlpL * dfb + 1e-18f; dw = (dw + 1) & (DLEN - 1);
      ml += yl * G(G_dlvl); mr += yr * G(G_dlvl);
      // Hall: acht Kammfilter, vier Allpässe
      static const int cl[8] = { 1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116 }, al[4] = { 556, 441, 341, 225 };
      const float sc = sr / 44100.f; float wl = 0, wr = 0;
      for (int j = 0; j < 8; ++j) { int len = (int) (cl[j] * sc); if (len > 8191) len = 8191;
        const float y = comb[j][cw[j]]; clp[j] = y + (clp[j] - y) * rdmp; comb[j][cw[j]] = rv * .12f + clp[j] * rfb + 1e-18f; if (++cw[j] >= len) cw[j] = 0; (j & 1 ? wr : wl) += y; }
      for (int j = 0; j < 4; ++j) { int len = (int) (al[j] * sc); if (len > 2047) len = 2047; float& w = j & 1 ? wr : wl;
        const float y = ap[j][aw[j]]; ap[j][aw[j]] = w + y * .5f; w = y - w; if (++aw[j] >= len) aw[j] = 0; }
      ml += wl * G(G_rlvl); mr += wr * G(G_rlvl);
      // Master: DJ-Filter, Sättigung, Kompressor
      djSm += (G(G_djf) - djSm) * .001f;
      if (djSm < .48f) { const float f = clampf(60.f * powf(300.f, djSm / .48f) / sr, .001f, .47f); djL.run(ml, f, 1.2f); djR.run(mr, f, 1.2f); ml = djL.lp; mr = djR.lp; }
      else if (djSm > .52f) { const float f = clampf(30.f * powf(200.f, (djSm - .52f) / .48f) / sr, .0005f, .47f); djL.run(ml, f, 1.2f); djR.run(mr, f, 1.2f); ml = djL.hp; mr = djR.hp; }
      ml = softclip(ml * drv) / (1.f + (drv - 1.f) * .25f); mr = softclip(mr * drv) / (1.f + (drv - 1.f) * .25f);
      const float pk = fmaxf(fabsf(ml), fabsf(mr));
      cenv += (pk - cenv) * (pk > cenv ? .01f : .0002f);
      const float th = .5f - .35f * comp; float g = 1.f;
      if (cenv > th) g = powf(cenv / th, -comp * .75f);
      g *= 1.f + comp * .8f;
      L[i] = softclip(ml * g * master); R[i] = softclip(mr * g * master);
    }
  }
};
}
