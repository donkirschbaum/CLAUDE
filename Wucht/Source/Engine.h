// WUCHT – Klangkern: Kick Engine, Bass Engine, Sequencer, Automation, LFOs, Effekte.
// Eine Quelle für Plugin und Browser (WebAssembly). Keine Speicheranforderung im Audiolauf.
#pragma once
#include "Params.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
namespace wucht {
static constexpr float PI = 3.14159265358979f;
static constexpr int CTRL = 16;                                   // Steuerrate in Samples
inline float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float frac(float x) { return x - std::floor(x); }
// Sinus aus der Phase 0..1
inline float sinp(float p) { p = p - std::floor(p); if (p > .5f) return -sinp(p - .5f); const float x = (p > .25f ? .5f - p : p) * 2 * PI, q = x * x; return x * (1 + q * (-1.f / 6 + q * (1.f / 120 + q * (-1.f / 5040 + q / 362880)))); }
inline float tanhf_(float x) { x = clamp(x, -4.97f, 4.97f); const float q = x * x; return x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28))); }
inline float semi(float st) { return std::exp2(st / 12); }
inline float dB(float d) { return std::pow(10.f, d / 20); }
inline float decayCoef(float ms, float sr) { return std::exp(-1.f / (ms * .001f * sr)); }

struct Rng { uint32_t s = 0x2545F491; float u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.f / 16777216); } float b() { return u() * 2 - 1; } };

struct Biquad {                                                   // Transponierte Direktform II, zwei Kanäle
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] = {}, kf = -1, kg = 0; bool flat = true;
    void clear() { std::memset(z, 0, sizeof z); }
    bool same(float f, float g) { if (f == kf && g == kg) return true; kf = f; kg = g; flat = std::fabs(g) < .02f; return false; }
    void bell(float f, float g, float q, float sr) {
        if (same(f, g)) return; const float A = std::pow(10.f, g / 40), w = 2 * PI * std::min(f, sr * .45f) / sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al / A;
        b0 = (1 + al * A) / a0; b1 = a1 = -2 * c / a0; b2 = (1 - al * A) / a0; a2 = (1 - al / A) / a0;
    }
    void shelf(float f, float g, bool high, float sr) {
        if (same(f, g)) return; const float A = std::pow(10.f, g / 40), w = 2 * PI * std::min(f, sr * .45f) / sr, c = std::cos(w) * (high ? -1.f : 1.f), be = 2 * std::sqrt(A) * std::sin(w) * .7071f, a0 = (A + 1) + (A - 1) * c + be, sg = high ? -1.f : 1.f;
        b0 = A * ((A + 1) - (A - 1) * c + be) / a0; b1 = sg * 2 * A * ((A - 1) - (A + 1) * c) / a0; b2 = A * ((A + 1) - (A - 1) * c - be) / a0; a1 = sg * -2 * ((A - 1) + (A + 1) * c) / a0; a2 = ((A + 1) + (A - 1) * c - be) / a0;
    }
    void hp(float f, float q, float sr) {
        if (same(f, 99)) return; const float w = 2 * PI * std::min(f, sr * .45f) / sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al;
        b0 = b2 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    float run(float x, int c = 0) { if (flat) return x; const float y = b0 * x + z[c][0]; z[c][0] = b1 * x - a1 * y + z[c][1]; z[c][1] = b2 * x - a2 * y; return y; }
};
struct Svf {                                                      // TPT-Filter 12 dB
    float g = .1f, k = 1, a = 1, s1[2] = {}, s2[2] = {}, lp = 0, bp = 0, hp = 0;
    void set(float f, float res, float sr) { g = std::tan(PI * clamp(f, 10, sr * .46f) / sr); k = 2 - 1.96f * res; a = 1 / (1 + g * (g + k)); }
    void run(float x, int c = 0) { hp = (x - (g + k) * s1[c] - s2[c]) * a; const float v = g * hp; bp = v + s1[c]; s1[c] = clamp(bp + v, -8, 8); const float w = g * bp; lp = w + s2[c]; s2[c] = clamp(lp + w, -8, 8); }
    void clear() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
};
struct Ladder {                                                   // 24 dB, nichtlinear, ohne Verzögerung in der Rückkopplung
    float g = .1f, G = .1f, k = 0, s[2][4] = {}, hs[2] = {}; bool acid = false; float hg = 0;
    void set(float f, float res, bool ac, float sr) { acid = ac; g = std::tan(PI * clamp(f, 10, sr * .45f) / sr); G = g / (1 + g); k = res * (ac ? 4.6f : 4.05f); hg = 1 - std::exp(-2 * PI * 130 / sr); }
    float run(float x, int c) {
        float* z = s[c]; const float m = 1 / (1 + g), S = (((z[0] * G + z[1]) * G + z[2]) * G + z[3]) * m, G4 = G * G * G * G; float y = (G4 * x * (1 + k * .4f) + S) / (1 + k * G4);
        if (acid) { hs[c] += hg * (y - hs[c]); y -= hs[c] * .8f; }
        float u = tanhf_(x * (1 + k * .4f) - k * y), o3 = 0;
        for (int i = 0; i < 4; ++i) { const float v = (u - z[i]) * G; u = v + z[i]; z[i] = u + v; if (i == 2) o3 = u; }
        return acid ? lerp(u, o3, .55f) : u;
    }
    void clear() { std::memset(s, 0, sizeof s); hs[0] = hs[1] = 0; }
};
struct Half {                                                     // Halbband aus Allpässen: zwei Samples hinein, eines heraus
    float x[2][2] = {}, y[2][2] = {}, d = 0;
    float run(float a, float b) {
        static constexpr float C[2][2] = { { .07986642623635751f, .5453536510711322f }, { .28382934487410993f, .8344118914807379f } }; float v[2] = { b, a };
        for (int p = 0; p < 2; ++p) for (int i = 0; i < 2; ++i) { const float o = x[p][i] + C[p][i] * (v[p] - y[p][i]); x[p][i] = v[p]; y[p][i] = o; v[p] = o; }
        return (v[0] + v[1]) * .5f;
    }
};
inline float shaper(int t, float x) {
    switch (t) { case 1: return clamp(x, -1, 1); case 2: return x > 0 ? 1 - std::exp(-x) : tanhf_(x * .75f) * 1.15f; case 3: return sinp(x * .23f); case 4: return tanhf_(std::fabs(x) * 1.7f - .55f) + .5f; default: return tanhf_(x); }
}
struct Drive {                                                    // Verzerrer mit Pegelausgleich und Bitreduktion
    int type = 0; float g = 1, mk = 1, mix = 1, cr = 0, q = 1, step = 1, dc[2] = {}, hold[2] = {}, cnt[2] = {}; bool on = false;
    void set(int t, float d, float m, float crush) { type = t; on = d > .002f; g = 1 + d * 2.5f + 34 * d * d * d; const float r = .75f; mk = r / std::max(.2f, tanhf_(g * r)) * (t == 1 ? .9f : 1.f) * (1 - .12f * d); if (d < .1f) mk = lerp(1, mk, d * 10); mix = m; cr = crush; q = std::exp2(13 - 11 * std::sqrt(crush)); step = std::exp2(-5.2f * crush); }
    float run(float x, int c) {
        if (on) { float y = shaper(type, x * g) * mk; if (type == 2 || type == 4) { dc[c] += .0007f * (y - dc[c]); y -= dc[c]; } x = lerp(x, y, mix); }
        if (cr > .002f) { cnt[c] += step; if (cnt[c] >= 1) { cnt[c] -= 1; hold[c] = std::round(x * q) / q; } x = hold[c]; }
        return x;
    }
};
struct Comp {                                                     // ein Regler: mehr Verdichtung, gleicher Spitzenpegel
    float e = 0, at = 0, re = 0, th = 1, sl = 0, mk = 1, gr = 1;
    void set(float a, float atk, float rel, float sr) { at = 1 - decayCoef(atk, sr); re = 1 - decayCoef(rel, sr); th = lerp(1, .16f, a); sl = a * .8f; mk = 1 + a * 1.1f; }
    float run(float in) { in = std::fabs(in); e += (in > e ? at : re) * (in - e); gr = e > th ? std::pow(th / e, sl) : 1.f; return gr * mk; }
    float gain(float in) { return sl < .002f ? 1.f : run(in); }
};
struct Line { std::vector<float> b; int n = 1, w = 0; void alloc(int len) { n = std::max(4, len); b.assign((size_t) n, 0.f); w = 0; } void put(float x) { b[(size_t) w] = x; if (++w >= n) w = 0; } float at(int d) const { int i = w - 1 - d; while (i < 0) i += n; return b[(size_t) i]; } float at(float d) const { const int i = (int) d; return lerp(at(i), at(i + 1), d - i); } void clear() { std::fill(b.begin(), b.end(), 0.f); } };

