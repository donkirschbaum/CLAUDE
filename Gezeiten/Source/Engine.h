// GEZEITEN - Klang-Engine (reines C++, ohne JUCE)
#pragma once
#include "Params.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace gz
{
constexpr float kPi = 3.14159265358979f;
inline float clampf (float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat (float x) { x = clampf (x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
// bis 0.8 linear, danach weich gegen 1
inline float limit (float x) { const float a = std::abs (x); if (a <= 0.8f) return x; const float y = 0.8f + 0.2f * sat ((a - 0.8f) * 5 * 0.5f); return x < 0 ? -y : y; }
inline uint32_t hash (uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ (x >> 16); }
inline float hashBi (uint32_t x) { return (float) (hash (x + 77) & 0xffffff) / 8388608.0f - 1.0f; }

inline float lfoShape (int s, float p, uint32_t cycle)
{
    switch (s)
    {
        case 0: return std::sin (2 * kPi * p);
        case 1: return p < 0.25f ? 4 * p : p < 0.75f ? 2 - 4 * p : 4 * p - 4;
        case 2: return 2 * p - 1;
        case 3: return 1 - 2 * p;
        case 4: return p < 0.5f ? 1.0f : -1.0f;
        case 5: return p < 0.25f ? 1.0f : -1.0f;
        case 6: return p < 0.125f ? 1.0f : -1.0f;
        case 7: return p < 0.75f ? 1.0f : -1.0f;
        case 8: return 2 * std::exp (-5 * p) - 1;
        case 9: return 2 * std::exp (5 * (p - 1)) - 1;
        case 10: return clampf (2.2f * lfoShape (1, p, 0), -1, 1);
        case 11: return 0.65f * std::sin (2 * kPi * p) + 0.55f * std::sin (4 * kPi * p);
        case 12: return 2 * std::max (0.0f, std::sin (2 * kPi * p)) - 1;
        case 13: return std::floor (p * 4) / 1.5f - 1;
        case 14: return hashBi (cycle);
        default: { const float t = p * p * (3 - 2 * p); return hashBi (cycle) * (1 - t) + hashBi (cycle + 1) * t; }
    }
}
inline float lfoWave (int w, float p, uint32_t cycle)
{
    const int s = w & 15, v = w >> 4;
    if (v == 1) return s == 14 ? hashBi (cycle * 4 + (uint32_t) (p * 4)) : std::round (lfoShape (s, std::floor (p * 8) / 8, cycle) * 4) / 4;
    if (v == 2) return lfoShape (s, p < 0.2f ? p * 2.5f : 0.5f + (p - 0.2f) * 0.625f, cycle);
    if (v == 3) return std::sin (lfoShape (s, p, cycle) * kPi * 1.25f);
    return lfoShape (s, p, cycle);
}

struct Adsr
{
    float env = 0; int stage = 0; // 0 aus/Release, 1 Attack, 2 Decay/Sustain
    void on() { stage = 1; }
    void off() { stage = 0; }
    static float co (float t, float dt) { return 1 - std::exp (-dt / std::max (0.0003f, t * 0.35f)); }
    float tick (float a, float d, float s, float r, float dt)
    {
        if (stage == 1) { env += (1.25f - env) * (1 - std::exp (-dt / std::max (0.0003f, a * 0.62f))); if (env >= 1) { env = 1; stage = 2; } }
        else if (stage == 2) env += (s - env) * co (d, dt);
        else env += (0 - env) * co (r, dt);
        return env;
    }
};

// 2x-Halbband (zwei Allpass-Pfade)
struct Half
{
    float x[2][2] {}, y[2][2] {};
    float path (int k, float in)
    {
        static const float c[2][2] = { { 0.07986642623635751f, 0.5453536510711322f }, { 0.28382934487410993f, 0.8344118914807379f } };
        for (int i = 0; i < 2; ++i) { const float o = x[k][i] + c[k][i] * (in - y[k][i]); x[k][i] = in; y[k][i] = o; in = o; }
        return in;
    }
    void up (float in, float& a, float& b) { a = path (0, in); b = path (1, in); }
    float down (float a, float b) { return 0.5f * (path (0, b) + path (1, a)); }
};

// Zwei Multimode-Stufen (Güte) in einer uebergeordneten, gesaettigten Resonanzschleife
struct Coef { float g = 0.05f, k = 1, a = 1, res = 0; int mode = 0; };
struct Filter
{
    float s1[2] {}, s2[2] {};
    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    float run (float in, const Coef& c)
    {
        const float g = c.g, k = c.k, a = c.a, ag = a * g;
        float G[2], S[2]; // Stufe: aus = G * ein + S
        const float gLP = ag * g, gBP = ag;
        for (int i = 0; i < 2; ++i)
        {
            const float sB = a * (s1[i] - g * s2[i]), sL = s2[i] + g * sB;
            switch (c.mode)
            {
                case mLP: G[i] = gLP; S[i] = sL; break;
                case mBP: G[i] = k * gBP; S[i] = k * sB; break;
                case mHP: G[i] = 1 - k * gBP - gLP; S[i] = -k * sB - sL; break;
                default:  G[i] = 1 - k * gBP; S[i] = -k * sB; break;
            }
        }
        float fbG, fbS, amt;
        if (c.mode == mNotch) { fbG = k * gBP; fbS = k * a * (s1[0] - g * s2[0]); amt = -c.res; }
        else
        {
            fbG = G[0] * G[1]; fbS = G[1] * S[0] + S[1];
            amt = c.mode == mBP ? -c.res : c.res * k * k;
        }
        // Schleife ohne Verzoegerung loesen, danach einmal mit der Saettigung nachziehen
        float y = (fbG * in + fbS) / std::max (0.05f, 1 + amt * fbG);
        const float r = std::abs (y) > 1e-4f ? sat (y) / y : 1.0f;
        y = (fbG * in + fbS) / std::max (0.05f, 1 + amt * r * fbG);
        float x = in - amt * sat (y);
        x = 4 * sat (x * 0.25f);
        for (int i = 0; i < 2; ++i)
        {
            const float v1 = a * (s1[i] + g * (x - s2[i])), v2 = s2[i] + g * v1;
            s1[i] = 5 * sat ((2 * v1 - s1[i]) * 0.2f);
            s2[i] = 2 * v2 - s2[i];
            x = c.mode == mLP ? v2 : c.mode == mBP ? k * v1 : c.mode == mHP ? x - k * v1 - v2 : x - k * v1;
        }
        return x;
    }
};

struct Line
{
    std::vector<float> b; int mask = 0, w = 0;
    void size (int n) { int s = 1; while (s < n) s <<= 1; b.assign ((size_t) s, 0.0f); mask = s - 1; w = 0; }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); }
    void push (float x) { w = (w + 1) & mask; b[(size_t) w] = x; }
    float read (float d) const
    {
        d = clampf (d, 1, (float) mask - 2);
        const int i = (int) d; const float f = d - (float) i;
        const float p = b[(size_t) ((w - i + 1) & mask)], q = b[(size_t) ((w - i) & mask)], r = b[(size_t) ((w - i - 1) & mask)], s = b[(size_t) ((w - i - 2) & mask)];
        const float c1 = 0.5f * (r - p), c2 = p - 2.5f * q + 2 * r - 0.5f * s, c3 = 0.5f * (s - p) + 1.5f * (q - r);
        return ((c3 * f + c2) * f + c1) * f + q;
    }
    float at (int d) const { return b[(size_t) ((w - d) & mask)]; }
};

struct Hall
{
    std::array<Line, 8> l; std::array<float, 8> lp {}; std::array<int, 8> len {}; Line pre;
    void prepare (float sr)
    {
        const float ms[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 61.9f, 71.3f, 83.9f };
        for (size_t i = 0; i < 8; ++i) { len[i] = (int) (ms[i] * 0.001f * sr); l[i].size (len[i] + 8); }
        pre.size ((int) (sr * 0.26f)); lp.fill (0);
    }
    void clear() { for (auto& x : l) x.clear(); pre.clear(); lp.fill (0); }
    void run (float inL, float inR, float decay, float bright, float preS, float& oL, float& oR)
    {
        pre.push (inL + inR);
        const float m = pre.read (1 + preS) * 0.25f, sd = (inL - inR) * 0.25f, c = 0.12f + 0.85f * bright;
        float v[8];
        for (size_t i = 0; i < 8; ++i) { lp[i] += (l[i].at (len[i] - 1) - lp[i]) * c; v[i] = lp[i] * decay; }
        oL = v[0] + v[2] - v[4] + v[6]; oR = v[1] - v[3] + v[5] + v[7];
        for (int h = 1; h < 8; h <<= 1) for (int i = 0; i < 8; i += 2 * h) for (int j = i; j < i + h; ++j) { const float p = v[j], q = v[j + h]; v[j] = p + q; v[j + h] = p - q; }
        for (size_t i = 0; i < 8; ++i) l[i].push (v[i] * 0.35355f + ((i & 1) ? m - sd : m + sd));
    }
};

struct Fx
{
    float sr = 48000; Line d[2]; Hall hall; float ph = 0, ph2 = 0, t[2] { 1000, 1000 }, lp[2] {}, hp[2] {}, last[2] {}, ap[2][6] {}, hold[2] {}, holdPh = 0, wob = 0, form[2][3][2] {}; int type = -1; uint32_t rng = 1;
    void prepare (float s) { sr = s; for (auto& x : d) x.size ((int) (s * 2.6f)); hall.prepare (s); type = -1; }
    void clear()
    {
        for (int c = 0; c < 2; ++c) { d[c].clear(); lp[c] = hp[c] = last[c] = hold[c] = 0; for (auto& x : ap[c]) x = 0; for (auto& x : form[c]) x[0] = x[1] = 0; }
        hall.clear(); ph = ph2 = holdPh = wob = 0;
    }
    static float tri (float p) { return p < 0.5f ? 4 * p - 1 : 3 - 4 * p; }
    float hz (float p) const { return 0.05f * std::pow (160.0f, p); }
    float shift (const Line& ln, float phase, float win) const
    {
        const float q = phase >= 0.5f ? phase - 0.5f : phase + 0.5f;
        const float g = std::sin (kPi * phase); // zwei Lesekoepfe, leistungsgleich
        return ln.read (2 + phase * win) * g * g + ln.read (2 + q * win) * (1 - g * g);
    }
    struct In { int type; float a, b, c, fb, beat; bool sync; float o1, tone, hz; };
    void run (float l, float r, const In& p, float& oL, float& oR)
    {
        if (p.type != type) { clear(); type = p.type; }
        const float in[2] = { l, r }; float o[2] = { 0, 0 };
        const float fb = p.fb * 0.97f;
        auto adv = [&] (float& x, float f) { x += f / sr; x -= std::floor (x); };
        auto damp = [&] (int c, float x, float tone) { lp[c] += (x - lp[c]) * tone; hp[c] += (lp[c] - hp[c]) * 0.003f; return lp[c] - hp[c]; };
        auto times = [&] (float ratioR) { const float tgt[2] = { p.o1, std::min (p.o1 * ratioR, sr * 2.4f) }; for (int c = 0; c < 2; ++c) t[c] += (tgt[c] - t[c]) * 0.0004f; };
        switch (p.type)
        {
            case 0: // Stereo-Delay
                times (1 + (p.b - 0.5f) * 0.5f);
                for (int c = 0; c < 2; ++c) { o[c] = d[c].read (t[c]); d[c].push (sat (in[c] + damp (c, o[c], p.tone) * fb)); }
                break;
            case 1: // Ping-Pong
            {
                times (1);
                const float a = d[0].read (t[0]), b = d[1].read (t[1]), m = 0.5f * (l + r);
                d[0].push (sat (m + damp (0, b, p.tone) * fb)); d[1].push (sat (damp (1, a, p.tone)));
                const float w = 0.5f + 0.5f * p.b; o[0] = a * w + b * (1 - w); o[1] = b * w + a * (1 - w);
                break;
            }
            case 2: // Delay + Hall
            {
                times (1);
                for (int c = 0; c < 2; ++c) { o[c] = d[c].read (t[c]); d[c].push (sat (in[c] + damp (c, o[c], p.tone) * fb)); }
                float hL, hR; hall.run (in[0] * 0.4f + o[0], in[1] * 0.4f + o[1], 0.86f, 0.5f, 0, hL, hR);
                o[0] += (hL * 1.6f - o[0] * 0.5f) * p.b; o[1] += (hR * 1.6f - o[1] * 0.5f) * p.b;
                break;
            }
            case 3: // Hall
                hall.run (l + last[0] * fb * 0.25f, r + last[1] * fb * 0.25f, 0.6f + 0.385f * std::sqrt (p.a), p.b, p.c * 0.25f * sr, o[0], o[1]);
                o[0] *= 0.9f; o[1] *= 0.9f; last[0] = sat (o[0]); last[1] = sat (o[1]);
                break;
            case 4: case 5: // Chorus, Chorus + Hall
            {
                adv (ph, p.sync ? p.hz : hz (p.a) * 0.6f);
                for (int c = 0; c < 2; ++c)
                {
                    const float w = p.type == 4 ? p.c : 0.8f; float q = ph + 0.25f * w * (float) c;
                    float y = 0;
                    for (int v = 0; v < 3; ++v) { q -= std::floor (q); y += d[c].read (sr * (0.009f + 0.004f * (float) v + 0.0055f * p.b * std::sin (2 * kPi * q))); q += 0.3333f; }
                    o[c] = y * 0.5f; d[c].push (sat (in[c] + o[c] * fb * 0.6f));
                }
                if (p.type == 5) { float hL, hR; hall.run (o[0], o[1], 0.9f, 0.45f, 0, hL, hR); o[0] += (hL * 1.7f - o[0] * 0.4f) * p.c; o[1] += (hR * 1.7f - o[1] * 0.4f) * p.c; }
                break;
            }
            case 6: // Flanger
                adv (ph, p.sync ? p.hz : hz (p.a) * 0.3f);
                for (int c = 0; c < 2; ++c)
                {
                    float q = ph + 0.2f * (float) c; q -= std::floor (q);
                    const float ms = 0.25f + p.c * 6 + p.b * 5 * (0.5f + 0.5f * tri (q));
                    const float y = d[c].read (ms * 0.001f * sr); d[c].push (sat (in[c] + y * fb)); o[c] = 0.7f * (in[c] + y);
                }
                break;
            case 7: // Phaser
                adv (ph, p.sync ? p.hz : hz (p.a) * 0.4f);
                for (int c = 0; c < 2; ++c)
                {
                    float q = ph + 0.2f * (float) c; q -= std::floor (q);
                    const float f = 120 * std::pow (2.0f, p.c * 5 + p.b * 2.2f * tri (q)), k = std::tan (kPi * std::min (f, sr * 0.4f) / sr), co = (k - 1) / (k + 1);
                    float x = sat (in[c] + last[c] * fb * 0.9f); const float x0 = x;
                    for (auto& z : ap[c]) { const float y = co * x + z; z = x - co * y; x = y; }
                    last[c] = x; o[c] = 0.7f * (x0 + x);
                }
                break;
            case 8: // Tremolo + Delay
            {
                times (1); adv (ph, p.sync ? p.hz : 0.3f * std::pow (60.0f, p.c));
                for (int c = 0; c < 2; ++c)
                {
                    float q = ph + 0.5f * (float) c; q -= std::floor (q);
                    const float y = (in[c] + d[c].read (t[c]) * 0.8f) * (1 - p.b * (0.5f + 0.5f * std::sin (2 * kPi * q)));
                    d[c].push (sat (in[c] + damp (c, d[c].read (t[c]), 0.4f) * fb)); o[c] = y;
                }
                break;
            }
            case 9: case 10: // Tonhoehe, Tonhoehen-Echo
            {
                const float semi = p.type == 9 ? std::round ((p.a - 0.5f) * 48) + (p.b - 0.5f) : std::round ((p.b - 0.5f) * 48);
                const float ratio = std::pow (2.0f, semi / 12), win = sr * (p.type == 9 ? 0.012f + 0.1f * p.c : 0.06f);
                adv (ph, (1 - ratio) * sr / win);
                if (p.type == 9)
                    for (int c = 0; c < 2; ++c) { o[c] = shift (d[c], ph, win); d[c].push (sat (in[c] + o[c] * fb)); }
                else
                {
                    times (1);
                    const float q = ph >= 0.5f ? ph - 0.5f : ph + 0.5f, g = std::sin (kPi * ph), g2 = g * g;
                    for (int c = 0; c < 2; ++c)
                    {
                        o[c] = d[c].read (t[c] + ph * win) * g2 + d[c].read (t[c] + q * win) * (1 - g2);
                        d[c].push (sat (in[c] + damp (c, o[c], p.tone) * fb));
                    }
                }
                break;
            }
            case 11: // Wellenleiter
                for (int c = 0; c < 2; ++c)
                {
                    const float n = 24 + std::round (p.a * 60) + (c ? p.c * 12 : 0), len = sr / (440 * std::pow (2.0f, (n - 69) / 12));
                    t[c] += (len - t[c]) * 0.002f;
                    const float y = d[c].read (std::max (2.0f, t[c] - 1)); lp[c] += (y - lp[c]) * (0.15f + 0.84f * p.b);
                    d[c].push (sat (in[c] * 0.5f + lp[c] * (0.8f + 0.199f * p.fb))); o[c] = y;
                }
                break;
            case 12: // Bitcrusher
            {
                holdPh += std::pow (2.0f, -6 * (1 - p.b)); const bool take = holdPh >= 1; if (take) holdPh -= std::floor (holdPh);
                const float st = std::pow (2.0f, 1 + p.a * 11), tone = 0.05f + 0.95f * p.c * p.c;
                for (int c = 0; c < 2; ++c)
                {
                    if (take) hold[c] = std::round (sat (in[c] + last[c] * fb * 0.8f) * st) / st;
                    lp[c] += (hold[c] - lp[c]) * tone; last[c] = lp[c]; o[c] = lp[c];
                }
                break;
            }
            case 13: // Bandschlupf
                adv (ph, p.sync ? p.hz : hz (p.a)); adv (ph2, (p.sync ? p.hz : hz (p.a)) * 0.37f);
                rng = rng * 1664525u + 1013904223u; wob += ((float) (rng >> 8) / 8388608.0f - 1 - wob) * 0.0008f;
                for (int c = 0; c < 2; ++c)
                {
                    const float m = 1 + 0.6f * std::sin (2 * kPi * ph) + 0.35f * std::sin (2 * kPi * ph2 + (float) c * 0.4f) + wob * 9;
                    const float y = d[c].read (sr * (0.002f + 0.012f * p.b * p.b * clampf (m, 0, 3)));
                    const float dr = 1 + 7 * p.c; d[c].push (sat (in[c] + last[c] * fb * 0.8f));
                    lp[c] += (sat (y * dr) / std::sqrt (dr) - lp[c]) * (0.9f - 0.6f * p.c); last[c] = lp[c]; o[c] = lp[c];
                }
                break;
            default: // Vokalfilter
            {
                static const float F[5][3] = { { 800, 1150, 2900 }, { 400, 1700, 2600 }, { 300, 2200, 3000 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
                adv (ph, p.sync ? p.hz : hz (p.b));
                const float v = clampf (p.a * 4 + (p.b > 0.02f ? 1.6f * std::sin (2 * kPi * ph) : 0), 0, 3.999f);
                const int i = (int) v; const float fr = v - (float) i, k = 0.3f - 0.26f * p.c;
                for (int c = 0; c < 2; ++c)
                {
                    const float x = in[c] + last[c] * fb * 0.5f; float y = 0;
                    for (int n = 0; n < 3; ++n)
                    {
                        const float g = std::tan (kPi * std::min (sr * 0.4f, F[i][n] + (F[i + 1][n] - F[i][n]) * fr) / sr), a = 1 / (1 + g * (g + k));
                        auto& z = form[c][n]; const float b = a * (z[0] + g * (x - z[1])), low = z[1] + g * b;
                        z[0] = 2 * b - z[0]; z[1] = 2 * low - z[1]; y += k * b * (n == 0 ? 1.0f : n == 1 ? 0.8f : 0.5f);
                    }
                    o[c] = y * 2.6f; last[c] = sat (o[c]);
                }
            }
        }
        oL = o[0]; oR = o[1];
    }
};

struct Pattern
{
    std::array<std::array<std::atomic<float>, kSteps>, kLanes> v; // Lanes -1..1, Gate 0/1
    Pattern() { clear(); }
    void clear() { for (int l = 0; l < kLanes; ++l) clearLane (l); }
    void clearLane (int l) { for (auto& x : v[(size_t) l]) x = 0.0f; }
};

class Engine
{
public:
    std::array<float, kNumParams> p {};
    std::array<Pattern, kPatterns> pat;
    // fuer die Anzeige
    std::atomic<int> step { -1 };
    std::atomic<float> liveCut[2], liveQ[2], liveRes[2], level[2];
    std::atomic<bool> rec { false }, padHeld { false }, hostPlaying { false };
    std::atomic<float> hostBpm { 120 };

    Engine() { for (size_t i = 0; i < kNumParams; ++i) p[i] = params()[i].def; for (int i = 0; i < 2; ++i) { liveCut[i] = 1200; liveQ[i] = 0.2f; liveRes[i] = 0.3f; level[i] = 0; } }

    void prepare (double rate)
    {
        sr = (float) rate; fx.prepare (sr); reset();
    }
    void reset()
    {
        for (auto& f : flt) for (auto& c : f) c.reset();
        up[0] = up[1] = down[0] = down[1] = dryUp[0] = dryUp[1] = dryDown[0] = dryDown[1] = Half();
        fx.clear(); follow = 0; loopL = loopR = 0; beat = 0; ctl = 0; lastStep = -1; envF = envV = Adsr(); notes = 0; dcx[0] = dcx[1] = dcy[0] = dcy[1] = 0;
        std::fill (std::begin (held), std::end (held), false);
        first = true;
    }
    void noteOn (int n)  { if (n < 0 || n > 127) return; if (! held[n]) { held[n] = true; ++notes; } note = (float) n; if ((int) p[pTrig] != 1) { envF.on(); envV.on(); } }
    void noteOff (int n)
    {
        if (n < 0 || n > 127 || ! held[n]) return;
        held[n] = false; --notes;
        if (notes > 0) { for (int i = 127; i >= 0; --i) if (held[i]) { note = (float) i; break; } }
        else if ((int) p[pTrig] != 1) { envF.off(); envV.off(); }
    }
    void allOff() { std::fill (std::begin (held), std::end (held), false); notes = 0; envF.off(); envV.off(); }

    void process (float* L, float* R, int n, double bpm, double ppq) { process (L, R, n, bpm, ppq, ppq >= 0, ppq >= 0); }
    // havePos: ppq ist gueltig (darf im Vorzaehler negativ sein). Steht der Host, laeuft die Uhr fuer die LFOs im Host-Tempo weiter.
    void process (float* L, float* R, int n, double bpm, double ppq, bool havePos, bool host)
    {
        if (havePos && host) beat = ppq;
        bpm = std::min (999.0, std::max (20.0, bpm));
        const double inc = bpm / 60.0 / sr;
        float pk[2] = { 0, 0 };
        for (int i = 0; i < n; ++i, beat += inc)
        {
            if (ctl == 0) control ((float) bpm, host);
            ctl = (ctl + 1) & 15;
            sample (L[i], R[i]);
            pk[0] = std::max (pk[0], std::abs (L[i])); pk[1] = std::max (pk[1], std::abs (R[i]));
        }
        for (int c = 0; c < 2; ++c) level[c] = std::max (pk[c], level[c].load() * std::exp (-(float) n / (sr * 0.25f)));
    }

    int stepAt (double b, float& frac) const
    {
        const double len = rateBeats ((int) p[pRate]), sw = p[pSwing] * 0.5;
        const double pos = b / len, pair = std::floor (pos * 0.5) * 2, in = pos - pair;
        const bool second = in >= 1 + sw;
        frac = (float) (second ? (in - 1 - sw) / (1 - sw) : in / (1 + sw));
        const double count = (int) p[pSteps] + 1, idx = pair + (second ? 1 : 0);
        return (int) (idx - std::floor (idx / count) * count);
    }

private:
    float sr = 48000; double beat = 0; int ctl = 0, lastStep = -1, notes = 0; bool held[128] {}, first = true, gate = false;
    float note = 60, follow = 0, loopL = 0, loopR = 0, lfoPh[2] {}, lane[kLanes] {}; uint32_t lfoCy[2] {}, rng = 22222;
    float metPh[6] {}, dcx[2] {}, dcy[2] {};
    Adsr envF, envV; Filter flt[2][2]; Coef co[2]; float tg[2] {}, tk[2] {}, tr[2] {};
    Half up[2], down[2], dryUp[2], dryDown[2]; Fx fx; Fx::In fi {};
    float gIn = 1, gOut = 1, gVca = 1, gMix = 1, gFx = 0, gLoop = 0, gNoise = 0, gSat = 1, tIn = 1, tOut = 1, tVca = 1, tMix = 1, tFx = 0, tLoop = 0, tNoise = 0, tSat = 1, folA = 0, folR = 0;

    float padMod (int target) const { return ((int) p[pPadXTo] == target ? 2 * p[pPadX] - 1 : 0) + ((int) p[pPadYTo] == target ? 2 * p[pPadY] - 1 : 0); }

    void record (int s, float v, int to)
    {
        auto& P = pat[(size_t) clampf (p[pPattern], 0, kPatterns - 1)].v;
        v = 2 * v - 1; const auto i = (size_t) s;
        if (to == 1 || to == 2 || to == 4) P[lCutA][i] = v;
        if (to == 1 || to == 3) P[lCutB][i] = v;
        if (to == 4) P[lCutB][i] = -v;
        if (to == 5) { P[lQA][i] = v; P[lQB][i] = v; }
        if (to == 6) { P[lResA][i] = v; P[lResB][i] = v; }
    }

    void control (float bpm, bool host)
    {
        const float dt = 16 / sr;
        const int run = (int) p[pRun]; const bool playing = run == 1 || (run == 2 && host);
        const int trig = (int) p[pTrig];
        float target[kLanes] {};
        if (playing)
        {
            float frac; const int s = stepAt (beat, frac);
            auto& P = pat[(size_t) clampf (p[pPattern], 0, kPatterns - 1)].v;
            if (rec && padHeld) { record (s, p[pPadX], (int) p[pPadXTo]); record (s, p[pPadY], (int) p[pPadYTo]); }
            for (int l = 0; l < kLanes; ++l) target[l] = P[(size_t) l][(size_t) s].load();
            if (trig != 0)
            {
                if (s != lastStep) { if (target[lGate] > 0.5f) { envF.on(); envV.on(); gate = true; } }
                if (gate && (target[lGate] <= 0.5f || frac > 0.6f)) { gate = false; if (trig == 1 || notes == 0) { envF.off(); envV.off(); } }
            }
            lastStep = s; step = s;
        }
        else { step = -1; lastStep = -1; if (gate) { gate = false; if (notes == 0) { envF.off(); envV.off(); } } }

        const float gl = p[pGlide] * p[pGlide] * rateBeats ((int) p[pRate]) * 60 / bpm * 1.2f + 0.0008f, gc = 1 - std::exp (-dt / gl);
        for (int l = 0; l < kLanes; ++l) lane[l] += (target[l] - lane[l]) * gc;

        const float eF = envF.tick (p[pFA], p[pFD], p[pFS], p[pFR], dt), eV = envV.tick (p[pVA], p[pVD], p[pVS], p[pVR], dt);
        const float lfoPad = 1 + padMod (7), fol = clampf (follow * 1.4f, 0, 1);
        for (int f = 0; f < 2; ++f)
        {
            auto v = [&] (int k) { return p[(size_t) fp (f, k)]; };
            const int sy = (int) v (fLfoSync);
            if (sy > 0) { const double c = beat / divBeats (sy - 1), fl = std::floor (c); lfoPh[f] = (float) (c - fl); lfoCy[f] = (uint32_t) (int64_t) fl; }
            else { lfoPh[f] += v (fLfoRate) * dt; if (lfoPh[f] >= 1) { lfoPh[f] -= std::floor (lfoPh[f]); ++lfoCy[f]; } }
            const float lfo = lfoWave ((int) v (fLfoWave), std::min (lfoPh[f], 0.99999f), lfoCy[f] + (sy > 0 ? 0u : (uint32_t) f * 9176u));
            float oct = lfo * v (fLfoAmt) * 4 * lfoPad + eF * v (fEnvAmt) * 7 + fol * v (fFolAmt) * 7 + lane[f ? lCutB : lCutA] * v (fSeqCut) * 5
                      + p[pKeyTrack] * (note - 60) / 12 + 4 * (padMod (1) + padMod (f ? 3 : 2) + (f ? -1.0f : 1.0f) * padMod (4));
            const float cut = clampf (v (fCut) * std::pow (2.0f, oct), 16, std::min (20000.0f, sr * 0.47f));
            const float q = clampf (v (fQ) + lane[f ? lQB : lQA] * v (fSeqQ) + padMod (5) * 0.6f, 0, 1);
            const float res = clampf (v (fRes) + lane[f ? lResB : lResA] * v (fSeqRes) + padMod (6) * 0.6f, 0, 1);
            liveCut[f] = cut; liveQ[f] = q; liveRes[f] = res;
            tg[f] = std::tan (kPi * cut / (2 * sr)); tk[f] = damping (q); tr[f] = resGain (res);
            co[f].mode = (int) v (fMode);
        }
        auto db = [] (float x) { return std::pow (10.0f, x / 20); };
        tIn = db (p[pDrive]); tOut = db (p[pOut]); tVca = 1 - p[pVcaAmt] + p[pVcaAmt] * eV; tMix = p[pMix];
        tFx = clampf (p[pFxMix] + padMod (8), 0, 1); tLoop = clampf (p[pLoop] + padMod (9), 0, 1) * 1.1f; tNoise = p[pNoise] * p[pNoise] * 0.8f; tSat = 1 + p[pVcaDrive] * p[pVcaDrive] * 12;
        folA = 1 - std::exp (-1 / (sr * p[pFolAtk])); folR = 1 - std::exp (-1 / (sr * p[pFolRel]));
        fi.type = (int) p[pFxType]; fi.a = p[pFx1]; fi.b = p[pFx2]; fi.c = p[pFx3]; fi.fb = p[pFxFb];
        fi.sync = p[pFxSync] > 0.5f;
        if (const int rk = fxInfo (fi.type).rate; rk >= 0 && fi.sync)
        {
            const float len = modBeats (p[(size_t) (pFx1 + rk)]); fi.hz = bpm / 60 / len;
            const double c = beat / len; if (fx.type == fi.type) fx.ph = (float) (c - std::floor (c)); // Phase haengt fest an der Songposition
        }
        const float sec = p[pFxSync] > 0.5f ? delayBeats (p[pFx1]) * 60 / bpm : 0.002f * std::pow (750.0f, p[pFx1]);
        fi.o1 = clampf (sec * sr, 8, sr * 2.4f);
        fi.tone = clampf ((1 - std::exp (-2 * kPi * 400 * std::pow (40.0f, p[pFx3]) / sr)), 0, 1);
        if (first)
        {
            first = false; gIn = tIn; gOut = tOut; gVca = tVca; gMix = tMix; gFx = tFx; gLoop = tLoop; gNoise = tNoise; gSat = tSat; fx.t[0] = fx.t[1] = fi.o1;
            for (int f = 0; f < 2; ++f) { co[f].g = tg[f]; co[f].k = tk[f]; co[f].res = tr[f]; }
        }
        if (! std::isfinite (loopL + loopR + flt[0][0].s2[0] + flt[0][1].s2[1] + flt[1][0].s2[0] + flt[1][1].s2[1])) { for (auto& f : flt) for (auto& c : f) c.reset(); fx.clear(); loopL = loopR = 0; }
    }

public:
    static float damping (float q) { return 1 / (0.55f * std::pow (9.0f, q)); }
    static float resGain (float r) { return r * (0.6f + 0.55f * r); } // ab ca. 90 % Selbstschwingung

private:
    void sample (float& L, float& R)
    {
        const float s1 = 0.012f;
        auto sm = [] (float& x, float t, float c) { x += (t - x) * c; };
        sm (gIn, tIn, s1); sm (gOut, tOut, s1); sm (gVca, tVca, 0.04f); sm (gMix, tMix, s1); sm (gFx, tFx, s1); sm (gLoop, tLoop, s1); sm (gNoise, tNoise, s1); sm (gSat, tSat, s1);
        const float dL = L, dR = R;
        const float pk = std::max (std::abs (L), std::abs (R)); follow += (pk - follow) * (pk > follow ? folA : folR);

        // Rauschquelle: weiss bis metallisch
        rng = rng * 1664525u + 1013904223u; const float w = (float) (int32_t) rng / 2147483648.0f;
        float nz = w;
        if (gNoise > 1e-5f && p[pMetal] > 0.001f)
        {
            static const float mf[6] = { 3171, 4153, 4801, 5583, 6829, 8237 }; float m = 0;
            for (int i = 0; i < 6; ++i) { metPh[i] += mf[i] / sr; metPh[i] -= std::floor (metPh[i]); m += metPh[i] < 0.5f ? 0.24f : -0.24f; }
            nz = w + (m * (0.7f + 0.3f * w) - w) * p[pMetal];
        }
        float x[2] = { L * gIn + nz * gNoise + w * 2e-6f, R * gIn + nz * gNoise - w * 2e-6f };
        const bool pre = p[pFxPos] < 0.5f;
        const bool useFx = gFx > 1e-4f;
        if (pre && useFx) { float a, b; fx.run (x[0], x[1], fi, a, b); mixFx (x[0], x[1], a, b); }

        const int route = (int) p[pRoute];
        // Rueckkopplung vom Ausgang (inkl. Effekt) in den Filtereingang
        const float lg = gLoop * (route == rFeedback || route == rParFeedback ? 1.0f : 0.72f);
        x[0] = x[0] + loopL * lg; x[1] = x[1] + loopR * lg;

        float o[2][2], u[2][2];
        up[0].up (x[0], u[0][0], u[0][1]); up[1].up (x[1], u[1][0], u[1][1]);
        for (int k = 0; k < 2; ++k)
        {
            for (int f = 0; f < 2; ++f)
            {
                auto& c = co[f]; sm (c.g, tg[f], 0.06f); sm (c.k, tk[f], 0.03f); sm (c.res, tr[f], 0.03f);
                c.a = 1 / (1 + c.g * (c.g + c.k));
            }
            const float a = u[0][k], b = u[1][k];
            float l, r;
            switch (route)
            {
                case rStereo: l = flt[0][0].run (a, co[0]); r = flt[1][1].run (b, co[1]); break;
                case rSerial: case rFeedback: l = flt[1][0].run (flt[0][0].run (a, co[0]), co[1]); r = flt[1][1].run (flt[0][1].run (b, co[0]), co[1]); break;
                default: l = 0.7f * (flt[0][0].run (a, co[0]) + flt[1][0].run (a, co[1])); r = 0.7f * (flt[0][1].run (b, co[0]) + flt[1][1].run (b, co[1])); break;
            }
            const float n = gVca / std::sqrt (gSat);
            o[0][k] = 1.5f * sat (l * gSat / 1.5f) * n; o[1][k] = 1.5f * sat (r * gSat / 1.5f) * n;
        }
        float y[2] = { down[0].down (o[0][0], o[0][1]), down[1].down (o[1][0], o[1][1]) };
        if (! pre && useFx) { float a, b; fx.run (y[0], y[1], fi, a, b); mixFx (y[0], y[1], a, b); }
        for (int c = 0; c < 2; ++c) { const float z = y[c] - dcx[c] + 0.9993f * dcy[c]; dcx[c] = y[c]; dcy[c] = z; y[c] = z; }
        // in den Rueckkopplungsarten gekreuzt und invertiert, damit es atmet statt zu droehnen
        if (route == rFeedback || route == rParFeedback) { loopL = -sat (y[1]); loopR = -sat (y[0]); }
        else { loopL = sat (y[0]); loopR = sat (y[1]); }

        float a, b;
        dryUp[0].up (dL, a, b); const float d0 = dryDown[0].down (a, b);
        dryUp[1].up (dR, a, b); const float d1 = dryDown[1].down (a, b);
        L = limit ((d0 + (y[0] - d0) * gMix) * gOut); R = limit ((d1 + (y[1] - d1) * gMix) * gOut);
    }
    void mixFx (float& l, float& r, float a, float b) const
    {
        const float dry = std::min (1.0f, 2 * (1 - gFx)), wet = std::min (1.0f, 2 * gFx);
        l = l * dry + a * wet; r = r * dry + b * wet;
    }
};
} // namespace gz
