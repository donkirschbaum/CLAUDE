// SANDBANK - Klangkern: vierstimmiger Wavetable-/FM-Oszillator, Rauschen und Audio-Eingang durch eine feste 12-Band-Filterbank,
// die gleichzeitig von acht ueberblendbaren Filterformen und von einem Sequencer mit 15 Spuren gesteuert wird.
#pragma once
#include "Waves.h"
namespace sb {
inline const float bandHz[12] = { 70, 130, 240, 350, 500, 700, 1000, 1400, 2000, 2800, 3900, 5600 };
inline float mtof (float n) { return 440.f * std::exp2 ((n - 69.f) / 12.f); }
inline float soft (float x) { return x * (27 + x * x) / (27 + 9 * x * x); } // tanh-Naeherung bis |x| = 3
struct Svf { float a = 0, b = 0; void clear() { a = b = 0; } float bp (float x, float g, float k, float h) { const float v = (a + g * (x - b)) * h, l = b + g * v; a = 2 * v - a; b = 2 * l - b; return v * k; } float hp (float x, float g, float k, float h) { const float v = (a + g * (x - b)) * h, l = b + g * v; a = 2 * v - a; b = 2 * l - b; return x - k * v - l; } };
inline uint16_t scaleMask (int s) { static const uint16_t m[] = { 0xfff, 0xab5, 0x5ad, 0x9ad, 0x6ad, 0x5ab, 0xad5, 0x6b5, 0x56b, 0x295, 0x4a9, 0x4e9, 0x555, 0x18d, 0x9b3, 0x081 }; return m[s & 15]; }

struct Voice { int note = -1; float pitch = 60, target = 60, vel = 0, ev = 0; double ph[7] {}, mp[2] {}; int stage = 0; bool gate = false; uint32_t age = 0; float drift = 0, dt = 0, fb = 0, amp0 = 0; void kill() { stage = 0; ev = 0; gate = false; note = -1; } };
struct Lfo { double ph = 0; float hold = 0, next = 0, out = 0; bool done = false; };
struct Held { int n; float v; };

struct Engine {
  float p[NumPar]; Pattern pat; Voice v[4]; Lfo lf[2]; const Waves& w = Waves::get();
  float sr = 48000, bend = 0, wheel = 0, peak = 0, bandOut[12] {}, gain[12] {}, trig[Tracks] {}, scope[256] {}; int scopeW = 0; int step[Tracks]; bool run = false, active = false; float envMax = 0;

  Engine() { for (int i = 0; i < NumPar; ++i) p[i] = table[i].def; for (int& s : step) s = -1; prepare (48000); }
  void set (int i, float x) { if (i < 0 || i >= NumPar) return; x = clampPar (i, x); if (i == voice && x != p[i]) for (auto& q : v) q.gate = false; if (i == hold && x < .5f && p[i] > .5f) dropLatched(); if ((i == arp || i == notes) && x != p[i]) allGatesOff(); p[i] = x; }
  void prepare (float rate) {
    sr = lim (rate, 8000.f, 384000.f); const size_t n = (size_t) (sr * 3.1f); da.assign (n, 0); db.assign (n, 0); ca.assign ((size_t) (sr * .05f) + 8, 0); cb = ca;
    static const float ln[8] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0617f, .0683f, .0797f }; for (int i = 0; i < 8; ++i) { rv[i].assign ((size_t) (ln[i] * sr) + 1, 0); rw[i] = 0; rl[i] = 0; } kill();
  }
  void kill() { for (auto& q : v) q.kill(); for (auto& f : flt) for (auto& s : f) s.clear(); std::fill (da.begin(), da.end(), 0.f); std::fill (db.begin(), db.end(), 0.f); for (auto& r : rv) std::fill (r.begin(), r.end(), 0.f); nh = 0; phys = 0; seqN = 0; arpNote = -1; for (auto& t : te) t = {}; lf[0] = lf[1] = Lfo(); rs = 0x1234567; beat = 0; }
  void off() { nh = 0; phys = 0; allGatesOff(); }
  void start (bool on) { if (on == run) return; run = on; if (on) rewind(); else { releaseSeq(); if (! keysRun()) stopSteps(); } }
  void host (double ppq) { hosted = ppq >= 0; if (hosted) { if (std::fabs (ppq - beat) > .02) { for (int& s : step) s = -1; } beat = ppq; } }