struct Reverb {                                                   // 8 Verzögerungen, Householder-Matrix, vier Allpässe davor
    Line pre, ap[4], d[8]; int len[8] = {}, al[4] = {}; float fb[8] = {}, lp[8] = {}, damp = .5f, sr = 48000; Biquad hp; int preN = 1; float tail = 0;
    void prepare(float rate) { sr = rate; static const float T[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.3f }, A[4] = { 4.7f, 3.6f, 12.7f, 9.3f }; pre.alloc((int) (sr * .5f)); for (int i = 0; i < 8; ++i) { len[i] = (int) (T[i] * .001f * sr) | 1; d[i].alloc(len[i] + 2); lp[i] = 0; } for (int i = 0; i < 4; ++i) { al[i] = (int) (A[i] * .001f * sr) | 1; ap[i].alloc(al[i] + 2); } hp.clear(); tail = 0; }
    void set(float sec, float dampHz, float lowCut, float preMs) { for (int i = 0; i < 8; ++i) fb[i] = std::pow(10.f, -3.f * len[i] / (sec * sr)); damp = 1 - std::exp(-2 * PI * std::min(dampHz, sr * .45f) / sr); hp.hp(lowCut, .7f, sr); preN = (int) clamp(preMs * .001f * sr, 0, pre.n - 4.f); }
    bool idle(float in) { if (std::fabs(in) > 1e-6f) tail = 1; return tail <= 0; }
    void run(float x, float& L, float& R) {
        if (idle(x)) { L = R = 0; return; }
        pre.put(hp.run(x)); float v = pre.at(preN);
        for (int i = 0; i < 4; ++i) { const float z = ap[i].at(al[i] - 1), y = z - .62f * v; ap[i].put(v + .62f * y); v = y; }
        float o[8], s = 0; for (int i = 0; i < 8; ++i) { lp[i] += damp * (d[i].at(len[i] - 1) - lp[i]); o[i] = lp[i] * fb[i]; s += o[i]; } s *= .25f;
        for (int i = 0; i < 8; ++i) d[i].put(v * .35f + o[i] - s);
        L = o[0] - o[2] + o[4] - o[6] + o[1] * .5f; R = o[1] - o[3] + o[5] - o[7] + o[0] * .5f;
        const float m = std::fabs(L) + std::fabs(R); tail = m > 2e-6f ? 1.f : tail - 1 / (sr * .6f);
    }
};

