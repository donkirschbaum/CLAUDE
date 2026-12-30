// SCHLAGFERTIG - Audio-Engine: Stimmen, Gruppenzuege, sechs Send-Effekte, Punch-in-Effekte, Sequencer, Aufnahme
#pragma once
#include "Model.h"
#include <atomic>

namespace sf {
struct Rng { uint32_t s = 0x9E3779B9u; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (float) (u() >> 8) / 16777216.0f; } float b() { return f() * 2 - 1; } };
inline float hash01 (int64_t n, int k) { uint32_t x = (uint32_t) n * 2654435761u ^ (uint32_t) (k * 40503 + 77); x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; x *= 3266489917u; x ^= x >> 16; return (float) (x >> 8) / 16777216.0f; }
inline float fastTanh (float x) { if (x > 3) return 1; if (x < -3) return -1; const float q = x * x; return x * (27 + q) / (27 + 9 * q); }
struct Svf { float s1[2] {}, s2[2] {}; void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    inline float tick (int ch, float x, float g, float k, int type) { const float a1 = 1 / (1 + g * (g + k)), v3 = x - s2[ch], v1 = a1 * (s1[ch] + g * v3), v2 = s2[ch] + g * v1; s1[ch] = 2 * v1 - s1[ch]; s2[ch] = 2 * v2 - s2[ch]; return type == 0 ? v2 : type == 1 ? x - k * v1 - v2 : v1 * k; } };
inline float cutHz (float c) { return 20.0f * std::pow (1000.0f, c); }
inline float tanG (float hz, float sr) { return std::tan ((float) kPi * std::min (.45f, hz / sr)); }
constexpr int kChunk = 32;

struct Ring { std::vector<float> l, r; int N = 0, w = 0; void prepare (int n) { N = n; l.assign ((size_t) n, 0.f); r.assign ((size_t) n, 0.f); w = 0; } void push (float a, float b) { l[(size_t) w] = a; r[(size_t) w] = b; if (++w >= N) w = 0; }
    float rd (const std::vector<float>& b, double p) const { while (p < 0) p += N; while (p >= N) p -= N; const int i = (int) p; const float f = (float) (p - i), a = b[(size_t) i], c = b[(size_t) (i + 1 >= N ? 0 : i + 1)]; return a + (c - a) * f; } };

// ---- Kompressor (Send-Effekt und Summe) ----
struct Comp { float env = 0; void run (float drive, float speed, float sr, float* L, float* R, int n) { const float in = 1 + drive * 7, th = .32f, at = 1 - std::exp (-1 / (sr * (.0004f + .03f * (1 - speed)))), rl = 1 - std::exp (-1 / (sr * (.03f + .5f * (1 - speed) * (1 - speed)))), mk = std::pow (in, -.42f);
        for (int i = 0; i < n; ++i) { const float a = L[i] * in, b = R[i] * in, p = std::max (std::fabs (a), std::fabs (b)); env += (p > env ? at : rl) * (p - env); const float g = env > th ? std::pow (env / th, -.75f) : 1.f; L[i] = a * g * mk; R[i] = b * g * mk; } } };

