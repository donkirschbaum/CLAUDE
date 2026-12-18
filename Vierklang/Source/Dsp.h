// VIERKLANG – DSP-Bausteine (ohne JUCE)
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vk {

constexpr float PI = 3.14159265358979f, TAU = 6.28318530717959f;
inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float softclip(float x) { x = clampf(x, -3.f, 3.f); return x * (27.f + x * x) / (27.f + 9.f * x * x); }
inline float semis(float s) { return std::exp2(s / 12.f); }
// Sinus über Phase 0..1 (Polynom, ausreichend sauber für FM)
inline float sinp(float p)
{
    p -= 0.25f; p -= std::floor(p);
    float x = p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;     // Dreieck -1..1 (= -cos-Form)
    const float x2 = x * x;
    return -x * (1.5707963f - x2 * (0.6459641f - x2 * (0.0796926f - x2 * 0.0046818f)));
}
struct Rng {
    uint32_t s = 22222;
    uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float)(u() >> 8) / 16777216.f; }
    float bi()  { return uni() * 2.f - 1.f; }
};

// ---------------------------------------------------------------- Oszillator
// Alle Sprünge (Wellenform, Hard-Sync) werden mit einem 2-Sample-BLEP geglättet.
struct Vco {
    float ph = 0, next = 0; float wrapFrac = -1;            // Zeit seit Phasenüberlauf (in Samples) oder -1
    static float tri(float p) { return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p; }
    static float value(int w, float p, float s)
    {
        if (w == 0) return p < 0.5f - 0.47f * s ? 1.f : -1.f;
        if (w == 1) {                                        // Dreieck mit Wellenfaltung
            const float x = tri(p) * (1.f + 4.f * s);
            return std::sin(x * PI * 0.5f) * s + tri(p) * (1.f - s);
        }
        float q = p + 0.5f; if (q >= 1.f) q -= 1.f;          // Säge + versetzte Säge -> Oktave
        return ((2.f * p - 1.f) + s * (2.f * q - 1.f)) / (1.f + 0.45f * s);
    }
    static float blepA(float t) { return 0.5f * t * t; }
    static float blepB(float t) { t = 1.f - t; return -0.5f * t * t; }

    // syncFrac >= 0: Hard-Sync, Wert = Zeit seit dem Sync-Ereignis in Samples
    float tick(int w, float dt, float s, float syncFrac = -1.f)
    {
        dt = clampf(dt, 0.f, 0.45f);
        float out = next; next = 0;
        wrapFrac = -1;
        const float before = ph;
        auto jump = [&](float h, float t) { out += h * blepA(t); next += h * blepB(t); };
        auto segment = [&](float from, float len, float tEnd) {   // Phase läuft len weiter, Ende liegt tEnd Samples zurück
            float to = from + len;
            auto edge = [&](float pos, float h) {
                if (from < pos && to >= pos) jump(h, clampf(tEnd + (to - pos) / dt, 0.f, 1.f));
            };
            if (w == 0) { const float pw = 0.5f - 0.47f * s; edge(pw, -2.f); edge(1.f, 2.f); edge(1.f + pw, -2.f); }
            if (w == 2) { const float k = 1.f / (1.f + 0.45f * s); edge(0.5f, -2.f * s * k); edge(1.f, -2.f * k); edge(1.5f, -2.f * s * k); }
            if (to >= 1.f) { wrapFrac = dt > 0 ? tEnd + (to - 1.f) / dt : 0; to -= 1.f; }
            return to;
        };
        if (dt <= 0) { next += value(w, ph, s); return out; }
        if (syncFrac >= 0) {
            const float p1 = segment(before, dt * (1.f - syncFrac), syncFrac);
            jump(value(w, 0.f, s) - value(w, p1, s), syncFrac);
            ph = segment(0.f, dt * syncFrac, 0.f);
        } else ph = segment(before, dt, 0.f);
        next += value(w, ph, s);
        return out;
    }
};

