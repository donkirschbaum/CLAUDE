// Sternenstaub - granularer Live-Puffer-Effekt. Klangerzeugung ohne JUCE.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace stern {

constexpr float kPi = 3.14159265358979f;
constexpr int kMaxVoices = 30;
constexpr float kBufferSeconds = 12.0f;

enum Id {
    engineSel, sync, division, size, density, pitch, spread, motion, tone, space,
    reverse, width, scatter, timing, scrub, freeze,
    fold, crush, reverb, magicType, magicAmt,
    padX, padY, padHold, padTouch, mix, output,
    kNumParams
};

struct ParamDef { const char* id; const char* name; float lo, hi, def; const char* choices; };

inline const std::array<ParamDef, kNumParams>& params()
{
    static const std::array<ParamDef, kNumParams> p {{
        { "engine",   "Modus",        0, 7, 0, "Korn|Mosaik|Gleiten|Traum|Echo-Halo|Gezeiten|Sterne|Umlauf" },
        { "sync",     "Takt-Sync",    0, 1, 1, "Aus|An" },
        { "division", "Raster",       0, 6, 3, "1/1|1/2|1/4|1/8|1/8T|1/16|1/32" },
        { "size",     "Zeit",         20, 1000, 180, nullptr },
        { "density",  "Dichte",       0, 1, 0.5f, nullptr },
        { "pitch",    "Tonhöhe",      -24, 24, 0, nullptr },
        { "spread",   "Spreizung",    0, 1, 0, nullptr },
        { "motion",   "Bewegung",     0, 1, 0.25f, nullptr },
        { "tone",     "Klangfarbe",   0, 1, 0.5f, nullptr },
        { "space",    "Raum",         0, 1, 0.2f, nullptr },
        { "reverse",  "Rückwärts",    0, 1, 0, nullptr },
        { "width",    "Breite",       0, 1, 0.6f, nullptr },
        { "scatter",  "Streuung",     0, 1, 0.2f, nullptr },
        { "timing",   "Zufallstakt",  0, 1, 0, nullptr },
        { "scrub",    "Lesepunkt",    0, 1, 0, nullptr },
        { "freeze",   "Einfrieren",   0, 1, 0, "Aus|An" },
        { "fold",     "Wavefold",     0, 1, 0, nullptr },
        { "crush",    "Bitcrush",     0, 1, 0, nullptr },
        { "reverb",   "Hall",         0, 1, 0.3f, nullptr },
        { "magic",    "Zauber",       0, 7, 0, "Aus|Chorus|Phaser|Ringmod|Tremolo|Vokal|Kammfilter|Telefon" },
        { "magicamt", "Zauberstärke", 0, 1, 0.5f, nullptr },
        { "padx",     "Feld X",       0, 1, 0, nullptr },
        { "pady",     "Feld Y",       0, 1, 0, nullptr },
        { "padhold",  "Feld halten",  0, 1, 0, "Aus|An" },
        { "padtouch", "Feld berührt", 0, 1, 0, "Aus|An" },
        { "mix",      "Mix",          0, 1, 0.5f, nullptr },
        { "output",   "Ausgang dB",   -24, 12, 0, nullptr },
    }};
    return p;
}

inline float divisionBeats (int i)
{
    static const float b[7] = { 4.0f, 2.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 0.125f };
    return b[std::clamp (i, 0, 6)];
}

struct Rng
{
    uint32_t s = 0x2545F491u;
    float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float bi()  { return uni() * 2.0f - 1.0f; }
};

struct Grain
{
    bool active = false, reversed = false, orbit = false;
    int age = 0, length = 1;          // age < 0: wartet noch auf den Einsatz
    double pos = 0.0;
    float inc = 1.0f, incStep = 0.0f, gain = 1.0f, pan = 0.0f, orbitSpeed = 0.0f, orbitPhase = 0.0f;
};

// Punkt für die Anzeige
struct Spark { float time = 0, pan = 0, level = 0, semis = 0; };

struct Delay
{
    std::vector<float> d; int w = 0;
    void prepare (int n) { d.assign ((size_t) std::max (n, 4), 0.0f); w = 0; }
    float read (float delay) const
    {
        const int n = (int) d.size();
        float r = (float) w - std::clamp (delay, 1.0f, (float) n - 2.0f);
        while (r < 0) r += (float) n;
        const int i = (int) r; const float f = r - (float) i;
        return d[(size_t) (i % n)] * (1.0f - f) + d[(size_t) ((i + 1) % n)] * f;
    }
    void write (float x) { d[(size_t) w] = x; if (++w >= (int) d.size()) w = 0; }
};

