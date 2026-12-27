// Pulswerk - Klangerzeugung (ohne JUCE).
// 8 Effektstufen, jede mit zwei Step-Sequenzern (Ebene A/B, je 32 Schritte).
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace pw
{
constexpr int kLanes = 8, kLayers = 2, kSteps = 32;
constexpr float kPi = 3.14159265358979f;

enum Lane { Filter, Drive, LoFi, Glitch, Gate, Pan, Delay, Hall };
enum Shape { Hold, Down, Up, Tri, Pluck, Pulse, kShapes };

// Parameter je Stufe
enum LaneParam { On, Type, Base, P1, P2, Mix, Smooth, RateA, LenA, DepthA, RateB, LenB, DepthB, kLaneParams };
enum GlobalParam { InGain, OutGain, DryWet, Swing, FreeBpm, Sync, Limiter, kGlobals };
constexpr int kNumParams = kGlobals + kLanes * kLaneParams;
inline int laneParam (int lane, int p) { return kGlobals + lane * kLaneParams + p; }

struct Def { std::string id, name; float lo, hi, def, mid; const char* choices; };

inline const char* laneName (int l)
{
    static const char* n[] = { "Filter", "Drive", "Lo-Fi", "Glitch", "Gate", "Pan", "Delay", "Hall" };
    return n[l];
}
inline const char* typeChoices (int l)
{
    static const char* c[] = { "Tiefpass|Hochpass|Bandpass|Notch|Phaser|Comb|Vokal|Ringmod|Pitch",
                               "Röhre|Overdrive|Wavefold|Hart", "Bits + Rate|Nur Bits|Nur Rate|Tape-Wow",
                               "Stutter|Reverse|Tape-Stop|Shuffle", "Volume|Ducker|Tremolo",
                               "Panorama|Breite|Haas", "Ping-Pong|Stereo|Tape", "Raum|Halle|Plate" };
    return c[l];
}
inline const char* p1Name (int l) { static const char* n[] = { "Resonanz", "Ton", "Bits", "Slice", "Attack", "Zentrum", "Zeit", "Größe" }; return n[l]; }
inline const char* p2Name (int l) { static const char* n[] = { "Bereich", "Pegel", "Rate", "Fade", "Release", "Weite", "Feedback", "Dämpfung" }; return n[l]; }
constexpr const char* kRates = "1/4|1/8|1/8T|1/16|1/16T|1/32";
inline double stepBeats (int r) { static const double b[] = { 1.0, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 }; return b[std::clamp (r, 0, 5)]; }

inline const std::vector<Def>& params()
{
    static const std::vector<Def> defs = []
    {
        std::vector<Def> d = {
            { "in", "Input dB", -24, 24, 0, 0, nullptr }, { "out", "Output dB", -24, 12, 0, 0, nullptr },
            { "drywet", "Dry/Wet", 0, 1, 1, 0, nullptr }, { "swing", "Swing", 0, 0.6f, 0, 0, nullptr },
            { "bpm", "Freies Tempo", 40, 240, 120, 0, nullptr }, { "sync", "Tempo", 0, 1, 0, 0, "Host|Frei" },
            { "limit", "Limiter", 0, 1, 1, 0, "Aus|An" } };
        static const float base[] = { 0.3f, 0, 0, 0, 0, 0.5f, 0, 0 }, mix[] = { 1, 1, 1, 1, 1, 1, 0.6f, 0.5f };
        static const float a1[] = { 0.35f, 0.6f, 0.5f, 0.4f, 0.05f, 0.5f, 0.3f, 0.6f }, a2[] = { 0.7f, 0.5f, 0.5f, 0.2f, 0.2f, 1.0f, 0.45f, 0.4f };
        for (int l = 0; l < kLanes; ++l)
        {
            const std::string i = "l" + std::to_string (l) + "_", n = std::string (laneName (l)) + " ";
            auto add = [&] (const char* id, const std::string& name, float lo, float hi, float def, const char* ch = nullptr)
            { d.push_back ({ i + id, n + name, lo, hi, def, 0, ch }); };
            add ("on", "An", 0, 1, 0, "Aus|An");
            add ("type", "Typ", 0, 8, 0, typeChoices (l));
            add ("base", "Basis", 0, 1, base[l]);
            add ("p1", p1Name (l), 0, 1, a1[l]);
            add ("p2", p2Name (l), 0, 1, a2[l]);
            add ("mix", "Mix", 0, 1, mix[l]);
            add ("smooth", "Glättung", 0, 1, 0.15f);
            add ("ratea", "Rate A", 0, 5, 3, kRates);
            add ("lena", "Laenge A", 1, 32, 16);
            add ("deptha", "Tiefe A", -1, 1, 0.7f);
            add ("rateb", "Rate B", 0, 5, 1, kRates);
            add ("lenb", "Laenge B", 1, 32, 8);
            add ("depthb", "Tiefe B", -1, 1, 0);
        }
        return d;
    }();
    return defs;
}

struct Pattern
{
    std::array<std::atomic<float>, kSteps> v;
    std::array<std::atomic<int>, kSteps> s;
    Pattern() { clear(); }
    void clear() { for (int i = 0; i < kSteps; ++i) { v[(size_t) i] = 0.0f; s[(size_t) i] = Hold; } }
};

inline float shapeValue (int shape, float t)
{
    switch (shape)
    {
        case Down:  return 1.0f - t;
        case Up:    return t;
        case Tri:   return 1.0f - std::abs (2.0f * t - 1.0f);
        case Pluck: return std::exp (-5.0f * t);
        case Pulse: return t < 0.5f ? 1.0f : 0.0f;
        default:    return 1.0f;
    }
}

struct Rng
{
    uint32_t s;
    explicit Rng (uint32_t seed = 1) : s (seed * 2654435761u + 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (float) (next() >> 8) / 16777216.0f; }
    int i (int n) { return (int) (next() % (uint32_t) n); }
};

struct Line
{
    std::vector<float> b; int w = 0;
    void prepare (int n) { b.assign ((size_t) std::max (n, 4), 0.0f); w = 0; }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); }
    void push (float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    // delay in Samples hinter dem zuletzt geschriebenen Wert
    float read (float delay) const
    {
        const int n = (int) b.size();
        float p = (float) (w - 1) - std::clamp (delay, 0.0f, (float) (n - 2));
        if (p < 0) p += (float) n;
        const int i = (int) p; const float fr = p - (float) i;
        return b[(size_t) (i % n)] * (1 - fr) + b[(size_t) ((i + 1) % n)] * fr;
    }
};

