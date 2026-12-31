// Doppelstrom DSP core. Framework-free so that it can be tested on its own.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "Sync.h"

namespace ds
{
constexpr float kPi = 3.14159265358979f;

inline float mapExp (float t, float lo, float hi) { return lo * std::pow (hi / lo, t); }

struct Settings
{
    float gain = 1.0f;                    // linear input drive
    float lfoAmount = 0.0f;               // -1 envelope-gated LFO ... 0 off ... +1 free LFO
    float lfoRate = 1.0f;                 // Hz
    std::array<float, 2> cutoff { 1200.0f, 1200.0f };
    std::array<float, 2> resonance { 0.0f, 0.0f };  // <0 low-end howl, >0 resonance
    std::array<float, 2> env { 0.0f, 0.0f };        // bipolar modulation depth
    std::array<float, 2> cross { 0.0f, 0.0f };      // [0] = into A from B, [1] = into B from A
    std::array<float, 2> fm { 0.0f, 0.0f };         // same order
    std::array<float, 2> delayIn { 0.0f, 0.0f };    // bipolar delay level into filter
    std::array<float, 2> delayFb { 0.0f, 0.0f };    // filter output back into delay
    std::array<float, 2> para { 0.5f, 0.5f };
    int program = 4;
    std::array<float, 2> syncTime { 0.0f, 0.0f };   // seconds; 0 = delay time follows para
    bool lfoSync = false;                           // tempo-locked: peaks no longer restart the LFO
    float lfoPhase = -1.0f;                         // 0..1 = song position at block start, <0 = keep running
};

struct Smooth
{
    float v = 0, a = 0.001f;
    void setTime (float sec, float fs) { a = 1.0f - std::exp (-1.0f / (sec * fs)); }
    float to (float t) { v += a * (t - v); return v; }
};

struct DcBlock
{
    float x1 = 0, y1 = 0, r = 0.999f;
    void prepare (float hz, float fs) { r = std::exp (-2.0f * kPi * hz / fs); x1 = y1 = 0; }
    float operator() (float x) { y1 = x - x1 + r * y1; x1 = x; return y1; }
};

struct OnePole
{
    float z = 0, a = 1;
    void set (float hz, float fs) { a = 1.0f - std::exp (-2.0f * kPi * std::min (hz, fs * 0.45f) / fs); }
    float lp (float x) { z += a * (x - z); return z; }
    float hp (float x) { return x - lp (x); }
};

class Line
{
public:
    void prepare (float maxSeconds, float fs)
    {
        size_t n = 16;
        while (n < (size_t) (maxSeconds * fs) + 8) n <<= 1;
        buf.assign (n, 0.0f); mask = n - 1; w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[w] = x; w = (w + 1) & mask; }
    // Hermite-interpolated read, d in samples (d = 1 is the sample pushed last)
    float read (float d) const
    {
        d = std::clamp (d, 2.0f, (float) mask - 4.0f);
        const auto i = (size_t) d;
        const float f = d - (float) i;
        const float a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2);
        const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - c);
        return ((c3 * f + c2) * f + c1) * f + b;
    }
private:
    float at (size_t d) const { return buf[(w - d) & mask]; }
    std::vector<float> buf { std::vector<float> (16, 0.0f) };
    size_t mask = 15, w = 0;
};

// Four-pole low-pass with saturating input and zero-delay resonance.
// Negative resonance switches to an AC-coupled positive loop that howls in the low bass.
struct Ladder
{
    std::array<float, 4> s {};
    float last = 0; DcBlock ac;
    void prepare (float fs) { s.fill (0); last = 0; ac.prepare (32.0f, fs); }
    float process (float x, float hz, float res, float fs)
    {
        const float g = std::tan (kPi * std::clamp (hz, 14.0f, fs * 0.42f) / fs);
        const float h = 1.0f / (1.0f + g), G = g * h;
        const float back = ac (last);
        float u;
        if (res >= 0)
        {
            const float k = 4.4f * res, G2 = G * G;
            const float S = h * (G2 * G * s[0] + G2 * s[1] + G * s[2] + s[3]);
            const float y = (G2 * G2 * x * (1.0f + 0.5f * k) + S) / (1.0f + k * G2 * G2);
            u = std::tanh (x * (1.0f + 0.5f * k) - k * y);
        }
        else
            u = std::tanh (x - 5.0f * res * back);

        for (auto& st : s) { const float v = (u - st) * G; u = v + st; st = u + v; }
        return last = u;
    }
};