class Engine
{
public:
    std::array<float, kNumParams> v {};

    Engine() { for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = params()[(size_t) i].def; }

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        N = (int) (sr * kBufferSeconds);
        bufL.assign ((size_t) N, 0.0f); bufR.assign ((size_t) N, 0.0f);
        for (auto& g : grains) g.active = false;
        for (int c = 0; c < 2; ++c)
        {
            echo[c].prepare ((int) (sr * 1.6f));
            mod[c].prepare ((int) (sr * 0.06f));
            lp[c] = hpState[c] = holdVal[c] = dcX[c] = dcY[c] = 0.0f;
            for (auto& s : ap[c]) s = 0.0f;
            for (auto& s : form[c]) s = 0.0f;
        }
        const float lens[8] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.0533f, 0.0611f, 0.0719f, 0.0797f };
        for (int i = 0; i < 8; ++i) { fdn[i].prepare ((int) (lens[i] * sr) + 8); fdnLen[i] = lens[i] * sr; fdnLp[i] = 0.0f; }
        write = 0; filled = 0; lastTick = INT64_MIN; freeBeat = 0.0; freeCount = 0.0;
        holdCount = 0.0f; magicPhase = 0.0f; frozen = 0.0f; first = true;
    }

    int activeVoices() const { int n = 0; for (auto& g : grains) n += g.active ? 1 : 0; return n; }

    void sparks (std::array<Spark, kMaxVoices>& out) const
    {
        for (int i = 0; i < kMaxVoices; ++i)
        {
            const auto& g = grains[(size_t) i];
            Spark s;
            if (g.active && g.age >= 0)
            {
                double d = (double) write - g.pos; while (d < 0) d += N;
                s.time = (float) (d / N);
                s.pan = g.pan;
                s.level = window (g) * std::min (g.gain, 1.0f);
                s.semis = 12.0f * std::log2 (std::max (0.05f, std::abs (g.inc)));
            }
            out[(size_t) i] = s;
        }
    }

    // ppq < 0: Host steht, dann läuft eine eigene Uhr im selben Tempo.
    void process (float* l, float* r, int numSamples, double bpm, double ppq)
    {
        if (bpm < 20.0) bpm = 120.0;
        const double beatsPerSample = bpm / 60.0 / sr;
        const float smooth = 1.0f - std::exp (-1.0f / (0.02f * sr));

        const float mixT = v[mix], outT = std::pow (10.0f, v[output] / 20.0f);
        const float foldT = v[fold], crushT = v[crush], revT = v[reverb], spaceT = v[space];
        const float toneT = v[tone], amtT = v[magicAmt];
        const int magic = (int) std::lround (v[magicType]);
        const bool frz = v[freeze] > 0.5f;
        if (first) { sMix = mixT; sOut = outT; sFold = foldT; sCrush = crushT; sRev = revT; sSpace = spaceT; sTone = toneT; sAmt = amtT; first = false; }

        const float beatLen = (float) (60.0 / bpm * sr);
        const float echoL = std::min (beatLen * 0.75f, 1.5f * sr), echoR = std::min (beatLen * 0.5f, 1.5f * sr);

        for (int n = 0; n < numSamples; ++n)
        {
            const float inL = std::isfinite (l[n]) ? l[n] : 0.0f;
            const float inR = std::isfinite (r[n]) ? r[n] : 0.0f;

            sMix += smooth * (mixT - sMix);       sOut += smooth * (outT - sOut);
            sFold += smooth * (foldT - sFold);    sCrush += smooth * (crushT - sCrush);
            sRev += smooth * (revT - sRev);       sSpace += smooth * (spaceT - sSpace);
            sTone += smooth * (toneT - sTone);    sAmt += smooth * (amtT - sAmt);
            frozen += smooth * ((frz ? 1.0f : 0.0f) - frozen);

            // Beim Einfrieren weich ausblenden, dann steht der Schreibkopf.
            if (frozen < 0.999f)
            {
                const float k = frozen;
                bufL[(size_t) write] = inL * (1.0f - k) + bufL[(size_t) write] * k;
                bufR[(size_t) write] = inR * (1.0f - k) + bufR[(size_t) write] * k;
                if (++write >= N) write = 0;
                if (filled < N) ++filled;
            }

            const double beat = ppq >= 0.0 ? ppq + n * beatsPerSample : freeBeat;
            freeBeat = beat + beatsPerSample;
            schedule (beat, beatsPerSample);

            float wl = 0.0f, wr = 0.0f;
            const float tide = tideGain (beat);
            for (auto& g : grains)
            {
                if (! g.active) continue;
                if (g.age < 0) { ++g.age; continue; }
                const float w = window (g) * g.gain;
                const int i0 = (int) g.pos; const float f = (float) (g.pos - i0);
                const int i1 = i0 + 1 >= N ? 0 : i0 + 1;
                const float a = bufL[(size_t) i0] + (bufL[(size_t) i1] - bufL[(size_t) i0]) * f;
                const float b = bufR[(size_t) i0] + (bufR[(size_t) i1] - bufR[(size_t) i0]) * f;
                float pan = g.pan;
                if (g.orbit) pan = std::sin (g.orbitPhase + g.orbitSpeed * (float) g.age) * std::max (0.3f, v[width]);
                const float pl = std::cos ((pan + 1.0f) * kPi * 0.25f) * 1.41421f;
                const float pr = std::sin ((pan + 1.0f) * kPi * 0.25f) * 1.41421f;
                wl += a * w * pl; wr += b * w * pr;

                g.pos += g.reversed ? -(double) g.inc : (double) g.inc;
                g.inc += g.incStep;
                if (g.pos >= N) g.pos -= N; else if (g.pos < 0) g.pos += N;
                if (++g.age >= g.length) g.active = false;
            }
            wl *= tide; wr *= tide;

            float s[2] = { wl, wr };
            effects (s, magic, echoL, echoR);

            const float dry = std::cos (sMix * kPi * 0.5f), wet = std::sin (sMix * kPi * 0.5f);
            l[n] = limit ((inL * dry + s[0] * wet) * sOut);
            r[n] = limit ((inR * dry + s[1] * wet) * sOut);
        }
    }