// ---- Die sechs Send-Effekte; Eingang = Summe der Wege, Ausgang = nur Effektsignal ----
struct SendFx {
    int type = 0; float sr = 44100, x = -1, y = 0, z[24] {}, dt = 0; Ring d; Svf f, f2; Comp c; double ph = 0; int idle = 1 << 30;
    void prepare (int t, double s) { type = t; sr = (float) s; d.prepare (t == FX_DELAY ? (int) (s * 3) : t == FX_REVERB ? (int) (s * 1.0) : (int) (s * .06)); clear(); }
    void clear() { std::fill (d.l.begin(), d.l.end(), 0.f); std::fill (d.r.begin(), d.r.end(), 0.f); for (auto& q : z) q = 0; d.w = 0; dt = 0; f.reset(); f2.reset(); c.env = 0; x = -1; idle = 1 << 30; }
    void run (float X, float Y, double beat, float* L, float* R, int n) {
        float pk = 0; for (int i = 0; i < n; ++i) pk = std::max (pk, std::fabs (L[i]) + std::fabs (R[i])); if (pk > 1e-6f) idle = 0; else if ((idle += n) > (int) (sr * 14)) { idle = 1 << 29; std::fill (L, L + n, 0.f); std::fill (R, R + n, 0.f); return; }
        if (x < 0) { x = X; y = Y; } x += (X - x) * .06f; y += (Y - y) * .06f;
        switch (type) {
        case FX_DELAY: { static const double dv[9] = {.125,.25,1./3,.375,.5,2./3,.75,1,1.5}; const float tg = (float) std::min (d.N - 8., dv[std::min (8, (int) (X * 8.999f))] * beat); if (dt <= 0) dt = tg; const float fb = y * 1.03f;
            for (int i = 0; i < n; ++i) { dt += (tg - dt) * .0005f; float a = d.rd (d.l, d.w - dt), b = d.rd (d.r, d.w - dt); z[0] += .45f * (a - z[0]); z[1] += .45f * (b - z[1]); z[2] += .012f * (z[0] - z[2]); z[3] += .012f * (z[1] - z[3]); const float a2 = z[0] - z[2], b2 = z[1] - z[3]; d.push (fastTanh ((L[i] + R[i]) * .5f + b2 * fb), fastTanh (a2 * fb + (L[i] - R[i]) * .25f)); L[i] = a; R[i] = b; } break; }
        case FX_REVERB: { static const int base[8] = {1559,1823,2137,2473,2879,3319,3761,4253}; const int seg = d.N / 8; const float rt = .35f * std::pow (34.f, x), damp = .12f + .84f * std::min (1.f, y * 1.6f), hp = .003f + .12f * std::max (0.f, y - .5f) * 2; float g[8]; int ln[8]; for (int k = 0; k < 8; ++k) { ln[k] = std::min (seg - 2, (int) ((float) base[k] * sr / 44100.f * (.55f + .45f * x))); g[k] = std::pow (10.f, -3.f * (float) ln[k] / (rt * sr)); }
            for (int i = 0; i < n; ++i) { z[16] += hp * (L[i] - z[16]); z[17] += hp * (R[i] - z[17]); const float a = L[i] - z[16], b = R[i] - z[17]; float o[8], s = 0; for (int k = 0; k < 8; ++k) { int p = d.w - ln[k]; if (p < 0) p += seg; const float v = d.l[(size_t) (k * seg + p)]; z[k] += damp * (v - z[k]); o[k] = z[k] * g[k]; s += o[k]; } s *= .25f;
                for (int k = 0; k < 8; ++k) d.l[(size_t) (k * seg + d.w)] = o[k] - s + ((k & 1) ? b : a) * ((k & 2) ? -.5f : .5f) + 1e-18f; if (++d.w >= seg) d.w = 0; L[i] = (o[0] - o[2] + o[4] - o[6]) * .7f; R[i] = (o[1] - o[3] + o[5] - o[7]) * .7f; } break; }
        case FX_DIST: { const float dr = 1.5f + 60 * x * x, cl = y * 2 - 1, g = tanG (cl < 0 ? 9000 * std::pow (.03f, -cl) : 60 * std::pow (40.f, cl), sr), k = 1.4f - 1.05f * std::fabs (cl), mk = .62f / (1 + x * .9f);
            for (int i = 0; i < n; ++i) for (int h = 0; h < 2; ++h) { float& s = h ? R[i] : L[i]; float v = s * dr; v = fastTanh (v + .18f) - .1775f; v = f.tick (h, v, g, k, cl < 0 ? 0 : 1); s = v * mk; } break; }
        case FX_CHORUS: { const double inc = .08 * std::pow (70., (double) x) / sr; const float fb = y * .82f, ce = .011f * sr, de = .0045f * sr;
            for (int i = 0; i < n; ++i) { ph += inc; if (ph >= 1) ph -= 1; const float a = d.rd (d.l, d.w - (ce + de * (float) std::sin (2 * kPi * ph))), b = d.rd (d.r, d.w - (ce * 1.13f + de * (float) std::sin (2 * kPi * (ph + .27)))); d.push (fastTanh (L[i] + b * fb), fastTanh (R[i] + a * fb)); L[i] = a; R[i] = b; } break; }
        case FX_FILTER: { const bool hp = x > .5f; const float g = tanG (hp ? 20 * std::pow (400.f, (x - .5f) * 2) : 60 * std::pow (330.f, x * 2), sr), k = 1.9f - 1.82f * y; for (int i = 0; i < n; ++i) for (int h = 0; h < 2; ++h) { float& s = h ? R[i] : L[i]; s = fastTanh (f2.tick (h, f.tick (h, s, g, k, hp), g, 1.4f, hp)); } break; }
        default: c.run (x, y, sr, L, R, n); }
    }
    static bool insert (int t) { return t == FX_DIST || t == FX_FILTER || t == FX_COMP; }     // ersetzt anteilig das Direktsignal
};