// ------------------------------------------------------------------ Kick
struct Kick {
    Rng rng; float sr = 96000; bool on = false; float vel = 1, t = 0, dec = 1, tune = 0;
    float ph = 0, pm = 0, ps = 0, pt = 0, pc = 0, pc2 = 0, e1 = 0, e2 = 0, ef = 0, ek = 0, en = 0, et = 0, el = 0, last = 0, off = 0, env = 0, v1 = 1, freq = 50;
    float base = 50, c1 = 0, c2 = 0, cf = 0, ck = 0, cn = 0, ct = 0, cl = 0, co = 0, hold = 0, att = 0, decS = 1, subS = 1; Svf nf, lf, hf, cfl; Drive dr; const float* S = nullptr; int dsT = 0;
    void ctrl(const float* s, float rootHz) {                     // Koeffizienten aus den aktuellen Werten
        S = s; base = rootHz * semi(12 * std::round(s[pkoct]) + std::round(s[pktun]) + s[pkfin] / 100);
        c1 = decayCoef(s[pkpd1], sr); c2 = decayCoef(s[pkpd2], sr); cf = decayCoef(s[pkfmd], sr); ck = decayCoef(s[pkcld], sr); cn = decayCoef(s[pknsd] * .4f, sr); ct = decayCoef(s[pktkd] * .4f, sr); cl = decayCoef(s[pklpd], sr); co = decayCoef(.8f, sr);
        att = s[pkatt] * .001f * sr; hold = s[pkhld] * .001f * sr; decS = 1 / (s[pkdec] * .001f * sr * dec); subS = 1 / (s[pksbd] * .001f * sr * dec);
        nf.set(s[pknsf], s[pknsq] * .95f, sr); hf.set(s[pkhpf], .35f, sr); cfl.set(std::min(s[pkclp], 11000.f), .3f, sr); dr.set((int) s[pkdrt], s[pkdrv], s[pkdrm], s[pkcrs]);
        lf.set(s[pklpf] * std::exp2(s[pklpe] * el), s[pklpr] * .97f, sr);
    }
    void hit(float v, float note, float len, const float* s) {
        off += last; last = 0; on = true; t = 0; tune = note; dec = clamp(len, .05f, 8); vel = 1 - s[pkvel] * (1 - v); v1 = 1 - s[pkvlp] * (1 - v); e1 = e2 = ef = ek = en = et = el = 1; ph = s[pkpha] * .5f; pm = ps = pt = pc = pc2 = 0; rng.s = 0x2545F491;
        decS = 1 / (s[pkdec] * .001f * sr * dec); subS = 1 / (s[pksbd] * .001f * sr * dec); nf.clear(); cfl.clear();
    }
    static float shape(float x, float c) { if (x >= 1) return 0; const float y = 1 - x, y2 = y * y; return lerp(y * (2 - y), y2 * y2 * y, c); }
    float run() {
        off *= co; if (! on) { env = 0; const float z = hfRun(0); return z + off; }
        const float* s = S, a = t < att ? t / att : 1.f, x = std::max(0.f, t - att - hold), A = a * shape(x * decS, s[pkcur]);
        const float st = e1 * s[pkpa1] * v1 + e2 * s[pkpa2] + tune, f = base * semi(st) / sr, fb = base * semi(tune) / sr; freq = f * sr;
        float o = 0; env = A;
        if (A > 0 && s[pkbdl] > .001f) {
            float p = ph; if (s[pkfma] > .001f) { p += sinp(pm) * s[pkfma] * 1.4f * ef * v1; pm = frac(pm + f * s[pkfmr]); }
            const float sn = sinp(p), q = frac(p), tr = q < .25f ? 4 * q : q < .75f ? 2 - 4 * q : 4 * q - 4, h = s[pkshp]; float w = h < .5f ? lerp(sn, tr, h * 2) : lerp(tr, tanhf_(sn * 5) * .82f, h * 2 - 1);
            o += w * A * s[pkbdl];
        }
        ph = frac(ph + f);
        if (s[pksbl] > .001f) { o += sinp(ps) * a * shape(x * subS, s[pkcur]) * s[pksbl]; ps = frac(ps + fb); }
        if (s[pkcll] > .001f && ek > 1e-4f) {
            float c = 0; const float fc = s[pkclp] / sr;
            switch ((int) s[pkclt]) {
                case 0: cfl.run(t < 2 ? 14.f : rng.b() * .35f * ek); c = cfl.bp * 1.6f; break;
                case 1: c = t < sr / (s[pkclp] * 2) ? 1.f : -.25f * ek; break;
                case 2: pc = frac(pc + fc * (.25f + ek * ek)); c = sinp(pc); break;
                case 3: { const float ms = t / sr * 1000, g = ms < 4 ? 1.f : ms > 7 && ms < 10 ? .9f : ms > 13 ? .75f : .12f; cfl.run(rng.b() * 2.2f); c = (cfl.bp + cfl.hp * .4f) * g; break; }
                case 4: pc = frac(pc + fc * .3f); pc2 = frac(pc2 + fc * .437f); c = sinp(pc) * .8f + sinp(pc2) * .6f * ek; break;
                default: pc = frac(pc + fc); pc2 = frac(pc2 + fc * 1.483f); c = (pc < .5f ? .6f : -.6f) * (pc2 < .5f ? 1.f : -1.f) + sinp(pc * 1.71f) * .3f;
            }
            o += c * ek * s[pkcll] * .8f * v1; ek *= ck;
        }
        if (s[pknsl] > .001f && en > 1e-4f) { nf.run(rng.b()); o += lerp(nf.lp, nf.bp * 1.3f, clamp(s[pknsq] * 2, 0, 1)) * en * s[pknsl] * 1.1f; en *= cn; }
        if (s[pktkl] > .001f && et > 1e-4f) { o += sinp(pt) * et * s[pktkl] * .8f; pt = frac(pt + s[pktkf] * (1 + .5f * et * et) * semi(tune) / sr); et *= ct; }
        e1 *= c1; e2 *= c2; ef *= cf; el *= cl; ++t;
        const bool tail = x * decS < 1 || (s[pksbl] > .001f && x * subS < 1) || (s[pkcll] > .001f && ek > 1e-3f) || (s[pknsl] > .001f && en > 1e-3f) || (s[pktkl] > .001f && et > 1e-3f); if (! tail) on = false;
        o = dr.run(o * vel, 0);
        if (s[pklpf] < 19500 || std::fabs(s[pklpe]) > .01f) { lf.run(o); o = lf.lp; }
        last = hfRun(o); return last + off;
    }
    float hfRun(float o) { hf.run(o); return hf.hp; }
};