  void note (int n, float vel) {
    n = lim (n, 0, 127);
    if (vel > 0) {
      const bool first = phys == 0; if (p[hold] > .5f && first && nh > 0) { nh = 0; if (! playsSteps()) for (auto& q : v) q.gate = false; }
      ++phys; int k = 0; while (k < nh && held[k].n != n) ++k; if (k == nh) { if (nh == 16) { std::memmove (held, held + 1, sizeof (Held) * 15); --nh; } } else { std::memmove (held + k, held + k + 1, sizeof (Held) * (size_t) (nh - k - 1)); --nh; } held[nh++] = { n, vel };
      if (first && ! run && ! hosted && (p[keyrun] > .5f || p[arp] > .5f)) rewind(); if (first && p[arp] > .5f) arpStep = -1;
      if (direct()) on (n, vel);
    } else {
      phys = std::max (0, phys - 1); if (p[hold] > .5f) return; int k = 0; while (k < nh && held[k].n != n) ++k; if (k == nh) return; std::memmove (held + k, held + k + 1, sizeof (Held) * (size_t) (nh - k - 1)); --nh;
      if (direct()) { if (p[voice] > .5f && nh > 0) on (held[nh - 1].n, held[nh - 1].v); else release (n); } else if (nh == 0) { if (! run) releaseSeq(); if (arpNote >= 0) { release (arpNote); arpNote = -1; } }
    }
  }

