// TROMMEL-8 – Klangerzeugung und Sequencer-Logik (ohne JUCE, eigenständig testbar).
// Acht analog modellierte Kanäle mit je 7 Klangreglern (dazu Pan und Volume im Mixer):
// Kick, Drum 1, Drum 2, Multi, Snare, Hi-Hat 1, Hi-Hat 2, Clap.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace t8
{
constexpr int kVoices = 8;
constexpr int kSteps  = 16;
constexpr int kKnobs  = 7;
constexpr float kTwoPi = 6.283185307179586f;

enum Type { Kick = 0, Drum1, Drum2, Multi, Snare, Hat1, Hat2, Clap };

inline bool isHat (int v) { return v == Hat1 || v == Hat2; }

inline const char* voiceName (int v)
{
    static const char* n[kVoices] = { "Kick", "Drum 1", "Drum 2", "Multi", "Snare", "Hi-Hat 1", "Hi-Hat 2", "Clap" };
    return n[v];
}

inline const char* voiceId (int v)
{
    static const char* n[kVoices] = { "kick", "drum1", "drum2", "multi", "snare", "hh1", "hh2", "clap" };
    return n[v];
}

// Reglerbezeichnungen: kurz (Bedienfeld) und lang (Automation)
inline const char* knobName (int v, int k)
{
    static const char* n[kVoices][kKnobs] = {
        { "Decay", "Pitch", "Bend", "Time", "Wave", "Noise", "Attack" },
        { "Decay", "Pitch", "Bend", "Attack", "FM Int", "FM Freq", "Wave" },
        { "Decay", "Pitch", "Bend", "Attack", "FM Int", "FM Freq", "Wave" },
        { "Decay", "Pitch", "Bend", "Attack", "Pitch 2", "Pitch 3", "Highpass" },
        { "Dec Rev", "Reverb", "Dec Noise", "Noise", "Attack", "Reso", "Filter" },
        { "Decay", "Filter", "Bend", "Attack", "Reso", "Mix", "Pitch" },
        { "Decay", "Filter", "Bend", "Attack", "Reso", "Mix", "Pitch" },
        { "Dec Rev", "Reverb", "Clap", "Color", "Noise", "Reso", "Filter" } };
    return n[v][k];
}

inline const char* knobLongName (int v, int k)
{
    static const char* n[kVoices][kKnobs] = {
        { "Decay", "Pitch", "Bend", "Time", "Wave", "Noise", "Attack" },
        { "Decay", "Pitch", "Bend", "Attack", "FM Intensity", "FM Frequency", "Wave" },
        { "Decay", "Pitch", "Bend", "Attack", "FM Intensity", "FM Frequency", "Wave" },
        { "Decay", "Pitch", "Bend", "Attack", "Pitch 2", "Pitch 3", "Highpass" },
        { "Reverb Decay", "Reverb", "Noise Decay", "Noise", "Attack", "Resonance", "Filter" },
        { "Decay", "Filter", "Bend", "Attack", "Resonance", "Mix", "Pitch" },
        { "Decay", "Filter", "Bend", "Attack", "Resonance", "Mix", "Pitch" },
        { "Reverb Decay", "Reverb", "Clap", "Noise Color", "Noise", "Resonance", "Filter" } };
    return n[v][k];
}

inline const char* knobId (int v, int k)
{
    static const char* n[kVoices][kKnobs] = {
        { "decay", "pitch", "bend", "time", "wave", "noise", "attack" },
        { "decay", "pitch", "bend", "attack", "fmint", "fmfreq", "wave" },
        { "decay", "pitch", "bend", "attack", "fmint", "fmfreq", "wave" },
        { "decay", "pitch", "bend", "attack", "pitch2", "pitch3", "highpass" },
        { "revdecay", "reverb", "noisedecay", "noise", "attack", "reso", "filter" },
        { "decay", "filter", "bend", "attack", "reso", "mix", "pitch" },
        { "decay", "filter", "bend", "attack", "reso", "mix", "pitch" },
        { "revdecay", "reverb", "clap", "color", "noise", "reso", "filter" } };
    return n[v][k];
}

// Bend-Regler (außer Kick) sind bipolar: Mitte = keine Modulation
inline bool knobBipolar (int v, int k) { return k == 2 && (v == Drum1 || v == Drum2 || v == Multi || isHat (v)); }

inline float knobDefault (int v, int k)
{
    static const float d[kVoices][kKnobs] = {
        { 0.60f, 0.30f, 0.45f, 0.50f, 0.15f, 0.25f, 0.40f },   // Kick
        { 0.68f, 0.30f, 0.62f, 0.30f, 0.00f, 0.50f, 0.10f },   // Drum 1
        { 0.60f, 0.30f, 0.60f, 0.35f, 0.15f, 0.75f, 0.00f },   // Drum 2
        { 0.61f, 0.61f, 0.50f, 0.20f, 0.72f, 0.00f, 0.30f },   // Multi (Cowbell)
        { 0.40f, 0.15f, 0.60f, 0.55f, 0.60f, 0.75f, 0.21f },   // Snare
        { 0.50f, 0.75f, 0.50f, 0.30f, 0.20f, 0.55f, 0.50f },   // Hi-Hat 1
        { 0.55f, 0.72f, 0.50f, 0.25f, 0.20f, 0.55f, 0.55f },   // Hi-Hat 2
        { 0.35f, 0.25f, 0.60f, 0.60f, 0.50f, 0.30f, 0.50f } }; // Clap
    return d[v][k];
}

// Bereich für die Klang-Zufallsfunktion: brauchbare Klänge statt Extremwerte
inline void knobRandomRange (int v, int k, float& lo, float& hi)
{
    static const float r[kVoices][kKnobs][2] = {
        { {.35f,.85f}, {.15f,.45f}, {.2f,.7f},  {.3f,.7f},  {0,.5f},    {0,.6f},   {0,.8f} },
        { {.4f,.8f},   {.1f,.6f},   {.35f,.75f},{0,.7f},    {0,.5f},    {0,1},     {0,.5f} },
        { {.4f,.8f},   {.1f,.6f},   {.35f,.75f},{0,.7f},    {0,.5f},    {0,1},     {0,.5f} },
        { {.35f,.75f}, {.35f,.8f},  {.35f,.7f}, {0,.6f},    {0,1},      {0,1},     {.1f,.6f} },
        { {.2f,.7f},   {0,.4f},     {.3f,.8f},  {.3f,.9f},  {.3f,.9f},  {.5f,.9f}, {.1f,.4f} },
        { {.2f,.75f},  {.5f,.95f},  {.3f,.7f},  {0,.6f},    {0,.6f},    {.2f,1},   {.25f,.8f} },
        { {.2f,.75f},  {.5f,.95f},  {.3f,.7f},  {0,.6f},    {0,.6f},    {.2f,1},   {.25f,.8f} },
        { {.2f,.7f},   {0,.5f},     {.2f,1},    {0,1},      {.2f,.8f},  {0,.6f},   {.3f,.75f} } };
    lo = r[v][k][0]; hi = r[v][k][1];
}

constexpr float kLevelDefault = 0.75f;

/* ---------- Bausteine ---------- */
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float bi()  { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    float uni() { return 0.5f * (bi() + 1.0f); }
};

// Zustandsvariablenfilter (TPT / Zavalishin)
struct SVF
{
    float a1 = 0, a2 = 0, a3 = 0, k = 1, ic1 = 0, ic2 = 0;
    float lp = 0, bp = 0, hp = 0;
    void set (float fc, float q, float sr)
    {
        fc = std::max (10.0f, std::min (fc, 0.45f * sr));
        const float g = std::tan (3.14159265f * fc / sr);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void reset() { ic1 = ic2 = lp = bp = hp = 0; }
    void process (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
};

// Abklingfaktor pro Sample für eine Zeit bis -60 dB
inline float t60 (float seconds, float sr) { return std::exp (-6.9077553f / (std::max (seconds, 0.0005f) * sr)); }

// Bandbegrenzte Rechteckwelle (PolyBLEP)
inline float blep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
inline float squareBL (float ph, float dt)
{
    dt = std::min (dt, 0.49f);
    float s = ph < 0.5f ? 1.0f : -1.0f;
    s += blep (ph, dt);
    float p2 = ph + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;
    s -= blep (p2, dt);
    return s;
}

// Sinus -> Rechteck mit zunehmender Übersteuerung
inline float waveShape (float sine, float wave)
{
    if (wave <= 0.001f) return sine;
    const float g = 1.0f + 18.0f * wave * wave;
    return std::tanh (sine * g) / std::tanh (g);
}

// Kleiner Kunsthall (4 Kammfilter, 2 Allpässe)
class FakeVerb
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        static const float combMs[4] = { 23.3f, 29.1f, 33.7f, 37.9f };
        static const float apMs[2] = { 5.0f, 1.7f };
        for (int i = 0; i < 4; ++i) { comb[i].assign ((size_t) (combMs[i] * 0.001f * sr) + 1, 0.0f); cpos[i] = 0; damp[i] = 0; }
        for (int i = 0; i < 2; ++i) { ap[i].assign ((size_t) (apMs[i] * 0.001f * sr) + 1, 0.0f); apos[i] = 0; }
        setDecay (1.0f);
    }
    void setDecay (float seconds)
    {
        for (int i = 0; i < 4; ++i)
        {
            const float d = (float) comb[i].size() / sr;
            fb[i] = std::pow (10.0f, -3.0f * d / std::max (0.05f, seconds));
        }
    }
    float process (float x)
    {
        float y = 0;
        for (int i = 0; i < 4; ++i)
        {
            auto& b = comb[i];
            const float o = b[cpos[i]];
            damp[i] = o + 0.35f * (damp[i] - o);
            b[cpos[i]] = x + damp[i] * fb[i];
            if (++cpos[i] >= b.size()) cpos[i] = 0;
            y += o;
        }
        y *= 0.25f;
        for (int i = 0; i < 2; ++i)
        {
            auto& b = ap[i];
            const float d = b[apos[i]];
            const float in = y + 0.6f * d;
            b[apos[i]] = in;
            if (++apos[i] >= b.size()) apos[i] = 0;
            y = d - 0.6f * in;
        }
        return y;
    }
private:
    float sr = 48000;
    std::vector<float> comb[4], ap[2];
    size_t cpos[4] {}, apos[2] {};
    float fb[4] {}, damp[4] {};
};

/* ---------- Stimme ---------- */
class Voice
{
public:
    void init (int voiceType, float sampleRate)
    {
        type = voiceType; sr = sampleRate;
        rng.s = 0x9E3779B9u + 7919u * (uint32_t) voiceType;
        for (int i = 0; i < kKnobs; ++i) k[i] = knobDefault (voiceType, i);
        env = penv = nenv = aenv = tail = 0; declick = 0; last = 0;
        t = int64_t (1) << 40;   // noch kein Schlag
        f1.reset(); f2.reset(); f3.reset();
        if (type == Snare || type == Clap) verb.prepare (sr);
        dirty = true;
    }

    void setKnobs (const float* kk, float lvl)
    {
        for (int i = 0; i < kKnobs; ++i)
            if (kk[i] != k[i]) { k[i] = kk[i]; dirty = true; }
        if (lvl != level) { level = lvl; dirty = true; }
    }

    void setOpen (bool o) { openMode = o; }

    void trigger (float velocity, bool forceOpen = false)
    {
        if (dirty) update();
        declick += last;            // Restsignal sanft ausblenden statt hart abschneiden
        last = 0;
        vel = velocity;
        env = 1; penv = 1; nenv = 1; aenv = 1; tail = 0; t = 0; choked = false;
        open = openMode || forceOpen;
        if (isHat (type))
        {
            for (int i = 0; i < 6; ++i) ph[i] = rng.uni();   // Oszillatoren nicht phasengleich starten
            hatCoef = t60 (open ? hatOpenT : 0.06f, sr);
        }
        else
        {
            for (auto& p : ph) p = 0;
        }
    }

    void choke() { if (open) choked = true; }

    float process()
    {
        if (dirty) update();
        float s = 0;
        switch (type)
        {
            case Kick:  s = kick(); break;
            case Drum1:
            case Drum2: s = drum(); break;
            case Multi: s = multi(); break;
            case Snare: s = snare(); break;
            case Hat1:
            case Hat2:  s = hat(); break;
            case Clap:  s = clap(); break;
            default: break;
        }
        s *= gain;
        if (type >= Snare) s = 1.5f * std::tanh (s * (1.0f / 1.5f));   // resonante Kanäle weich begrenzen
        last = s;
        s += declick;
        declick *= dcCoef;
        ++t;
        return s;
    }

    int type = 0;
    float k[kKnobs] {};
    float level = kLevelDefault;

private:
    static float bipolar (float x) { return (x - 0.5f) * 2.0f; }

    void update()
    {
        dirty = false;
        dcCoef = std::exp (-1.0f / (0.0012f * sr));
        aCoef  = t60 (0.003f, sr);    // Attack-Spitze
        switch (type)
        {
            case Kick:
                decayCoef = t60 (0.04f * std::pow (50.0f, k[0]), sr);    // 40 ms – 2 s
                f0 = 25.0f * std::pow (8.0f, k[1]);                       // 25–200 Hz
                bendAmt = 8.0f * k[2] * k[2];
                pCoef = t60 (0.005f * std::pow (60.0f, k[3]), sr);        // 5–300 ms
                nCoef = t60 (0.015f, sr);
                break;
            case Drum1:
            case Drum2:
                decayCoef = t60 (0.005f * std::pow (400.0f, k[0]), sr);  // 5 ms – 2 s
                f0 = (type == Drum1 ? 50.0f : 110.0f) * std::pow (16.0f, k[1]);
                bendAmt = bipolar (k[2]) * 2.0f;                           // ±2 Oktaven über Decay
                fmDepth = 2.0f * k[4] * k[4];                              // Oktaven
                fmFreq = 0.5f * std::pow (10000.0f, k[5]);                 // 0,5 Hz – 5 kHz
                break;
            case Multi:
                decayCoef = t60 (0.01f * std::pow (200.0f, k[0]), sr);
                f0 = 100.0f * std::pow (30.0f, k[1]);                      // 100 Hz – 3 kHz
                bendAmt = bipolar (k[2]) * 2.0f;
                ratio2 = k[4] < 0.02f ? 0.0f : std::pow (2.0f, -2.0f * (1.0f - k[4]));
                ratio3 = k[5] < 0.02f ? 0.0f : std::pow (2.0f, -2.0f * (1.0f - k[5]));
                f1.set (20.0f * std::pow (250.0f, k[6]), 0.7f, sr);        // Hochpass
                f2.set (f0 * 2.5f, 0.8f, sr);                              // Glättung
                break;
            case Snare:
            {
                verb.setDecay (0.2f * std::pow (15.0f, k[0]));
                nCoef = t60 (0.03f * std::pow (20.0f, k[2]), sr);
                const float fc = 60.0f * std::pow (250.0f, k[6]);          // 60 Hz – 15 kHz
                const float q = 0.6f * std::pow (80.0f, k[5]);
                f1.set (fc, q, sr);                                        // resonanter Tiefpass (Ton)
                f2.set (std::min (fc * 30.0f, 0.45f * sr), 0.6f, sr);      // Tiefpass Rauschen
                f3.set (400.0f, 0.7f, sr);                                 // Hochpass Rauschen
                resoNorm = 1.0f / std::sqrt (q);
                break;
            }
            case Hat1:
            case Hat2:
            {
                const float scale = 0.5f * std::pow (4.0f, k[6]);
                static const float base[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
                for (int i = 0; i < 6; ++i) inc[i] = base[i] * scale * 1.6f / sr;
                hatOpenT = 0.05f * std::pow (40.0f, k[0]);                // 50 ms – 2 s
                hatCoef = t60 (open ? hatOpenT : 0.06f, sr);
                cutoff = 1500.0f * std::pow (12.0f, k[1]);                 // 1,5–18 kHz
                hatQ = 0.6f * std::pow (15.0f, k[4]);
                bendAmt = bipolar (k[2]) * 3.0f;
                f1.set (cutoff, hatQ, sr);
                f3.set (1500.0f, 0.7f, sr);
                resoNorm = 1.0f / std::max (1.0f, std::sqrt (hatQ));
                chokeCoef = t60 (0.03f, sr);
                break;
            }
            case Clap:
                verb.setDecay (0.2f * std::pow (15.0f, k[0]));
                clapCount = 1 + (int) (k[2] * 4.999f);
                clapSpacing = std::max (1, (int) ((0.011f - 0.005f * k[2]) * sr));
                bCoef = t60 (0.03f, sr);
                nCoef = t60 (0.22f, sr);
            {
                const float q = 0.6f * std::pow (15.0f, k[5]);
                f1.set (300.0f * std::pow (50.0f, k[6]), q, sr);
                resoNorm = 1.0f / std::max (1.0f, std::sqrt (q));
            }
                break;
            default: break;
        }
        static const float trim[kVoices] = { 1.0f, 0.85f, 0.85f, 0.6f, 1.1f, 0.85f, 0.7f, 0.8f };
        gain = level * level * 1.6f * trim[type];
    }

    float attackSpike (float shape)
    {
        // Kurzer Impuls; der Regler verschiebt ihn von weich (positiv) zu klickend
        const float tt = (float) t / sr;
        const float click = std::sin (kTwoPi * 3200.0f * tt);
        const float s = aenv * ((1.0f - shape) + shape * click);
        aenv *= aCoef;
        return s;
    }

    float kick()
    {
        const float f = f0 * (1.0f + bendAmt * penv);
        ph[0] += f / sr; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        float s = waveShape (std::sin (kTwoPi * ph[0]), k[4]) * env;
        s += rng.bi() * nenv * 0.45f * k[5];
        s += attackSpike (k[6]) * 0.9f * k[6];
        env *= decayCoef; penv *= pCoef; nenv *= nCoef;
        const float drive = 1.0f + 2.0f * k[4];
        return std::tanh (s * drive * vel) / std::tanh (drive);
    }

    float drum()
    {
        float f = f0 * std::pow (2.0f, bendAmt * env);
        if (fmDepth > 0.0f)
        {
            ph[1] += fmFreq / sr; if (ph[1] >= 1.0f) ph[1] -= 1.0f;
            f *= std::pow (2.0f, fmDepth * std::sin (kTwoPi * ph[1]));
        }
        ph[0] += f / sr; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        float s = waveShape (std::sin (kTwoPi * ph[0]), k[6]) * env;
        s += attackSpike (k[3]) * 0.8f * k[3];
        env *= decayCoef;
        return s * vel;
    }

    float multi()
    {
        const float f = f0 * std::pow (2.0f, bendAmt * env);
        float s = 0; int n = 0;
        const float r[3] = { 1.0f, ratio2, ratio3 };
        for (int i = 0; i < 3; ++i)
        {
            if (r[i] <= 0.0f) continue;
            const float dt = f * r[i] / sr;
            ph[i] += dt; if (ph[i] >= 1.0f) ph[i] -= 1.0f;
            s += squareBL (ph[i], dt); ++n;
        }
        s /= (float) std::max (1, n);
        f2.process (s);
        f1.process (f2.lp * env + attackSpike (k[3]) * 0.8f * k[3]);
        env *= decayCoef;
        return f1.hp * vel;
    }

    float snare()
    {
        const float exc = attackSpike (0.0f) * (0.15f + 2.5f * k[4]);
        f1.process (exc + 0.02f * rng.bi() * nenv);
        const float tone = f1.lp * resoNorm * 2.2f;
        f3.process (rng.bi());
        f2.process (f3.hp);
        const float noise = f2.lp * nenv * k[3] * 1.4f;
        nenv *= nCoef;
        const float dry = (tone + noise) * vel;
        return dry + verb.process (dry) * k[1] * 1.6f;
    }

    float hat()
    {
        float sq = 0;
        for (int i = 0; i < 6; ++i)
        {
            ph[i] += inc[i]; if (ph[i] >= 1.0f) ph[i] -= 1.0f;
            sq += squareBL (ph[i], inc[i]);
        }
        sq *= 1.0f / 6.0f;
        if (std::abs (bendAmt) > 0.01f && (t & 15) == 0)
            f1.set (cutoff * std::pow (2.0f, -bendAmt * env), hatQ, sr);
        const float src = k[5] * sq + (1.0f - k[5]) * rng.bi();
        f1.process (src);
        f3.process (f1.lp);
        float s = f3.hp * env * 2.0f * resoNorm;
        s += sq * aenv * k[3] * 0.9f;
        aenv *= aCoef;
        env *= choked ? chokeCoef : hatCoef;
        return s * vel;
    }

    float clap()
    {
        for (int i = 1; i < clapCount; ++i)
            if (t == (int64_t) i * clapSpacing) env = 1.0f;
        if (t == (int64_t) clapCount * clapSpacing) tail = 1.0f;
        const float w = rng.bi();
        pk[0] = 0.99765f * pk[0] + w * 0.0990460f;
        pk[1] = 0.96300f * pk[1] + w * 0.2965164f;
        pk[2] = 0.57000f * pk[2] + w * 1.0526913f;
        const float pink = (pk[0] + pk[1] + pk[2] + w * 0.1848f) * 0.22f;
        const float n = pink + k[3] * (w - pink);
        const float e = env + tail * k[4] * 0.9f;
        f1.process (n * e);
        env *= bCoef; tail *= nCoef;
        const float dry = f1.lp * 1.8f * resoNorm * vel;
        return dry + verb.process (dry) * k[1] * 1.6f;
    }

    float sr = 48000, vel = 1, gain = 1;
    bool dirty = true, choked = false, open = false, openMode = false;
    Rng rng;
    SVF f1, f2, f3;
    FakeVerb verb;
    float ph[6] {}, inc[6] {}, pk[3] {};
    float env = 0, penv = 0, nenv = 0, aenv = 0, tail = 0;
    float decayCoef = 0, pCoef = 0, nCoef = 0, aCoef = 0, bCoef = 0, hatCoef = 0, chokeCoef = 0, dcCoef = 0;
    float f0 = 100, bendAmt = 0, fmDepth = 0, fmFreq = 1, ratio2 = 0, ratio3 = 0, resoNorm = 1;
    float cutoff = 8000, hatQ = 0.7f, hatOpenT = 0.3f;
    float declick = 0, last = 0;
    int clapCount = 3, clapSpacing = 400;
    int64_t t = 0;
};

/* ---------- Engine ---------- */
class Engine
{
public:
    void prepare (double sampleRate)
    {
        for (int i = 0; i < kVoices; ++i) voices[(size_t) i].init (i, (float) sampleRate);
    }
    void setVoice (int v, const float* knobs, float level) { voices[(size_t) v].setKnobs (knobs, level); }
    void setHatOpen (int v, bool open) { voices[(size_t) v].setOpen (open); }
    bool chokeHats = true;   // Hi-Hat 1 würgt eine klingende offene Hi-Hat 2 ab

    void trigger (int v, float vel, bool forceOpen = false)
    {
        if (v == Hat1 && chokeHats) voices[Hat2].choke();
        voices[(size_t) v].trigger (vel, forceOpen);
    }
    // Jede Stimme in ihren eigenen Puffer (Mono) schreiben, ab Position start.
    void render (float* const* outs, int start, int n)
    {
        for (int v = 0; v < kVoices; ++v)
        {
            float* o = outs[v] + start;
            auto& voice = voices[(size_t) v];
            for (int i = 0; i < n; ++i) o[i] = voice.process();
        }
    }
    std::array<Voice, kVoices> voices;
};

// Weicher Summenbegrenzer: linear bis 0,7, darüber sanft gegen 1,0
inline float softLimit (float x)
{
    const float a = std::abs (x);
    if (a <= 0.7f) return x;
    const float y = 0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f);
    return x < 0 ? -y : y;
}

// Gleichleistungs-Panorama, Mitte = 1,0 auf beiden Seiten
inline void panGains (float pan, float& l, float& r)
{
    const float a = std::max (0.0f, std::min (1.0f, pan)) * 1.5707963f;
    l = std::cos (a) * 1.4142136f;
    r = std::sin (a) * 1.4142136f;
}

/* ---------- Sequencer ---------- */
// Pro Spur: Bit s = Step an, Bit 16+s = Akzent.
struct Pattern
{
    std::array<uint32_t, kVoices> bits {};
    std::array<int, kVoices> len {};
    Pattern() { len.fill (kSteps); }
};

inline bool stepOn  (uint32_t b, int s) { return (b >> s) & 1u; }
inline bool stepAcc (uint32_t b, int s) { return (b >> (16 + s)) & 1u; }

inline int stepFor (long long tick, int len)
{
    len = std::max (1, std::min (kSteps, len));
    long long m = tick % len;
    if (m < 0) m += len;
    return (int) m;
}

// Swing 0.50 (gerade) … 0.75: Verschiebung der ungeraden 16tel in Vierteln.
inline double swingShift (float swing) { return (double) swing * 0.5 - 0.25; }

// Ruft fn(sampleOffset, tick) für jedes 16tel auf, dessen Zeitpunkt in [ppqStart, ppqEnd) liegt.
template <class F>
void forEachTick (double ppqStart, double ppqEnd, double samplesPerBeat, float swing, int numSamples, F&& fn)
{
    const double sh = swingShift (swing);
    const long long k0 = (long long) std::floor (ppqStart * 4.0) - 1;
    const long long k1 = (long long) std::ceil (ppqEnd * 4.0) + 1;
    for (long long k = k0; k <= k1; ++k)
    {
        const bool odd = ((k % 2) + 2) % 2 == 1;
        const double tp = (double) k * 0.25 + (odd ? sh : 0.0);
        if (tp >= ppqStart && tp < ppqEnd)
        {
            int off = (int) ((tp - ppqStart) * samplesPerBeat);
            off = std::max (0, std::min (numSamples - 1, off));
            fn (off, k);
        }
    }
}

// Normale Steps spielen mit voller Lautstärke, Akzente zusätzlich lauter (Accent-Regler).
inline float velocityFor (bool accent, float accentAmount) { return accent ? 1.0f + 0.45f * accentAmount : 1.0f; }

// Zufallsmuster mit stimmtypischer Dichte (Kick auf Zählzeiten, Snare auf 2 und 4 …)
inline uint32_t randomTrack (int v, Rng& r)
{
    uint32_t b = 0;
    for (int s = 0; s < kSteps; ++s)
    {
        const bool quarter = s % 4 == 0, eighth = s % 2 == 0, backbeat = s == 4 || s == 12, offbeat = s % 4 == 2;
        float p = 0.2f;
        switch (v)
        {
            case Kick:  p = s == 0 ? 0.95f : quarter ? 0.6f : eighth ? 0.22f : 0.12f; break;
            case Snare: p = backbeat ? 0.9f : quarter ? 0.05f : 0.1f; break;
            case Hat1:  p = eighth ? 0.8f : 0.35f; break;
            case Hat2:  p = offbeat ? 0.4f : 0.03f; break;
            case Clap:  p = backbeat ? 0.55f : 0.06f; break;
            case Multi: p = eighth ? 0.12f : 0.25f; break;
            case Drum1:
            case Drum2: p = quarter ? 0.12f : 0.2f; break;
            default: break;
        }
        if (r.uni() < p)
        {
            b |= 1u << s;
            const float pa = (v == Kick && quarter) || (v == Snare && backbeat) ? 0.6f : 0.2f;
            if (r.uni() < pa) b |= 1u << (16 + s);
        }
    }
    return b;
}

// Zufälliger, aber brauchbarer Klang für einen Kanal
inline void randomSound (int v, Rng& r, float* out)
{
    for (int k = 0; k < kKnobs; ++k)
    {
        float lo, hi; knobRandomRange (v, k, lo, hi);
        out[k] = lo + (hi - lo) * r.uni();
    }
}

inline Pattern defaultPattern()
{
    Pattern p;
    auto set = [&p] (int v, std::initializer_list<int> steps, std::initializer_list<int> acc = {})
    {
        for (int s : steps) p.bits[(size_t) v] |= 1u << s;
        for (int s : acc)   p.bits[(size_t) v] |= (1u << s) | (1u << (16 + s));
    };
    set (Kick, { 0, 4, 8, 12, 14 }, { 0, 8 });
    set (Snare, { 4, 12 }, { 12 });
    set (Hat1, { 0, 2, 4, 6, 8, 10, 12, 3, 11 }, { 2, 10 });
    set (Hat2, { 14 });
    set (Clap, { 12 });
    set (Drum1, { 10 });
    set (Drum2, { 7 });
    set (Multi, { 3, 6, 11 });
    p.len[Multi] = 12;
    return p;
}

/* ---------- Offline-Rendering (Audio-Export) ---------- */
struct RenderSettings
{
    double sampleRate = 48000, bpm = 120;
    int bars = 4;
    float swing = 0.5f, accent = 0.5f;
    bool chokeHats = true;
    bool hatOpen[kVoices] {};
    Pattern pattern;
    float knobs[kVoices][kKnobs] {};
    float level[kVoices] {};
};

inline RenderSettings defaultRenderSettings()
{
    RenderSettings rs;
    rs.pattern = defaultPattern();
    rs.hatOpen[Hat2] = true;
    for (int v = 0; v < kVoices; ++v)
    {
        for (int k = 0; k < kKnobs; ++k) rs.knobs[v][k] = knobDefault (v, k);
        rs.level[v] = kLevelDefault;
    }
    return rs;
}

// Rendert jede Spur einzeln (Mono, vor Panorama). Der Ausklang nach dem Loop wird an den
// Anfang gefaltet, damit die Dateien nahtlos loopen.
inline std::vector<std::vector<float>> renderStems (const RenderSettings& rs)
{
    Engine e;
    e.prepare (rs.sampleRate);
    e.chokeHats = rs.chokeHats;
    for (int v = 0; v < kVoices; ++v) { e.setVoice (v, rs.knobs[v], rs.level[v]); e.setHatOpen (v, rs.hatOpen[v]); }

    const double spb = rs.sampleRate * 60.0 / rs.bpm;
    const double beats = rs.bars * 4.0;
    const int len = (int) std::llround (beats * spb);
    const int tailLen = (int) std::min (spb * 4.0, rs.sampleRate * 4.0);
    const int total = len + tailLen;

    std::vector<std::vector<float>> out (kVoices, std::vector<float> ((size_t) total, 0.0f));
    float* ptr[kVoices];
    for (int v = 0; v < kVoices; ++v) ptr[v] = out[(size_t) v].data();

    const int block = 256;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        const double p0 = pos / spb, p1 = std::min ((pos + n) / spb, beats);
        int done = 0;
        if (p0 < beats)
        {
            forEachTick (p0, p1, spb, rs.swing, n, [&] (int off, long long tick)
            {
                if (off > done) { e.render (ptr, pos + done, off - done); done = off; }
                for (int v = 0; v < kVoices; ++v)
                {
                    const int s = stepFor (tick, rs.pattern.len[(size_t) v]);
                    if (stepOn (rs.pattern.bits[(size_t) v], s))
                        e.trigger (v, velocityFor (stepAcc (rs.pattern.bits[(size_t) v], s), rs.accent));
                }
            });
        }
        if (n > done) e.render (ptr, pos + done, n - done);
    }

    for (auto& b : out)
    {
        for (int i = 0; i < tailLen && i < len; ++i) b[(size_t) i] += b[(size_t) (len + i)];
        b.resize ((size_t) len);
    }
    return out;
}
} // namespace t8
