// EIGENSINN - Klangkern (C++17, ohne Abhaengigkeiten): Modulations- und Komplexoszillator, Low Pass Gate, Cycler, XLFO, Sequenz, Effekte
#pragma once
#include "Params.h"
#include <vector>
#include <cstdint>
#include <cstring>
namespace es {
constexpr float Pi = 3.14159265f, Tau = 6.2831853f;
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float lim(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float fsin(float x) { x -= std::floor(x); x = x * 2 - 1; const float y = 4 * x * (1 - std::fabs(x)); return -(y * (.775f + .225f * std::fabs(y))); } // x in Umlaeufen
inline float soft(float x) { x = lim(x, -3.f, 3.f); return x * (27 + x * x) / (27 + 9 * x * x); }
struct Rng { uint32_t s = 22222; uint32_t n() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float u() { return (float)(n() >> 8) * (1.f / 16777216.f); } float b() { return u() * 2 - 1; } };
struct Ramp { float v = 0, d = 0; void to(float t, float inv) { d = (t - v) * inv; } float next() { return v += d; } void snap(float t) { v = t; d = 0; } };

// Huellkurvenformen, stufenlos ueberblendbar
inline float envShape(int k, float p) {
    if (p >= 1) return 0;
    switch (k) { case 0: return std::exp(-9 * p) * (1 - p); case 1: return std::exp(-3.5f * p) * (1 - p);
        case 2: return p < .06f ? p / .06f : p < .4f ? 1 : (1 - (p - .4f) / .6f) * (1 - (p - .4f) / .6f);
        case 3: return std::sin(Pi * p); case 4: return p < .9f ? (p / .9f) * (p / .9f) : (1 - p) * 10;
        default: { const float q = p * 4; const int i = (int)q; return std::exp(-5 * (q - (float)i)) * (1 - .22f * (float)i); } }
}
inline float blend(float (*f)(int, float), float m, float p) { m = lim(m, 0, 1) * 5; const int i = std::min(4, (int)m); return lerp(f(i, p), f(i + 1, p), m - (float)i); }

struct Fx { // ein Effektplatz mit sechs Effekten
    std::vector<float> d[2]; int w = 0, N = 0, type = 0; float sr = 48000, ph = 0, z[2] {}, fb[2] {}, tm = 0, damp[8] {}, sz = .5f, tn = .5f, mx = 0, pos = 0; static constexpr int L = 16384 * 2; std::vector<float> f[8]; int fl[8] {}, fw[8] {};
    void prepare(float s) { sr = s; N = (int)(s * 2.6f); for (auto& x : d) x.assign((size_t)N, 0.f); static const float ms[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 61.9f, 71.3f, 79.1f }; for (int i = 0; i < 8; ++i) { fl[i] = (int)(ms[i] * .001f * s) | 1; f[i].assign((size_t)fl[i], 0.f); fw[i] = 0; } clear(); }
    void clear() { for (auto& x : d) std::fill(x.begin(), x.end(), 0.f); for (auto& x : f) std::fill(x.begin(), x.end(), 0.f); std::memset(damp, 0, sizeof damp); z[0] = z[1] = fb[0] = fb[1] = 0; w = 0; }
    float rd(int c, float t) const { t = lim(t, 1.f, (float)N - 3); float p = (float)w - t; if (p < 0) p += (float)N; int i = (int)p; const float q = p - (float)i; if (i >= N) i -= N; const int j = i + 1 >= N ? 0 : i + 1; return lerp(d[c][(size_t)i], d[c][(size_t)j], q); }
    static float beats(float s) { static const float b[9] = { .125f, .25f, 1.f / 3, .5f, .75f, 1, 1.5f, 2, 3 }; return b[(int)std::lround(lim(s, 0, 1) * 8)]; }
    void run(float* l, float* r, int n, int ty, float size, float tone, float mix, float bpm) {
        if (ty != type) { type = ty; clear(); mx = 0; tm = 0; } if (!ty) return;
        const float k = 1 - std::exp(-1.f / (.03f * sr)); const float goal = ty == 2 ? std::min(beats(size) * 60 / bpm, 2.5f) * sr : 0; if (tm <= 0) tm = goal;
        for (int i = 0; i < n; ++i) {
            sz += (size - sz) * k; tn += (tone - tn) * k; mx += (mix - mx) * k; const float x[2] = { l[i], r[i] }; float y[2] {};
            switch (ty) {
            case 1: { // Hall: Rueckkopplungsnetz mit acht Leitungen
                float o[8], s = 0; const float g = .72f + .265f * sz, c = .06f + .85f * tn * tn; for (int j = 0; j < 8; ++j) { o[j] = f[j][(size_t)fw[j]]; damp[j] += (o[j] - damp[j]) * c; o[j] = damp[j]; s += o[j]; }
                s *= -.25f; ph += .31f / sr; if (ph >= 1) ph -= 1;
                for (int j = 0; j < 8; ++j) { f[j][(size_t)fw[j]] = x[j & 1] * .5f + (o[j] + s) * g + 1e-18f; if (++fw[j] >= fl[j]) fw[j] = 0; } y[0] = (o[0] - o[2] + o[4] - o[6]) * .7f; y[1] = (o[1] - o[3] + o[5] - o[7]) * .7f; break; }
            case 2: { tm += (goal - tm) * k * .25f; const float a = rd(0, tm), b = rd(1, tm), fbk = tn * .88f; z[0] += (a - z[0]) * .35f; z[1] += (b - z[1]) * .35f; d[0][(size_t)w] = soft(x[0] * .6f + x[1] * .4f + z[1] * fbk); d[1][(size_t)w] = soft(z[0] * std::max(fbk, .55f)); y[0] = a; y[1] = b; break; }
            case 3: { ph += (.08f + 4 * tn * tn) / sr; if (ph >= 1) ph -= 1; for (int c = 0; c < 2; ++c) { d[c][(size_t)w] = x[c]; const float o = c ? .25f : 0; y[c] = .7f * (rd(c, sr * (.012f + .008f * sz * fsin(ph + o))) + rd(c, sr * (.019f + .009f * sz * fsin(ph * 1 + o + .5f)))); } break; }
            case 4: { ph += (.03f + 1.5f * sz * sz) / sr; if (ph >= 1) ph -= 1; for (int c = 0; c < 2; ++c) { const float o = .5f + .5f * fsin(ph + (c ? .25f : 0)); y[c] = rd(c, sr * (.0004f + .0065f * o * o)); d[c][(size_t)w] = soft(x[c] + y[c] * (tn * 1.7f - .85f)); } break; }
            case 5: { const float st = std::round(sz * 36 - 12), rt = 1 - std::pow(2.f, st / 12), win = .055f * sr; pos += rt / win; pos -= std::floor(pos); for (int c = 0; c < 2; ++c) { const float p2 = pos >= .5f ? pos - .5f : pos + .5f, ga = std::sin(Pi * pos), gb = std::sin(Pi * p2); y[c] = rd(c, 8 + pos * win) * ga * ga + rd(c, 8 + p2 * win) * gb * gb; z[c] += (y[c] - z[c]) * .4f; d[c][(size_t)w] = soft(x[c] + z[c] * tn * .8f); } break; }
            default: { const float g = 1 + 34 * sz * sz, c = .03f + .95f * tn * tn, o = 1.f / std::sqrt(std::sqrt(g)); for (int j = 0; j < 2; ++j) { const float q = soft(x[j] * g + .15f * sz) - .15f * sz; z[j] += (q - z[j]) * c; y[j] = z[j] * o; } }
            }
            if (++w >= N) w = 0; const bool wet = ty == 1 || ty == 2; const float dry = wet ? 1 - mx * mx * .7f : 1 - mx, g = wet ? mx * 1.1f : mx; l[i] = x[0] * dry + y[0] * g; r[i] = x[1] * dry + y[1] * g;
        }
    }
};

struct Voice {
    float note = 60, cur = 60, vel = 1, ep = 2, ev = 0, uncV = 0, ph = 0, mph = 0, vac = 0, lp = 0, bp = 0, lastM = 0, age = 0, dc = 0, dcx = 0; int key = -1, gate = 0; bool fresh = true; float h[2] {}; float hb[12] {}; int hp = 0;
    Ramp rf, rm, rs, rt, ry, rfm, ram, rc, rn, rmx;
};

class Engine {
public:
    float p[NumPar]; Fx fa, fb; Voice v[4]; float sr = 48000, peak = 0, scope[256] {}; int scopeW = 0, step = -1, ticks = 0; bool run = false;
    float cp = 0, cyc = 0, xp = 0, xl = 0, un = 0, press = 0, bendV = 0; // sichtbare Werte der Quellen
    Engine() { for (int i = 0; i < NumPar; ++i) p[i] = i < matrix ? table[i].def : 0; prepare(48000); }
    void prepare(float s) { sr = lim(s, 8000, 384000); fa.prepare(sr); fb.prepare(sr); for (auto& x : v) x = Voice(); for (auto& k : keys) k = 0; nk = 0; count = 0; cp = xp = 0; vol = p[volume]; lev = p[level]; }
    void set(int i, float x) { if (i >= 0 && i < NumPar) p[i] = clampPar(i, x); }
    void start(bool on) { if (on == run) return; run = on; if (on) { cp = 1; step = -1; dirc = 1; ticks = 0; hostIdx = -1e9; } else for (auto& x : v) if (x.key < 0) x.gate = 0; }
    // Position der DAW in Vierteln; negativ = keine
    void host(double q) { ppq = q; }
    void off() { nk = 0; for (auto& x : v) x.gate = 0; }
    void kill() { off(); for (auto& x : v) { x.ep = 2; x.ev = x.vac = 0; } }
    void note(int n, float ve) {
        if (n < 0 || n > 127) return; int at = -1; for (int i = 0; i < nk; ++i) if (keys[i] == n) at = i;
        if (at >= 0) { for (int i = at; i + 1 < nk; ++i) { keys[i] = keys[i + 1]; kv[i] = kv[i + 1]; } --nk; }
        if (ve > 0) { const bool had = nk > 0; if (nk == 16) { for (int i = 0; i < 15; ++i) { keys[i] = keys[i + 1]; kv[i] = kv[i + 1]; } --nk; } keys[nk] = n; kv[nk++] = ve; base = n;
            if (run) return; if (p[eTrig] > .5f) { if (!had) { cp = 1; step = -1; dirc = 1; ticks = 0; } return; }
            fire((float)n, ve, n, !(had && p[voices] == 1)); }
        else { if (!run) { if (p[voices] == 2) { for (auto& x : v) if (x.key == n) { x.gate = 0; x.key = -1; } } else if (nk) { if (at == nk && p[eTrig] < .5f) fire((float)keys[nk - 1], kv[nk - 1], keys[nk - 1], p[voices] == 0); } else for (auto& x : v) x.gate = 0; } if (nk) base = keys[nk - 1]; }
    }
    void process(float* L, float* R, int n) { while (n > 0) { const int m = std::min(n, 16); chunk(L, R, m); L += m; R += m; n -= m; if (ppq >= 0) ppq += m * (double)p[bpm] / (60. * sr); } }
    static float degree(int d, int sc) { static const signed char S[14][13] = { {12,0,1,2,3,4,5,6,7,8,9,10,11},{7,0,2,4,5,7,9,11},{7,0,2,3,5,7,8,10},{7,0,2,3,5,7,9,10},{7,0,1,3,5,7,8,10},{7,0,2,4,6,7,9,11},{7,0,2,4,5,7,9,10},{7,0,2,3,5,7,8,11},{5,0,2,4,7,9},{5,0,3,5,7,10},{6,0,2,4,6,8,10},{5,0,2,3,7,8},{6,0,3,5,6,7,10},{1,0} }; const int n = S[sc][0]; int o = d >= 0 ? d / n : -((-d + n - 1) / n); return (float)(o * 12 + S[sc][1 + d - o * n]); }
    static double cycleBeats(int s) { static const double b[11] = { 0, 16, 8, 4, 2, 1, .5, 1. / 3, .25, 1. / 6, .125 }; return b[s]; }
private:
    Rng rng; int keys[17] {}, nk = 0, count = 0, base = 60, dirc = 1, vi = 0; float kv[17] {}, sA = .5f, sB = .5f, cAmp = 1, xf = 0, vol = .8f, lev = 1, gateT = 0; double ppq = -1, hostIdx = -1e9, xIdx = 0;
    float tuned(float n) const { static const float T[6][12] = { {0,0,0,0,0,0,0,0,0,0,0,0},{0,11.7f,3.9f,15.6f,-13.7f,-2,-9.8f,2,13.7f,-15.6f,17.6f,-11.7f},{0,-9.8f,3.9f,-5.9f,7.8f,-2,11.7f,2,-7.8f,5.9f,-3.9f,9.8f},{0,-24,-6.8f,10.3f,-13.7f,3.4f,-20.5f,-3.4f,-27.4f,-10.3f,6.8f,-17.1f},{0,5,3.9f,-2.5f,-13.7f,-29.2f,-48.7f,2,40.5f,5.9f,-31.2f,-11.7f},{0,0,0,0,0,0,0,0,0,0,0,0} };
        const int t = (int)p[tuning]; const int i = (int)std::lround(n); int k = (i - (int)p[sRoot]) % 12; if (k < 0) k += 12; return n + T[t][k] * .01f + (t == 5 ? (n - 60) * .012f : 0); }
    void fire(float n, float ve, int key, bool trig) {
        int i = 0; if (p[voices] == 2) { float old = -1; for (int k = 0; k < 4; ++k) { const int j = (vi + 1 + k) & 3; const float a = v[j].ep >= 1 && !v[j].gate ? 1e9f : v[j].gate ? v[j].age * .01f : v[j].age; if (a > old) { old = a; i = j; } } vi = i; }
        auto& x = v[i]; const float from = p[voices] == 2 ? lastNote : x.fresh ? n : x.cur; x.note = tuned(n); if (p[glide] < .005f || x.fresh) x.cur = x.note; else x.cur = from; x.fresh = false; lastNote = x.note; x.key = key; x.gate = 1; x.vel = ve; x.age = 0;
        if (trig || x.ep >= 1) { x.ep = 0; un = x.uncV = rng.b(); xf = 0; }
    }
    float lastNote = 60;
    void tick() {
        ++ticks; const float u = p[unc]; sA = sB; sB = rng.u(); cAmp = 1 - u * .8f * rng.u();
        const int len = (int)p[sLen]; switch ((int)p[sDir]) { case 0: step = (step + 1) % len; break; case 1: step = (step + len - 1 + (step < 0)) % len; break; case 2: if (len < 2) step = 0; else { if (step < 0) { step = 0; dirc = 1; } else { step += dirc; if (step >= len) { step = len - 2; dirc = -1; } if (step < 0) { step = 1; dirc = 1; } } } break; default: step = (int)(rng.n() % (uint32_t)len); }
        if (step >= len) step = 0; const bool first = ticks == 1; if (first) step = 0; // der erste Anschlag kommt immer
        if (!(run || (p[eTrig] > .5f && nk))) return; const bool sq = p[sOn] > .5f; const int a = sq ? (int)p[a1 + step] : 1; if (a == 0 || (!first && (rng.u() > p[cDens] || rng.u() < u * .3f))) return;
        int d = sq ? (int)p[s1 + step] : 0; if (rng.u() < u * .7f) d += (int)std::lround(rng.b() * (1 + u * 7)); const int b0 = nk || base != 60 ? base : 60; float n = (float)(b0 + 12 * (int)p[sOct]) + degree(d, (int)p[sScale]) + (sq ? p[sRoot] : 0);
        fire(lim(n, 0, 127), lim((a == 2 ? 1.f : .72f) * (1 - u * .4f * rng.u()), 0, 1), -1, true); gateT = .55f;
    }
    float cycShape(int k, float q) const { switch (k) { case 0: return (1 - q) * (1 - q); case 1: return q < .5f ? q * 2 : 2 - q * 2; case 2: return q; case 3: return q < .5f ? 1.f : 0.f; case 4: return sB; default: { const float s = q * q * (3 - 2 * q); return lerp(sA, sB, s); } } }
    void chunk(float* L, float* R, int n) {
        const float dt = (float)n / sr, B = p[bpm]; // Cycler
        { const int s = (int)p[cSync]; const double be = cycleBeats(s); if (s && ppq >= 0) { const double q = ppq / be, i = std::floor(q); if (i != hostIdx && !(i == hostIdx - 1 && q - i > .8)) { hostIdx = i; tick(); } cp = (float)(q - i); }
          else { cp += dt * (s ? (float)(B / 60 / be) : p[cRate]) * (1 + (sA - .5f) * p[unc] * .5f * (s ? 0.f : 1.f)); if (cp >= 1) { cp -= std::floor(cp); tick(); } } }
        { const float k = lim(p[cSkew], .02f, .98f), q = cp < k ? .5f * cp / k : .5f + .5f * (cp - k) / (1 - k), m = p[cShape] * 5; const int i = std::min(4, (int)m); cyc = lerp(cycShape(i, q), cycShape(i + 1, q), m - (float)i) * cAmp; }
        if (gateT > 0 && cp > gateT) { gateT = 0; for (auto& x : v) if (x.key < 0) x.gate = 0; }
        { const int s = (int)p[xSync]; xp += dt * (s ? (float)(B / 60 / cycleBeats(s)) : p[xRate]); xp -= std::floor(xp); if (s && ppq >= 0) { const double q = ppq / cycleBeats(s); xp = (float)(q - std::floor(q)); } const float t = p[xFade] * p[xFade] * 6; xf = std::min(1.f, xf + (t > .01f ? dt / t : 1.f)); xl = (xp < .5f ? xp * 4 - 1 : 3 - xp * 4) * xf; }
        float l[16] {}, r[16] {}; const bool poly = p[voices] == 2; float fxm = 0;
        for (int i = 0; i < (poly ? 4 : 1); ++i) voice(v[i], i, l, r, n, dt, fxm);
        for (int i = 0; i < n; ++i) { l[i] *= .62f; r[i] *= .62f; }
        fa.run(l, r, n, (int)p[fxA], p[fxASize], p[fxATone], lim(p[fxAMix] + fxm, 0, 1), B); fb.run(l, r, n, (int)p[fxB], p[fxBSize], p[fxBTone], p[fxBMix], B);
        for (int i = 0; i < n; ++i) { vol += (p[volume] - vol) * .002f; lev += (p[level] - lev) * .004f; const float g = vol * vol * 1.5f * lev; float a = l[i] * g, b = r[i] * g; a = std::fabs(a) < .5f ? a : (a > 0 ? 1.f : -1.f) * (.5f + .49f * soft((std::fabs(a) - .5f) * 2)); b = std::fabs(b) < .5f ? b : (b > 0 ? 1.f : -1.f) * (.5f + .49f * soft((std::fabs(b) - .5f) * 2)); if (!(a == a) || !(b == b)) { a = b = 0; fa.clear(); fb.clear(); for (auto& x : v) x = Voice(); } L[i] = a; R[i] = b; peak = std::max(peak, std::max(std::fabs(a), std::fabs(b))); if (++count % 4 == 0) { scope[scopeW] = (a + b) * .5f; scopeW = (scopeW + 1) & 255; } }
        peak *= 1 - dt * 5;
    }
    static float pblep(float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
    void voice(Voice& x, int idx, float* l, float* r, int n, float dt, float& fxm) {
        x.age += dt; const float sv[Src] = { cyc, xl, x.uncV, x.ev, x.vel, press }; float m[Dst]; for (int d = 0; d < Dst; ++d) { m[d] = 0; for (int s = 0; s < Src; ++s) m[d] += p[matrix + s * Dst + d] * sv[s]; } if (idx == vi || p[voices] != 2) fxm = m[9];
        { const float s = p[eShape]; const bool hold = s > .28f && s < .52f && x.gate && !(p[eLoop] > .5f); const float T = p[eTime] * std::pow(2.f, m[8] * 4); if (!(hold && x.ep > .38f)) x.ep += dt / std::max(.004f, T); else x.ep = .38f; if (x.ep >= 1 && p[eLoop] > .5f && (x.gate || (run && idx == 0))) x.ep -= std::floor(x.ep); x.ev = x.ep < 1 ? blend(envShape, s, x.ep) : 0; }
        const float ve = 1 - p[eVel] * (1 - x.vel); float open = p[gLevel] * (idx == 0 || x.ep < 1 ? 1.f : 0.f) + p[gAmt] * x.ev * ve + m[7]; if (idx && x.ep >= 1) open = 0; if (idx == 0 && p[gLevel] < .001f && x.ep >= 1 && !x.gate) open = 0; open = lim(open, 0, 1);
        if (open <= 0 && x.vac < 1e-4f && std::fabs(x.lp) + std::fabs(x.bp) < 1e-4f) { x.vac = 0; return; }
        if (p[glide] < .005f) x.cur = x.note; else x.cur += (x.note - x.cur) * (1 - std::exp(-dt / (.004f + .5f * p[glide] * p[glide]))); // Tonhoehe
        const auto oct = [](float d) { return (d < 0 ? -d * d : d * d) * 36; }; const float bn = bendV * p[bend] + p[tune], os = 2 * sr, inv = 1.f / (float)(n * 2), hz = 440 * std::pow(2.f, (x.cur + bn + p[oPitch] + p[oFine] * .01f + oct(m[0]) - 69) / 12);
        float mh; if (p[mRange] < .5f) mh = .05f * std::pow(2.f, (p[mPitch] + 36) / 72 * 9.6f + oct(m[1]) / 12) * (p[mTrack] > .5f ? std::pow(2.f, (x.cur - 60) / 12) : 1); else mh = 440 * std::pow(2.f, ((p[mTrack] > .5f ? x.cur + bn + p[oPitch] : 60.f) + p[mPitch] + p[mFine] * .01f + oct(m[1]) - 69) / 12);
        const auto go = [&](Ramp& a, float t) { a.to(t, inv); }; go(x.rf, lim(hz, .1f, os * .2f) / os); go(x.rm, lim(mh, .01f, os * .2f) / os); go(x.rs, lim(p[shape] + m[2], 0, 1)); go(x.rt, lim(p[timbre] + m[3], 0, 1)); go(x.ry, lim(p[sym] + m[4], 0, 1)); { const float f = lim(p[fm] + m[5], 0, 1); go(x.rfm, f * f * 7); } go(x.ram, lim(p[am] + m[6], 0, 1)); go(x.rn, p[noise] * p[noise]); go(x.rmx, p[mMix]);
        const int fo = (int)p[form], mw = (int)p[mWave], md = (int)p[gMode]; const bool low = p[mRange] < .5f; const float up = 1 - std::exp(-1.f / (.0012f * os)), dn = 1.f / ((.004f + .55f * p[gDamp] * p[gDamp]) * os), K = 2 - 1.93f * std::sqrt(p[gRes]), trk = p[gKey] * (x.cur - 60) / 12, pan = p[voices] == 2 ? (idx - 1.5f) * .22f : 0, gl = 1 - std::max(0.f, pan), gr = 1 + std::min(0.f, pan);
        // Der Optokoppler schliesst unten langsamer als oben: das typische Nachklingen
        float cut = 0, amp = 0, G = 0, A1 = 0; for (int i = 0; i < n; ++i) { float y = 0; for (int o = 0; o < 2; ++o) {
            if (open > x.vac) x.vac += (open - x.vac) * up; else x.vac += (open - x.vac) * std::min(.9f, dn * (.35f + 2.2f * x.vac)); if ((i & 3) == 0 && o == 0) { const float c = lim(x.vac, 0, 1); cut = lim(14 * std::pow(2.f, c * 10.3f + trk * std::min(1.f, c * 4)), 8, sr * .46f); G = std::tan(Pi * cut / os); A1 = 1 / (1 + G * (G + K)); amp = md == 2 ? std::min(1.f, c * 25) : c * std::sqrt(c); }
            const float mi = x.rm.next(); x.mph += mi; if (x.mph >= 1) x.mph -= 1; float q; const float t = x.mph; if (mw == 0) q = 2 * t - 1 - (low ? 0 : pblep(t, mi)); else if (mw == 1) { q = t < .5f ? 1.f : -1.f; if (!low) { float t2 = t + .5f; if (t2 >= 1) t2 -= 1; q += pblep(t, mi) - pblep(t2, mi); } } else q = 1 - 4 * std::fabs(t - .5f);
            const float f = x.rf.next() * (1 + x.rfm.next() * q); x.ph += lim(f, -.3f, .3f); x.ph -= std::floor(x.ph); const float h = x.rs.next(); float s = fsin(x.ph); // Sinuskern, stufenlos zu Nadel, Rechteck oder Saege
            if (h > .001f) { if (fo == 0) { const float c = .5f + .5f * s, c4 = c * c * c * c; s = lerp(s, c4 * c4 * 2 - .6f, h); } else if (fo == 1) s = lerp(s, soft(s * (1 + h * 11)) * .8f, std::min(1.f, h * 3)); else { const float b = .5f - .47f * h, w = x.ph < b ? x.ph * .5f / b : .5f + (x.ph - b) * .5f / (1 - b); s = -fsin(w + .25f) * (1 - .1f * h); } }
            const float ti = x.rt.next(), sy = x.ry.next(); if (ti > .001f || sy > .001f) { const float dr = s * (1 + ti * ti * 9 + ti) + sy * 1.2f, fd = -fsin(dr * .25f + .5f); s = lerp(s, fd, std::min(1.f, ti * 5 + sy * 2)); } // Wellenfalter
            const float a = x.ram.next(); s *= 1 - a + a * (low ? .5f + .5f * q : q); const float mx = x.rmx.next(), nz = x.rn.next(); s = s * (1 - mx * .4f) + q * mx * .7f + (nz > 0 ? rng.b() * nz : 0);
            x.dc += (s - x.dc) * .0004f; s -= x.dc; // Gleichanteil weg
            if (md > 0) { const float hp = (s - (K + G) * x.bp - x.lp) * A1, b = G * hp + x.bp, lo = G * b + x.lp; x.bp = soft(G * hp + b); x.lp = lo + G * b; if (std::fabs(x.lp) > 8) x.lp = x.lp > 0 ? 8.f : -8.f; s = lo; }
            s *= amp; x.h[0] += (s - x.h[0]) * .62f; x.h[1] += (x.h[0] - x.h[1]) * .62f; y += x.h[1] * .5f; }
          l[i] += y * gl; r[i] += y * gr; }
        x.lastM = open;
    }
};
}