// ---- Punch-in-Effekte auf der Summe, frei kombinierbar; Wert = Druck ----
struct Punch {
    Ring h, e; float sr = 44100, was[NPUNCH] {}; int head = -1; double cap = 0, len = 0, rp = 0, sp = 1, gph = 0, pph = 0; float mix = 0, cr[2] {}, dz[2] {}, tail = 0; double cph = 0; Svf lp, hp; Rng rn;
    void prepare (double s) { sr = (float) s; h.prepare ((int) (s * 5)); e.prepare ((int) (s * 2.5)); clear(); }
    void clear() { std::fill (h.l.begin(), h.l.end(), 0.f); std::fill (h.r.begin(), h.r.end(), 0.f); std::fill (e.l.begin(), e.l.end(), 0.f); std::fill (e.r.begin(), e.r.end(), 0.f); head = -1; mix = 0; tail = 0; lp.reset(); hp.reset(); for (auto& x : was) x = 0; }
    void run (const float* p, double beat, double pos, float* L, float* R, int n) {
        static const int hd[6] = {0,1,2,3,6,7}; for (int q : hd) { if (p[q] > 0 && was[q] <= 0) { head = q; cap = 0; rp = 0; sp = 1; mix = 0; const double dv[8] = {.5,.25,.125,1./6,0,0,1,2}; len = std::min (h.N * .45, dv[q] * beat); } } if (head >= 0 && p[head] <= 0) { head = -1; for (int q : hd) if (p[q] > 0) { head = q; cap = 0; rp = 0; sp = 1; const double dv[8] = {.5,.25,.125,1./6,0,0,1,2}; len = dv[q] * beat; } }
        for (int q = 0; q < NPUNCH; ++q) was[q] = p[q];
        const bool ec = p[11] > 0; if (ec) tail = 6; const float hold = head >= 0 ? p[head] : 0;
        for (int i = 0; i < n; ++i) {
            float a = L[i], b = R[i]; h.push (a, b); const int now = h.w - 1;
            if (head >= 0) { float x = a, y = b;
                if (head < 4) { const double ln = len * (hold > .97f ? .5 : 1); if (cap >= ln) { const double q = std::fmod (cap, ln); const float fd = (float) std::min (1., std::min (q, ln - q) / 60.), pt = hold > .6f && hold <= .97f ? 1.f + (float) std::floor (cap / ln) * .06f * (hold - .6f) * 4 : 1.f; const double s = now - cap + std::fmod (q * pt, ln); x = h.rd (h.l, s) * fd; y = h.rd (h.r, s) * fd; } cap += 1; if (cap > h.N * .9) cap = std::fmod (cap, ln) + ln; }
                else if (head == 6) { cap += 1; const double T = beat * (2.2 - 1.8 * hold); sp = std::max (0., 1 - cap / T); rp += sp; const double s = now - cap + rp; x = h.rd (h.l, s) * (float) std::min (1., sp * 6); y = h.rd (h.r, s) * (float) std::min (1., sp * 6); if (cap > h.N * .8) { cap = h.N * .8; x = y = 0; } }
                else { cap += 1; const double q = std::fmod (cap, len * (hold > .97f ? .25 : hold > .6f ? .5 : 1)), ln = len * (hold > .97f ? .25 : hold > .6f ? .5 : 1); const float fd = (float) std::min (1., std::min (q, ln - q) / 90.); const double s = now - q * 2; x = h.rd (h.l, s) * fd; y = h.rd (h.r, s) * fd; }
                mix = std::min (1.f, mix + 1 / 64.f); a += (x - a) * mix; b += (y - b) * mix; }
            if (p[8] > 0) { dz[0] = a; dz[1] = b; const double W = sr * .045, r = p[8] < .5f ? -.5 : 1.0; pph += r / W; if (pph >= 1) pph -= 1; if (pph < 0) pph += 1; float x = 0, y = 0; for (int k = 0; k < 2; ++k) { double q = pph + k * .5; if (q >= 1) q -= 1; const float w = (float) (.5 - .5 * std::cos (2 * kPi * q)); const double s = now - (1 - q) * W; x += h.rd (h.l, s) * w; y += h.rd (h.r, s) * w; } a = x; b = y; }
            if (p[9] > 0) { cph += 1 - .93 * std::sqrt (p[9]); if (cph >= 1) { cph -= 1; const float st = std::pow (2.f, 9 - 6.5f * p[9]); cr[0] = std::floor (a * st + .5f) / st; cr[1] = std::floor (b * st + .5f) / st; } a = cr[0]; b = cr[1]; }
            if (p[10] > 0) { const double c = beat * (p[10] > .75f ? .125 : .25), q = std::fmod (pos + i, c) / c; const float w = .65f - .4f * p[10]; const float g = q < w ? (float) std::min (1., q * c / 80) : (float) std::max (0., 1 - (q - w) * c / 160); a *= g; b *= g; }
            if (tail > 0) { const double t = std::min (e.N - 8., beat * .75); const float x = e.rd (e.l, e.w - t), y = e.rd (e.r, e.w - t), fb = ec ? .35f + .6f * p[11] : .55f; e.push (fastTanh ((ec ? a * (.35f + .65f * p[11]) : 0) + y * fb), fastTanh ((ec ? b * (.35f + .65f * p[11]) : 0) + x * fb)); a += x * .8f; b += y * .8f; tail -= 1 / sr; }
            L[i] = a; R[i] = b; }
        if (p[4] > 0) { const float g = tanG (9000 * std::pow (.018f, p[4]), sr); for (int i = 0; i < n; ++i) { L[i] = fastTanh (lp.tick (0, L[i], g, .5f, 0)); R[i] = fastTanh (lp.tick (1, R[i], g, .5f, 0)); } }
        if (p[5] > 0) { const float g = tanG (120 * std::pow (45.f, p[5]), sr); for (int i = 0; i < n; ++i) { L[i] = fastTanh (hp.tick (0, L[i], g, .5f, 1)); R[i] = fastTanh (hp.tick (1, R[i], g, .5f, 1)); } }
    }
};

struct Voice {
    const Sample* s = nullptr; float v[NP] {}; int g = 0, pad = 0, note = 0, delay = 0, age = 0; double pos = 0, a = 0, b = 0; float env = 0, vel = 1, z = 0; double gate = -1; bool on = false, rel = false, held = false, kill = false; int key = -1;
    double gs[2] {}; int ga[2] {}; double semi = 0, glide = 0; Svf f;
};