// ------------------------------------------------------------------ Bass
struct Env {                                                      // ADSR, läuft beim Neustart vom aktuellen Wert weiter
    float v = 0, a = 1, d = .99f, s = .5f, r = .99f; int st = 0;
    void set(float A, float D, float S, float R, float sr) { a = 1 / std::max(1.f, A * .001f * sr); d = decayCoef(D * .3f, sr); s = S; r = decayCoef(R * .3f, sr); }
    void on() { st = 1; } void offNote() { if (st) st = 3; }
    float run() { if (st == 1) { v += a; if (v >= 1) { v = 1; st = 2; } } else if (st == 2) v = s + (v - s) * d; else if (st == 3) { v *= r; if (v < 1e-4f) { v = 0; st = 0; } } return v; }
};
inline float blep(float t, float dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }
inline float osc(int w, float p, float dt, float pw) {
    switch (w) { case 0: return sinp(p); case 1: return p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4; case 2: return (2 * p - 1 - blep(p, dt)) * .75f; default: { const float q = frac(p + 1 - pw); return ((p < pw ? 1.f : -1.f) + blep(p, dt) - blep(q, dt) - (2 * pw - 1)) * .62f; } }
}
struct Bass {
    Rng rng; float sr = 96000; bool gate = false; Env amp, fil; const float* S = nullptr;
    float note = 0, cur = 0, vel = 1, vf = 1, ep = 0, cp = 0, gl = 1, p1[5] = {}, p2 = 0, psb = 0, off[2] = {}, lastO[2] = {}, co = 0, base = 50, cutBase = 600, rat[5] = {}, pan[5][2] = {}, o2r = 1, env = 0; int nv = 1, cnt = 0;
    Svf sv, v2; Ladder ld; Drive dr;
    void ctrl(const float* s, float rootHz) {
        S = s; base = rootHz * semi(12 * std::round(s[pboct]) + std::round(s[pbtun]) + s[pbfin] / 100); amp.set(s[pbaat], s[pbade], s[pbasu], s[pbare], sr); fil.set(s[pbfat], s[pbfde], s[pbfsu], s[pbfre], sr);
        cp = decayCoef(s[pbped] * .4f, sr); gl = 1 - decayCoef(s[pbgli] * .3f, sr); co = decayCoef(1.2f, sr); nv = (int) clamp(std::round(s[pbun]), 1, 5); const float norm = 1 / std::sqrt((float) nv);
        for (int i = 0; i < nv; ++i) { const float u = nv == 1 ? 0.f : 2.f * i / (nv - 1) - 1; rat[i] = semi(u * s[pbud] / 100 + 12 * std::round(s[pbo1o])); const float w = u * s[pbuw] * ((i & 1) ? -1.f : 1.f); pan[i][0] = norm * std::sqrt(1 - w) ; pan[i][1] = norm * std::sqrt(1 + w); }
        o2r = semi(12 * std::round(s[pbo2o]) + std::round(s[pbo2s]) + s[pbo2f] / 100); dr.set((int) s[pbdrt], s[pbdrv], s[pbdrm], s[pbcrs]);
    }
    void play(float st, float v, bool slide) {
        const float* s = S; const bool leg = slide && gate; note = st; vf = v; vel = 1 - s[pbvel] * (1 - v); if (! (leg || (s[pbglm] > .5f && amp.st))) cur = st;
        if (! leg) { if (s[pbphr] > .5f) { off[0] += lastO[0]; off[1] += lastO[1]; lastO[0] = lastO[1] = 0; for (int i = 0; i < 5; ++i) p1[i] = nv > 1 ? frac(i * .37f) : 0.f; p2 = psb = 0; amp.v = 0; } amp.on(); fil.on(); ep = 1; }
        gate = true;
    }
    void stop() { gate = false; amp.offNote(); fil.offNote(); }
    void filt(const float* s, float fe) {
        float c = s[pbcut] * std::exp2(s[pbenv] * fe - s[pbvfl] * (1 - vf) * 3 + s[pbktr] * cur / 12); c = clamp(c, 20, 20000); const int t = (int) s[pbflt]; const float r = s[pbres];
        if (t == 0 || t == 5) ld.set(c, r, t == 5, sr);
        else if (t == 6) { static const float F[5][2] = { { 300, 640 }, { 450, 1030 }, { 650, 1080 }, { 400, 1700 }, { 270, 2300 } }; const float x = clamp(std::log(c / 60) / std::log(100.f), 0, .999f) * 4; const int i = (int) x; const float u = x - i; sv.set(lerp(F[i][0], F[i + 1][0], u), .7f + r * .27f, sr); v2.set(lerp(F[i][1], F[i + 1][1], u), .75f + r * .22f, sr); }
        else sv.set(c, r * .98f, sr);
    }
    void run(float* out) {
        for (int c = 0; c < 2; ++c) off[c] *= co;
        const float* s = S, a = amp.run(), fe = fil.run(); env = a;
        if (amp.st == 0 && a == 0) { out[0] = off[0]; out[1] = off[1]; lastO[0] = lastO[1] = 0; return; }
        if ((cnt++ & 7) == 0) filt(s, fe);
        cur += gl * (note - cur); ep *= cp; const float f = base * semi(cur + s[pbpea] * ep) / sr, pw = s[pbpw];
        const float f2 = f * o2r; float y2 = 0; if (s[pbo2l] > .001f || s[pbfma] > .001f || std::fabs(s[pbfme]) > .001f || s[pbrng] > .001f) y2 = osc((int) s[pbo2w], p2, std::min(f2, .45f), pw); p2 += f2; if (p2 >= 1) p2 -= std::floor(p2);
        const float fm = clamp(s[pbfma] + s[pbfme] * fe, 0, 1); const float mod = fm > .001f ? y2 * fm * fm * 2.2f : 0.f; float m[2] = {};
        if (s[pbo1l] > .001f) for (int i = 0; i < nv; ++i) { const float df = f * rat[i]; p1[i] += df; if (p1[i] >= 1) { p1[i] -= std::floor(p1[i]); if (i == 0 && s[pbsyn] > .5f) p2 = p1[0] / std::max(df, 1e-6f) * f2; } const float y = osc((int) s[pbo1w], mod != 0 ? frac(p1[i] + mod) : p1[i], std::min(df, .45f), pw) * s[pbo1l]; m[0] += y * pan[i][0]; m[1] += y * pan[i][1]; }
        psb = frac(psb + f * (s[pbsbo] < -1.5f ? .25f : s[pbsbo] < -.5f ? .5f : 1.f)); const float sb = s[pbsbl] > .001f ? osc(s[pbsbw] > 1.5f ? 3 : (int) s[pbsbw], psb, f, .5f) * s[pbsbl] : 0.f, nz = s[pbnsl] > .001f ? rng.b() * s[pbnsl] * .6f : 0.f, fd = 1 + s[pbfdr] * s[pbfdr] * 9, fk = 1 / std::sqrt(fd); const int ft = (int) s[pbflt];
        for (int c = 0; c < 2; ++c) {
            float x = m[c]; if (s[pbrng] > .001f) x = lerp(x, x * y2 * 1.6f, s[pbrng]); x += y2 * s[pbo2l] + nz; const bool lows = ft == 2 || ft == 3 || ft == 6; if (! lows) x += sb;   // bei Band-/Hochpass und Vokal läuft der Sub am Filter vorbei
            if (s[pbfol] > .001f) x = lerp(x, sinp(x * (.2f + s[pbfol] * .9f)), std::min(1.f, s[pbfol] * 3));
            if (s[pbfdr] > .001f && ft != 0 && ft != 5) x = tanhf_(x * fd) * fk * 1.1f;
            switch (ft) { case 0: case 5: x = ld.run(x * .8f * fd, c) * 1.25f * lerp(1, fk, .7f); break; case 1: sv.run(x, c); x = sv.lp; break; case 2: sv.run(x, c); x = sv.bp * lerp(1, sv.k, .5f) * 1.5f; break; case 3: sv.run(x, c); x = sv.hp; break; case 4: sv.run(x, c); x = sv.lp + sv.hp; break; default: sv.run(x, c); v2.run(x, c); x = (sv.bp * sv.k * 1.5f + v2.bp * v2.k * 1.1f); }
            if (lows) x += sb;
            x = dr.run(x * a * vel, c); lastO[c] = x; out[c] = x + off[c];
        }
    }
};