// ---------------------------------------------------------------- Filter: 2-Pol, nichtlinear, selbstschwingend. Typ 0 LP, 1 BP, 2 HP, 3 Notch
struct Filter {
    float s1 = 0, s2 = 0, bp = 0;
    float tick(float x, float g, float res, float drive, int type = 0)
    {
        if (drive > 0) { const float k = 1.f + 5.f * drive; x = softclip(x * k) * (1.f + 0.25f * drive) / std::sqrt(k); }
        const float k = 2.f - 2.06f * res;
        const float a1 = 1.f / (1.f + g * (g + k));
        const float v3 = x - s2;
        const float v1 = a1 * (s1 + g * v3);
        const float v2 = s2 + g * v1;
        s1 = 1.6f * softclip((2.f * v1 - s1) / 1.6f);        // Sättigung im Resonanzpfad
        s2 = 2.f * v2 - s2;
        s2 = clampf(s2, -6.f, 6.f);
        switch (type) {
            case 1: return v1 * (0.8f + 0.5f * std::max(0.f, k));
            case 2: return (x - k * v1 - v2) * (1.f + 0.2f * res);
            case 3: return x - std::max(0.f, k) * v1;
            default: return v2 * (1.f + 0.5f * res);
        }
    }
};
struct OnePole { float z = 0; float lp(float x, float a) { z += a * (x - z); return z; } float hp(float x, float a) { return x - lp(x, a); } };

// Halbband-Dezimator (2x -> 1x), 31 Taps
struct Decim {
    float h[31] {}; float buf[64] {}; int w = 0;
    Decim() {
        float sum = 0;
        for (int i = 0; i < 31; ++i) {
            const int n = i - 15;
            const float s = n == 0 ? 0.5f : std::sin(PI * 0.5f * (float)n) / (PI * (float)n);
            const float win = 0.42f - 0.5f * std::cos(TAU * (float)(i + 1) / 32.f) + 0.08f * std::cos(2 * TAU * (float)(i + 1) / 32.f);
            h[i] = s * win; sum += h[i];
        }
        for (auto& v : h) v /= sum;
    }
    void push(float x) { w = (w + 1) & 31; buf[w] = buf[w + 32] = x; }
    float out() const { float y = 0; const float* b = buf + w + 1; for (int i = 0; i < 31; ++i) y += h[i] * b[i + 1]; return y; }
};

// ---------------------------------------------------------------- Hüllkurve
struct Adsr {
    enum St { Idle, A, D, R } st = Idle;
    float v = 0;
    void on(bool retrig) { if (retrig || st == Idle || st == R) st = A; }
    void off() { if (st != Idle) st = R; }
    static float coef(float sec, float sr) { return 1.f - std::exp(-1.f / std::max(1.f, sec * sr)); }
    float tick(float ca, float cd, float s, float cr)
    {
        switch (st) {
            case A: v += ca * (1.3f - v); if (v >= 1.f) { v = 1.f; st = D; } break;
            case D: v += cd * (s - v); break;
            case R: v += cr * (-0.001f - v); if (v <= 0.f) { v = 0; st = Idle; } break;
            default: break;
        }
        return v;
    }
};
inline float envTime(float x, float maxS) { return 0.0006f * std::pow(maxS / 0.0006f, x); }