struct RecEv { int g; Ev e; int pat; int kind; Au a; };
class Engine {
public:
    Project* prj = nullptr; std::atomic<float> H[NH]; double sr = 44100;
    std::atomic<int> scene { 0 }, nextScene { -1 }, songRow { -1 }, selG { 0 }, repeat { 0 }, grid { 24 }; std::atomic<bool> songMode { false }, rec { false }, playing { false }; std::atomic<float> qAmt { 1 }; std::atomic<int> sel[kGroups];
    std::atomic<float> hostBpm { 0 }, mL { 0 }, uiTick { 0 }, meter[kGroups], duck { 1 }; std::atomic<uint32_t> hit[kGroups]; std::atomic<int> gStep[kGroups];
    // Aufnahme von Eingang (1) oder Summe (2)
    std::vector<float> rl, rr; std::atomic<int> smpSrc { 0 }, smpLen { 0 }; std::atomic<float> smpLevel { 0 };
    // Ringpuffer Audio -> Oberflaeche fuer eingespielte Noten
    RecEv fifo[512]; std::atomic<uint32_t> fw { 0 }, fr { 0 };

    Engine() { for (int i = 0; i < NH; ++i) H[i] = hostDef (i); for (int g = 0; g < kGroups; ++g) { sel[g] = 0; meter[g] = 0; hit[g] = 0; gStep[g] = -1; } }
    void prepare (double s) { sr = s; for (int i = 0; i < NFX; ++i) fx[i].prepare (i, s); punch.prepare (s); rl.assign ((size_t) (s * 30), 0.f); rr.assign ((size_t) (s * 30), 0.f); smpSrc = 0; smpLen = 0; reset(); }
    void reset() { for (auto& v : voices) v = Voice(); for (auto& f : fx) f.clear(); punch.clear(); for (int g = 0; g < kGroups; ++g) { lpA[g].reset(); lpB[g].reset(); hpA[g].reset(); for (int k = 0; k < NF; ++k) eff[g][k] = seen[g][k] = H[H_FADER + g * NF + k]; touch[g] = -1; } mc.env = 0; dkPh = 1e9; for (auto& h : hold) h.on = false; }
    double tempo() const { return hostBpm > 0 ? hostBpm.load() : prj ? prj->bpm : 120; }
    bool isPlaying() const { return playing; }
    void setPlaying (bool p) { if (p == playing) return; playing = p; pos = 0; base = 0; songRow = -1; for (auto& h : hold) { h.t0 = 0; h.rec = false; } if (p) { if (nextScene >= 0) { scene = nextScene.load(); nextScene = -1; } if (songMode) songAt (0); } else for (auto& v : voices) if (v.on) release (v); }
    void hostSync (bool play, double beats, double bpm) { hostBpm = (float) std::min (400., std::max (20., bpm)); const double t = beats * kPPQ; if (play != playing) { setPlaying (play); pos = t; base = 0; if (songMode) songAt (t); } else if (play && std::fabs (t - pos) > 2) { if (t < pos) base = 0; pos = t; if (songMode) songAt (t); } else if (play) pos = t; }

    // vel 0 = loslassen. key < 0: Pad, sonst spielt note chromatisch
    void padOn (int g, int p, int note, float vel, int off = 0, bool live = true) {
        trigger (g, p, note, vel, -1, off, live ? 1 : 0); if (! live) return; Hold* h = nullptr; for (auto& x : hold) if (x.on && x.g == g && x.p == p && x.n == note) h = &x; if (! h) for (auto& x : hold) if (! x.on) { h = &x; break; } if (! h) return; *h = Hold(); h->on = true; h->g = g; h->p = p; h->n = note; h->vel = vel; h->t0 = pos; h->last = pos; h->rec = rec && playing;
        if (h->rec) { h->pat = patOf (g); h->tick = quant (g, pos); }
    }
    void padOff (int g, int p, int note) {
        for (auto& h : hold) if (h.on && h.g == g && h.p == p && h.n == note) { h.on = false; if (h.rec && repeat == 0 && h.pat >= 0) emit (h, h.tick, std::max (6., pos - h.t0)); }
        for (auto& v : voices) if (v.on && v.held && v.g == g && v.pad == p && v.note == note) { v.held = false; if ((int) v.v[MODE] != ONESHOT) release (v); }
    }
    void allOff() { for (auto& h : hold) h.on = false; for (auto& v : voices) if (v.on) release (v); }
    void preview (const Sample* s) { pv = s; pvPos = 0; }
    int patOf (int g) const { return prj->scenes[scene].pat[g]; }
    void setHost (int i, float v) { H[i] = std::isfinite (v) ? std::min (1.f, std::max (0.f, v)) : 0; }