struct Svf
{
    float a = 0, b = 0, lp = 0, bp = 0, hp = 0;
    void run (float x, float g, float k)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, v3 = x - b;
        const float v1 = a1 * a + a2 * v3, v2 = b + a2 * a + g * a2 * v3;
        a = 2 * v1 - a; b = 2 * v2 - b;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
    void reset() { a = b = 0; }
};

class Engine
{
public:
    std::array<float, kNumParams> p {};
    std::array<std::array<Pattern, kLayers>, kLanes> pat;
    std::array<std::atomic<int>, kLanes> order;
    std::array<std::array<std::atomic<int>, kLayers>, kLanes> playStep;
    std::array<std::atomic<float>, kLanes> modOut;
    std::atomic<float> peak { 0.0f };

    Engine()
    {
        for (int i = 0; i < kNumParams; ++i) p[(size_t) i] = params()[(size_t) i].def;
        resetOrder();
        for (auto& a : playStep) for (auto& s : a) s = 0;
        for (auto& m : modOut) m = 0.0f;
    }
    void resetOrder() { for (int i = 0; i < kLanes; ++i) order[(size_t) i] = i; }

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (int c = 0; c < 2; ++c)
        {
            comb[c].prepare ((int) (sr * 0.06f)); pitch[c].prepare ((int) (sr * 0.2f));
            wow[c].prepare ((int) (sr * 0.05f)); glitchBuf[c].prepare ((int) (sr * 8.0f));
            haas[c].prepare ((int) (sr * 0.05f)); echo[c].prepare ((int) (sr * 4.0f));
        }
        static const int fdnLen[8] = { 1117, 1367, 1559, 1823, 2089, 2341, 2617, 2903 };
        static const int apLen[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 8; ++i) fdn[i].prepare ((int) ((float) fdnLen[i] * sr / 44100.0f * 2.2f) + 8);
        for (int i = 0; i < 4; ++i) ap[i].prepare ((int) ((float) apLen[i] * sr / 44100.0f) + 4);
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            comb[c].clear(); pitch[c].clear(); wow[c].clear(); glitchBuf[c].clear(); haas[c].clear(); echo[c].clear();
            svf[c].reset(); v1[c].reset(); v2[c].reset();
            apz[c].fill (0); phFb[c] = driveLp[c] = hold[c] = echoLp[c] = prevIn[c] = 0;
        }
        for (auto& l : fdn) l.clear();
        for (auto& l : ap) l.clear();
        fdnLp.fill (0);
        smooth.fill (0); onGain.fill (0); trem = ring = wowPh = pitchPh = holdPh = 0;
        gStep = -1; gateEnv = 0; gActive = false; gWet = 0; freeBeat = 0; limGain = 1; echoTime = 0;
    }

    // ppq < 0: Host steht, die Sequenzer laufen frei weiter.
    void process (float* l, float* r, int n, double hostBpm, double ppq)
    {
        const bool freeRun = p[Sync] > 0.5f;
        const double bpm = std::clamp (freeRun ? (double) p[FreeBpm] : hostBpm, 20.0, 400.0);
        const double inc = bpm / 60.0 / sr;
        if (! freeRun && ppq >= 0) freeBeat = ppq;
        const float inG = dbGain (p[InGain]), outG = dbGain (p[OutGain]), dw = p[DryWet];
        float pk = 0;

        for (int i = 0; i < n; ++i)
        {
            const float dry0 = l[i], dry1 = r[i];
            float x0 = dry0 * inG, x1 = dry1 * inG;
            beat = freeBeat; freeBeat += inc;

            for (int k = 0; k < kLanes; ++k)
            {
                const int lane = std::clamp (order[(size_t) k].load (std::memory_order_relaxed), 0, kLanes - 1);
                const float target = par (lane, On) > 0.5f ? 1.0f : 0.0f;
                float& og = onGain[(size_t) lane];
                og += (target - og) * 0.004f;
                const float m = modulation (lane);
                if (og < 0.0001f) continue;
                float y0 = x0, y1 = x1;
                const float wet = par (lane, Mix) * og;
                switch (lane)
                {
                    case Filter: doFilter (y0, y1, m); break;
                    case Drive:  doDrive (y0, y1, m); break;
                    case LoFi:   doLoFi (y0, y1, m); break;
                    case Glitch: doGlitch (y0, y1, m, bpm); break;
                    case Gate:   doGate (y0, y1, m, inc); break;
                    case Pan:    doPan (y0, y1, m); break;
                    case Delay:  doDelay (y0, y1, m, bpm); x0 += y0 * wet; x1 += y1 * wet; continue;
                    case Hall:   doHall (y0, y1, m);       x0 += y0 * wet; x1 += y1 * wet; continue;
                }
                x0 += (y0 - x0) * wet; x1 += (y1 - x1) * wet;
            }

            float o0 = (dry0 + (x0 - dry0) * dw) * outG, o1 = (dry1 + (x1 - dry1) * dw) * outG;
            if (! std::isfinite (o0) || ! std::isfinite (o1)) { reset(); o0 = o1 = 0; }
            if (p[Limiter] > 0.5f)
            {
                const float a = std::max (std::abs (o0), std::abs (o1)), want = a > 0.98f ? 0.98f / a : 1.0f;
                limGain = want < limGain ? want : limGain + (want - limGain) * 0.0005f;
                o0 *= limGain; o1 *= limGain;
            }
            l[i] = o0; r[i] = o1;
            pk = std::max (pk, std::max (std::abs (o0), std::abs (o1)));
        }
        peak = pk;
    }