struct Reverb
{
    static constexpr int N = 8;
    std::array<Line, N> l; std::array<Line, 4> ap; std::array<OnePole, N> damp;
    std::array<OnePole, 2> hp;
    float fs = 48000, phase = 0;
    void prepare (float f)
    {
        fs = f; phase = 0;
        for (auto& x : l) x.prepare (0.16f, fs);
        for (auto& x : ap) x.prepare (0.03f, fs);
    }
    void clear() { for (auto& x : l) x.clear(); for (auto& x : ap) x.clear(); for (auto& d : damp) d.z = 0; for (auto& d : hp) d.z = 0; }
    void configure (bool large, float decay, float lpHz, float hpHz)
    {
        big = large;
        static constexpr float ms[N] { 13.1f, 16.7f, 19.3f, 22.9f, 26.3f, 29.9f, 34.1f, 37.7f };
        for (int i = 0; i < N; ++i)
        {
            const float sec = ms[i] * 0.001f * (large ? 2.9f : 1.0f);
            len[(size_t) i] = sec * fs;
            fb[(size_t) i] = std::pow (10.0f, -3.0f * sec / decay);
            damp[(size_t) i].set (lpHz, fs);
        }
        for (auto& h : hp) h.set (hpHz, fs);
    }
    void process (float& a, float& b)
    {
        float in[2] { hp[0].hp (a), hp[1].hp (b) };
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 2; ++k)
            {
                auto& line = ap[(size_t) (c * 2 + k)];
                const float d = line.read (fs * (0.0047f + 0.0031f * (float) k + 0.0006f * (float) c) * (big ? 2.1f : 1.0f));
                const float v = in[c] - 0.62f * d;
                line.push (v); in[c] = d + 0.62f * v;
            }
        phase += (big ? 0.31f : 0.7f) / fs; if (phase >= 1) phase -= 1;
        const float wob = std::sin (2 * kPi * phase) * fs * (big ? 0.0005f : 0.00015f);
        float y[N];
        for (int i = 0; i < N; ++i)
            y[i] = damp[(size_t) i].lp (l[(size_t) i].read (len[(size_t) i] + ((i & 1) ? wob : -wob))) * fb[(size_t) i];
        a = 0.5f * (y[0] - y[2] + y[4] - y[6]); b = 0.5f * (y[1] - y[3] + y[5] - y[7]);
        for (int st = 1; st < N; st <<= 1)                      // Hadamard mix
            for (int i = 0; i < N; i += st * 2)
                for (int j = i; j < i + st; ++j) { const float p = y[j], q = y[j + st]; y[j] = p + q; y[j + st] = p - q; }
        for (int i = 0; i < N; ++i) l[(size_t) i].push (in[i & 1] * 0.6f + y[i] * 0.35355339f);
    }
private:
    std::array<float, N> len {}, fb {}; bool big = false;
};