    void process (const float* const* in, float* L, float* R, float* (*stems)[2], int n) { for (int i = 0; i < n; i += kChunk) { const int m = std::min (kChunk, n - i); chunk (in ? in[0] + i : nullptr, in ? in[1] + i : nullptr, L + i, R + i, stems, i, m); } }

private:
    struct Hold { bool on = false, rec = false; int g = 0, p = 0, n = 0, pat = 0, tick = 0; float vel = 0; double t0 = 0, last = 0; };
    Voice voices[32]; SendFx fx[NFX]; Punch punch; Comp mc; Svf lpA[kGroups], lpB[kGroups], hpA[kGroups]; Hold hold[24]; float eff[kGroups][NF] {}, seen[kGroups][NF] {}, gl[kGroups] {}, gsend[kGroups] {}; int touch[kGroups] = {-1,-1,-1,-1}, touchT[kGroups] {}, lastAu[kGroups] {}; double pos = 0, base = 0, dkPh = 1e9, smpT = 0, lfo = 0, pvPos = 0; const Sample* pv = nullptr; float lim = 1, dcL = 0, dcR = 0, mst = -1;

    double swing (double t) const { const double c = 48, q = std::floor (t / c), x = t - q * c, h = 24 * (1 + .66 * prj->swing); return q * c + (x < 24 ? x * h / 24 : h + (x - 24) * (c - h) / 24); }
    double unswing (double t) const { const double c = 48, q = std::floor (t / c), x = t - q * c, h = 24 * (1 + .66 * prj->swing); return q * c + (x < h ? x * 24 / h : 24 + (x - h) * 24 / (c - h)); }
    int quant (int g, double p) const { const int pi = patOf (g); const int len = pi < 0 ? kBar : prj->pat[g][pi].ticks(); double t = unswing (std::fmod (std::max (0., p - base), len)); const int gr = grid; const double q = std::floor (t / gr + .5) * gr; t += (q - t) * qAmt; int r = (int) std::floor (t + .5); return ((r % len) + len) % len; }
    void put (const RecEv& e) { const uint32_t w = fw; if (w - fr < 512) { fifo[w & 511] = e; fw = w + 1; } }
    void emit (const Hold& h, int tick, double len) { RecEv r {}; r.g = h.g; r.pat = h.pat; r.kind = 0; r.e.tick = (int16_t) tick; r.e.len = (int16_t) std::min (kBar * 4., len); r.e.pad = (uint8_t) h.p; r.e.note = (int8_t) h.n; r.e.vel = (uint8_t) std::max (1.f, h.vel * 127); put (r); }
    void songAt (double t) { double a = 0; int total = 0; for (const auto& r : prj->song) if (r.reps > 0) total += r.reps * sceneTicks (r.scene); else break; if (total <= 0) return; t = std::fmod (t, total); const double off = pos - std::fmod (pos, total); for (int i = 0; i < kSong; ++i) { const auto& r = prj->song[i]; if (r.reps <= 0) break; const double l = r.reps * sceneTicks (r.scene); if (t < a + l) { if (songRow != i) { songRow = i; scene = r.scene; base = off + a; } return; } a += l; } }
    int sceneTicks (int s) const { int m = 1; for (int g = 0; g < kGroups; ++g) { const int p = prj->scenes[s].pat[g]; if (p >= 0) m = std::max (m, prj->pat[g][p].bars); } return m * kBar; }
    static void release (Voice& v) { v.rel = true; }

    void trigger (int g, int p, int note, float vel, double gate, int off, int live) {
        const Pad& d = prj->pad[g][p]; hit[g] = hit[g] | (1u << p); if (prj->scOn && g == prj->scGroup && p == prj->scPad) { dkPh = -off / sr; } if (! d.smp || d.smp->frames < 8) return; const int mode = (int) d.v[MODE], mg = (int) d.v[MUTEGRP];
        for (auto& v : voices) if (v.on && ! v.kill) { if (mg && v.g == g && (int) v.v[MUTEGRP] == mg && v.pad != p) v.kill = true; else if (v.g == g && v.pad == p && mode != GATE && ! (mode == LEGATO)) v.kill = true; }
        if (mode == LEGATO) for (auto& v : voices) if (v.on && ! v.rel && ! v.kill && v.g == g && v.pad == p) { v.glide = note; v.note = note; v.vel = vel; v.gate = gate < 0 ? -1 : gate + off; v.held = live != 0; return; }
        Voice* q = nullptr; for (auto& v : voices) if (! v.on) { q = &v; break; } if (! q) { q = &voices[0]; for (auto& v : voices) if (v.age > q->age) q = &v; }
        *q = Voice(); q->on = true; q->s = d.smp.get(); std::memcpy (q->v, d.v, sizeof q->v); q->g = g; q->pad = p; q->note = note; q->semi = q->glide = note; q->vel = vel; q->delay = off; q->held = live != 0; q->gate = gate < 0 ? -1 : gate + off; const double fr = d.smp->frames; q->a = std::min (d.v[START], d.v[END] - .0005f) * fr; q->b = std::max (q->a + 8, d.v[END] * fr); if (q->b > fr) { q->b = fr; q->a = std::min (q->a, fr - 8); } q->pos = 0; q->ga[1] = -1;
    }