struct Chan {                                                     // Kanalzug: EQ, Kompressor, Delay, Reverb
    Biquad lo, mid, hi; Comp cp; Line dl[2]; float dlp[2] = {}, dhp[2] = {}, dt = 1000; Reverb rv; float sr = 48000, quiet = 0;
    void prepare(float r) { sr = r; for (auto& d : dl) d.alloc((int) (r * 2.2f)); rv.prepare(r); lo.clear(); mid.clear(); hi.clear(); dlp[0] = dlp[1] = dhp[0] = dhp[1] = 0; quiet = 1e9f; cp = Comp(); dt = 0; }
    void fx(const float* S, float beat, float l, float r, float ds, float rs, float& L, float& R) {
        static const float DT[11] = { .125f, 1.f / 6, .25f, .375f, 1.f / 3, .5f, .75f, 2.f / 3, 1, 1.5f, 2 }; const float tgt = clamp(DT[(int) S[pdtim]] * beat, 16, (float) dl[0].n - 8); if (dt <= 0) dt = tgt; dt += (tgt - dt) * .0006f;
        const float in = std::fabs(l) + std::fabs(r); L = R = 0; if (ds > .001f && in > 1e-5f) quiet = 0; else quiet += 1;
        if (quiet < sr * 20) {
            const float a = dl[0].at(dt), b = dl[1].at(dt), w = S[pdwid], fb = S[pdfbk] * .98f, cl = kl, ch = kh; float x = (l + r) * .5f * ds, i0 = lerp(l * ds, x * 1.2f, w) + lerp(a, b, w) * fb, i1 = lerp(r * ds, 0, w) + lerp(b, a, w) * fb;
            dlp[0] += cl * (i0 - dlp[0]); dlp[1] += cl * (i1 - dlp[1]); dhp[0] += ch * (dlp[0] - dhp[0]); dhp[1] += ch * (dlp[1] - dhp[1]); dl[0].put(tanhf_(dlp[0] - dhp[0])); dl[1].put(tanhf_(dlp[1] - dhp[1])); L = a * S[pdlev]; R = b * S[pdlev];
        }
        float a, b; rv.run((l + r) * .5f * rs + (L + R) * rs * .25f, a, b); L += a * S[prlev]; R += b * S[prlev];
    }
    float kl = .5f, kh = .01f;
    void ctrl(const float* S) { kl = 1 - std::exp(-2 * PI * S[pdton] / sr); kh = 1 - std::exp(-2 * PI * S[pdhpf] / sr); rv.set(S[prsiz], S[prdmp], S[prhpf], S[prpre]); }
};

// ------------------------------------------------------------------ Engine
struct Engine {
    float P[NP], S[NP], pat[NSLOT][PATN]; float meter[24] = {}; double sr = 48000;
    Kick kick; Bass bass; Chan kc, bc; Reverb rum; Svf rlp; Biquad bhp; Svf dj[2]; Half hk, hb[2]; Comp glue; Rng rng;
    double ppq = 0, bps = 2, hostPpq = 0; bool hostOn = false, play = false, run = false, snap = true; double freeT = 0;
    struct Ev { double t; float v, note, len, gate; bool slide, kick, off; }; Ev q[96]; int nq = 0; long lastK[2] = { 0, 0 }; double gateEnd = -1, swAt = 0; int cur = 0, req = 0;
    float lv[4] = {}, lph[4] = {}, lr0[4] = {}, lr1[4] = {}; long lcy[4] = {}; float kgain = 1, bgain = 1, duck = 0, duckT = 1e9f, phs = 0, ap[2][4] = {}, pfb[2] = {}, limG = 1, xm = 0, rumT = 1e9f; Line cho; float chp = 0, djx[2] = {}; int kHits = 0, bHits = 0;
    Engine() { for (int i = 0; i < NP; ++i) P[i] = S[i] = kParams[i].def; for (auto& p : pat) blank(p); }
    static void blank(float* p) {
        std::fill(p, p + PATN, 0.f); p[0] = p[1] = 16; p[2] = p[3] = 2; for (int l = 0; l < NLANE; ++l) { float* h = p + 8 + l * 4; h[0] = -1; h[1] = 16; h[2] = 0; h[3] = 1; }
        for (int i = 0; i < 2 * MAXSTEP; ++i) for (int f = 0; f < FIELDS; ++f) p[OK_ + i * FIELDS + f] = kStepDef[f]; for (int i = OL_; i < PATN; ++i) p[i] = -1;
    }
    static float toNorm(int i, float v) { const auto& k = kParams[i]; return k.kind == 'e' ? std::log(v / k.min) / std::log(k.max / k.min) : (v - k.min) / (k.max - k.min); }
    static float fromNorm(int i, float n) { const auto& k = kParams[i]; n = clamp(n, 0, 1); const float v = k.kind == 'e' ? k.min * std::pow(k.max / k.min, n) : k.min + (k.max - k.min) * n; return k.kind == 'f' || k.kind == 'e' ? v : std::round(v); }
    void prepare(double rate) {
        sr = rate; const float r = (float) rate; kick = Kick(); bass = Bass(); kick.sr = bass.sr = r * 2; kc.prepare(r); bc.prepare(r); rum.prepare(r); rlp.clear(); bhp.clear(); dj[0].clear(); dj[1].clear(); hk = Half(); hb[0] = hb[1] = Half(); glue = Comp(); cho.alloc((int) (r * .06f)); snap = true; nq = 0; duckT = rumT = 1e9f; limG = 1; run = false; gateEnd = -1; std::memset(ap, 0, sizeof ap); pfb[0] = pfb[1] = 0; xm = 0; ctrl(0);
    }
    void host(bool playing, double p) { hostOn = playing; hostPpq = p; }
    void trigKick(float v) { hitKick(v, 0, 1); } void noteOn(float st, float v) { ctrlIf(); bass.play(st, v, bass.gate); gateEnd = -1; ++bHits; lfoTrig(3); } void noteOff() { bass.stop(); }
    void allOff() { bass.stop(); nq = 0; gateEnd = -1; }
    void setPlay(bool p) { if (p && ! play) restart(0); if (! p && play) { bass.stop(); nq = 0; } play = p; }

