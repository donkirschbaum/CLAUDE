#pragma once
// Fuenfklang: eigenstaendige DSP (keine JUCE-Abhaengigkeit, separat testbar).
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace fk
{
constexpr double kPi = 3.14159265358979323846;

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }

struct Params
{
    float gainDb = 0.0f;
    float cutoffHz = 12000.0f;
    float resonance = 0.15f;       // 0..1
    float note = 36.0f;            // MIDI-Note von Resonator 1
    std::array<float, 4> offsets { 7.0f, 12.0f, 16.0f, 19.0f };
    float decaySec = 1.5f;
    float damping = 0.3f;          // 0..1
    float spreadCents = 6.0f;
    float envSemis = 0.0f;
    float envAttackMs = 10.0f;
    float envReleaseMs = 200.0f;
    float compAmount = 0.4f;       // 0..1
    float mix = 0.5f;
    float lowDb = 0.0f, midDb = 0.0f, highDb = 0.0f;
    float outputDb = 0.0f;
};

// Zustandsvariabler Tiefpass (TPT)
struct Svf
{
    float s1 = 0, s2 = 0;
    float process (float x, float g, float k)
    {
        const float hp = (x - (g + k) * s1 - s2) / (1.0f + g * (g + k));
        const float bp = g * hp + s1;
        const float lp = g * bp + s2;
        s1 = g * hp + bp;
        s2 = g * bp + lp;
        return lp;
    }
    void reset() { s1 = s2 = 0; }
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = float (B0 / A0); b1 = float (B1 / A0); b2 = float (B2 / A0);
        a1 = float (A1 / A0); a2 = float (A2 / A0);
    }
    // RBJ Audio-EQ-Cookbook
    void peak (double fs, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / fs;
        const double al = std::sin (w) / (2 * q), c = std::cos (w);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void shelf (double fs, double f, double db, bool high)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / fs;
        const double c = std::cos (w), s = high ? -1.0 : 1.0;
        const double beta = std::sin (w) * std::sqrt (2.0 * A);
        set (A * ((A + 1) - s * (A - 1) * c + beta),
             s * 2 * A * ((A - 1) - s * (A + 1) * c),
             A * ((A + 1) - s * (A - 1) * c - beta),
             (A + 1) + s * (A - 1) * c + beta,
             s * -2 * ((A - 1) + s * (A + 1) * c),
             (A + 1) + s * (A - 1) * c - beta);
    }
};

// Karplus-Strong-Resonator mit gestimmter, gedaempfter Rueckkopplung
class Resonator
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        size_t n = 1;
        while (n < size_t (fs / 15.0) + 8) n <<= 1;
        buf.assign (n, 0.0f);
        mask = n - 1;
        reset();
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); pos = 0; lp = 0; }

    void setTarget (double freq, float decaySec, float damping)
    {
        freq = std::clamp (freq, 20.0, fs * 0.22);
        // Grenzfrequenz relativ zum Grundton: 128x (hell) bis 12x (dumpf)
        const double fc = freq * std::pow (2.0, 7.0 - 3.4 * damping);
        const double a = std::exp (-2 * kPi * std::min (fc, fs * 0.45) / fs);
        const double w = 2 * kPi * freq / fs;
        const double filterDelay = std::atan2 (a * std::sin (w), 1.0 - a * std::cos (w)) / w;
        const double mag = (1.0 - a) / std::sqrt (1.0 - 2.0 * a * std::cos (w) + a * a);
        // Verlust des Daempfungsfilters beim Grundton ausgleichen
        const double g = std::pow (10.0, -3.0 / (freq * decaySec)) / mag;
        coef = float (a);
        feedback = float (std::min (g, 0.9995));
        delayTarget = float (std::max (2.0, fs / freq - filterDelay));
        const float eff = float (feedback * mag);
        inGain = std::max (0.06f, std::sqrt (std::max (0.0f, 1.0f - eff * eff)));
        if (delay <= 0) delay = delayTarget;
    }

    float process (float x)
    {
        delay += 0.002f * (delayTarget - delay); // weiches Gleiten

        const float rp = float (pos + buf.size()) - delay;
        const size_t i = size_t (rp);
        const float t = rp - float (i);
        // Lagrange 3. Ordnung
        const float y0 = buf[(i - 1) & mask], y1 = buf[i & mask],
                    y2 = buf[(i + 1) & mask], y3 = buf[(i + 2) & mask];
        const float c1 = y2 - y0 / 3.0f - y1 / 2.0f - y3 / 6.0f;
        const float c2 = (y0 + y2) / 2.0f - y1;
        const float c3 = (y3 - y0) / 6.0f + (y1 - y2) / 2.0f;
        const float d = ((c3 * t + c2) * t + c1) * t + y1;

        lp = (1.0f - coef) * d + coef * lp;
        if (std::fabs (lp) < 1.0e-15f) lp = 0.0f;
        const float out = x * inGain + feedback * lp;
        buf[pos] = out;
        pos = (pos + 1) & mask;
        return out;
    }