    void sequence (int n, double tps) {
        const double p1 = pos + n * tps;
        // Taktgrenze: Szenenwechsel, Song
        const double bar = std::floor (p1 / kBar) * kBar; if (bar > pos || pos == base) { if (songMode) songAt (std::max (pos, bar)); else if (nextScene >= 0 && bar > pos) { scene = nextScene.load(); nextScene = -1; base = bar; } }
        const double spt = 1 / tps;
        for (int g = 0; g < kGroups; ++g) { const int pi = patOf (g); gStep[g] = -1; if (pi < 0) continue; const Pattern& P = prj->pat[g][pi]; const int len = P.ticks(); const double a = std::fmod (std::max (0., pos - base), len), b = a + n * tps; gStep[g] = (int) (a / 24);
            for (const Ev& e : P.ev) { if (e.tick >= len) continue; const double t = swing (e.tick); double at = -1; if (t >= a && t < b) at = t; else if (t + len >= a && t + len < b) at = t + len; if (at < 0) continue; const float vs = eff[g][F_VEL], vv = e.vel / 127.f, vel = vs < .5f ? 1 + (vv - 1) * vs * 2 : vv * (1 - (vs - .5f) * 1.2f * hash01 ((int64_t) (pos / 24), e.tick + g)); trigger (g, e.pad, e.note, vel, e.len * spt, std::min (n - 1, std::max (0, (int) ((at - a) * spt))), 0); }
        }
        if (repeat > 0) for (auto& h : hold) if (h.on) { const double r = repeat, k = std::floor (p1 / r) * r; if (k > pos && k > h.t0 + r * .3) { trigger (h.g, h.p, h.n, h.vel, r * .9 * spt, std::min (n - 1, (int) ((k - pos) * spt)), 0); if (h.rec && h.pat >= 0) { const int ln = prj->pat[h.g][h.pat].ticks(); emit (h, (int) std::fmod (std::max (0., k - base), ln), r * .9); } } }
        pos = p1; uiTick = (float) (pos - base);
    }
    void faders (int n) {
        for (int g = 0; g < kGroups; ++g) { const int pi = playing ? patOf (g) : -1; float want[NF]; for (int k = 0; k < NF; ++k) { const float v = H[H_FADER + g * NF + k]; want[k] = v; if (std::fabs (v - seen[g][k]) > 1e-5f) { seen[g][k] = v; touch[g] = k; touchT[g] = (int) (sr * .35); lastAu[g] = -1; } }
            if (pi >= 0) { const Pattern& P = prj->pat[g][pi]; const int st = std::max (0, gStep[g].load()); if (! P.au.empty()) { int best[NF]; for (auto& b : best) b = -9999; const int tot = P.bars * 16; for (const Au& a : P.au) { if (a.step >= tot || a.par >= NF) continue; const int d = a.step <= st ? a.step : a.step - tot; if (d > best[a.par]) { best[a.par] = d; if (a.par != touch[g]) want[a.par] = a.v; } } }
                if (touch[g] >= 0 && rec && lastAu[g] != st) { lastAu[g] = st; RecEv r {}; r.g = g; r.pat = pi; r.kind = 1; r.a.step = (int16_t) st; r.a.par = (uint8_t) touch[g]; r.a.v = want[touch[g]]; put (r); } }
            if (touch[g] >= 0 && (touchT[g] -= n) < 0) touch[g] = -1;
            for (int k = 0; k < NF; ++k) eff[g][k] += (want[k] - eff[g][k]) * .12f; }
    }