    static double rate(float c) { static const double R[7] = { 2, 3, 4, 6, 8, 1, 12 }; return R[(int) clamp(c, 0, 6)]; }   // Steps pro Viertel: 1/8 1/8T 1/16 1/16T 1/32 1/4 1/32T
    void restart(double p) { ppq = p; nq = 0; swAt = p; cur = req = wantSlot(); for (int t = 0; t < 2; ++t) { const double x = p * rate(pat[cur][2 + t]), k = std::floor(x + .5); lastK[t] = (long) (x > k + .02 ? k : k - 1); } }
    int wantSlot() const { return (int) clamp(std::round(P[pslot]) - 1, 0, NSLOT - 1); }
    void push(const Ev& e) { if (nq < 96) q[nq++] = e; }
    void schedule() {                                             // Schritte eine halbe Schrittlänge im Voraus planen
        if (const int w = wantSlot(); w != req) { req = w; swAt = std::ceil(ppq / 4 - 1e-6) * 4; if (swAt - ppq < .13) swAt += 4; }
        if (cur != req && ppq >= swAt - 1e-9) { cur = req; for (int t = 0; t < 2; ++t) { const double x = ppq * rate(pat[cur][2 + t]); lastK[t] = std::min((long) std::floor(x + .5), std::max(lastK[t], (long) std::floor(x + .5) - 1)); } }
        for (int t = 0; t < 2; ++t) {
            const double r = rate(pat[cur][2 + t]); const long kk = (long) std::floor(ppq * r + .5);
            if (lastK[t] > kk || lastK[t] < kk - 4) lastK[t] = kk - 1;
            while (lastK[t] < kk) {
                const long k = ++lastK[t]; const double nom = k / r; const float* p = pat[cur != req && nom >= swAt - 1e-6 ? req : cur]; const int len = (int) clamp(p[t], 1, MAXSTEP); const int i = (int) (((k % len) + len) % len); const float* s = p + (t ? OB_ : OK_) + i * FIELDS;
                if (s[0] < .5f || (s[4] < .999f && rng.u() >= s[4])) continue;
                const double t0 = (k + s[7] + ((k & 1) ? S[pswng] * .5 : 0)) / r; const int n = (int) clamp(s[5], 1, 8); const int hop = std::max(1, (int) std::ceil(s[3] - .01f)); const float* nx = p + OB_ + ((i + hop) % len) * FIELDS; const bool tie = t && nx[0] > .5f && nx[6] > .5f;
                for (int j = 0; j < n; ++j) { const double g = n > 1 ? .75 / n : s[3]; push({ t0 + j / (r * n), s[1] * (n > 1 ? .72f + .28f * (j + 1) / n : 1.f), s[2], s[3], (float) ((tie && j == n - 1 ? hop + .6 - (double) j / n : g) / r), s[6] > .5f && j == 0, t == 0, false }); }
            }
        }
    }
    void lfoTrig(int m) { for (int n = 0; n < 4; ++n) if ((int) P[pl1rt + n * LFOP] == m) lph[n] = 0; }
    void ctrlIf() { if (kick.S == nullptr || bass.S == nullptr) ctrl(0); }
    void hitKick(float v, float note, float len) { ctrlIf(); kick.hit(v, note, len, S); duckT = 0; ++kHits; lfoTrig(2); }
    void fire(const Ev& e) { if (e.kick) hitKick(e.v, e.note, e.len); else { bass.play(e.note, e.v, e.slide); gateEnd = e.t + e.gate; ++bHits; if (! e.slide) lfoTrig(3); } }