private:
    std::vector<float> buf;
    size_t mask = 0, pos = 0;
    double fs = 44100.0;
    float delay = 0, delayTarget = 100, feedback = 0.9f, coef = 0.2f, inGain = 0.3f, lp = 0;
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& ch : res)
            for (auto& r : ch) r.prepare (fs);
        reset();
    }

    void reset()
    {
        for (auto& ch : res)
            for (auto& r : ch) r.reset();
        for (int c = 0; c < 2; ++c)
        {
            svf[c].reset(); low[c].reset(); mid[c].reset(); high[c].reset();
            dcX[c] = dcY[c] = 0;
        }
        env = compEnv = 0;
        counter = 0;
        smoothInit = false;
    }

    void setParams (const Params& p)
    {
        params = p;
        for (int c = 0; c < 2; ++c)
        {
            low[c].shelf (fs, 150.0, p.lowDb, false);
            mid[c].peak (fs, 1000.0, 0.7, p.midDb);
            high[c].shelf (fs, std::min (5000.0, fs * 0.4), p.highDb, true);
        }
    }

    float envelope() const { return env; }

    // right darf nullptr sein (Mono)
    void process (float* left, float* right, int numSamples)
    {
        const Params& p = params;
        const float gain = dbToGain (p.gainDb), out = dbToGain (p.outputDb);
        const float g = float (std::tan (kPi * std::min (double (p.cutoffHz), fs * 0.45) / fs));
        const float k = 2.0f - 1.9f * p.resonance;
        const float att = float (std::exp (-1.0 / (0.001 * p.envAttackMs * fs)));
        const float rel = float (std::exp (-1.0 / (0.001 * p.envReleaseMs * fs)));
        const float cAtt = float (std::exp (-1.0 / (0.003 * fs)));
        const float cRel = float (std::exp (-1.0 / (0.120 * fs)));
        const float thresholdDb = -6.0f - 18.0f * p.compAmount;
        const float slope = p.compAmount * 0.85f;
        const float makeup = dbToGain (-thresholdDb * slope * 0.5f);
        const float smooth = float (1.0 - std::exp (-1.0 / (0.02 * fs)));

        if (! smoothInit)
        {
            sGain = gain; sOut = out; sMix = p.mix; sG = g;
            smoothInit = true;
        }

        const int channels = right != nullptr ? 2 : 1;
        float* io[2] = { left, right };

        for (int n = 0; n < numSamples; ++n)
        {
            sGain += smooth * (gain - sGain);
            sOut += smooth * (out - sOut);
            sMix += smooth * (p.mix - sMix);
            sG += smooth * (g - sG);

            float dry[2] = { left[n], right != nullptr ? right[n] : left[n] };

            const float level = std::max (std::fabs (dry[0]), std::fabs (dry[1]));
            const float ec = level > env ? att : rel;
            env = level + ec * (env - level);

            if (counter-- <= 0)
            {
                counter = 15;
                retune();
            }

            float wet[2] = { 0, 0 };
            for (int c = 0; c < channels; ++c)
            {
                // Gain-Stufe: ueber 0 dBFS weiche Saettigung
                const float driven = std::tanh (dry[c] * sGain);
                const float filtered = svf[c].process (driven, sG, k);
                float sum = 0;
                for (auto& r : res[c]) sum += r.process (filtered);
                sum *= 0.4f;
                const float hp = sum - dcX[c] + 0.9985f * dcY[c];
                dcX[c] = sum;
                dcY[c] = std::fabs (hp) < 1.0e-15f ? 0.0f : hp;
                wet[c] = hp;
            }

            // Stereo-verkoppelter Kompressor/Limiter
            const float peak = std::max (std::fabs (wet[0]), std::fabs (wet[1]));
            const float cc = peak > compEnv ? cAtt : cRel;
            compEnv = peak + cc * (compEnv - peak);
            const float levelDb = 20.0f * std::log10 (compEnv + 1.0e-9f);
            const float over = std::max (0.0f, levelDb - thresholdDb);
            const float cg = dbToGain (-over * slope) * makeup;

            for (int c = 0; c < channels; ++c)
            {
                float w = wet[c] * cg;
                const float a = std::fabs (w);
                if (a > 0.8f) w = std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.0f), w);
                float y = dry[c] * (1.0f - sMix) + w * sMix;
                y = high[c].process (mid[c].process (low[c].process (y)));
                io[c][n] = y * sOut;
            }
        }
    }

private:
    void retune()
    {
        const Params& p = params;
        const float envShift = p.envSemis * std::min (1.0f, env * 2.0f);
        for (int c = 0; c < 2; ++c)
            for (int v = 0; v < 5; ++v)
            {
                const float off = v == 0 ? 0.0f : p.offsets[size_t (v - 1)];
                const float side = (c == 0 ? -0.5f : 0.5f) * p.spreadCents / 100.0f;
                const double note = p.note + off + envShift + side;
                const double freq = 440.0 * std::pow (2.0, (note - 69.0) / 12.0);
                res[c][size_t (v)].setTarget (freq, p.decaySec, p.damping);
            }
    }

    Params params;
    double fs = 44100.0;
    std::array<std::array<Resonator, 5>, 2> res;
    Svf svf[2];
    Biquad low[2], mid[2], high[2];
    float dcX[2] {}, dcY[2] {};
    float env = 0, compEnv = 0, sGain = 1, sOut = 1, sMix = 0.5f, sG = 0.5f;
    int counter = 0;
    bool smoothInit = false;
};
} // namespace fk