    void render (Voice& v, float* L, float* R, int n, double beat) {
        const Sample& s = *v.s; const float* E = eff[v.g]; const float fs = (float) sr; int i = 0; if (v.delay >= n) { v.delay -= n; return; } i = v.delay; v.delay = 0;
        v.semi += (v.glide - v.semi) * .25; const double vib = E[F_MOD] > .001f ? std::sin (2 * kPi * lfo) * E[F_MOD] * E[F_MOD] * 1.5 : 0; const double semi = v.semi + v.v[PITCH] + v.v[FINE] + (E[F_PITCH] - .5) * 24 + (E[F_TUNE] - .5) * 2 + vib; const double srr = s.sr / sr; double rate = std::pow (2., semi / 12) * srr, tr = rate; const int stx = (int) v.v[STRETCH]; const double region = v.b - v.a; const float ft = E[F_TIME]; bool grain = false;
        if (stx > 0) { double want = stx == 1 ? (s.bpm > 0 ? s.bpm : 0) : 0; if (stx == 1) { if (want > 0) { tr = srr * (sr * 60 / beat) / want; grain = true; } } else { tr = region / (stretchBars()[stx] * 4 * beat); grain = true; } }
        if (std::fabs (ft - .5f) > .01f) { tr *= std::pow (4., (double) ft - .5); grain = true; } if (grain && std::fabs (tr / rate - 1) < .002) grain = false;
        const int mode = (int) v.v[MODE]; const bool loop = mode == LOOP; const bool rv = v.v[REV] > .5f; const float at = std::max (v.v[ATK], E[F_ATK]), ai = 1 / (1 + fs * (.0004f + 2.5f * at * at * at)), rm = std::pow (16.f, E[F_REL] * 2 - 1), rd = std::exp (-1 / (fs * (.004f + 1.6f * v.v[REL] * v.v[REL] * rm))), oneD = E[F_REL] < .49f ? std::exp (-1 / (fs * (.008f + 3.f * std::pow (E[F_REL] * 2, 3.f)))) : 1.f, kd = std::exp (-1 / (fs * .0015f));
        const float vl = 1 - v.v[VELS] + v.v[VELS] * v.vel * v.vel, amp = v.v[VOL] * v.v[VOL] * 1.6f * vl, pan = std::min (1.f, std::max (-1.f, v.v[PAN] + (E[F_PAN] - .5f) * 2)), pl = std::min (1.f, 1 - pan) * amp, pr = std::min (1.f, 1 + pan) * amp, ct = v.v[CUT], dr = v.v[DRIVE], dg = 1 + dr * dr * 24, dm = 1 / (1 + dr * 1.8f); const bool fl = std::fabs (ct) > .01f; const float g = fl ? tanG (ct < 0 ? cutHz (1 + ct * .8f) : cutHz (.1f + ct * .75f), fs) : 0, k = 1.9f - 1.8f * v.v[RES]; const bool st = ! s.r.empty();
        const int G = (int) (fs * .06f); auto rd1 = [&] (const std::vector<float>& b, double p) -> float { if (loop) p = std::fmod (p, region); if (p < 0 || p >= region - 1) return 0; if (rv) p = region - 1 - p; p += v.a; const int q = (int) p; const float f = (float) (p - q), x0 = b[(size_t) q], x1 = b[(size_t) std::min (s.frames - 1, q + 1)], xm = b[(size_t) std::max (0, q - 1)], x2 = b[(size_t) std::min (s.frames - 1, q + 2)]; const float c = (x1 - xm) * .5f, w = x0 - x1, y = c + w, a = y + w + (x2 - x0) * .5f, h = y + a; return ((a * f - h) * f + c) * f + x0; };
        for (; i < n; ++i) {
            float x, y; if (! grain) { x = rd1 (s.l, v.pos); y = st ? rd1 (s.r, v.pos) : x; v.pos += rate; }
            else { x = y = 0; for (int q = 0; q < 2; ++q) { if (v.age == 0 && q == 0) { v.gs[0] = v.pos; v.ga[0] = G / 2; v.gs[0] -= 0; } if (v.ga[q] < 0) { if (q == 1 && v.ga[0] >= G / 2) { v.ga[1] = 0; v.gs[1] = v.pos; } else continue; } if (v.ga[q] >= G) { v.ga[q] = 0; v.gs[q] = v.pos; } const float w = .5f - .5f * (float) std::cos (2 * kPi * v.ga[q] / G); const double p = v.gs[q] + (q == 0 && v.age < G / 2 ? v.ga[0] - G / 2 : v.ga[q]) * rate; x += rd1 (s.l, p) * w; if (st) y += rd1 (s.r, p) * w; ++v.ga[q]; } if (! st) y = x; v.pos += tr; }
            if (v.gate >= 0 && --v.gate < 0) { v.gate = -1; if (mode != ONESHOT && ! v.held) v.rel = true; }
            if (v.kill) v.env *= kd; else if (v.rel) v.env *= rd; else if (v.z < 1) { v.z = std::min (1.f, v.z + ai); v.env = v.z; } else if (mode == ONESHOT) v.env *= oneD;
            if (! loop) { const double left = region - 1 - v.pos; if (left < 0) { v.on = false; break; } if (left < 64 * rate) { const float q = (float) (left / (64 * rate)); x *= q; y *= q; } } else if (v.pos > 1e8) v.pos = std::fmod (v.pos, region);
            if (dr > .001f) { x = fastTanh (x * dg) * dm; y = fastTanh (y * dg) * dm; } if (fl) { x = v.f.tick (0, x, g, k, ct < 0 ? 0 : 1); y = v.f.tick (1, y, g, k, ct < 0 ? 0 : 1); }
            L[i] += x * v.env * pl; R[i] += y * v.env * pr; ++v.age; }
        if ((v.kill || v.rel || oneD < 1) && v.env < .0003f && v.z >= 1) v.on = false; if ((v.kill || v.rel) && v.env < .0003f) v.on = false;
    }

