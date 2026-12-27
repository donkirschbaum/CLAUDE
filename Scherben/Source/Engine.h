// SCHERBEN – Granular-Effekt. Klangerzeugung ohne JUCE, ohne Allokationen in process().
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace scherben {

constexpr int kGrains = 64;
constexpr float kPi = 3.14159265358979f;

struct ParamDef { const char* id; const char* name; float lo, hi, def, mid; const char* choices; };

#define SC_DIVS "1/32|1/16T|1/16|1/8T|1/8|1/8D|1/4|1/4D|1/2|1/1"
#define SC_FX "Aus|Filter|Drive|Delay|EQ|Chorus|Phaser|Crusher|Hall"
#define SC_TARGETS "Aus|Groesse|Rate|Offset|Spray|Jitter|Stereo|Reverse|Form|Neigung|Feld X|Feld Y|Feedback|Mix|FX-Anteil|FX1 A|FX1 B|FX1 C|FX1 Mix|FX2 A|FX2 B|FX2 C|FX2 Mix|Delay|Hall|LFO1 Tempo|LFO2 Tempo|LFO3 Tempo|LFO4 Tempo"
#define SC_LFO(n) \
    X(l##n##shape, "LFO" #n " Form",  0, 5, 0, 0, "Sinus|Rechteck|Saege|Dreieck|S&H|S&H weich") \
    X(l##n##rate,  "LFO" #n " Tempo", 0.02f, 20, 0.5f, 1, nullptr) \
    X(l##n##sync,  "LFO" #n " Sync",  0, 1, 0, 0, "Frei|Sync") \
    X(l##n##div,   "LFO" #n " Teiler",0, 9, 6, 0, SC_DIVS) \
    X(l##n##tgt1,  "LFO" #n " Ziel A",0, 28, 0, 0, SC_TARGETS) \
    X(l##n##amt1,  "LFO" #n " Tiefe A",-1, 1, 0, 0, nullptr) \
    X(l##n##tgt2,  "LFO" #n " Ziel B",0, 28, 0, 0, SC_TARGETS) \
    X(l##n##amt2,  "LFO" #n " Tiefe B",-1, 1, 0, 0, nullptr)
#define SC_SLOT(n, t) \
    X(fx##n##type, "FX" #n " Typ", 0, 8, t, 0, SC_FX) \
    X(fx##n##a,    "FX" #n " A",   0, 1, 0.5f, 0, nullptr) \
    X(fx##n##b,    "FX" #n " B",   0, 1, 0.4f, 0, nullptr) \
    X(fx##n##c,    "FX" #n " C",   0, 1, 0.3f, 0, nullptr) \
    X(fx##n##mix,  "FX" #n " Mix", 0, 1, 0.5f, 0, nullptr)

#define SC_PARAMS \
    X(size,    "Groesse ms", 20, 1000, 120, 150, nullptr) \
    X(sizesync,"Groesse Sync", 0, 1, 0, 0, "Frei|Sync") \
    X(sizediv, "Groesse Teiler", 0, 9, 4, 0, SC_DIVS) \
    X(rate,    "Rate Hz", 0.5f, 100, 18, 12, nullptr) \
    X(ratesync,"Rate Sync", 0, 1, 0, 0, "Frei|Sync") \
    X(ratediv, "Rate Teiler", 0, 9, 2, 0, SC_DIVS) \
    X(offset,  "Offset s", 0, 8, 0.15f, 1, nullptr) \
    X(spray,   "Spray", 0, 1, 0.1f, 0, nullptr) \
    X(jitter,  "Jitter", 0, 1, 0.2f, 0, nullptr) \
    X(stereo,  "Stereo", 0, 1, 0.6f, 0, nullptr) \
    X(reverse, "Reverse", 0, 1, 0, 0, nullptr) \
    X(shape,   "Form", 0, 1, 0.5f, 0, nullptr) \
    X(tilt,    "Neigung", -1, 1, 0, 0, nullptr) \
    X(padx,    "Feld X", 0, 1, 0.5f, 0, nullptr) \
    X(pady,    "Feld Y", 0, 1, 0.33f, 0, nullptr) \
    X(pa,      "Ton A", -12, 12, 0, 0, nullptr) \
    X(pb,      "Ton B", -12, 12, 7, 0, nullptr) \
    X(pc,      "Ton C", -12, 12, 12, 0, nullptr) \
    X(quant,   "Halbtoene", 0, 1, 1, 0, "Frei|Raster") \
    X(chord,   "Akkord", 0, 12, 0, 0, "Aus|Oktaven|Quinten|Dur|Moll|Sus2|Sus4|Dur7|Moll7|Dom7|Add9|Vermindert|Pentatonik") \
    X(freeze,  "Freeze", 0, 1, 0, 0, "Aus|An") \
    X(feedback,"Feedback", 0, 0.95f, 0, 0, nullptr) \
    X(mix,     "Mix", 0, 1, 0.6f, 0, nullptr) \
    X(gain,    "Ausgang dB", -24, 12, 0, 0, nullptr) \
    SC_SLOT(1, 0) SC_SLOT(2, 0) \
    X(routing, "Routing", 0, 1, 0, 0, "Seriell|Parallel") \
    X(chain,   "FX-Anteil", 0, 1, 1, 0, nullptr) \
    X(dsend,   "Delay", 0, 1, 0, 0, nullptr) \
    X(dtime,   "Delay s", 0.02f, 2, 0.375f, 0.4f, nullptr) \
    X(dsync,   "Delay Sync", 0, 1, 1, 0, "Frei|Sync") \
    X(ddiv,    "Delay Teiler", 0, 9, 5, 0, SC_DIVS) \
    X(dfb,     "Delay FB", 0, 0.92f, 0.4f, 0, nullptr) \
    X(dtone,   "Delay Ton", 0, 1, 0.6f, 0, nullptr) \
    X(rsend,   "Hall", 0, 1, 0.15f, 0, nullptr) \
    X(rsize,   "Raum", 0, 1, 0.7f, 0, nullptr) \
    X(rdamp,   "Daempfung", 0, 1, 0.4f, 0, nullptr) \
    X(rpre,    "Vorlauf s", 0, 0.2f, 0.02f, 0, nullptr) \
    SC_LFO(1) SC_LFO(2) SC_LFO(3) SC_LFO(4)

enum Id {
#define X(id, ...) id,
    SC_PARAMS
#undef X
    kNumParams
};

inline const std::array<ParamDef, kNumParams>& params()
{
    static const std::array<ParamDef, kNumParams> p { {
#define X(id, name, lo, hi, def, mid, ch) { #id, name, (float) (lo), (float) (hi), (float) (def), (float) (mid), ch },
        SC_PARAMS
#undef X
    } };
    return p;
}

// Reihenfolge entspricht SC_TARGETS (ohne "Aus")
inline int targetParam (int t)
{
    static const int m[] = { size, rate, offset, spray, jitter, stereo, reverse, shape, tilt, padx, pady, feedback, mix, chain,
                             fx1a, fx1b, fx1c, fx1mix, fx2a, fx2b, fx2c, fx2mix, dsend, rsend, l1rate, l2rate, l3rate, l4rate };
    return (t >= 1 && t <= 28) ? m[t - 1] : -1;
}

inline float divBeats (int i)
{
    static const float b[] = { 0.125f, 1.f / 6, 0.25f, 1.f / 3, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 4.0f };
    return b[std::clamp (i, 0, 9)];
}

struct Rng
{
    uint32_t s = 0x9e3779b9u;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) / 16777216.0f; }
    float bi() { return next() * 2 - 1; }
};

// Gewichte der drei Ecken (A unten links, B unten rechts, C oben) zur Position im Feld
inline std::array<float, 3> padWeights (float x, float y)
{
    const float vx[3] = { 0, 1, 0.5f }, vy[3] = { 0, 0, 1 };
    std::array<float, 3> w {};
    float sum = 0;
    for (int i = 0; i < 3; ++i)
    {
        const float d2 = (x - vx[i]) * (x - vx[i]) + (y - vy[i]) * (y - vy[i]);
        w[(size_t) i] = 1.0f / (d2 * d2 + 1.0e-5f);
        sum += w[(size_t) i];
    }
    for (auto& v : w) v /= sum;
    return w;
}

struct Delay
{
    std::vector<float> b;
    int w = 0;
    void prepare (int n) { b.assign ((size_t) n + 4, 0.0f); w = 0; }
    void push (float x) { b[(size_t) w] = x; if (++w == (int) b.size()) w = 0; }
    float read (float d) const // d >= 1 Samples zurueck
    {
        const int n = (int) b.size();
        float p = (float) w - std::clamp (d, 1.0f, (float) (n - 2));
        if (p < 0) p += (float) n;
        int i = (int) p; const float f = p - (float) i;
        if (i >= n) i -= n;
        return b[(size_t) i] + f * (b[(size_t) (i + 1 == n ? 0 : i + 1)] - b[(size_t) i]);
    }
};

struct Svf
{
    float ic1 = 0, ic2 = 0, g = 0.1f, k = 1, a1 = 1, a2 = 0, a3 = 0;
    void set (float hz, float q, float sr)
    {
        g = std::tan (kPi * std::clamp (hz, 15.0f, sr * 0.45f) / sr);
        k = 1.0f / q; a1 = 1.0f / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void tick (float x, float& lp, float& bp, float& hp)
    {
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

class Reverb
{
public:
    void prepare (float sr)
    {
        static const float ms[2][4] = { { 29.7f, 37.1f, 41.1f, 43.7f }, { 30.9f, 36.3f, 40.3f, 45.1f } };
        for (int c = 0; c < 2; ++c)
        {
            for (int i = 0; i < 4; ++i) { len[c][i] = ms[c][i] * 0.001f * sr; comb[c][i].prepare ((int) len[c][i] + 2); lp[c][i] = 0; }
            for (int i = 0; i < 2; ++i) { const float a = (i == 0 ? 5.0f : 1.7f) + 0.23f * c; apLen[c][i] = a * 0.001f * sr; ap[c][i].prepare ((int) apLen[c][i] + 2); }
        }
    }
    void tick (float& l, float& r, float size, float damp)
    {
        const float fb = 0.7f + 0.27f * size, d = 0.05f + 0.75f * damp;
        float io[2] = { l, r };
        for (int c = 0; c < 2; ++c)
        {
            float out = 0;
            for (int i = 0; i < 4; ++i)
            {
                const float y = comb[c][i].read (len[c][i]);
                lp[c][i] = y + d * (lp[c][i] - y);
                comb[c][i].push (io[c] * 0.25f + lp[c][i] * fb);
                out += y;
            }
            for (int i = 0; i < 2; ++i)
            {
                const float y = ap[c][i].read (apLen[c][i]);
                const float v = out + y * 0.5f;
                ap[c][i].push (v);
                out = y - v * 0.5f;
            }
            io[c] = out;
        }
        l = io[0]; r = io[1];
    }
private:
    Delay comb[2][4], ap[2][2];
    float len[2][4] {}, apLen[2][2] {}, lp[2][4] {};
};

class Fx
{
public:
    void prepare (float s) { sr = s; dl[0].prepare ((int) (sr * 1.1f)); dl[1].prepare ((int) (sr * 1.1f)); verb.prepare (sr); clear(); type = 0; }
    void set (int t, float a_, float b_, float c_, float m)
    {
        if (t != type) { type = t; clear(); }
        a = a_; b = b_; c = c_; mix = m;
        if (type == 1) for (auto& f : f1) f.set (40 * std::pow (400.0f, a), 0.6f + b * b * 11, sr);
        if (type == 2 || type == 7) coef = 1 - std::exp (-2 * kPi * std::min (400 * std::pow (45.0f, type == 2 ? b : c), sr * 0.45f) / sr);
        if (type == 3) coef = 1 - std::exp (-2 * kPi * std::min (500 * std::pow (32.0f, c), sr * 0.45f) / sr);
        if (type == 4)
            for (int ch = 0; ch < 2; ++ch) { f1[ch].set (60 * std::pow (30.0f, a), 1.4f, sr); f2[ch].set (600 * std::pow (20.0f, b), 1.4f, sr); }
    }
    void tick (float& l, float& r)
    {
        if (type == 0) return;
        float x[2] = { l, r }, y[2] = { l, r };
        if (type == 5 || type == 6) { phase += 0.05f * std::pow (120.0f, a) / sr; phase -= std::floor (phase); }
        if (type == 8)
        {
            verb.tick (y[0], y[1], a, b);
            const float m = (y[0] + y[1]) * 0.5f;
            y[0] = m + (y[0] - m) * c * 2; y[1] = m + (y[1] - m) * c * 2;
        }
        else
        {
            if (type == 7 && --hold <= 0) { hold += 1 + b * b * 40; held[0] = x[0]; held[1] = x[1]; }
            for (int ch = 0; ch < 2; ++ch)
            {
                float lp, bp, hp;
                switch (type)
                {
                    case 1: f1[ch].tick (x[ch], lp, bp, hp); y[ch] = c < 0.34f ? lp : c < 0.67f ? bp : hp; break;
                    case 2:
                    {
                        const float g = 1 + a * a * 40, bias = c * 0.6f;
                        const float s = (std::tanh (x[ch] * g + bias) - std::tanh (bias)) / std::sqrt (g) * 1.4f;
                        z[ch] += coef * (s - z[ch]); y[ch] = z[ch]; break;
                    }
                    case 3:
                    {
                        const float d = dl[ch].read ((0.01f + a * a * 0.99f) * sr);
                        z[ch] += coef * (d - z[ch]);
                        dl[ch].push (x[ch] + z[ch] * b * 0.92f);
                        y[ch] = x[ch] + z[ch]; break;
                    }
                    case 4:
                    {
                        const float gn = std::pow (10.0f, (c * 36 - 18) / 20.0f) - 1;
                        f1[ch].tick (x[ch], lp, bp, hp); float s = x[ch] + gn * bp * f1[ch].k;
                        f2[ch].tick (s, lp, bp, hp); y[ch] = s + gn * bp * f2[ch].k; break;
                    }
                    case 5:
                    {
                        const float m = std::sin (2 * kPi * (phase + 0.25f * ch));
                        const float d = dl[ch].read ((0.012f + 0.009f * b * m) * sr);
                        dl[ch].push (x[ch] + d * c * 0.8f);
                        y[ch] = (x[ch] + d) * 0.7f; break;
                    }
                    case 6:
                    {
                        const float m = std::sin (2 * kPi * (phase + 0.25f * ch));
                        const float hz = std::min (700 * std::pow (2.0f, m * b * 2.5f), sr * 0.4f);
                        const float t = std::tan (kPi * hz / sr), k = (t - 1) / (t + 1);
                        float s = x[ch] + z[ch] * c * 0.85f;
                        for (int i = 0; i < 6; ++i) { const float o = k * s + ap[ch][i]; ap[ch][i] = s - k * o; s = o; }
                        z[ch] = s; y[ch] = (x[ch] + s) * 0.6f; break;
                    }
                    case 7:
                    {
                        const float q = std::pow (2.0f, 1 + (1 - a) * 11);
                        const float s = std::round (held[ch] * q) / q;
                        z[ch] += coef * (s - z[ch]); y[ch] = z[ch]; break;
                    }
                    default: break;
                }
            }
        }
        l = x[0] + (y[0] - x[0]) * mix;
        r = x[1] + (y[1] - x[1]) * mix;
    }
private:
    void clear()
    {
        for (int i = 0; i < 2; ++i)
        {
            f1[i].ic1 = f1[i].ic2 = f2[i].ic1 = f2[i].ic2 = z[i] = held[i] = 0;
            std::fill (ap[i].begin(), ap[i].end(), 0.0f);
            std::fill (dl[i].b.begin(), dl[i].b.end(), 0.0f);
        }
        if (type == 8) verb.prepare (sr); // gleiche Groesse: keine neue Allokation
    }
    float sr = 48000, a = 0, b = 0, c = 0, mix = 0, coef = 1, phase = 0, hold = 0;
    int type = 0;
    Svf f1[2], f2[2];
    Delay dl[2];
    Reverb verb;
    float z[2] {}, held[2] {};
    std::array<float, 6> ap[2] {};
};

class Engine
{
public:
    std::array<float, kNumParams> p {};
    // Anzeige (vom GUI-Thread gelesen): Position im Puffer 0..1, Lautstaerke
    std::array<std::atomic<float>, kGrains> vizPos {}, vizAmp {};

    Engine() { for (int i = 0; i < kNumParams; ++i) p[(size_t) i] = params()[(size_t) i].def; }

    void prepare (double s)
    {
        sr = (float) s;
        len = (int) (sr * 10.0f);
        for (auto& b : buf) b.assign ((size_t) len, 0.0f);
        for (auto& f : fx) f.prepare (sr);
        for (auto& d : echo) d.prepare ((int) (sr * 4.1f));
        for (auto& d : pre) d.prepare ((int) (sr * 0.25f));
        verb.prepare (sr);
        reset();
    }

    void reset()
    {
        for (auto& g : grains) g.on = false;
        for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f);
        write = 0; next = 0; ctrl = 0; fbL = fbR = tone[0] = tone[1] = 0;
        lfoPhase = {}; lfoHeld = {}; lfoSmooth = {}; lfoVal = {};
        m = p; echoTime = 0; mixS = p[mix]; gainS = std::pow (10.0f, p[gain] / 20.0f);
    }

    // ppq < 0: Transport steht, Sync laeuft frei mit bpm
    void process (float* L, float* R, int n, double bpm, double ppq)
    {
        const float tempo = (float) std::clamp (bpm, 20.0, 999.0);
        const double beatsPerSample = tempo / 60.0 / sr;
        for (int i = 0; i < n; ++i)
        {
            if (ctrl <= 0) { ctrl = 16; control (tempo); }
            --ctrl;

            const float inL = std::isfinite (L[i]) ? L[i] : 0.0f;
            const float inR = std::isfinite (R[i]) ? R[i] : 0.0f;
            const bool frozen = m[freeze] > 0.5f;

            if (! frozen)
            {
                const float fb = m[feedback];
                buf[0][(size_t) write] = inL + std::tanh (fbL) * fb;
                buf[1][(size_t) write] = inR + std::tanh (fbR) * fb;
                if (++write == len) write = 0;
            }

            if (m[ratesync] > 0.5f && ppq >= 0)
            {
                const double d = divBeats ((int) m[ratediv]), now = ppq + i * beatsPerSample;
                const auto step = (long long) std::floor (now / d);
                if (step != lastStep) { lastStep = step; spawn (tempo, frozen); }
            }
            else if (--next <= 0)
            {
                spawn (tempo, frozen);
                const float interval = m[ratesync] > 0.5f ? divBeats ((int) m[ratediv]) * 60.0f / tempo * sr : sr / m[rate];
                next = std::max (8.0f, interval * (1.0f + rng.bi() * m[jitter] * 0.9f)) + std::max (next, -1.0f);
            }

            float cl = 0, cr = 0, wl = 0, wr = 0; // cl/cr: trocken, wl/wr: durch die FX-Kette
            for (auto& g : grains)
            {
                if (! g.on) continue;
                const float w = window (g.age / g.length);
                const int i0 = (int) g.pos, i1 = i0 + 1 == len ? 0 : i0 + 1;
                const float f = (float) (g.pos - i0);
                const float a = buf[0][(size_t) i0] + f * (buf[0][(size_t) i1] - buf[0][(size_t) i0]);
                const float b = buf[1][(size_t) i0] + f * (buf[1][(size_t) i1] - buf[1][(size_t) i0]);
                const float l = a * w * g.gl, r = b * w * g.gr;
                if (g.toFx) { wl += l; wr += r; } else { cl += l; cr += r; }
                g.pos += g.inc;
                if (g.pos >= len) g.pos -= len; else if (g.pos < 0) g.pos += len;
                if (++g.age >= g.length) g.on = false;
            }

            if (m[routing] < 0.5f) { fx[0].tick (wl, wr); fx[1].tick (wl, wr); }
            else
            {
                const bool a0 = m[fx1type] > 0.5f, a1 = m[fx2type] > 0.5f;
                float al = wl, ar = wr, bl = wl, br = wr;
                fx[0].tick (al, ar); fx[1].tick (bl, br);
                if (a0 && a1) { wl = (al + bl) * 0.5f; wr = (ar + br) * 0.5f; }
                else if (a0)  { wl = al; wr = ar; }
                else if (a1)  { wl = bl; wr = br; }
            }
            float gl = cl + wl, gr = cr + wr;
            fbL = gl; fbR = gr;

            // Delay (Ping-Pong)
            echoTime += 0.0005f * (echoTarget - echoTime);
            const float el = echo[0].read (echoTime * sr), er = echo[1].read (echoTime * sr);
            tone[0] += toneCoef * (el - tone[0]); tone[1] += toneCoef * (er - tone[1]);
            echo[0].push ((gl + gr) * 0.5f * m[dsend] + tone[1] * m[dfb]);
            echo[1].push (tone[0] * m[dfb]);
            gl += el; gr += er;

            // Hall
            pre[0].push (gl * m[rsend]); pre[1].push (gr * m[rsend]);
            float vl = pre[0].read (m[rpre] * sr + 1), vr = pre[1].read (m[rpre] * sr + 1);
            verb.tick (vl, vr, m[rsize], m[rdamp]);
            gl += vl; gr += vr;

            // weicher Begrenzer fuer den Effektweg (greift erst ab 0,8)
            for (float* v : { &gl, &gr })
                if (std::abs (*v) > 0.8f) *v = std::copysign (0.8f + 0.4f * std::tanh ((std::abs (*v) - 0.8f) / 0.4f), *v);

            mixS += 0.002f * (m[mix] - mixS);
            gainS += 0.002f * (gainTarget - gainS);
            const float dry = std::cos (mixS * kPi * 0.5f), wet = std::sin (mixS * kPi * 0.5f);
            L[i] = (inL * dry + gl * wet) * gainS;
            R[i] = (inR * dry + gr * wet) * gainS;
        }
    }

private:
    struct Grain { bool on = false, toFx = false; double pos = 0, inc = 1; float age = 0, length = 1, gl = 0, gr = 0; };

    float window (float x) const
    {
        const float c = 0.5f + 0.47f * m[tilt];
        const float q = x < c ? 0.5f * x / c : 0.5f + 0.5f * (x - c) / (1 - c);
        const float h = std::max (0.0f, 0.5f - 0.5f * std::cos (2 * kPi * q));
        const float s = m[shape];
        return std::pow (h, s < 0.5f ? std::max (0.06f, 2 * s) : 1 + (s - 0.5f) * 10);
    }

    float pickSemis()
    {
        const auto w = padWeights (m[padx], m[pady]);
        const float u = rng.next();
        float semis = m[u < w[0] ? pa : u < w[0] + w[1] ? pb : pc];
        if (m[quant] > 0.5f) semis = std::round (semis);
        static const std::array<int, 6> chords[] = {
            { 1, 0 }, { 3, -12, 0, 12 }, { 3, 0, 7, 12 }, { 3, 0, 4, 7 }, { 3, 0, 3, 7 }, { 3, 0, 2, 7 }, { 3, 0, 5, 7 },
            { 4, 0, 4, 7, 11 }, { 4, 0, 3, 7, 10 }, { 4, 0, 4, 7, 10 }, { 4, 0, 4, 7, 14 }, { 4, 0, 3, 6, 9 }, { 5, 0, 2, 4, 7, 9 } };
        const auto& ch = chords[std::clamp ((int) m[chord], 0, 12)];
        return semis + (float) ch[(size_t) (1 + std::min (ch[0] - 1, (int) (rng.next() * ch[0])))];
    }

    void spawn (float tempo, bool frozen)
    {
        Grain* g = nullptr;
        for (auto& x : grains) if (! x.on) { g = &x; break; }
        if (g == nullptr) return;

        const float seconds = m[sizesync] > 0.5f ? divBeats ((int) m[sizediv]) * 60.0f / tempo : m[size] * 0.001f;
        const float ratio = std::pow (2.0f, pickSemis() / 12.0f);
        const bool rev = rng.next() < m[reverse];
        const float room = (float) len - 8;
        const float slope = (frozen ? 0.0f : 1.0f) + (rev ? ratio : -ratio); // Aenderung des Abstands je Sample
        float length = std::max (32.0f, seconds * sr);
        if (std::abs (slope) * length > room * 0.5f) length = room * 0.5f / std::abs (slope);

        // Abstand hinter dem Schreibkopf so begrenzen, dass das Korn ihn nie ueberholt
        const float lo = 4 + std::max (0.0f, -slope * length), hi = room - std::max (0.0f, slope * length);
        float delay = (m[offset] + rng.next() * m[spray] * 2.0f) * sr;
        delay = std::clamp (delay, lo, std::max (lo, hi));

        double pos = write - (double) delay;
        while (pos < 0) pos += len;
        const float overlap = (m[ratesync] > 0.5f ? tempo / 60.0f / divBeats ((int) m[ratediv]) : m[rate]) * length / sr;
        const float amp = 1.0f / std::sqrt (std::max (1.0f, overlap * 0.5f));
        const float pan = rng.bi() * m[stereo];
        g->pos = pos < len ? pos : 0;
        g->inc = rev ? -ratio : ratio;
        g->age = 0; g->length = length;
        g->gl = amp * std::min (1.0f, 1 - pan); g->gr = amp * std::min (1.0f, 1 + pan);
        g->toFx = rng.next() < m[chain];
        g->on = true;
    }

    void control (float tempo)
    {
        // Modulation: LFOs wirken auf eine Kopie der Parameter, auch gegenseitig (mit Werten des letzten Schritts)
        m = p;
        for (int l = 0; l < 4; ++l)
        {
            const int base = l1shape + l * (l2shape - l1shape);
            const int t[2] = { targetParam ((int) p[(size_t) (base + 4)]), targetParam ((int) p[(size_t) (base + 6)]) };
            const float amt[2] = { p[(size_t) (base + 5)], p[(size_t) (base + 7)] };
            for (int k = 0; k < 2; ++k)
            {
                if (t[k] < 0) continue;
                const auto& d = params()[(size_t) t[k]];
                auto& v = m[(size_t) t[k]];
                const float x = lfoVal[(size_t) l] * amt[k];
                if (d.mid > 0 && d.lo > 0) v *= std::pow (2.0f, x * 3); // Zeiten und Raten: +-3 Oktaven
                else                       v += x * (d.hi - d.lo) * 0.5f;
                v = std::clamp (v, d.lo, d.hi);
            }
        }
        for (int l = 0; l < 4; ++l)
        {
            const int base = l1shape + l * (l2shape - l1shape);
            const float hz = m[(size_t) (base + 2)] > 0.5f ? tempo / 60.0f / divBeats ((int) m[(size_t) (base + 3)]) : m[(size_t) (base + 1)];
            auto& ph = lfoPhase[(size_t) l];
            ph += hz * 16.0f / sr;
            if (ph >= 1) { ph -= std::floor (ph); lfoHeld[(size_t) l] = rng.bi(); }
            float v = 0;
            switch ((int) m[(size_t) base])
            {
                case 0: v = std::sin (2 * kPi * ph); break;
                case 1: v = ph < 0.5f ? 1.0f : -1.0f; break;
                case 2: v = 2 * ph - 1; break;
                case 3: v = 1 - 4 * std::abs (ph - 0.5f); break;
                case 4: v = lfoHeld[(size_t) l]; break;
                default:
                    lfoSmooth[(size_t) l] += std::min (1.0f, hz * 80.0f / sr) * (lfoHeld[(size_t) l] - lfoSmooth[(size_t) l]);
                    v = lfoSmooth[(size_t) l]; break;
            }
            lfoVal[(size_t) l] = v;
        }
        fx[0].set ((int) m[fx1type], m[fx1a], m[fx1b], m[fx1c], m[fx1mix]);
        fx[1].set ((int) m[fx2type], m[fx2a], m[fx2b], m[fx2c], m[fx2mix]);
        echoTarget = std::clamp (m[dsync] > 0.5f ? divBeats ((int) m[ddiv]) * 60.0f / tempo : m[dtime], 0.02f, 4.0f);
        if (echoTime <= 0) echoTime = echoTarget;
        toneCoef = 1 - std::exp (-2 * kPi * std::min (500 * std::pow (32.0f, m[dtone]), sr * 0.45f) / sr);
        gainTarget = std::pow (10.0f, m[gain] / 20.0f);

        for (int i = 0; i < kGrains; ++i)
        {
            const auto& g = grains[(size_t) i];
            float d = (float) write - (float) g.pos;
            if (d < 0) d += (float) len;
            vizPos[(size_t) i].store (std::min (1.0f, d / (8.0f * sr)), std::memory_order_relaxed);
            vizAmp[(size_t) i].store (g.on ? window (g.age / g.length) : 0.0f, std::memory_order_relaxed);
        }
    }

    float sr = 48000, next = 0, fbL = 0, fbR = 0, echoTime = 0, echoTarget = 0.3f, toneCoef = 0.5f, mixS = 0, gainS = 1, gainTarget = 1;
    int len = 0, write = 0, ctrl = 0;
    long long lastStep = -1;
    std::vector<float> buf[2];
    std::array<Grain, kGrains> grains {};
    std::array<float, kNumParams> m {};
    std::array<float, 4> lfoPhase {}, lfoHeld {}, lfoSmooth {}, lfoVal {};
    Fx fx[2];
    Delay echo[2], pre[2];
    Reverb verb;
    float tone[2] {};
    Rng rng;
};

} // namespace scherben