// ---------------------------------------------------------------- Delayline
struct Line {
    std::vector<float> b; int m = 0, w = 0;
    void init(int n) { int s = 1; while (s < n + 4) s <<= 1; b.assign((size_t)s, 0.f); m = s - 1; w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    void push(float x) { w = (w + 1) & m; b[(size_t)w] = x; }
    float at(int d) const { return b[(size_t)((w - d) & m)]; }
    float read(float d) const { const int i = (int)d; const float f = d - (float)i; return lerp(at(i), at(i + 1), f); }
};

// ---------------------------------------------------------------- Effekte
struct ModFx {
    float sr = 48000; Line l, r; float ph = 0, fbL = 0, fbR = 0; float apL[12] {}, apR[12] {};
    void init(float s) { sr = s; l.init((int)(s * 0.06f)); r.init((int)(s * 0.06f)); }
    void clear() { l.clear(); r.clear(); fbL = fbR = 0; for (int i = 0; i < 12; ++i) apL[i] = apR[i] = 0; }
    void tick(float& L, float& R, int type, int sub, float rate, float depth)
    {
        static const float spd[8]  = {1, 0.6f, 0.5f, 1, 3, 0.8f, 2.2f, 0.7f};
        static const float dep[8]  = {1, 0.5f, 1.8f, 1, 0.6f, 1, 1.2f, 1.1f};
        static const float fbk[8]  = {0, 0, 0.1f, 0, 0, 0.6f, 0, 0.25f};
        const float hz = 0.05f * std::pow(160.f, rate) * spd[sub];
        ph += hz / sr; if (ph >= 1) ph -= 1;
        const bool mono = sub == 3, vib = sub == 6, tri3 = sub == 7;
        const float offs = mono ? 0.f : 0.25f;
        const float ms = sr * 0.001f;
        if (type == 0 || type == 1) {
            l.push(L + fbL * fbk[sub]); r.push(R + fbR * fbk[sub]);
            const int taps = type == 1 || tri3 ? 3 : 1;
            const float base = (type == 1 ? 9.f : 7.f) * ms, amt = (type == 1 ? 3.2f : 3.f) * dep[sub] * ms * depth;
            float wl = 0, wr = 0;
            for (int t = 0; t < taps; ++t) {
                const float p = ph + (float)t / 3.f;
                float ml = sinp(p), mr = sinp(p + offs);
                if (type == 1) { ml = 0.8f * ml + 0.2f * sinp(p * 1.f + ph * 9.f); mr = 0.8f * mr + 0.2f * sinp(p + offs + ph * 9.f); }
                wl += l.read(base + amt * ml); wr += r.read(base + amt * mr);
            }
            const float n = taps == 1 ? 1.f : 0.6f;
            fbL = wl * n; fbR = wr * n;
            const float dry = vib ? 0.f : (type == 1 ? 0.45f : 0.75f), wet = vib ? 1.f : 0.75f * (0.35f + 0.65f * depth);
            L = L * dry + fbL * wet; R = R * dry + fbR * wet;
        } else if (type == 2) {
            const int stages = sub == 1 ? 4 : (sub == 2 || tri3 ? 10 : 6);
            const float fb = (sub == 5 ? 0.8f : 0.35f) * depth;
            auto run = [&](float x, float* z, float m, float& f) {
                const float fc = 250.f * std::pow(16.f, (m * 0.5f * dep[std::min(sub, 3)] + 0.5f) * 0.9f);
                const float t = std::tan(PI * std::min(fc / sr, 0.45f)), a = (t - 1) / (t + 1);
                float y = x + f * fb;
                for (int i = 0; i < stages; ++i) { const float o = a * y + z[i]; z[i] = y - a * o; y = o; }
                f = softclip(y); return y;
            };
            const float a = run(L, apL, sinp(ph), fbL), b = run(R, apR, sinp(ph + offs), fbR);
            const float w = vib ? 1.f : 0.5f;
            L = L * (1 - w) * 1.3f + a * w * 1.3f; R = R * (1 - w) * 1.3f + b * w * 1.3f;
        } else {
            const float fb = (sub == 5 ? 0.88f : 0.6f) * depth;
            const float a = l.read(ms * (0.4f + 3.4f * (0.5f + 0.5f * sinp(ph)) * std::min(1.f, dep[sub])));
            const float b = r.read(ms * (0.4f + 3.4f * (0.5f + 0.5f * sinp(ph + offs)) * std::min(1.f, dep[sub])));
            l.push(L + softclip(a * fb)); r.push(R + softclip(b * fb));
            const float dry = vib ? 0.f : 0.75f;
            L = L * dry + a * 0.75f; R = R * dry + b * 0.75f;
        }
    }
};

struct DelayFx {
    float sr = 48000; Line l, r; float tSm = 0.3f, ph = 0; OnePole lpL, lpR, hpL, hpR;
    void init(float s) { sr = s; l.init((int)(s * 2.1f)); r.init((int)(s * 2.1f)); }
    void clear() { l.clear(); r.clear(); }
    void tick(float& L, float& R, int type, float sec, float depth, float mix)
    {
        tSm += (clampf(sec, 0.001f, 1.95f) - tSm) * (4.f / sr);
        ph += 0.7f / sr; if (ph >= 1) ph -= 1;
        float tl = tSm * sr, tr = tl, fb = depth * 0.95f, il = L, ir = R;
        if (type == 4) tl = tr = tl * (1.f + 0.0018f * sinp(ph) + 0.0004f * sinp(ph * 9.f));
        if (type == 0) tr = tl * 0.985f;
        if (type == 5) fb = 0;
        if (type == 6) { tl = 0.012f * sr + tl * 0.02f; tr = tl * 1.6f; fb = 0; }
        float a = l.read(tl), b = r.read(tr);
        const float cLp = type == 4 ? 0.28f : 0.6f, cHp = type == 3 ? 0.07f : 0.004f, n = 48000.f / sr;
        a = hpL.hp(lpL.lp(a, std::min(1.f, cLp * n)), cHp * n); b = hpR.hp(lpR.lp(b, std::min(1.f, cLp * n)), cHp * n);
        if (type == 4) { a = softclip(a * 1.3f) / 1.25f; b = softclip(b * 1.3f) / 1.25f; }
        if (type == 1 || type == 2) il = ir = 0.5f * (L + R);
        if (type == 2) { l.push(softclip(il + b * fb)); r.push(a); }
        else { l.push(softclip(il + a * fb)); r.push(softclip(ir + b * fb)); }
        const float lvl = type >= 5 ? depth * 1.2f : 1.f, d = std::min(1.f, 2.f - 2.f * mix), w = std::min(1.f, 2.f * mix) * lvl;
        L = L * d + a * w; R = R * d + b * w;
    }
};

struct Reverb {                                              // 8-faches Feedback-Delay-Netzwerk
    float sr = 48000; Line d[8], ap[4], pre, sh; OnePole lp[8], hp; float ph = 0, gp = 0, lenS = 1;
    void init(float s) {
        sr = s;
        for (auto& x : d) x.init((int)(s * 0.22f)); for (auto& x : ap) x.init((int)(s * 0.03f));
        pre.init((int)(s * 0.2f)); sh.init((int)(s * 0.15f));
    }
    void clear() { for (auto& x : d) x.clear(); for (auto& x : ap) x.clear(); pre.clear(); sh.clear(); for (auto& x : lp) x.z = 0; }
    float shifter(float x, float ratio) {
        sh.push(x); const float W = 0.08f * sr;
        gp += (1.f - ratio) / W; gp -= std::floor(gp);
        float q = gp + 0.5f; if (q >= 1) q -= 1;
        return sh.read(1 + gp * W) * (1.f - std::fabs(2 * gp - 1)) + sh.read(1 + q * W) * (1.f - std::fabs(2 * q - 1));
    }
    void tick(float& L, float& R, int type, float time, float depth, float mix)
    {
        struct T { float size, t0, t1, damp, pre, mod, shift; };
        static const T ty[10] = {
            {1.00f,0.6f,7,0.45f,0.02f,0.4f,0}, {0.85f,0.5f,5,0.25f,0.01f,0.8f,0}, {1.45f,1,11,0.5f,0.04f,0.3f,0}, {0.55f,0.4f,5,0.8f,0,0.3f,0},
            {0.32f,0.15f,1.4f,0.5f,0.004f,0.1f,0}, {0.45f,0.06f,0.35f,0.7f,0.008f,0,0}, {1.60f,2,24,0.4f,0.03f,1.2f,0},
            {1.40f,1.5f,14,0.55f,0.02f,0.8f,2.f}, {1.50f,1.5f,14,0.16f,0.02f,1.5f,0.5f}, {1.45f,1.2f,12,0.3f,0.02f,2.5f,0.9439f} };
        static const float ms[8] = {31.1f,37.9f,43.7f,53.3f,61.9f,71.3f,83.9f,97.1f}, ams[4] = {4.7f,7.3f,11.9f,17.1f};
        const T& t = ty[type]; const float k = sr * 0.001f, rt = t.t0 * std::pow(t.t1 / t.t0, time);
        lenS += (t.size - lenS) * (8.f / sr);
        float x = 0.5f * (L + R); x = hp.hp(x, 0.012f * 48000.f / sr);
        pre.push(x); x = pre.read(1 + t.pre * sr);
        for (int i = 0; i < 4; ++i) { const float z = ap[i].read(ams[i] * k); const float v = x - 0.6f * z; ap[i].push(v); x = z + 0.6f * v; }
        ph += 0.31f / sr; if (ph >= 1) ph -= 1;
        float o[8], sum = 0;
        const float damp = std::min(1.f, t.damp * 48000.f / sr);
        for (int i = 0; i < 8; ++i) {
            const float len = ms[i] * lenS * k + t.mod * k * 0.12f * (1.f + sinp(ph + (float)i * 0.125f));
            const float g = std::exp(-6.9078f * len / (rt * sr));
            o[i] = lp[i].lp(d[i].read(len), damp) * g; sum += o[i];
        }
        float extra = 0;
        if (t.shift > 0) extra = shifter((o[0] + o[3] - o[5]) * 0.5f, t.shift) * 0.55f * depth;
        for (int i = 0; i < 8; ++i) d[i].push(clampf(x * (i & 1 ? -0.5f : 0.5f) + o[i] - 0.25f * sum + extra * (i & 2 ? 0.3f : -0.3f), -4.f, 4.f));
        const float wl = (o[0] - o[2] + o[4] - o[6]) * 0.75f, wr = (o[1] - o[3] + o[5] - o[7]) * 0.75f;
        const float dry = std::min(1.f, 2.f - 2.f * mix), w = std::min(1.f, 2.f * mix) * (0.25f + 1.1f * depth);
        L = L * dry + wl * w; R = R * dry + wr * w;
    }
};

} // namespace vk