private:
    float sr = 48000.0f;
    int N = 0, write = 0, filled = 0;
    std::vector<float> bufL, bufR;
    std::array<Grain, kMaxVoices> grains {};
    Rng rng;
    int64_t lastTick = INT64_MIN;
    double freeBeat = 0.0, freeCount = 0.0;   // eigene Uhr ohne Host
    Delay echo[2], mod[2], fdn[8];
    float fdnLen[8] {}, fdnLp[8] {};
    float lp[2] {}, hpState[2] {}, holdVal[2] {}, dcX[2] {}, dcY[2] {}, ap[2][4] {}, form[2][4] {};
    float holdCount = 0, magicPhase = 0, frozen = 0;
    float sMix = 0, sOut = 1, sFold = 0, sCrush = 0, sRev = 0, sSpace = 0, sTone = 0.5f, sAmt = 0.5f;
    bool first = true;

    static float limit (float x)
    {
        if (! std::isfinite (x)) return 0.0f;
        const float a = std::abs (x);
        if (a <= 0.8f) return x;
        return std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.0f), x);
    }

    // Tukey-Fenster; Traum nutzt ein volles Hann-Fenster.
    float window (const Grain& g) const
    {
        if (g.age < 0) return 0.0f;
        const float t = (float) g.age / (float) g.length;
        const float edge = (int) std::lround (v[engineSel]) == 3 ? 0.5f : 0.3f;
        const float fade = std::min (std::max (edge * g.length, 1.0f), 0.5f * g.length);
        const float d = std::min (t, 1.0f - t) * (float) g.length;
        return d >= fade ? 1.0f : 0.5f - 0.5f * std::cos (kPi * d / fade);
    }

    float tideGain (double beat) const
    {
        if ((int) std::lround (v[engineSel]) != 5) return 1.0f;
        const float rate = v[motion] < 0.34f ? 0.25f : v[motion] < 0.67f ? 0.5f : 1.0f; // Wellen pro Schlag
        return 0.15f + 0.85f * (0.5f - 0.5f * (float) std::cos (2.0 * 3.141592653589793 * beat * rate));
    }

    bool padActive() const { return v[padHold] > 0.5f || v[padTouch] > 0.5f; }

    void schedule (double beat, double beatsPerSample)
    {
        float dens = v[density];
        if (padActive()) dens = v[padY];
        const int perStep = 1 + (int) std::lround (dens * 3.0f);

        int64_t tick; int64_t stepIndex; double intervalBeats;
        if (v[sync] > 0.5f)
        {
            intervalBeats = divisionBeats ((int) std::lround (v[division])) / (double) perStep;
            tick = (int64_t) std::floor (beat / intervalBeats + 1.0e-7);
            stepIndex = tick;
        }
        else
        {
            const double rate = 1.5 * std::pow (30.0, (double) dens);
            freeCount += rate / sr;
            tick = (int64_t) std::floor (freeCount);
            stepIndex = tick;
            intervalBeats = beatsPerSample * sr / rate;
        }
        if (tick == lastTick) return;
        lastTick = tick;
        trigger (stepIndex, intervalBeats / beatsPerSample);
    }

    Grain* freeVoice()
    {
        for (auto& g : grains) if (! g.active) return &g;
        return nullptr;     // lieber auslassen als hart abschneiden
    }

    void trigger (int64_t step, double intervalSamples)
    {
        const int eng = (int) std::lround (v[engineSel]);
        float len = v[size] * 0.001f * sr;
        float semis = v[pitch], gain = 1.0f, rev = v[reverse];
        float endSemis = 1000.0f;
        float extraDelay = 0.0f;
        bool orbit = false;
        float pan = rng.bi() * v[width];

        switch (eng)
        {
            case 1: { static const float set[6] = { 0, 7, 12, 4, -12, 19 };
                      semis += set[(int) (rng.uni() * (2.0f + 3.99f * std::max (v[motion], 0.3f)))]; break; }
            case 2: { const float amt = 2.0f + 10.0f * v[motion];
                      endSemis = semis + (rng.uni() < 0.5f ? amt : -amt); break; }
            case 3: len *= 2.0f; rev = 0.5f + 0.5f * v[reverse]; break;
            case 6: { static const int anchor[16] = { 1,0,0,1, 0,0,1,0, 0,0,1,0, 1,0,0,0 };
                      const int s = (int) (((step % 16) + 16) % 16);
                      if (anchor[s]) { gain = 1.25f; pan *= 0.3f; }
                      else { semis += rng.uni() < 0.5f ? 12.0f : 24.0f; gain = 0.45f; len *= 0.5f; } break; }
            case 7: orbit = true; break;
            default: break;
        }

        float spr = v[spread];
        if (rng.uni() < spr)
        {
            static const float fifths[5] = { 7, 12, -12, 19, -5 };
            const float shift = fifths[(int) (rng.uni() * 4.99f)];
            semis += shift;
            if (endSemis < 999.0f) endSemis += shift;
        }

        // Überlappung ausgleichen, damit die Dichte den Pegel kaum ändert.
        const float overlap = std::max (1.0f, std::min ((float) kMaxVoices, len / (float) std::max (intervalSamples, 1.0)));
        gain *= 1.0f / std::sqrt (overlap * 0.7f + 0.3f);

        const float jitter = v[timing] * rng.uni() * (float) std::min (intervalSamples, 0.5 * sr) * 0.8f;
        spawn (len, semis, endSemis, gain, rev, pan, orbit, extraDelay, (int) jitter);

        if (eng == 4)   // Echo-Halo: leisere Geister aus der Vergangenheit
            for (int e = 1; e <= 3; ++e)
                spawn (len, semis + (e == 2 ? 12.0f * v[motion] : 0.0f), 1000.0f, gain * std::pow (0.55f, (float) e),
                       rev, -pan * (e & 1 ? 1.0f : -1.0f), false,
                       (float) std::min (intervalSamples * 2.0 * e, 2.5 * sr * e), (int) jitter);
    }

    void spawn (float len, float semis, float endSemis, float gain, float rev, float pan, bool orbit, float extraDelay, int wait)
    {
        Grain* g = freeVoice();
        if (g == nullptr) return;

        const float inc = std::clamp (std::pow (2.0f, semis / 12.0f), 0.125f, 8.0f);
        const float inc1 = endSemis < 999.0f ? std::clamp (std::pow (2.0f, endSemis / 12.0f), 0.125f, 8.0f) : inc;
        const float hi = std::max (inc, inc1);
        len = std::clamp (len, 0.005f * sr, (float) N * 0.4f / std::max (1.0f, hi));
        const bool reversed = rng.uni() < rev;
        const bool isFrozen = v[freeze] > 0.5f;

        // Lesekopf darf den Schreibkopf während des ganzen Korns nie überholen.
        float minDelay, maxDelay;
        if (reversed)
        {
            minDelay = 64.0f;
            maxDelay = (float) N - (hi + 1.0f) * len - 128.0f;
        }
        else
        {
            minDelay = std::max (0.0f, (hi - (isFrozen ? 0.0f : 1.0f)) * len) + 64.0f;
            maxDelay = (float) N - std::max (0.0f, 1.0f - std::min (inc, inc1)) * len - 128.0f;
        }
        minDelay += (float) wait * (isFrozen ? 0.0f : 1.0f);

        float scr = v[scrub], scat = v[scatter];
        if (padActive()) scr = v[padX];
        const float avail = (float) std::min (filled, N);
        float delay = minDelay + extraDelay
                    + scr * std::max (0.0f, std::min (maxDelay, avail) - minDelay)
                    + scat * rng.uni() * 2.0f * sr
                    + v[motion] * 0.25f * sr * (0.5f + 0.5f * std::sin ((float) freeBeat * 0.7f));
        delay = std::clamp (delay, minDelay, std::max (minDelay, maxDelay));
        if (delay > avail) return;   // noch nichts aufgenommen

        double start = (double) write - delay + (isFrozen ? 0.0 : (double) wait);
        while (start < 0) start += N;
        while (start >= N) start -= N;

        g->active = true;
        g->reversed = reversed;
        g->orbit = orbit;
        g->age = -wait;
        g->length = std::max (16, (int) len);
        g->pos = start;
        g->inc = inc;
        g->incStep = (inc1 - inc) / (float) g->length;
        g->gain = gain;
        g->pan = pan;
        g->orbitPhase = rng.uni() * 2.0f * kPi;
        g->orbitSpeed = 2.0f * kPi * (0.4f + 3.0f * v[motion]) / sr;
    }

    void effects (float (&s)[2], int magic, float echoL, float echoR)
    {
        // Wavefolder
        if (sFold > 0.0005f)
            for (float& x : s)
            {
                const float f = std::sin (x * (1.0f + 7.0f * sFold) * kPi * 0.5f);
                const float k = std::min (1.0f, sFold * 4.0f);
                x = x * (1.0f - k) + f * k * (1.0f - 0.35f * sFold);
            }

        // Bitcrusher mit Sample-Hold
        if (sCrush > 0.0005f)
        {
            holdCount += 1.0f;
            const float period = 1.0f + sCrush * sCrush * 24.0f * sr / 48000.0f;
            const float steps = std::pow (2.0f, 15.0f - 11.0f * sCrush);
            if (holdCount >= period)
            {
                holdCount -= period;
                for (int c = 0; c < 2; ++c) holdVal[c] = std::round (s[c] * steps) / steps;
            }
            const float k = std::min (1.0f, sCrush * 4.0f);
            for (int c = 0; c < 2; ++c) s[c] = s[c] * (1.0f - k) + holdVal[c] * k;
        }

        // Klangfarbe: links dunkel, rechts hell
        const float lpHz = sTone < 0.5f ? 250.0f * std::pow (72.0f, sTone * 2.0f) : 18000.0f;
        const float hpHz = sTone > 0.5f ? 20.0f * std::pow (60.0f, (sTone - 0.5f) * 2.0f) : 20.0f;
        const float a = 1.0f - std::exp (-2.0f * kPi * std::min (lpHz, sr * 0.45f) / sr);
        const float b = 1.0f - std::exp (-2.0f * kPi * hpHz / sr);
        for (int c = 0; c < 2; ++c)
        {
            lp[c] += a * (s[c] - lp[c]);
            hpState[c] += b * (lp[c] - hpState[c]);
            s[c] = lp[c] - hpState[c];
        }

        zauber (s, magic);

        // Raum: Ping-Pong-Echo
        {
            const float dl = echo[0].read (echoL), dr = echo[1].read (echoR);
            const float fb = 0.25f + 0.5f * sSpace;
            echo[0].write (s[0] * sSpace + dr * fb);
            echo[1].write (s[1] * sSpace + dl * fb);
            s[0] += dl * 0.7f * std::min (1.0f, sSpace * 3.0f);
            s[1] += dr * 0.7f * std::min (1.0f, sSpace * 3.0f);
        }

        // Hall: 8er-Netzwerk mit Householder-Matrix
        {
            float o[8], sum = 0.0f;
            for (int i = 0; i < 8; ++i)
            {
                fdnLp[i] += 0.45f * (fdn[i].read (fdnLen[i]) - fdnLp[i]);
                o[i] = fdnLp[i]; sum += o[i];
            }
            const float decay = 0.75f + 0.22f * sRev;
            const float in = (s[0] + s[1]) * 0.25f;
            for (int i = 0; i < 8; ++i)
                fdn[i].write ((o[i] - 0.25f * sum) * decay + (i & 1 ? s[1] : s[0]) * 0.3f + in * 0.1f);
            const float wl = (o[0] - o[2] + o[4] - o[6]) * 0.7f, wr = (o[1] - o[3] + o[5] - o[7]) * 0.7f;
            s[0] = s[0] * (1.0f - 0.35f * sRev) + wl * sRev;
            s[1] = s[1] * (1.0f - 0.35f * sRev) + wr * sRev;
        }

        // Gleichanteil entfernen
        for (int c = 0; c < 2; ++c)
        {
            const float y = s[c] - dcX[c] + 0.9995f * dcY[c];
            dcX[c] = s[c]; dcY[c] = y; s[c] = y;
        }
    }

    // Die sieben Zauber-Algorithmen
    void zauber (float (&s)[2], int type)
    {
        magicPhase += 1.0f / sr;
        if (magicPhase > 1000.0f) magicPhase -= 1000.0f;
        const float amt = sAmt;
        for (int c = 0; c < 2; ++c)
        {
            float x = s[c];
            const float lfo = std::sin (2.0f * kPi * (magicPhase * 0.6f + 0.25f * (float) c));
            const float d = mod[c].read (type == 6 ? sr / (90.0f + 400.0f * amt) * (c ? 1.01f : 1.0f)
                                                   : sr * (0.012f + 0.006f * lfo));
            mod[c].write (type == 6 ? std::clamp (x + d * 0.85f, -4.0f, 4.0f) : x);
            switch (type)
            {
                case 1: x = x * (1.0f - 0.4f * amt) + d * amt * 0.8f; break;
                case 2: {
                    const float g = 0.2f + 0.7f * (0.5f + 0.5f * lfo);
                    float y = x;
                    for (auto& z : ap[c]) { const float o = -g * y + z; z = y + g * o; y = o; }
                    x = x * (1.0f - 0.5f * amt) + y * 0.5f * amt * 1.6f; break; }
                case 3: x = x * (1.0f - amt) + x * std::sin (2.0f * kPi * magicPhase * (80.0f + 900.0f * amt)) * amt * 1.4f; break;
                case 4: x *= 1.0f - amt * (0.5f + 0.5f * std::sin (2.0f * kPi * magicPhase * (3.0f + 5.0f * amt))); break;
                case 5: {
                    const float m = 0.5f + 0.5f * std::sin (2.0f * kPi * magicPhase * 0.3f);
                    const float y = bandpass (form[c], x, 400.0f + 500.0f * m, 6.0f)
                                  + bandpass (form[c] + 2, x, 900.0f + 1400.0f * m, 8.0f);
                    x = x * (1.0f - amt) + y * amt * 1.8f; break; }
                case 6: x = x * (1.0f - 0.5f * amt) + d * amt * 0.5f; break;
                case 7: x = x * (1.0f - amt) + std::tanh (bandpass (form[c], x, 1500.0f, 1.2f) * 3.0f) * 0.6f * amt; break;
                default: break;
            }
            s[c] = x;
        }
    }

    // Zustandsvariabler Bandpass
    float bandpass (float* z, float x, float hz, float q) const
    {
        const float g = std::tan (kPi * std::min (hz, sr * 0.4f) / sr), k = 1.0f / q;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float v3 = x - z[1], v1 = a1 * (z[0] + g * v3), v2 = z[1] + g * v1;
        z[0] = 2.0f * v1 - z[0]; z[1] = 2.0f * v2 - z[1];
        return v1 * k;
    }
};

} // namespace stern
