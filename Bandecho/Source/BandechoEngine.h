// BANDECHO – Bandecho-Engine (ohne JUCE, eigenständig testbar).
//
// Modell eines klassischen Bandschleifen-Echos mit drei Wiedergabeköpfen
// und Federhall:
//   Eingang -> Vorverstärker -> Aufnahmekopf (Pre-Emphasis + Bandsättigung)
//   -> Bandschleife -> 3 Wiedergabeköpfe (Abstand 1 : 2 : 3)
//   -> Bandverluste / Bass / Höhen -> Rückkopplung (Intensity) zum Aufnahmekopf
//   -> Federhall (Dispersion durch Allpass-Ketten) -> Ausgang
//
// Der Repeat-Rate-Regler ändert die Bandgeschwindigkeit. Wie beim echten Gerät
// folgt der Motor träge, die Wiederholungen gleiten deshalb in der Tonhöhe.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace be
{
constexpr float kPi = 3.14159265358979f;
constexpr int kNumModes = 12;
constexpr int kNumHeads = 3;
// Kopfabstände relativ zu Kopf 1 (leicht unregelmäßig wie bei echter Mechanik)
constexpr float kHeadRatio[kNumHeads] = { 1.0f, 1.985f, 2.96f };

// Mode-Wahlschalter: welche Köpfe aktiv sind (Bitmaske) und ob der Hall läuft.
struct ModeInfo { uint8_t heads; bool reverb; };
constexpr ModeInfo kModes[kNumModes] = {
    { 0b001, false }, // 1  Kopf 1
    { 0b010, false }, // 2  Kopf 2
    { 0b100, false }, // 3  Kopf 3
    { 0b110, false }, // 4  Kopf 2+3
    { 0b001, true },  // 5  Kopf 1 + Hall
    { 0b010, true },  // 6  Kopf 2 + Hall
    { 0b100, true },  // 7  Kopf 3 + Hall
    { 0b011, true },  // 8  Kopf 1+2 + Hall
    { 0b110, true },  // 9  Kopf 2+3 + Hall
    { 0b101, true },  // 10 Kopf 1+3 + Hall
    { 0b111, true },  // 11 Kopf 1+2+3 + Hall
    { 0b000, true },  // 12 nur Hall
};

struct Params
{
    float inputDb   = 0.0f;   // -24 .. +18 dB (in den Vorverstärker)
    int   mode      = 11;     // 1..12
    float rate      = 0.5f;   // 0 = langsam (lange Echos) .. 1 = schnell
    bool  sync      = false;  // Kopf 1 auf Notenwert synchronisieren
    float syncMs    = 125.0f; // Kopf-1-Zeit, wenn sync
    float intensity = 0.45f;  // 0..1, ab ~0.8 Selbstoszillation
    float echo      = 0.6f;   // 0..1 Echolautstärke
    float reverb    = 0.35f;  // 0..1 Halllautstärke
    float bass      = 0.0f;   // -1..1
    float treble    = 0.0f;   // -1..1
    float wow       = 0.3f;   // 0..1 Gleichlaufschwankungen
    float age       = 0.3f;   // 0..1 Bandzustand (dunkler, Rauschen, mehr Leiern)
    float spread    = 0.35f;  // 0..1 Stereo-Verteilung der Köpfe
    float dry       = 1.0f;   // 0..1 Direktsignal
    float outputDb  = 0.0f;   // -24 .. +12 dB
};

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

// ---------------------------------------------------------------- Filter
struct OnePole // Tiefpass 1. Ordnung
{
    float a = 0, z = 0;
    void setCutoff (float fc, float sr) { a = 1.0f - std::exp (-2.0f * kPi * fc / sr); }
    float lp (float x) { z += a * (x - z); return z; }
    float hp (float x) { return x - lp (x); }
    void reset() { z = 0; }
};

struct Biquad // RBJ
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float process (float x)
    {
        float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
    void set (float nb0, float nb1, float nb2, float na0, float na1, float na2)
    {
        b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
    }
    void lowpass (float fc, float q, float sr)
    {
        float w = 2 * kPi * fc / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highpass (float fc, float q, float sr)
    {
        float w = 2 * kPi * fc / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (float fc, float q, float db, float sr)
    {
        float A = std::pow (10.0f, db / 40), w = 2 * kPi * fc / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (float fc, float db, float sr)
    {
        float A = std::pow (10.0f, db / 40), w = 2 * kPi * fc / sr, c = std::cos (w), s = std::sin (w);
        float al = s / 2 * std::sqrt (2.0f), sq = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
             (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void highShelf (float fc, float db, float sr)
    {
        float A = std::pow (10.0f, db / 40), w = 2 * kPi * fc / sr, c = std::cos (w), s = std::sin (w);
        float al = s / 2 * std::sqrt (2.0f), sq = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
             (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }
};

struct Allpass1 // Allpass 1. Ordnung (Dispersion der Feder)
{
    float a = 0.6f, x1 = 0, y1 = 0;
    float process (float x) { float y = a * x + x1 - a * y1; x1 = x; y1 = y; return y; }
    void reset() { x1 = y1 = 0; }
};

struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;
    void init (int minSize)
    {
        int n = 1;
        while (n < minSize) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    float tap (int d) const { return buf[(size_t) ((w - d) & mask)]; }
    // Hermite-interpoliert, d in Samples (>= 2)
    float read (float d) const
    {
        float rp = (float) w - d;
        int i = (int) std::floor (rp);
        float f = rp - (float) i;
        float xm1 = buf[(size_t) ((i - 1) & mask)], x0 = buf[(size_t) (i & mask)];
        float x1 = buf[(size_t) ((i + 1) & mask)], x2 = buf[(size_t) ((i + 2) & mask)];
        float c1 = 0.5f * (x1 - xm1);
        float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
};

struct SchroederAllpass
{
    DelayLine d; int len = 100; float g = 0.6f;
    void init (int n, float gain) { d.init (n + 4); len = n; g = gain; }
    float process (float x)
    {
        float v = d.tap (len);
        float u = x + g * v;
        d.push (u);
        return v - g * u;
    }
};

// ------------------------------------------------------------- Federhall
// Zwei Federn (L/R) mit unterschiedlicher Länge. Jede Feder: Rückkopplungs-
// schleife aus Allpass-Kaskade (Dispersion -> typisches "Boing"/Chirp),
// Laufzeit, Tiefpass. Davor ein Hochpass, danach etwas Diffusion.
class SpringReverb
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        const float lenMs[2] = { 37.3f, 43.9f };
        for (int s = 0; s < 2; ++s)
        {
            auto& sp = springs[(size_t) s];
            sp.len = lenMs[s] * 0.001f * sr;
            sp.line.init ((int) (sp.len * 1.2f) + 8);
            for (auto& ap : sp.chain) { ap.a = 0.64f; ap.reset(); }
            sp.damp.lowpass (4300.0f, 0.6f, sr);
            sp.lowCut.highpass (90.0f, 0.7f, sr);
            sp.diff[0].init ((int) ((s ? 6.1f : 5.3f) * 0.001f * sr), 0.55f);
            sp.diff[1].init ((int) ((s ? 2.3f : 1.9f) * 0.001f * sr), 0.5f);
            sp.fb = 0;
            sp.lfoPhase = s * 0.37f;
        }
        inHp.highpass (220.0f, 0.7f, sr);
        inLp.lowpass (5200.0f, 0.7f, sr);
        bumpL.peak (1600.0f, 0.9f, 3.0f, sr); // Federn klingen mittig
        bumpR = bumpL;
    }

    void process (float in, float& outL, float& outR)
    {
        float x = inLp.process (inHp.process (in));
        // Federtreiber übersteuert leicht
        x = std::tanh (x * 1.5f) * 0.66f;
        float o[2];
        for (int s = 0; s < 2; ++s)
        {
            auto& sp = springs[(size_t) s];
            float v = x + sp.fb;
            for (auto& ap : sp.chain) v = ap.process (v);
            sp.line.push (v);
            sp.lfoPhase += 0.53f / sr;
            if (sp.lfoPhase >= 1.0f) sp.lfoPhase -= 1.0f;
            float d = sp.len * (1.0f + 0.0025f * std::sin (2 * kPi * sp.lfoPhase));
            float y = sp.line.read (d);
            y = sp.lowCut.process (sp.damp.process (y));
            sp.fb = std::tanh (y * decay);
            float z = sp.diff[1].process (sp.diff[0].process (y));
            o[s] = z;
        }
        const float l = bumpL.process (o[0]), r = bumpR.process (o[1]);
        outL = l * 0.8f + r * 0.2f;
        outR = r * 0.8f + l * 0.2f;
    }

    void reset()
    {
        for (auto& sp : springs)
        {
            sp.line.clear(); sp.fb = 0; sp.damp.reset(); sp.lowCut.reset();
            for (auto& ap : sp.chain) ap.reset();
        }
        inHp.reset(); inLp.reset(); bumpL.reset(); bumpR.reset();
    }

    float decay = 0.82f;

private:
    struct Spring
    {
        DelayLine line;
        float len = 1000;
        std::array<Allpass1, 14> chain;
        Biquad damp, lowCut;
        SchroederAllpass diff[2];
        float fb = 0, lfoPhase = 0;
    };
    float sr = 48000;
    std::array<Spring, 2> springs;
    Biquad inHp, inLp, bumpL, bumpR;
};

// Wiedergabeverstärker: Bandverluste + Bass/Höhen (je Kanal eine Instanz)
struct PlaybackVoice
{
    Biquad lp1, lp2, hp, mid, bass, treb;
    float process (float x)
    {
        x = lp2.process (lp1.process (x));
        x = hp.process (x);
        x = mid.process (x);
        x = bass.process (x);
        return treb.process (x);
    }
    void reset() { lp1.reset(); lp2.reset(); hp.reset(); mid.reset(); bass.reset(); treb.reset(); }
    void configure (float sr, float age, float bassAmt, float trebleAmt)
    {
        const float lpFc = 7200.0f * std::pow (2600.0f / 7200.0f, age);
        lp1.lowpass (lpFc, 0.55f, sr);
        lp2.lowpass (lpFc * 1.25f, 0.8f, sr);
        hp.highpass (110.0f, 0.6f, sr);
        mid.peak (900.0f, 0.7f, 1.5f + 1.5f * age, sr);
        bass.lowShelf (180.0f, 12.0f * bassAmt, sr);
        treb.highShelf (2800.0f, 12.0f * trebleAmt, sr);
    }
};

// --------------------------------------------------------------- Engine
class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        // längste Zeit: Kopf 3 bei 400 ms Kopf-1-Zeit (Sync) + Wow-Reserve
        tape.init ((int) (sr * 1.45f) + 64);
        recHp.highpass (35.0f, 0.7f, sr);
        emphHp.setCutoff (2500.0f, sr);
        fbDc.setCutoff (25.0f, sr);
        flutterNoise.setCutoff (9.0f, sr);
        wowNoise.setCutoff (0.8f, sr);
        hissLp.setCutoff (7000.0f, sr);
        spring.prepare (sr);
        vuRelease = std::exp (-1.0f / (0.3f * sr));
        lastToneKey = -1e9f;
        reset();
    }

    void reset()
    {
        tape.clear();
        recHp.reset();
        for (auto& v : voices) v.reset();
        spring.reset();
        fbSample = 0;
        baseDelay = -1;
        for (auto& g : headGain) g = 0;
        revGain = 0;
        vuLevel = 0;
    }

    void setParams (const Params& p) { prm = p; }

    // Sofort auf Ziel springen (z. B. nach prepare), ohne Motor-Anlauf
    void snapToTargets()
    {
        baseDelay = targetDelaySamples();
        auto m = kModes[std::clamp (prm.mode, 1, kNumModes) - 1];
        for (int h = 0; h < kNumHeads; ++h) headGain[h] = ((m.heads >> h) & 1) ? 1.0f : 0.0f;
        revGain = m.reverb ? 1.0f : 0.0f;
    }

    float targetDelaySamples() const
    {
        float ms;
        if (prm.sync) ms = std::clamp (prm.syncMs, 20.0f, 400.0f);
        else ms = 175.0f * std::pow (55.0f / 175.0f, std::clamp (prm.rate, 0.0f, 1.0f)); // log. 175 -> 55 ms
        return ms * 0.001f * sr;
    }

    // Stereo-Verarbeitung (inL/inR dürfen gleich outL/outR sein)
    void process (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        updateFilters();
        const float inGain = dbToGain (prm.inputDb) * 1.4f;
        const float outGain = dbToGain (prm.outputDb);
        const auto mode = kModes[std::clamp (prm.mode, 1, kNumModes) - 1];
        int activeHeads = 0;
        for (int h = 0; h < kNumHeads; ++h) activeHeads += (mode.heads >> h) & 1;
        // Mehr Köpfe -> mehr Schleifenverstärkung (wie beim Original), etwas gezähmt
        const float intensity = std::clamp (prm.intensity, 0.0f, 1.0f);
        const float fbGain = 1.18f * std::pow (intensity, 1.15f) / (1.0f + 0.32f * (float) std::max (0, activeHeads - 1));
        const float echoGain = prm.echo * prm.echo * 1.8f;
        const float revOutGain = prm.reverb * prm.reverb * 2.2f;
        const float age = std::clamp (prm.age, 0.0f, 1.0f);
        const float wowAmt = std::clamp (prm.wow, 0.0f, 1.0f);
        const float wowDepth = 0.0006f + 0.0055f * wowAmt * wowAmt + 0.002f * age;
        const float flutterDepth = 0.00015f + 0.0012f * wowAmt + 0.0008f * age;
        const float hissLevel = dbToGain (-84.0f + 26.0f * age);
        const float sp = std::clamp (prm.spread, 0.0f, 1.0f);
        float panL[kNumHeads], panR[kNumHeads];
        const float pan[kNumHeads] = { -sp, 0.0f, sp };
        for (int h = 0; h < kNumHeads; ++h)
        {
            panL[h] = std::sqrt (1.0f - pan[h]);
            panR[h] = std::sqrt (1.0f + pan[h]);
        }
        const float target = targetDelaySamples();
        if (baseDelay < 0) snapToTargets();
        const float motor = 1.0f - std::exp (-1.0f / (0.35f * sr)); // Motorträgheit
        const float gainSlew = 1.0f - std::exp (-1.0f / (0.025f * sr));
        spring.decay = 0.80f + 0.05f * age;

        for (int i = 0; i < n; ++i)
        {
            const float dl = inL[i], dr = inR[i];
            const float mono = 0.5f * (dl + dr) * inGain;

            const float a = std::abs (mono);
            vuLevel = a > vuLevel ? a : vuLevel * vuRelease;

            // --- Aufnahmekopf: Pre-Emphasis + asymmetrische Bandsättigung
            float rec = mono + fbSample;
            rec = rec + 0.8f * emphHp.hp (rec);
            rec = std::tanh (rec + 0.12f) - 0.11942f; // - tanh(0.12)
            rec = recHp.process (rec);
            tape.push (rec * 0.92f);

            // --- Gleichlauf: Wow (langsam) + Flutter (schnell) + Zufall
            wowPhase += 0.63f / sr; if (wowPhase >= 1) wowPhase -= 1;
            flPhase += 5.7f / sr;   if (flPhase >= 1) flPhase -= 1;
            const float rnd = nextNoise();
            const float wn = wowNoise.lp (rnd) * 6.0f;
            const float fn = flutterNoise.lp (rnd) * 2.5f;
            const float speedMod = wowDepth * (0.7f * std::sin (2 * kPi * wowPhase) + 0.6f * wn)
                                 + flutterDepth * (0.6f * std::sin (2 * kPi * flPhase) + fn);

            baseDelay += motor * (target - baseDelay);

            // --- Wiedergabeköpfe
            float sum = 0, sumL = 0, sumR = 0;
            for (int h = 0; h < kNumHeads; ++h)
            {
                const float tg = ((mode.heads >> h) & 1) ? 1.0f : 0.0f;
                headGain[h] += gainSlew * (tg - headGain[h]);
                if (headGain[h] < 1e-4f) continue;
                const float d = std::max (4.0f, baseDelay * kHeadRatio[h] * (1.0f + speedMod));
                const float y = tape.read (d) * headGain[h];
                sum += y;
                sumL += y * panL[h];
                sumR += y * panR[h];
            }

            // --- Wiedergabeverstärker: Bandverluste + Klangregelung (auch in der Rückkopplung)
            const float hiss = hissLp.lp (nextNoise()) * hissLevel;
            const float echoMono = voices[0].process (sum + hiss);
            const float eL = voices[1].process (sumL + hiss);
            const float eR = voices[2].process (sumR + hiss);

            // Rückkopplung zum Aufnahmekopf (DC-frei, weich begrenzt)
            const float fb = fbDc.hp (echoMono) * fbGain;
            fbSample = 1.2f * std::tanh (fb / 1.2f);

            // --- Federhall: Eingang + Echo
            revGain += gainSlew * ((mode.reverb ? 1.0f : 0.0f) - revGain);
            float rl = 0, rr = 0;
            spring.process ((mono * 0.7f + echoMono * 0.6f) * revGain, rl, rr);

            // Ausgangsverstärker: Effektsignal weich begrenzt (Selbstoszillation bleibt erträglich)
            const float wL = softLimit (eL * echoGain + rl * revOutGain);
            const float wR = softLimit (eR * echoGain + rr * revOutGain);
            outL[i] = (dl * prm.dry + wL) * outGain;
            outR[i] = (dr * prm.dry + wR) * outGain;
        }
    }

    float getVu() const { return vuLevel; }
    float getBaseDelayMs() const { return baseDelay > 0 ? baseDelay / sr * 1000.0f : 0.0f; }

private:
    void updateFilters()
    {
        const float key = prm.age * 1000.0f + prm.bass * 31.0f + prm.treble * 7.0f;
        if (key == lastToneKey) return;
        lastToneKey = key;
        const float age = std::clamp (prm.age, 0.0f, 1.0f);
        for (auto& v : voices)
            v.configure (sr, age, std::clamp (prm.bass, -1.0f, 1.0f), std::clamp (prm.treble, -1.0f, 1.0f));
    }

    static float softLimit (float x)
    {
        // linear bis ~0.7, danach sanfte Sättigung gegen 1.6
        const float t = 0.7f, c = 0.9f;
        const float ax = std::abs (x);
        if (ax <= t) return x;
        return std::copysign (t + c * std::tanh ((ax - t) / c), x);
    }

    float nextNoise()
    {
        rng = rng * 1664525u + 1013904223u;
        return (float) (rng >> 8) * (2.0f / 16777216.0f) - 1.0f;
    }

    float sr = 48000;
    Params prm;
    DelayLine tape;
    Biquad recHp;
    PlaybackVoice voices[3]; // mono (Rückkopplung), L, R
    OnePole emphHp, fbDc, flutterNoise, wowNoise, hissLp;
    SpringReverb spring;
    float fbSample = 0, baseDelay = -1;
    float headGain[kNumHeads] = {};
    float revGain = 0;
    float wowPhase = 0, flPhase = 0.3f;
    float vuLevel = 0, vuRelease = 0.999f;
    float lastToneKey = -1e9f;
    uint32_t rng = 0x1234567u;
};
} // namespace be