private:
    float par (int lane, int id) const { return p[(size_t) laneParam (lane, id)]; }
    static float dbGain (float db) { return std::pow (10.0f, db / 20.0f); }

    // Schritt und Position eines Sequenzers, Swing verschiebt jeden zweiten Schritt.
    void position (int lane, int layer, long long& step, float& frac) const
    {
        const double sb = stepBeats ((int) par (lane, layer == 0 ? RateA : RateB));
        const double pos = std::max (0.0, beat) / sb;
        const double pair = std::floor (pos / 2.0), in = pos - pair * 2.0, split = 1.0 + p[Swing] * 0.66;
        if (in < split) { step = (long long) pair * 2;     frac = (float) (in / split); }
        else            { step = (long long) pair * 2 + 1; frac = (float) ((in - split) / (2.0 - split)); }
    }

    float modulation (int lane)
    {
        float v = par (lane, Base);
        for (int y = 0; y < kLayers; ++y)
        {
            long long step; float frac;
            position (lane, y, step, frac);
            const int len = std::max (1, (int) (par (lane, y == 0 ? LenA : LenB) + 0.5f));
            const int idx = (int) (step % len);
            playStep[(size_t) lane][(size_t) y].store (idx, std::memory_order_relaxed);
            const auto& pt = pat[(size_t) lane][(size_t) y];
            const float sv = pt.v[(size_t) idx].load (std::memory_order_relaxed)
                           * shapeValue (pt.s[(size_t) idx].load (std::memory_order_relaxed), frac);
            v += sv * par (lane, y == 0 ? DepthA : DepthB);
        }
        v = std::clamp (v, 0.0f, 1.0f);
        const float ms = 0.5f + par (lane, Smooth) * par (lane, Smooth) * 120.0f;
        float& s = smooth[(size_t) lane];
        s += (v - s) * (1.0f - std::exp (-1000.0f / (ms * sr)));
        modOut[(size_t) lane].store (s, std::memory_order_relaxed);
        return s;
    }

    void doFilter (float& a, float& b, float m)
    {
        const int type = (int) par (Filter, Type);
        const float res = par (Filter, P1), range = par (Filter, P2);
        float* io[2] = { &a, &b };
        const float hz = std::min (40.0f * std::exp2 (m * (4.0f + 4.8f * range)), sr * 0.45f);
        const float g = std::tan (kPi * hz / sr), k = 2.0f - 1.9f * res;
        if (type <= 3)
        {
            for (int c = 0; c < 2; ++c)
            {
                svf[c].run (*io[c], g, k);
                *io[c] = type == 0 ? svf[c].lp : type == 1 ? svf[c].hp : type == 2 ? svf[c].bp * (0.6f + k * 0.4f) : svf[c].lp + svf[c].hp;
            }
        }
        else if (type == 4)
        {
            const float t = std::tan (kPi * std::min (hz, sr * 0.4f) / sr), co = (t - 1) / (t + 1);
            for (int c = 0; c < 2; ++c)
            {
                float x = *io[c] + phFb[c] * res * 0.85f;
                for (auto& z : apz[c]) { const float y = co * x + z; z = x - co * y; x = y; }
                phFb[c] = x;
                *io[c] = 0.6f * (*io[c] + x);
            }
        }
        else if (type == 5)
        {
            const float d = sr / std::max (hz * 0.5f + 40.0f, 20.0f);
            for (int c = 0; c < 2; ++c)
            {
                const float y = *io[c] + comb[c].read (d) * (0.4f + res * 0.55f);
                comb[c].push (y);
                *io[c] = y * (1.0f - res * 0.5f);
            }
        }
        else if (type == 6)
        {
            static const float f1[5] = { 730, 530, 270, 570, 300 }, f2[5] = { 1090, 1840, 2290, 840, 870 };
            const float pos = m * 3.999f; const int i0 = (int) pos; const float fr = pos - (float) i0;
            const float sh = 0.7f + range * 0.6f;
            const float g1 = std::tan (kPi * (f1[i0] + (f1[i0 + 1] - f1[i0]) * fr) * sh / sr);
            const float g2 = std::tan (kPi * (f2[i0] + (f2[i0 + 1] - f2[i0]) * fr) * sh / sr);
            const float q = 0.3f - res * 0.22f;
            for (int c = 0; c < 2; ++c)
            {
                v1[c].run (*io[c], g1, q); v2[c].run (*io[c], g2, q);
                *io[c] = (v1[c].bp + v2[c].bp * 0.7f) * q * 2.5f;
            }
        }
        else if (type == 7)
        {
            ring += std::min (20.0f * std::exp2 (m * (3.0f + 4.0f * range)), sr * 0.4f) / sr;
            ring -= std::floor (ring);
            const float o = std::sin (2 * kPi * ring);
            for (auto* s : io) *s = *s * (1 - res) * 0.3f + *s * o * (0.7f + res * 0.3f);
        }
        else
        {
            const float semis = std::round ((m * 2.0f - 1.0f) * (range * 24.0f));
            const float ratio = std::exp2 (semis / 12.0f), win = sr * (0.03f + 0.07f * (1 - res));
            pitchPh += (1.0f - ratio) / win; pitchPh -= std::floor (pitchPh);
            const float ph2 = pitchPh + 0.5f - std::floor (pitchPh + 0.5f);
            const float w1 = std::sin (kPi * pitchPh), w2 = std::sin (kPi * ph2);
            for (int c = 0; c < 2; ++c)
            {
                pitch[c].push (*io[c]);
                *io[c] = pitch[c].read (pitchPh * win) * w1 * w1 + pitch[c].read (ph2 * win) * w2 * w2;
            }
        }
    }

    static float shaper (int type, float x)
    {
        switch (type)
        {
            case 0:  return x >= 0 ? std::tanh (x) : std::tanh (0.7f * x) / 0.85f;
            case 1:  return (2.0f / kPi) * std::atan (x * 1.6f);
            case 2:  return std::sin (x);
            default: return std::clamp (x, -0.8f, 0.8f);
        }
    }

    void doDrive (float& a, float& b, float m)
    {
        const int type = (int) par (Drive, Type);
        const float gain = 1.0f + m * m * 30.0f, tone = par (Drive, P1), level = 0.25f + par (Drive, P2) * 1.0f;
        const float coef = 1.0f - std::exp (-2 * kPi * std::min (800.0f * std::exp2 (tone * 4.6f), sr * 0.45f) / sr);
        const float comp = level / std::sqrt (1.0f + m * 5.0f);
        float* io[2] = { &a, &b };
        for (int c = 0; c < 2; ++c)
        {
            const float x = *io[c];
            // 2x Oversampling gegen Aliasing
            const float y = 0.5f * (shaper (type, (prevIn[c] + x) * 0.5f * gain) + shaper (type, x * gain));
            prevIn[c] = x;
            driveLp[c] += (y - driveLp[c]) * coef;
            *io[c] = driveLp[c] * comp * 1.3f;
        }
    }

    void doLoFi (float& a, float& b, float m)
    {
        const int type = (int) par (LoFi, Type);
        float* io[2] = { &a, &b };
        if (type == 3)
        {
            wowPh += (0.6f + par (LoFi, P2) * 6.0f) / sr; wowPh -= std::floor (wowPh);
            const float d = sr * 0.004f * (1.0f + m * 2.5f * (0.5f + 0.5f * std::sin (2 * kPi * wowPh)));
            const float levels = std::exp2 (6.0f + par (LoFi, P1) * 8.0f);
            for (int c = 0; c < 2; ++c) { wow[c].push (*io[c]); *io[c] = std::round (wow[c].read (d) * levels) / levels; }
            return;
        }
        const float levels = std::exp2 (std::max (1.5f, 14.0f - m * (9.0f + par (LoFi, P1) * 8.0f)));
        const float down = 1.0f + m * m * par (LoFi, P2) * 60.0f;
        holdPh += 1.0f;
        const bool take = type == 1 || holdPh >= down;
        if (holdPh >= down) holdPh -= down;
        for (int c = 0; c < 2; ++c)
        {
            if (take) hold[c] = *io[c];
            *io[c] = type == 2 ? hold[c] : std::round (hold[c] * levels) / levels;
        }
    }

    // Schritt mit Wert > 0 loest den Effekt aus; hoeherer Wert = kuerzere Slices.
    void doGlitch (float& a, float& b, float m, double bpm)
    {
        glitchBuf[0].push (a); glitchBuf[1].push (b);
        long long step; float frac;
        position (Glitch, 0, step, frac);
        const float stepLen = (float) (stepBeats ((int) par (Glitch, RateA)) * 60.0 / bpm) * sr;
        const bool active = m > 0.08f;
        if (active && ! gActive) { gPos = 0; gRead = 0; gRng = Rng ((uint32_t) step + 7u); gOffset = (float) (1 + gRng.i (7)); }
        if (active && step != gStep) gOffset = (float) (1 + gRng.i (7));
        gStep = step; gActive = active;
        gWet += ((active ? 1.0f : 0.0f) - gWet) * (1.0f - std::exp (-1.0f / (sr * (0.001f + par (Glitch, P2) * 0.02f))));
        if (gWet < 0.001f) { gPos += 1; return; }

        const int type = (int) par (Glitch, Type);
        const int div = 1 << std::clamp ((int) (m * 3.0f + par (Glitch, P1) * 2.0f), 0, 4);
        const float slice = std::clamp (stepLen / (float) div * (type == 3 ? 1.0f : 2.0f), 64.0f, sr * 2.0f);
        const float ph = std::fmod (gPos, slice);
        float delay;
        if (type == 0)      delay = slice * std::floor (gPos / slice);   // ersten Slice wiederholen
        else if (type == 1) delay = 2.0f * ph;
        else if (type == 2) { gRead += std::max (0.0f, 1.0f - gPos / (slice * (1.0f + par (Glitch, P1) * 3.0f))); delay = gPos - gRead; }
        else                delay = gOffset * stepLen;
        const float edge = std::min ({ 1.0f, ph / 64.0f, (slice - ph) / 64.0f });
        float env = type == 2 ? std::max (0.0f, 1.0f - gPos / (slice * (2.0f + par (Glitch, P1) * 4.0f))) : std::max (0.0f, edge);
        if (type == 0 && gPos < slice) env = 1.0f;
        a += (glitchBuf[0].read (delay) * env - a) * gWet;
        b += (glitchBuf[1].read (delay) * env - b) * gWet;
        gPos += 1;
    }

    void doGate (float& a, float& b, float m, double inc)
    {
        const int type = (int) par (Gate, Type);
        const float att = 0.2f + par (Gate, P1) * 60.0f, rel = 1.0f + par (Gate, P2) * 250.0f;
        float want = type == 1 ? 1.0f - m : m;
        if (type == 2)
        {
            trem += (float) inc * 4.0f; trem -= std::floor (trem);
            want = 1.0f - m * (0.5f + 0.5f * std::sin (2 * kPi * trem));
        }
        float& e = gateEnv;
        e += (want - e) * (1.0f - std::exp (-1000.0f / ((want > e ? att : rel) * sr)));
        a *= e; b *= e;
    }

    void doPan (float& a, float& b, float m)
    {
        const int type = (int) par (Pan, Type);
        const float pos = std::clamp ((par (Pan, P1) - 0.5f) + (m - 0.5f) * 2.0f * par (Pan, P2), -1.0f, 1.0f);
        if (type == 0)
        {
            const float ang = (pos + 1.0f) * 0.25f * kPi;
            a *= std::cos (ang) * 1.414f; b *= std::sin (ang) * 1.414f;
        }
        else if (type == 1)
        {
            haas[0].push (0.5f * (a + b));                 // macht auch Mono-Signale breit
            const float mid = 0.5f * (a + b);
            const float side = (0.5f * (a - b) * (1.0f + par (Pan, P2)) + haas[0].read (sr * 0.012f) * par (Pan, P2) * 0.6f) * m;
            a = mid + side; b = mid - side;
        }
        else
        {
            haas[0].push (a); haas[1].push (b);
            const float d = std::abs (pos) * sr * 0.025f;
            if (pos > 0) a = haas[0].read (d); else b = haas[1].read (d);
        }
    }

    void doDelay (float& a, float& b, float m, double bpm)
    {
        static const float beats[] = { 0.125f, 0.25f, 0.333333f, 0.375f, 0.5f, 0.666667f, 0.75f, 1.0f, 1.5f, 2.0f };
        const int type = (int) par (Delay, Type);
        const float want = std::min (beats[std::clamp ((int) (par (Delay, P1) * 9.99f), 0, 9)] * 60.0f / (float) bpm * sr, sr * 3.9f);
        echoTime = echoTime <= 0 ? want : echoTime + (want - echoTime) * 0.0007f;
        const float fb = par (Delay, P2) * 0.92f;
        const float d0 = echo[0].read (echoTime - 1), d1 = echo[1].read (echoTime - 1);
        const float c = type == 2 ? 0.25f : 0.7f;
        echoLp[0] += (d0 - echoLp[0]) * c; echoLp[1] += (d1 - echoLp[1]) * c;
        float f0 = echoLp[0] * fb, f1 = echoLp[1] * fb;
        if (type == 2) { f0 = std::tanh (f0); f1 = std::tanh (f1); }
        const float s0 = a * m, s1 = b * m;
        if (type == 0) { echo[0].push (0.5f * (s0 + s1) + f1); echo[1].push (f0); }
        else           { echo[0].push (s0 + f0); echo[1].push (s1 + f1); }
        a = d0; b = d1;
    }

    void doHall (float& a, float& b, float m)
    {
        const int type = (int) par (Hall, Type);
        const float size = par (Hall, P1), damp = 1.0f - par (Hall, P2) * 0.85f;
        float in = 0.5f * (a + b) * m;
        for (int i = 0; i < 4; ++i)
        {
            const float d = ap[i].read ((float) ap[i].b.size() - 4);
            const float y = d - 0.6f * in;
            ap[i].push (in + 0.6f * y);
            in = y;
        }
        const float scale = (type == 0 ? 0.35f + size * 0.5f : type == 1 ? 0.9f + size * 1.2f : 0.6f + size * 0.6f) * sr / 44100.0f;
        const float fb = type == 0 ? 0.6f + size * 0.25f : type == 1 ? 0.78f + size * 0.19f : 0.72f + size * 0.22f;
        static const int len[8] = { 1117, 1367, 1559, 1823, 2089, 2341, 2617, 2903 };
        float d[8], sum = 0;
        for (int i = 0; i < 8; ++i) { d[i] = fdn[i].read ((float) len[i] * scale); sum += d[i]; }
        for (int i = 0; i < 8; ++i)
        {
            float v = d[i] - sum * 0.25f;                 // Householder-Matrix
            fdnLp[(size_t) i] += (v - fdnLp[(size_t) i]) * damp;
            fdn[i].push (in + fdnLp[(size_t) i] * fb);
        }
        a = 0.35f * (d[0] - d[2] + d[4] - d[6]);
        b = 0.35f * (d[1] - d[3] + d[5] - d[7]);
    }

    float sr = 48000, trem = 0, ring = 0, wowPh = 0, pitchPh = 0, holdPh = 0, gateEnv = 0, limGain = 1, echoTime = 0;
    float gPos = 0, gRead = 0, gWet = 0, gOffset = 1;
    double freeBeat = 0, beat = 0;
    long long gStep = -1;
    bool gActive = false;
    Rng gRng { 1 };
    Line comb[2], pitch[2], wow[2], glitchBuf[2], haas[2], echo[2], fdn[8], ap[4];
    Svf svf[2], v1[2], v2[2];
    std::array<float, 6> apz[2] {};
    std::array<float, 8> fdnLp {};
    std::array<float, kLanes> smooth {}, onGain {};
    float phFb[2] {}, driveLp[2] {}, hold[2] {}, echoLp[2] {}, prevIn[2] {};
};
} // namespace pw