    void ctrl(int n) {                                            // Lanes und LFOs auf die Grundwerte rechnen
        float T[NP]; std::memcpy(T, P, sizeof T); static const float LB[13] = { 32, 16, 8, 4, 2, 1.5f, 1, 2.f / 3, .75f, .5f, 1.f / 3, .25f, .125f };
        if (run) for (int l = 0; l < NLANE; ++l) {
            const float* h = pat[cur] + 8 + l * 4, *v = pat[cur] + OL_ + l * MAXSTEP; const int tg = (int) std::round(h[0]); if (tg < 0 || tg >= NP || ! kParams[tg].mod || h[3] < .5f) continue;
            const int len = (int) clamp(h[1], 1, MAXSTEP); const double x = ppq * 4; const long k = (long) std::floor(x); const int i = (int) (((k % len) + len) % len); float a = v[i]; if (a < -.5f) continue;
            if (h[2] > .5f) { const float b = v[(i + 1) % len]; if (b > -.5f) a = lerp(a, b, (float) (x - k)); } T[tg] = fromNorm(tg, a);
        }
        for (int m = 0; m < 4; ++m) {
            const int b = pl1on + m * LFOP; lv[m] = 0; const bool sync = T[b + 2] > .5f; const float beats = LB[(int) clamp(T[b + 4], 0, 12)], hz = sync ? (float) bps / beats : T[b + 3]; float p;
            if ((int) T[b + 7] == 1 && sync && run) { const double x = ppq / beats; const long c = (long) std::floor(x); p = (float) (x - c); if (c != lcy[m]) { lcy[m] = c; lr0[m] = lr1[m]; lr1[m] = rng.b(); } lph[m] = p; }
            else { lph[m] += hz * n / (float) sr; if (lph[m] >= 1) { lph[m] = frac(lph[m]); lr0[m] = lr1[m]; lr1[m] = rng.b(); } p = lph[m]; }
            if (T[b] < .5f) continue; const float raw = p; p = frac(p + T[b + 6]); float y = 0;
            switch ((int) T[b + 1]) { case 0: y = sinp(p); break; case 1: y = p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4; break; case 2: y = 2 * p - 1; break; case 3: y = 1 - 2 * p; break; case 4: y = p < .5f ? 1.f : -1.f; break; case 5: y = lr1[m]; break; default: { const float u = raw * raw * (3 - 2 * raw); y = lerp(lr0[m], lr1[m], u); } }
            lv[m] = y; const int tg = (int) std::round(P[b + 8]); if (tg >= 0 && tg < NP && kParams[tg].mod) T[tg] = fromNorm(tg, toNorm(tg, T[tg]) + y * T[b + 5] * .5f);
        }
        const float c = snap ? 1.f : 1 - std::exp(-n / (.0025f * (float) sr)); for (int i = 0; i < NP; ++i) { const char k = kParams[i].kind; if (k == 'f' || k == 'e') { S[i] += c * (T[i] - S[i]); if (std::fabs(S[i] - T[i]) < 1e-5f * (kParams[i].max - kParams[i].min)) S[i] = T[i]; } else S[i] = T[i]; } snap = false;
        const float r = (float) sr, rk = std::round(S[proot]), hz = 440 * semi(26 + std::fmod(rk + 10, 12.f) - 69 + S[pgtun] / 100);   // tiefes Register D1 bis C#2
        kick.ctrl(S, hz); bass.ctrl(S, hz); kc.ctrl(S); bc.ctrl(S);
        kc.lo.bell(kick.base * 1.15f, S[pkelo], .9f, r); kc.mid.bell(S[pkemf], S[pkemg], 1.1f, r); kc.hi.shelf(5000, S[pkehi], true, r); bc.lo.shelf(110, S[pbelo], false, r); bc.mid.bell(S[pbemf], S[pbemg], 1.1f, r); bc.hi.shelf(4500, S[pbehi], true, r); bhp.hp(S[pbhpf], .75f, r);
        kc.cp.set(S[pkcmp], 9, 90, r); bc.cp.set(S[pbcmp], 6, 120, r); glue.set(S[pmglu] * .6f, 12, 140, r);
        rum.set(S[pkrud] * .001f, 2400, 25, 2 + (S[pkrps] > 1.5f ? .5f : S[pkrps] > .5f ? .25f : 0.f) / (float) bps * 1000); rlp.set(S[pkrut], .25f, r);
        const float d = S[pmdjf]; for (auto& f : dj) f.set(d < 0 ? 20000 * std::pow(.002f, -d) : 20 * std::pow(350.f, d), S[pmdjr] * .9f, r);
    }
    float duckEnv(float t, float hold, float rel) const { const float a = .0015f * (float) sr; if (t < a) return t / a; t -= a + hold; if (t <= 0) return 1; const float x = t / rel; return x >= 1 ? 0.f : .5f + .5f * std::cos(PI * std::sqrt(x)); }