  void process (const float* inL, const float* inR, float* L, float* R, int n) {
    int at = 0; while (at < n) { const int m = std::min (16 - tick, n - at); if (tick == 0) control(); block (inL ? inL + at : nullptr, inR ? inR + at : nullptr, L + at, R + at, m); tick = (tick + m) & 15; at += m; beat += m * (double) p[bpm] / (60. * sr); }
  }
  static constexpr int NumMeters = 172;
  void meters (float* m) const { int k = 0; m[k++] = peak; m[k++] = lf[0].out; m[k++] = lf[1].out; m[k++] = envMax; m[k++] = run ? 1.f : 0.f; for (float x : gain) m[k++] = x; for (float x : bandOut) m[k++] = x; for (int x : step) m[k++] = (float) x; for (int i = 0; i < 128; ++i) m[k++] = scope[(scopeW + 128 + i) & 255]; }
  bool playsSteps() const { return p[notes] > .5f && pat.on (0) && hasNotes() && (run || (p[notes] > 1.5f && p[keyrun] > .5f)); }

private:
  struct Trk { float lev = 0, goal = 0; bool up = false; }; Trk te[Tracks]; Svf flt[12][2]; float g[12] {}, gs[12] {}, fg[12] {}, fk[2] {}; Held held[16] {}; int nh = 0, phys = 0, tick = 0; double beat = 0; bool hosted = false;
  int seqN = 0, seqNote[4] {}, arpNote = -1, arpStep = -1, arpPos = 0; uint32_t clock = 0, rs = 0x1234567; std::vector<float> da, db, ca, cb, rv[8]; size_t dw = 0, cw = 0, rw[8] {}; float rl[8] {}, dl = 0, dls = 0, dlf = 0, drf = 0, cph = 0, oa = 0, na = 0, ia = 0, nd = 0, ampM = 1, hpL = 0, hpR = 0;
  float mColor = 0, mPitch = 0;
  float rnd01() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (float) (rs & 0xffffff) / 16777216.f; }
  bool hasNotes() const { for (int s = 0; s < pat.len (0); ++s) if (pat.vel (0, s)) return true; return false; }
  bool keysRun() const { return p[keyrun] > .5f && nh > 0; }
  bool direct() const { return ! playsSteps() && p[arp] < .5f; }
  void rewind() { if (! hosted) beat = 0; for (int& s : step) s = -1; arpStep = -1; arpPos = 0; }
  void stopSteps() { for (int& s : step) s = -1; }
  void allGatesOff() { for (auto& q : v) q.gate = false; seqN = 0; arpNote = -1; }
  void dropLatched() { if (phys == 0) { nh = 0; allGatesOff(); } }
  void releaseSeq() { for (int i = 0; i < seqN; ++i) release (seqNote[i]); seqN = 0; }
  float quant (int n) const { const uint16_t m = scaleMask ((int) p[scale]); const int r = (int) p[root]; for (int k = 0; k < 12; ++k) if (m >> (((n - r - k) % 12 + 12) % 12) & 1) return (float) (n - k); return (float) n; }
  void on (int n, float vel) {
    const bool poly = p[voice] < .5f; Voice* q = &v[0]; bool legato = false; const float last = lastPitch;
    if (poly) { q = nullptr; for (auto& x : v) if (x.note == n && x.stage) q = &x; if (! q) for (auto& x : v) if (! x.stage) { q = &x; break; } if (! q) { for (auto& x : v) if (! x.gate && (! q || x.ev < q->ev)) q = &x; } if (! q) { q = &v[0]; for (auto& x : v) if (x.age < q->age) q = &x; } }
    else { for (int i = 1; i < 4; ++i) v[i].gate = false; legato = q->gate; }
    q->target = quant (n); if (q->stage == 0) { for (auto& a : q->ph) a = rnd01(); q->ph[0] = 0; q->mp[0] = q->mp[1] = 0; } if (p[glide] < .002f) q->pitch = q->target; else if (poly || q->stage == 0) q->pitch = last > 0 ? last : q->target;
    lastPitch = q->target; q->note = n; q->age = ++clock; q->gate = true; if (! legato) { q->vel = vel; q->stage = 1; for (int i = 0; i < 2; ++i) if (p[(i ? l2retrig : l1retrig)] > .5f || p[(i ? l2one : l1one)] > .5f) { lf[i].ph = 0; lf[i].done = false; } }
  }
  float lastPitch = 0;
  void release (int n) { for (auto& q : v) if (q.note == n) q.gate = false; }

  static int stepAt (double beat, float len, float sw, double& frac) { const double q = beat / len, pr = std::floor (q / 2), f = q - pr * 2, b = 1 + sw * .5; if (f < b) { frac = f / b; return (int) (pr * 2); } frac = (f - b) / (2 - b); return (int) (pr * 2) + 1; }
  void control() {
    const float dt = 16 / sr; clockwork(); const bool steps = run || keysRun(); active = steps;
    // LFOs
    float lp = 0, lc = 0, lx = 0, la = 0;
    for (int i = 0; i < 2; ++i) { const int o = i * (l2shape - l1shape); auto& l = lf[i]; static const float syncB[] = { 0, 16, 8, 4, 3, 2, 4.f / 3, 1.5f, 1, 2.f / 3, .75f, .5f, 1.f / 3, .375f, .25f, 1.f / 6, .125f }; const int sy = (int) p[l1sync + o]; const float hz = sy ? p[bpm] / 60 / syncB[sy] : p[l1rate + o]; double old = l.ph;
      if (sy && (run || hosted) && p[l1retrig + o] < .5f && p[l1one + o] < .5f) { l.ph = beat / syncB[sy]; l.ph -= std::floor (l.ph); } else if (! l.done) l.ph += hz * dt; bool wrap = l.ph < old; if (l.ph >= 1) { wrap = true; if (p[l1one + o] > .5f) { l.done = true; l.ph = .99999; } else l.ph -= std::floor (l.ph); } if (wrap) { l.hold = l.next; l.next = rnd01() * 2 - 1; }
      const float x = (float) l.ph; const auto sh = [&] (int s) { switch (s) { case 0: return 1 - 2 * x; case 1: return x < .25f ? 4 * x : x < .75f ? 2 - 4 * x : 4 * x - 4; case 2: return 2 * x - 1; case 3: return x < .5f ? 1.f : -1.f; case 4: return l.next; default: { const float u = x * x * (3 - 2 * x); return l.hold + (l.next - l.hold) * u; } } };
      const int a = std::min (4, (int) p[l1shape + o]); const float f = p[l1shape + o] - (float) a; const float y = sh (a) * (1 - f) + sh (a + 1) * f; l.out += (y - l.out) * std::min (1.f, dt * 900); if (l.done && p[l1one + o] > .5f) l.out += (0 - l.out) * dt * 30;
      const float P = p[l1pitch + o]; lp += l.out * P * std::fabs (P) * 24; lc += l.out * p[l1color + o]; lx += l.out * p[l1cut + o]; const float A = p[l1amp + o]; la += (l.out * (A < 0 ? -1.f : 1.f) - 1) * .5f * std::fabs (A); }
    ampM = lim (1 + la, 0.f, 1.f);
    // Huellkurven
    float em = 0; const float ka = 1 - std::exp (-dt / (p[att] * .4f)), kd = 1 - std::exp (-dt / (p[dec] * .3f)), kr = 1 - std::exp (-dt / (p[rel] * .25f)), kg = p[glide] < .002f ? 1 : 1 - std::exp (-dt / (p[glide] * p[glide] * .6f + .003f));
    for (auto& q : v) { if (! q.stage) continue; if (! q.gate) q.stage = 3; if (q.stage == 1) { q.ev += (1.1f - q.ev) * ka; if (q.ev >= 1) { q.ev = 1; q.stage = 2; } } else if (q.stage == 2) q.ev += (p[sus] - q.ev) * kd; else { q.ev -= q.ev * kr; if (q.ev < 2e-4f) { q.kill(); continue; } } if (q.stage == 2 && p[sus] < .001f && q.ev < 2e-4f) q.ev = 0; em = std::max (em, q.ev); q.pitch += (q.target - q.pitch) * kg; q.dt -= dt; if (q.dt <= 0) { q.dt = .2f + rnd01() * .4f; q.drift = q.drift * .6f + (rnd01() - .5f) * .03f; } }
    envMax = em; mPitch = lp + bend * 2 + (float) p[tune] + p[oct] * 12 + p[fine] * .01f; mColor = p[color] + lc * .5f + wheel * .5f;
    // Trigger-Huellkurven je Spur
    const float ra = dt / p[ta], rr = 1 - std::exp (-dt / (p[tr] * .3f)); for (int t = 1; t < Tracks; ++t) { auto& e = te[t]; if (e.up) { e.lev += ra * e.goal; if (e.lev >= e.goal) { e.lev = e.goal; e.up = false; } } else e.lev = e.lev < 1e-5f ? 0 : e.lev - e.lev * rr; trig[t] = e.lev; }
    // Filterbank
    const float x = lim (p[cut] + lx * .5f + p[ecut] * em, -.1f, 1.1f) * 13 - 1; const int t0 = std::min (6, (int) p[type]); const float tf = p[type] - (float) t0, mt = std::min (1.f, 2 * (1 - p[mix])), ms = std::min (1.f, 2 * p[mix]);
    for (int i = 0; i < 12; ++i) { const float a = form (t0, (float) i, x) * (1 - tf) + form (t0 + 1, (float) i, x) * tf; g[i] = p[b1 + i] * std::min (1.4f, a * mt + te[3 + i].lev * ms); gain[i] = g[i]; const float q = i < 2 ? 1.2f + p[reso] * p[reso] * 14 : 1.55f + p[reso] * p[reso] * 9; fk[i < 2 ? 0 : 1] = 1 / q; fg[i] = std::tan (3.14159265f * std::min (bandHz[i] * (1 + .006f * std::sin (i * 2.4f + 1)) / sr, .45f)); }
    static const float dB[] = { .25f, 1.f / 3, .5f, .75f, 1, 1.5f, 2 }; dl = lim (dB[(int) p[dtime]] * 60 / p[bpm] * sr, 32.f, (float) da.size() - 4); if (dls == 0) dls = dl;
  }
  static float sig (float x) { return 1 / (1 + std::exp (-x * 2.6f)); }
  static float form (int t, float i, float x) { const float d = i - x; const auto bell = [] (float z, float w) { z /= w; return std::exp (-z * z); };
    switch (t) { case 0: return sig (d + .5f); case 1: return bell (d, .6f); case 2: return bell (d, 1.3f); case 3: return bell (d, 2.5f); case 4: return 1 - bell (d, 1.5f); case 5: return std::max (sig (x * .35f - i), bell (d, .9f)); case 6: return std::max (sig (x - 2.6f - i), sig (i - x - 2.6f)); default: return sig (.5f - d); } }

  void clockwork() {
    const bool steps = run || keysRun(); const bool melodic = playsSteps();
    if (steps) for (int t = 0; t < Tracks; ++t) {
      if (! pat.on (t)) { step[t] = -1; if (t == 0 && seqN) releaseSeq(); continue; } double f; const float bl = pat.beats (t); const int raw = stepAt (beat + 1e-6, bl, bl < .51f ? p[swing] * .66f : 0, f), s = ((raw % pat.len (t)) + pat.len (t)) % pat.len (t); const bool fresh = raw != lastRaw[t] || step[t] < 0; lastRaw[t] = raw; const int prev = step[t]; step[t] = s;
      if (t == 0) { if (! melodic) continue; if (fresh) playStep (s, prev); else if (seqN && ! pat.tie (s) && f > p[gate]) releaseSeq(); }
      else if (fresh) { const int q = pat.vel (t, s); if (q && (p[chance] > .999f || rnd01() < p[chance])) { te[t].goal = q / 127.f * (1 - p[rnd] * rnd01()); te[t].up = true; if (te[t].lev > te[t].goal) te[t].up = false; } }
    }
    else { for (int& s : step) s = -1; if (seqN) releaseSeq(); }
    if (p[arp] > .5f && ! melodic) arpeggio();
  }
  int lastRaw[Tracks] {};
  void playStep (int s, int prev) {
    if (! run && nh == 0) { releaseSeq(); return; } const int q = pat.vel (0, s); if (! q) { if (! (prev >= 0 && pat.tie (prev))) releaseSeq(); return; } if (p[chance] < .999f && rnd01() > p[chance]) { releaseSeq(); return; }
    if (nh) trans = held[nh - 1].n - 60; int nn[4], c = 0; for (int k = 0; k < 4; ++k) if (pat.note (s, k)) nn[c++] = lim (pat.note (s, k) - 64 + 60 + trans, 0, 127); const bool tied = prev >= 0 && pat.tie (prev); bool keep[4] {};
    for (int i = 0; i < seqN; ++i) { bool stay = false; if (tied) for (int k = 0; k < c; ++k) if (nn[k] == seqNote[i]) stay = keep[k] = true; if (! stay && (p[voice] < .5f || ! tied)) release (seqNote[i]); } seqN = 0; for (int k = 0; k < c; ++k) { if (! keep[k]) on (nn[k], q / 127.f * (1 - p[rnd] * .5f * rnd01())); seqNote[seqN++] = nn[k]; }
  }
  int trans = 0;
  void arpeggio() {
    if (nh == 0) { if (arpNote >= 0) release (arpNote); arpNote = -1; arpStep = -1; return; } double f; const float bl = stepBeats[(int) p[arate]]; const int s = stepAt (beat + 1e-6, bl, p[swing] * .66f, f);
    if (s == arpStep) { if (arpNote >= 0 && f > p[agate]) { release (arpNote); arpNote = -1; } return; } if (arpStep == -1) arpPos = 0; arpStep = s; if (arpNote >= 0) release (arpNote);
    Held o[16]; std::copy (held, held + nh, o); const int m = (int) p[arp]; if (m != 5) std::sort (o, o + nh, [] (const Held& a, const Held& b) { return a.n < b.n; }); const int oc = (int) p[aoct], N = nh * oc; int i = 0;
    if (m == 1 || m == 5) i = arpPos % N; else if (m == 2) i = N - 1 - arpPos % N; else if (m == 3) { const int c = std::max (1, 2 * N - 2); i = arpPos % c; if (i >= N) i = c - i; } else if (m == 4) { i = arpPos % (2 * N); if (i >= N) i = 2 * N - 1 - i; } else i = (int) (rnd01() * N) % N; ++arpPos;
    arpNote = lim (o[i % nh].n + 12 * (i / nh), 0, 127); on (arpNote, o[i % nh].v);
  }

  static float blep (float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
  void voices (float* o, int n) {
    std::fill (o, o + n, 0.f); const int wv = (int) p[wave]; const bool uni = p[voice] > 1.5f; const float dt = p[detune] * p[detune] * .5f, up = 16.f / sr; (void) up;
    for (auto& q : v) { if (! q.stage) continue; const float c = lim (mColor + p[ecolor] * q.ev, 0.f, 1.f), lv = q.ev * (1 - p[velo] + p[velo] * q.vel * q.vel); if (cSm[&q - v] < 0 || q.amp0 == 0) cSm[&q - v] = c; const float c0 = cSm[&q - v], cd = (c - c0) / 16; cSm[&q - v] = c0 + cd * (float) n; const float l0 = q.amp0, ld = (lv - l0) / 16; q.amp0 = l0 + ld * (float) n;
      const int uc = uni ? 4 : dt > 1e-6f ? 2 : 1; const float ug = uc == 1 ? 1 : uc == 2 ? .72f : .55f;
      for (int u = 0; u < uc; ++u) { static const float sp4[] = { -1, -.33f, .37f, 1 }; const float dd = uc == 1 ? 0 : uc == 2 ? (u ? 1.f : -1.f) * dt : sp4[u] * (dt + .02f); const float hz = lim (mtof (q.pitch + q.drift + mPitch + dd), 4.f, sr * .45f), inc = hz / sr; double& ph = q.ph[u];
        if (wv < 48) { int l = 0; while (l < 7 && (256 >> l) * inc > .6f) ++l; for (int i = 0; i < n; ++i) { o[i] += w.read (wv, c0 + cd * (float) i, l, (float) ph) * ug * (l0 + ld * (float) i) * 1.7f; ph += inc; if (ph >= 1) ph -= 1; } }
        else for (int i = 0; i < n; ++i) { const float cc = c0 + cd * (float) i, x = (float) ph; float y = 0;
          if (wv == 48) { const float pw = .5f - cc * .46f; float x2 = x + 1 - pw; if (x2 >= 1) x2 -= 1; y = ((x < pw ? 1.f : -1.f) + blep (x, inc) - blep (x2, inc)) * .5f; }
          else if (wv == 49) { const float s = 2 * x - 1 - blep (x, inc); float x2 = x + .5f * cc; if (x2 >= 1) x2 -= 1; y = (s + cc * -(2 * x2 - 1 - blep (x2, inc))) * .55f; }
          else if (wv < 54) { static const float r[] = { 1, 2, 3.5f, 1.4142f }; const float ix = cc * cc * (wv == 50 ? 6.f : 5.f) * lim (3000 / (hz + 200), .15f, 1.f); q.fb = std::sin (6.2831853f * (float) q.mp[0] + (wv == 53 ? q.fb * cc * 1.2f : 0)); y = std::sin (6.2831853f * x + ix * q.fb) * .6f; if (u == 0) { q.mp[0] += inc * r[wv - 50]; q.mp[0] -= std::floor (q.mp[0]); } }
          else if (wv == 54) { static const float sp[] = { 0, .11f, -.12f, .06f, -.065f, .02f, -.019f }; if (u == 0) { for (int k = 0; k < 7; ++k) { const float ii = inc * (1 + sp[k] * cc * cc * .6f + sp[k] * .01f); const float z = (float) q.ph[k]; y += 2 * z - 1 - blep (z, ii); q.ph[k] += ii; if (q.ph[k] >= 1) q.ph[k] -= 1; } y *= .24f; } ph -= u == 0 ? inc : 0; if (u) y = 0; }
          else { const float s = (x < .5f ? 1.f : -1.f) + blep (x, inc) - blep (x < .5f ? x + .5f : x - .5f, inc); if (u == 0) { const float ii = inc * (1 + cc * 1.0f); const float z = (float) q.mp[1]; const float s2 = (z < .5f ? 1.f : -1.f) + blep (z, ii) - blep (z < .5f ? z + .5f : z - .5f, ii); q.mp[1] += ii; if (q.mp[1] >= 1) q.mp[1] -= 1; y = (s + s2) * .27f; } else y = s * .4f; }
          o[i] += y * (wv == 54 ? 1 : ug) * (l0 + ld * (float) i); ph += inc; if (ph >= 1) ph -= 1; if (ph < 0) ph = 0; } }
    }
    for (int k = 0; k < 4; ++k) if (! v[k].stage) { v[k].amp0 = 0; cSm[k] = -1; }
  }
  float cSm[4] { -1, -1, -1, -1 };

  void block (const float* il, const float* ir, float* L, float* R, int n) {
    float o[16]; voices (o, n); const bool steps = active; const auto gateOf = [&] (int t) { return te[t].lev; }; const auto stat = [&] (int t) { return steps && pat.on (t) && any (t) ? 0.f : 1.f; };
    // Rauschen und Eingang: ohne Schritte folgen sie der Huellkurve bzw. laufen durch, mit Schritten steuert ihre Spur
    const float ng = p[noise] * (gateOf (2) + stat (2) * envMax), ig = p[input] * (gateOf (1) + stat (1)), ndg = p[noised] * (gateOf (2) + stat (2) * envMax); const float sm = 1 - std::exp (-1 / (sr * .0015f)), out = p[level] * p[level] * p[volume] * p[volume] * 5.f, dg = 1 + p[drive] * p[drive] * 14, dn = 1 / std::sqrt (dg);
    float pan[12][2]; for (int i = 0; i < 12; ++i) { const float a = (i < 2 ? .15f : 1) * p[spread] * (i & 1 ? 1.f : -1.f) * .9f; pan[i][0] = std::sqrt ((1 - a) * .5f); pan[i][1] = std::sqrt ((1 + a) * .5f); }
    const float dfl = 1 - std::exp (-6.2831853f * 5200 / sr), cInc = .55f / sr, rs0 = .55f + p[size] * .43f; static const float ln[8] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0617f, .0683f, .0797f }; float rg[8]; const float rt = .25f + p[size] * p[size] * 9; for (int i = 0; i < 8; ++i) rg[i] = std::pow (10.f, -3 * ln[i] / rt); (void) rs0;
    for (int i = 0; i < n; ++i) {
      oa += (p[oscl] * ampM - oa) * sm; na += (ng * ampM - na) * sm; ia += (ig - ia) * sm; nd += (ndg - nd) * sm; const float wn = rnd01() * 2 - 1, wn2 = rnd01() * 2 - 1;
      float x = o[i] * oa + wn * na * .5f + (il ? (il[i] + (ir ? ir[i] : il[i])) * .5f * ia : 0); x = soft (x * 1.1f) + wn * 1e-9f; float l = 0, r = 0; // winziges Rauschen haelt die Filter von denormalen Zahlen fern
      for (int b = 0; b < 12; ++b) { gs[b] += (g[b] - gs[b]) * sm; float y; if (b < 2) { const float k = fk[0], h = 1 / (1 + fg[b] * (fg[b] + k)); y = flt[b][0].bp (x, fg[b], std::pow (k, .5f), h) * 1.15f; } else if (b < 11) { const float k = fk[1], h = 1 / (1 + fg[b] * (fg[b] + k)); y = flt[b][1].bp (flt[b][0].bp (x, fg[b], k, h), fg[b], k, h) * (1.25f + p[reso]); if (b & 1) y = -y; } else { const float k = .9f + (fk[1] - .64f) * .8f, k2 = std::max (.12f, k), h = 1 / (1 + fg[b] * (fg[b] + k2)); y = flt[b][1].hp (flt[b][0].hp (x, fg[b], 1.6f, 1 / (1 + fg[b] * (fg[b] + 1.6f))), fg[b], k2, h); }
        y = soft (y * gs[b] * 1.2f) * .85f; bandOut[b] = std::max (std::fabs (y), bandOut[b] * .9997f); l += y * pan[b][0]; r += y * pan[b][1]; }
      l = l * 1.4f + wn * (nd * .3f + 1e-9f); r = r * 1.4f + wn2 * (nd * .3f + 1e-9f); if (p[drive] > .001f) { l = soft (l * dg) * dn * 1.3f; r = soft (r * dg) * dn * 1.3f; }
      // Chorus
      ca[cw] = l; cb[cw] = r; if (p[chorus] > .001f) { cph += cInc; if (cph >= 1) cph -= 1; const float d1 = (.012f + .0045f * std::sin (6.2831853f * cph)) * sr, d2 = (.0155f + .0045f * std::sin (6.2831853f * (cph + .37f))) * sr; const float a = tap (ca, cw, d1), b = tap (cb, cw, d2); l = l * (1 - .3f * p[chorus]) + b * .75f * p[chorus]; r = r * (1 - .3f * p[chorus]) + a * .75f * p[chorus]; } cw = (cw + 1) % ca.size();
      // Ping-Pong-Delay
      dls += (dl - dls) * .0004f; const float ea = tap (da, dw, dls), eb = tap (db, dw, dls); dlf += (ea - dlf) * dfl; drf += (eb - drf) * dfl; da[dw] = soft ((l + r) * .5f * std::min (1.f, p[delay] * 20) + drf * p[dfb]); db[dw] = soft (dlf * p[dfb]) * .98f; dw = (dw + 1) % da.size(); float sl = l + ea * p[delay], sr2 = r + eb * p[delay];
      // Hall
      if (p[verb] > .001f) { float t[8], s = 0; for (int k = 0; k < 8; ++k) { t[k] = rv[k][rw[k]]; rl[k] += (t[k] - rl[k]) * .55f; t[k] = rl[k] * rg[k]; s += t[k]; } s *= .25f; const float in[2] = { sl * .32f, sr2 * .32f }; float wl = 0, wr = 0; for (int k = 0; k < 8; ++k) { rv[k][rw[k]] = t[k] - s + in[k & 1] * (k & 2 ? -1.f : 1.f); rw[k] = (rw[k] + 1) % rv[k].size(); (k & 1 ? wr : wl) += t[k] * (k & 4 ? -1.f : 1.f); } sl += wl * p[verb] * 1.1f; sr2 += wr * p[verb] * 1.1f; }
      hpL += (sl - hpL) * .0009f; hpR += (sr2 - hpR) * .0009f; sl = (sl - hpL) * out; sr2 = (sr2 - hpR) * out; const auto lm = [] (float z) { const float a = std::fabs (z); return a < .7f ? z : (z < 0 ? -1.f : 1.f) * (.7f + .29f * (1 - std::exp (-(a - .7f) / .29f))); }; if (! (sl == sl) || ! (sr2 == sr2)) { sl = sr2 = 0; kill(); } L[i] = lm (sl); R[i] = lm (sr2);
      peak = std::max (std::max (std::fabs (L[i]), std::fabs (R[i])), peak * .9998f); if (++sd >= 4) { sd = 0; scope[scopeW] = (L[i] + R[i]) * .5f; scopeW = (scopeW + 1) & 255; }
    }
  }
  int sd = 0; bool any (int t) const { for (int s = 0; s < pat.len (t); ++s) if (pat.vel (t, s)) return true; return false; }
  static float tap (const std::vector<float>& b, size_t w, float d) { const float n = (float) b.size(); float x = (float) w - d; if (x < 0) x += n; size_t i = (size_t) x; if (i >= b.size()) i = 0; const float f = x - (float) i; const size_t j = i + 1 >= b.size() ? 0 : i + 1; return b[i] + (b[j] - b[i]) * f; }
};
}