    void chunk (const float* iL, const float* iR, float* L, float* R, float* (*stems)[2], int o, int n) {
        const double bpm = tempo(), beat = sr * 60 / bpm, tps = kPPQ / beat; const double p0 = pos; faders (n); if (playing) sequence (n, tps); else { if (repeat > 0) sequenceIdle (n, tps); else pos = base = 0; gStep[0] = gStep[1] = gStep[2] = gStep[3] = -1; }
        lfo += 5.3 * n / sr; if (lfo > 1) lfo -= 1; float bl[kGroups][2][kChunk] {}, sx[NFX][2][kChunk] {}, mx[2][kChunk] {}; 
        for (auto& v : voices) if (v.on) render (v, bl[v.g][0], bl[v.g][1], n, beat);
        // Sidechain: Ducking ab dem ausloesenden Pad
        float dk[kChunk]; { const double T = .04 + .9 * prj->scLen * prj->scLen; const float sh = .35f + 3 * prj->scShape * prj->scShape; for (int i = 0; i < n; ++i) { dkPh += 1 / sr; const double q = dkPh / T; dk[i] = ! prj->scOn || q >= 1 ? 1.f : q < 0 ? 1.f : .04f + .96f * std::pow ((float) q, sh); } duck = dk[n-1]; }
        const float fs = (float) sr;
        for (int g = 0; g < kGroups; ++g) { const float* E = eff[g]; float *a = bl[g][0], *b = bl[g][1]; if (E[F_LP] < .995f) { const float q = tanG (cutHz (.12f + .88f * E[F_LP]), fs); for (int i = 0; i < n; ++i) { a[i] = lpB[g].tick (0, lpA[g].tick (0, a[i], q, .9f, 0), q, 1.3f, 0); b[i] = lpB[g].tick (1, lpA[g].tick (1, b[i], q, .9f, 0), q, 1.3f, 0); } }
            if (E[F_HP] > .005f) { const float q = tanG (cutHz (.85f * E[F_HP]), fs); for (int i = 0; i < n; ++i) { a[i] = hpA[g].tick (0, a[i], q, 1.1f, 1); b[i] = hpA[g].tick (1, b[i], q, 1.1f, 1); } }
            const float t = H[H_MUTE + g] > .5f ? 0.f : (E[F_LEVEL] / .8f) * (E[F_LEVEL] / .8f), l0 = gl[g], s0 = gsend[g], s1 = E[F_SEND]; const int f = std::min (NFX - 1, std::max (0, prj->fx[g])); const bool ins = SendFx::insert (f), d = prj->scOn && (prj->scMask >> g & 1); float pk = 0;
            for (int i = 0; i < n; ++i) { const float q = (float) (i + 1) / (float) n, lv = (l0 + (t - l0) * q) * (d ? dk[i] : 1.f), sd = s0 + (s1 - s0) * q, dry = ins ? 1 - sd : 1.f; const float x = a[i] * lv, y = b[i] * lv; pk = std::max (pk, std::fabs (x) + std::fabs (y)); sx[f][0][i] += x * sd; sx[f][1][i] += y * sd; mx[0][i] += x * dry; mx[1][i] += y * dry; if (stems && stems[g][0]) { stems[g][0][o + i] = x * prj->gain; stems[g][1][o + i] = y * prj->gain; } }
            gl[g] = t; gsend[g] = s1; meter[g] = std::max (meter[g] * .97f, pk * .5f * prj->gain); }
        for (int f = 0; f < NFX; ++f) { fx[f].run (H[H_FX + f * 2], H[H_FX + f * 2 + 1], beat, sx[f][0], sx[f][1], n); for (int i = 0; i < n; ++i) { mx[0][i] += sx[f][0][i]; mx[1][i] += sx[f][1][i]; } }
        for (int i = 0; i < n; ++i) { mx[0][i] *= prj->gain; mx[1][i] *= prj->gain; }
        float pu[NPUNCH]; for (int i = 0; i < NPUNCH; ++i) pu[i] = H[H_PUNCH + i]; punch.run (pu, beat, p0 / tps, mx[0], mx[1], n);
        if (H[H_CDRV] > .002f) mc.run (H[H_CDRV] * .8f, H[H_CSPD], fs, mx[0], mx[1], n);
        if (pv) for (int i = 0; i < n; ++i) { const int q = (int) pvPos; if (q >= pv->frames - 1) { pv = nullptr; break; } mx[0][i] += pv->l[(size_t) q] * .45f; mx[1][i] += (pv->r.empty() ? pv->l : pv->r)[(size_t) q] * .45f; pvPos += pv->sr / sr; }
        const int src = smpSrc; if (src) { int w = smpLen; float pk = 0; const float* a = src == 1 ? iL : mx[0]; const float* b = src == 1 ? iR : mx[1]; for (int i = 0; i < n && w < (int) rl.size(); ++i, ++w) { rl[(size_t) w] = a ? a[i] : 0; rr[(size_t) w] = b ? b[i] : 0; pk = std::max (pk, std::fabs (rl[(size_t) w])); } smpLen = w; smpLevel = std::max (smpLevel * .95f, pk); }
        const float m = H[H_MASTER] / .8f, tg = m * m; if (mst < 0) mst = tg; float pk = 0;
        for (int i = 0; i < n; ++i) { mst += (tg - mst) * .002f; float x = mx[0][i] * mst, y = mx[1][i] * mst; dcL += .0006f * (x - dcL); dcR += .0006f * (y - dcR); x -= dcL; y -= dcR; const float p = std::max (std::fabs (x), std::fabs (y)) * lim; if (p > .93f) lim *= .93f / p; else lim += (1 - lim) * .0004f; x *= lim; y *= lim; if (! std::isfinite (x) || ! std::isfinite (y)) { x = y = 0; reset(); } L[i] = x; R[i] = y; pk = std::max (pk, std::max (std::fabs (x), std::fabs (y))); }
        mL = std::max (mL * .97f, pk);
    }
    void sequenceIdle (int n, double tps) { const double p1 = pos + n * tps, spt = 1 / tps; for (auto& h : hold) if (h.on) { const double r = repeat, k = std::floor (p1 / r) * r; if (k > pos && k > h.t0 + r * .3) trigger (h.g, h.p, h.n, h.vel, r * .9 * spt, std::min (n - 1, (int) ((k - pos) * spt)), 0); } pos = p1; }
};
} // namespace sf