    // Sechs Kanäle: Summe L/R, Kick L/R, Bass L/R
    void process(float* const* out, int n) {
        bps = P[pbpm] / 60; const bool was = run, hostRun = hostOn && P[phost] > .5f; run = hostRun || play;
        if (hostRun) { if (! was || std::fabs(hostPpq - ppq) > .02) restart(hostPpq); else ppq = hostPpq; play = false; }
        if (was && ! run) { bass.stop(); nq = 0; gateEnd = -1; }
        float pk = 0, pb = 0, pm = 0; const float r = (float) sr; int at = 0;
        while (at < n) {
            const int c = std::min(CTRL, n - at); const double dp = bps / sr; if (! run) cur = req = wantSlot(); else schedule(); ctrl(c);
            const bool solo = S[pksol] > .5f || S[pbsol] > .5f; const float kg = S[pkmut] > .5f || (solo && S[pksol] < .5f) ? 0.f : 1.f, bg = S[pbmut] > .5f || (solo && S[pbsol] < .5f) ? 0.f : 1.f, beat = (float) (sr / bps), kv = S[pkvol] * S[pkvol] * 1.35f, bv = S[pbvol] * S[pbvol] * 1.35f, mv = S[pmvol] * S[pmvol] * 1.5f;
            const float mx = 1 - std::exp(-2 * PI * S[pbmon] / r), dh = S[pbdkh] * .001f * r, dl = S[pbdkr] * .001f * r, phi = S[pbphs] / r, mdg = 1 + S[pmdrv] * S[pmdrv] * 5, rel = 1 - decayCoef(90, r); const float djm = clamp(std::fabs(S[pmdjf]) * 25, 0, 1);
            for (int i = 0; i < c; ++i, ++at) {
                if (run) { for (int e = 0; e < nq;) { if (q[e].t < ppq + dp * .5) { const Ev x = q[e]; q[e] = q[--nq]; fire(x); } else ++e; } if (gateEnd >= 0 && ppq >= gateEnd) { gateEnd = -1; bass.stop(); } ppq += dp; hostPpq = ppq; }
                kgain += .004f * (kg - kgain); bgain += .004f * (bg - bgain);
                const float k1 = kick.run(), k2 = kick.run(); float k = hk.run(k1, k2), b1[2], b2[2]; bass.run(b1); bass.run(b2); float bl = hb[0].run(b1[0], b2[0]), br = hb[1].run(b1[1], b2[1]);
                // Kick-Kanal
                k = kc.hi.run(kc.mid.run(kc.lo.run(k))); k *= kc.cp.gain(k); float kl = k, krr = k;
                const float rg = S[pkrul]; if (rg > .001f || rum.tail > 0) { float a, b; rum.run(rg > .001f ? k * .8f : 0.f, a, b); const float g = 1 + S[pkrur] * 5; rlp.run(tanhf_((a + b) * g)); const float z = rlp.lp * rg * 1.5f / std::sqrt(g) * (1 - S[pkruk] * duckEnv(duckT, .03f * r, .16f * r)); kl += z; krr += z; }
                float fl, fr; kc.fx(S, beat, kl, krr, S[pkdly], S[pkrev], fl, fr); kl = (kl + fl) * kv * kgain; krr = (krr + fr) * kv * kgain;
                // Bass-Kanal
                bl = bc.hi.run(bc.mid.run(bc.lo.run(bhp.run(bl, 0), 0), 0), 0); br = bc.hi.run(bc.mid.run(bc.lo.run(bhp.run(br, 1), 1), 1), 1); const float cg = bc.cp.gain(std::max(std::fabs(bl), std::fabs(br))); bl *= cg; br *= cg;
                if (const float w = S[pbphm]; w > .001f) { phs = frac(phs + phi); float* zz[2] = { &bl, &br }; for (int ch = 0; ch < 2; ++ch) { const float f = 180 * std::exp2(4.2f * (.5f + .5f * sinp(phs + ch * .12f))), g = std::tan(PI * f / r), a = (g - 1) / (g + 1); float x = *zz[ch] + pfb[ch] * .45f * w; for (int j = 0; j < 4; ++j) { const float y = a * x + ap[ch][j]; ap[ch][j] = x - a * y; x = y; } pfb[ch] = x; *zz[ch] = lerp(*zz[ch], (*zz[ch] + x) * .6f, w); } }
                if (const float w = S[pbchm]; w > .001f) { cho.put((bl + br) * .5f); chp = frac(chp + .55f / r); const float d = r * .001f; bl += cho.at((9 + 3.2f * sinp(chp)) * d) * w * .6f; br += cho.at((11 + 3.2f * sinp(chp + .5f)) * d) * w * .6f; const float m = 1 / (1 + .35f * w); bl *= m; br *= m; }
                { const float sd = (bl - br) * .5f, md = (bl + br) * .5f; xm += mx * (sd - xm); const float h = sd - xm; bl = md + h; br = md - h; }
                const float dk = 1 - S[pbdka] * duckEnv(duckT, dh, dl); duckT += 1; bl *= dk; br *= dk; bc.fx(S, beat, bl, br, S[pbdly], S[pbrev], fl, fr); bl = (bl + fl) * bv * bgain; br = (br + fr) * bv * bgain;
                // Summe
                float L = kl + bl, R = krr + br; const float gg = glue.gain(std::max(std::fabs(L), std::fabs(R))); L *= gg; R *= gg; if (S[pmdrv] > .001f) { const float u = 1 / std::pow(mdg, .6f); L = tanhf_(L * mdg) * u; R = tanhf_(R * mdg) * u; }
                dj[0].run(L); dj[1].run(R); if (djm > 0) { const bool lo = S[pmdjf] < 0; L = lerp(L, lo ? dj[0].lp : dj[0].hp, djm); R = lerp(R, lo ? dj[1].lp : dj[1].hp, djm); }
                { const float m = (L + R) * .5f, sd = (L - R) * .5f * S[pmwid]; L = (m + sd) * mv; R = (m - sd) * mv; }
                const float pe = std::max(std::fabs(L), std::fabs(R)); const float tg = pe > .97f ? .97f / pe : 1.f; limG = tg < limG ? tg : limG + rel * (tg - limG); L *= limG; R *= limG;
                out[0][at] = L; out[1][at] = R; out[2][at] = kl; out[3][at] = krr; out[4][at] = bl; out[5][at] = br;
                pk = std::max(pk, std::max(std::fabs(kl), std::fabs(krr))); pb = std::max(pb, std::max(std::fabs(bl), std::fabs(br))); pm = std::max(pm, std::max(std::fabs(L), std::fabs(R)));
            }
        }
        meter[0] = pk; meter[1] = pb; meter[2] = pm; meter[3] = (float) std::fmod(ppq, 6720.); meter[4] = run ? 1.f : 0.f; meter[5] = (float) cur; meter[6] = P[pbpm]; meter[7] = (float) (kHits & 0xffff); meter[8] = (float) (bHits & 0xffff); meter[9] = (float) req; meter[10] = limG; for (int i = 0; i < 4; ++i) meter[11 + i] = lv[i];
    }
};

// Export: Kick, Bass und Summe in einem Durchgang, als nahtloser Loop oder mit Ausklang
struct Render {
    Engine e; long len = 0, at = 0, quiet = 0; int fold = 0; bool loop = true, done = false; float buf[6][512];
    void begin(double beats, double bpm, bool seamless) {
        e.P[pbpm] = (float) bpm; e.P[phost] = 0; e.P[pkmut] = e.P[pksol] = e.P[pbmut] = e.P[pbsol] = 0; loop = seamless; len = std::lround(beats * 60 / bpm * e.sr); fold = loop ? (int) (.01 * e.sr) : 0; at = 0; quiet = 0; done = false;
        if (loop) while (at > -(long) (6 * e.sr)) at -= len; e.setPlay(true);
    }
    int next() {                                                  // Samples in buf, 0 im Vorlauf, -1 am Ende. Ein Loop liefert len + fold
        if (done) return -1; int n = 512; if (at < 0) n = (int) std::min<long>(n, -at); else if (at < len) n = (int) std::min<long>(n, len - at); else if (loop) n = (int) std::min<long>(n, len + fold - at);
        if (! loop && at == len) e.setPlay(false);
        float* o[6]; for (int i = 0; i < 6; ++i) o[i] = buf[i]; e.process(o, n); const bool pre = at < 0; at += n; if (pre) return 0;
        if (loop) done = at >= len + fold; else if (at > len) { float p = 0; for (auto& c : buf) for (int i = 0; i < n; ++i) p = std::max(p, std::fabs(c[i])); quiet = p < 1e-4f ? quiet + n : 0; done = quiet > e.sr * .3 || at > len + 15 * e.sr; }
        return n;
    }
    static void blend(float* x, long len, int fold) { for (int i = 0; i < fold; ++i) { const float t = (float) i / fold; x[i] = lerp(x[len + i], x[i], t); } }
};
}