// The eight delay programs. One call per sample, stereo in / stereo out.
class DelaySection
{
public:
    void prepare (float f)
    {
        fs = f;
        for (auto& x : main) x.prepare (maxSyncedDelay + 0.1f, fs);
        for (auto& x : pipe) x.prepare (0.05f, fs);
        for (auto& t : time) t.setTime (0.08f, fs);
        for (auto& a : aa) a.set (15000.0f, fs);
        rev.prepare (fs); fade = 0; active = -1;
    }
    void process (float inA, float inB, float& outA, float& outB, int program, float p1, float p2, float mod, float depth, const std::array<float, 2>& fixed)
    {
        // Short fade out, clear, switch, fade in: no clicks and no stale tails.
        const float step = 1.0f / (0.012f * fs);
        if (program != active)
        {
            fade -= step;
            if (fade <= 0) { fade = 0; active = program; clear(); }
        }
        else fade = std::min (1.0f, fade + step);

        const float a = aa[0].lp (std::tanh (inA * 0.6f) * 1.6667f), b = aa[1].lp (std::tanh (inB * 0.6f) * 1.6667f);
        float ya = 0, yb = 0;
        switch (active)
        {
            case 0: case 1: modulated (a, b, ya, yb, active == 1, p1, p2, depth); break;
            case 2: case 3: pipes (a, b, ya, yb, active == 3, p1, p2, mod); break;
            case 4: case 5:
            {
                const bool lng = active == 5;
                const float t0 = glide (0, (fixed[0] > 0 ? fixed[0] : mapExp (p1, 0.003f, lng ? 1.0f : 0.5f)) * fs);
                const float t1 = glide (1, (fixed[1] > 0 ? fixed[1] : lng ? mapExp (p2, 0.0006f, 0.06f) : mapExp (p2, 0.003f, 0.5f)) * fs);
                main[0].push (a); main[1].push (b);
                ya = main[0].read (t0); yb = main[1].read (t1); break;
            }
            case 6: case 7:
                if (--tick <= 0)
                {
                    tick = 32;
                    rev.configure (active == 7, mapExp (p2, 0.3f, 18.0f), mapExp (std::clamp (0.6f + 0.5f * mod, 0.0f, 1.0f), 900.0f, 15000.0f), mapExp (p1, 20.0f, 2500.0f));
                }
                ya = a; yb = b; rev.process (ya, yb); break;
            default: break;
        }
        outA = ya * fade; outB = yb * fade;
    }
    void clear()
    {
        for (auto& x : main) x.clear();
        for (auto& x : pipe) x.clear();
        for (auto& d : damp) d.z = 0;
        rev.clear(); tick = 0; fbA = fbB = 0;
        snapMask = 0;
    }
private:
    float glide (size_t i, float target)
    {
        if (! (snapMask & (1u << i))) { snapMask |= 1u << i; time[i].v = target; }
        return time[i].to (target);
    }
    void modulated (float a, float b, float& ya, float& yb, bool flange, float p1, float p2, float depth)
    {
        phase += mapExp (p1, 0.05f, 8.0f) / fs; if (phase >= 1) phase -= 1;
        const float s = std::sin (2 * kPi * phase), c = std::cos (2 * kPi * phase);
        const float base = flange ? 0.0032f : 0.013f, sway = (flange ? 0.0029f : 0.0075f) * depth;
        const float fb = flange ? 0.68f : 0.0f;
        main[0].push (a + fb * fbA); main[1].push (b + fb * fbB);
        fbA = main[0].read ((base + sway * s) * fs); fbB = main[1].read ((base + sway * c) * fs);
        const float scale = flange ? 0.6f : 1.0f;
        if (--tick <= 0) { tick = 256; rev.configure (false, 2.4f, 7000.0f, 90.0f); }
        float ra = fbA * scale, rb = fbB * scale;
        rev.process (ra, rb);
        ya = fbA * scale * (1 - p2) + ra * p2 * 1.3f; yb = fbB * scale * (1 - p2) + rb * p2 * 1.3f;
    }
    void pipes (float a, float b, float& ya, float& yb, bool six, float p1, float p2, float mod)
    {
        const float ta = mapExp (p1, 0.0006f, 0.03f) * fs;
        const float tb = (six ? mapExp (p2, 0.0003f, 0.015f) : mapExp (p2, 0.0006f, 0.03f)) * fs;
        static constexpr float r4[2] { 1.0f, 0.7491f }, r6[3] { 1.0f, 0.5f, 0.66667f };
        const int n = six ? 3 : 2;
        for (int ch = 0; ch < 2; ++ch)
        {
            const float in = ch ? b : a, t = ch ? tb : ta;
            float sum = 0;
            for (int k = 0; k < n; ++k)
            {
                const auto i = (size_t) (ch * 3 + k);
                const float m = six ? 1.0f + 0.05f * mod : (k == 1 ? std::exp2 (0.8f * mod) : 1.0f);
                const float y = pipe[i].read (glide (i, t * (six ? r6[k] : r4[k])) * m);
                damp[i].a = 0.55f;
                pipe[i].push (in * 0.35f + 0.955f * damp[i].lp (y));
                sum += y;
            }
            (ch ? yb : ya) = std::tanh (sum * (six ? 0.7f : 0.9f));
        }
    }
    float fs = 48000, fade = 0, phase = 0, fbA = 0, fbB = 0;
    int active = -1, tick = 0; unsigned snapMask = 0;
    std::array<Line, 2> main; std::array<Line, 6> pipe;
    std::array<Smooth, 6> time; std::array<OnePole, 6> damp; std::array<OnePole, 2> aa;
    Reverb rev;
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        for (auto& f : ladder) f.prepare (fs);
        for (auto& d : loopDc) d.prepare (6.0f, fs);
        delay.prepare (fs);
        for (auto& s : sm) s.setTime (0.02f, fs);
        crest.setTime (0.001f, fs); attack = 1 - std::exp (-1 / (0.002f * fs)); release = 1 - std::exp (-1 / (0.14f * fs));
        y = {}; envelope = 0; phase = 0; primed = false;
    }
    void process (float* l, float* r, int n, const Settings& p)
    {
        float goal[18];
        for (int i = 0; i < 18; ++i) goal[i] = target (p, i);
        if (! primed) { primed = true; for (int i = 0; i < 18; ++i) sm[(size_t) i].v = goal[i]; }
        if (p.lfoSync && p.lfoPhase >= 0) phase = p.lfoPhase;
        for (int i = 0; i < n; ++i)
        {
            float v[18];
            for (int k = 0; k < 18; ++k) v[k] = sm[(size_t) k].to (goal[k]);
            const float in[2] { l[i] * v[0], r[i] * v[0] };

            // Envelope follower; loud peaks restart the gated LFO at its crest.
            const float lvl = std::min (1.0f, std::max (std::abs (in[0]), std::abs (in[1])));
            envelope += (lvl > envelope ? attack : release) * (lvl - envelope);
            if (armed && lvl > 0.4f && v[1] < 0 && ! p.lfoSync) { phase = 0; armed = false; }
            else if (envelope < 0.28f) armed = true;
            phase += p.lfoRate / fs; if (phase >= 1) phase -= 1;
            const float cs = crest.to (std::cos (2 * kPi * phase));   // 1 ms slew hides jumps in song position
            const float mod = v[1] >= 0 ? v[1] * cs : -v[1] * envelope * (0.5f + 0.5f * cs) * 1.4f;

            float d[2];
            delay.process (in[0] + v[14] * y[0], in[1] + v[15] * y[1], d[0], d[1], p.program, v[16], v[17], mod, std::abs (v[1]), p.syncTime);

            const std::array<float, 2> prev = y;
            for (size_t c = 0; c < 2; ++c)
            {
                const float x = in[c] + v[8 + c] * 1.5f * prev[1 - c] + v[12 + c] * 1.5f * d[c];
                const float oct = v[2 + c] + 5.0f * v[6 + c] * mod + 4.0f * v[10 + c] * prev[1 - c];
                const float out = ladder[c].process (x, std::exp2 (std::clamp (oct, 3.5f, 15.5f)), v[4 + c], fs);
                y[c] = loopDc[c] (out);
                if (! std::isfinite (y[c])) { prepare (fs); l[i] = r[i] = 0; return; }
            }
            l[i] = y[0]; r[i] = y[1];
            lastMod = mod;
        }
    }
    float modulation() const { return lastMod; }
private:
    static float target (const Settings& p, int k)
    {
        switch (k)
        {
            case 0: return p.gain;                case 1: return p.lfoAmount;
            case 2: case 3: return std::log2 (p.cutoff[(size_t) k - 2]);
            case 4: case 5: return p.resonance[(size_t) k - 4];
            case 6: case 7: return p.env[(size_t) k - 6];
            case 8: case 9: return p.cross[(size_t) k - 8];
            case 10: case 11: return p.fm[(size_t) k - 10];
            case 12: case 13: return p.delayIn[(size_t) k - 12];
            case 14: case 15: return p.delayFb[(size_t) k - 14];
            default: return p.para[(size_t) k - 16];
        }
    }
    float fs = 48000, envelope = 0, phase = 0, attack = 0, release = 0, lastMod = 0;
    bool armed = true, primed = false;
    std::array<float, 2> y {};
    std::array<Ladder, 2> ladder; std::array<DcBlock, 2> loopDc; std::array<Smooth, 18> sm; Smooth crest;
    DelaySection delay;
};
} // namespace ds
