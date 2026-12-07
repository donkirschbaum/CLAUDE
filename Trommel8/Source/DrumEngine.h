// TROMMEL-8 – Klangerzeugung und Sequencer-Logik (ohne JUCE, eigenständig testbar).
// Acht analog modellierte Drum-Stimmen: Kick, Drum 1, Drum 2, Multi (FM), Snare,
// Hi-Hat closed, Hi-Hat open (wird von closed abgewürgt), Clap.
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
constexpr int kKnobs  = 4;
constexpr float kTwoPi = 6.283185307179586f;

enum Type { Kick = 0, Drum1, Drum2, Multi, Snare, HatClosed, HatOpen, Clap };

inline const char* voiceName (int v)
{
    static const char* n[kVoices] = { "Kick", "Drum 1", "Drum 2", "Multi", "Snare", "Hi-Hat C", "Hi-Hat O", "Clap" };
    return n[v];
}

inline const char* voiceId (int v)
{
    static const char* n[kVoices] = { "kick", "drum1", "drum2", "multi", "snare", "hhc", "hho", "clap" };
    return n[v];
}

inline const char* knobName (int v, int k)
{
    static const char* n[kVoices][kKnobs] = {
        { "Tune", "Decay", "Pitch", "Punch" },
        { "Tune", "Decay", "Pitch", "Tone" },
        { "Tune", "Decay", "Pitch", "Tone" },
        { "Tune", "Decay", "FM", "Ratio" },
        { "Tune", "Decay", "Snappy", "Tone" },
        { "Tune", "Decay", "Tone", "Metal" },
        { "Tune", "Decay", "Tone", "Metal" },
        { "Tone", "Decay", "Spread", "Snap" } };
    return n[v][k];
}

inline float knobDefault (int v, int k)
{
    static const float d[kVoices][kKnobs] = {
        { 0.35f, 0.60f, 0.45f, 0.50f },
        { 0.30f, 0.55f, 0.30f, 0.20f },
        { 0.50f, 0.50f, 0.25f, 0.35f },
        { 0.45f, 0.50f, 0.40f, 0.55f },
        { 0.40f, 0.40f, 0.60f, 0.50f },
        { 0.50f, 0.30f, 0.55f, 0.60f },
        { 0.50f, 0.50f, 0.55f, 0.60f },
        { 0.50f, 0.40f, 0.50f, 0.60f } };
    return d[v][k];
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
        fc = std::min (fc, 0.45f * sr);
        const float g = std::tan (3.14159265f * fc / sr);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void reset() { ic1 = ic2 = 0; }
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

/* ---------- Stimme ---------- */
class Voice
{
public:
    void init (int voiceType, float sampleRate)
    {
        type = voiceType; sr = sampleRate;
        rng.s = 0x9E3779B9u + 7919u * (uint32_t) voiceType;
        for (int i = 0; i < kKnobs; ++i) k[i] = knobDefault (voiceType, i);
        dirty = true; env = penv = nenv = menv = benv = tail = 0; declick = 0; last = 0;
        t = int64_t (1) << 40;   // noch kein Schlag: Clap-Bursts nicht auslösen
        f1.reset(); f2.reset();
    }

    void setKnobs (const float* kk, float lvl)
    {
        for (int i = 0; i < kKnobs; ++i)
            if (kk[i] != k[i]) { k[i] = kk[i]; dirty = true; }
        level = lvl;
    }

    void trigger (float velocity)
    {
        if (dirty) update();
        declick += last;            // Restsignal sanft ausblenden statt hart abschneiden
        last = 0;
        vel = velocity;
        env = 1; penv = 1; nenv = 1; menv = 1; benv = 1; tail = 0; t = 0; choked = false;
        for (auto& p : ph) p = 0;
        if (type == HatClosed || type == HatOpen)  // Oszillatoren nicht phasengleich starten
            for (int i = 0; i < 6; ++i) ph[i] = rng.uni();
        if (type == Clap) { f1.reset(); }
    }

    void choke() { choked = true; }

    float process()
    {
        if (dirty) update();
        float s = 0;
        switch (type)
        {
            case Kick:      s = kick(); break;
            case Drum1:
            case Drum2:     s = drum(); break;
            case Multi:     s = multi(); break;
            case Snare:     s = snare(); break;
            case HatClosed:
            case HatOpen:   s = hat(); break;
            case Clap:      s = clap(); break;
            default: break;
        }
        s *= vel * gain;
        last = s;
        s += declick;
        declick *= dcCoef;
        ++t;
        return s;
    }

    bool active() const { return env > 1.0e-5f || tail > 1.0e-5f || std::abs (declick) > 1.0e-5f; }

    int type = 0;
    float k[kKnobs] {};
    float level = kLevelDefault;

private:
    void update()
    {
        dirty = false;
        dcCoef = std::exp (-1.0f / (0.0012f * sr));
        switch (type)
        {
            case Kick:
                f0 = 30.0f * std::pow (4.0f, k[0]);                 // 30–120 Hz
                aCoef = t60 (0.05f * std::pow (40.0f, k[1]), sr);   // 50 ms – 2 s
                pAmt = 7.0f * k[2] * k[2];                          // Pitch-Hüllkurve
                pCoef = t60 (0.02f + 0.16f * (1.0f - k[3]), sr);
                nCoef = t60 (0.006f, sr);                           // Klick
                drive = 1.0f + 2.5f * k[3];
                norm = 1.0f / std::tanh (drive);
                break;
            case Drum1:
            case Drum2:
                f0 = 50.0f * std::pow (16.0f, k[0]);                // 50–800 Hz
                aCoef = t60 (0.03f * std::pow (50.0f, k[1]), sr);   // 30 ms – 1.5 s
                pAmt = 3.0f * k[2];
                pCoef = t60 (0.12f, sr);
                drive = 1.0f + 6.0f * k[3];
                norm = 1.0f / std::tanh (drive);
                f1.set (f0 * 2.2f, 2.0f, sr);
                break;
            case Multi:
                f0 = 100.0f * std::pow (20.0f, k[0]);               // 100–2000 Hz
                aCoef = t60 (0.02f * std::pow (60.0f, k[1]), sr);
                mCoef = t60 (0.01f * std::pow (60.0f, k[1]), sr);
                pAmt = 9.0f * k[2] * k[2];                          // FM-Index
                ratio = 0.5f + 5.5f * k[3];
                f1.set (60.0f, 0.7f, sr);
                break;
            case Snare:
                f0 = 120.0f * std::pow (2.5f, k[0]);                // 120–300 Hz
                aCoef = t60 (0.04f * std::pow (10.0f, k[1]), sr);
                nCoef = t60 ((0.06f + 0.35f * k[3]) * (0.5f + k[1]), sr);
                pCoef = t60 (0.03f, sr);
                f1.set (1800.0f * std::pow (4.0f, k[3]), 0.8f, sr);
                break;
            case HatClosed:
            case HatOpen:
            {
                const float scale = 0.6f * std::pow (2.7f, k[0]);
                static const float base[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
                for (int i = 0; i < 6; ++i) inc[i] = base[i] * scale * 1.5f / sr;
                const float T = (type == HatClosed ? 0.015f : 0.08f) * std::pow (15.0f, k[1]);
                aCoef = t60 (T, sr);
                cCoef = t60 (0.03f, sr);
                f1.set (std::min (8000.0f * scale, 0.42f * sr), 1.3f, sr);
                f2.set (2500.0f * std::pow (4.0f, k[2]), 0.7f, sr);
                break;
            }
            case Clap:
                f1.set (600.0f * std::pow (4.0f, k[0]), 1.6f, sr);
                aCoef = t60 (0.08f * std::pow (10.0f, k[1]), sr);
                spread = std::max (1, (int) ((0.004f + 0.014f * k[2]) * sr));
                bCoef = t60 (0.035f, sr);
                break;
            default: break;
        }
        static const float trim[kVoices] = { 1.0f, 0.9f, 0.85f, 0.7f, 0.8f, 0.9f, 0.85f, 1.3f };
        gain = level * level * 1.6f * trim[type];
        lastLevel = level;
    }

    float kick()
    {
        if (level != lastLevel) dirty = true;
        const float f = f0 * (1.0f + pAmt * penv);
        ph[0] += f / sr; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        float s = std::sin (kTwoPi * ph[0]) * env;
        s += rng.bi() * nenv * 0.35f * k[3];
        env *= aCoef; penv *= pCoef; nenv *= nCoef;
        return std::tanh (s * drive) * norm;
    }

    float drum()
    {
        if (level != lastLevel) dirty = true;
        const float f = f0 * (1.0f + pAmt * penv);
        ph[0] += f / sr; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        float s = std::tanh (std::sin (kTwoPi * ph[0]) * drive) * norm;
        f1.process (rng.bi());
        s += f1.bp * k[3] * k[3] * 1.2f;
        s *= env;
        env *= aCoef; penv *= pCoef;
        return s;
    }

    float multi()
    {
        if (level != lastLevel) dirty = true;
        ph[1] += f0 * ratio / sr; if (ph[1] >= 1.0f) ph[1] -= 1.0f;
        const float mod = std::sin (kTwoPi * ph[1]) * pAmt * menv;
        ph[0] += f0 / sr; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        const float s = std::sin (kTwoPi * ph[0] + mod) * env;
        f1.process (s);                                  // Gleichanteil/Rumpeln weg
        env *= aCoef; menv *= mCoef;
        return f1.hp;
    }

    float snare()
    {
        if (level != lastLevel) dirty = true;
        const float f = f0 * (1.0f + 0.5f * penv);
        ph[0] += f / sr;          if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        ph[1] += f * 1.62f / sr;  if (ph[1] >= 1.0f) ph[1] -= 1.0f;
        const float body = (0.65f * std::sin (kTwoPi * ph[0]) + 0.35f * std::sin (kTwoPi * ph[1])) * env;
        f1.process (rng.bi());
        const float noise = (0.7f * f1.hp + 0.6f * f1.bp) * nenv;
        env *= aCoef; nenv *= nCoef; penv *= pCoef;
        return body * (1.0f - 0.45f * k[2]) + noise * 1.3f * k[2];
    }

    float hat()
    {
        if (level != lastLevel) dirty = true;
        float sq = 0;
        for (int i = 0; i < 6; ++i)
        {
            ph[i] += inc[i]; if (ph[i] >= 1.0f) ph[i] -= 1.0f;
            sq += ph[i] < 0.5f ? 1.0f : -1.0f;
        }
        const float src = k[3] * sq * (1.0f / 6.0f) + (1.0f - k[3]) * rng.bi();
        f1.process (src);
        f2.process (f1.bp);
        const float s = f2.hp * env * 2.2f;
        env *= choked ? cCoef : aCoef;
        return s;
    }

    float clap()
    {
        if (level != lastLevel) dirty = true;
        if (t == spread || t == 2 * spread) benv = 1.0f;
        if (t == 3 * spread) tail = 1.0f;
        f1.process (rng.bi());
        const float e = benv * (0.4f + 0.8f * k[3]) + tail * 0.75f;
        benv *= bCoef; tail *= aCoef;
        env = std::max (benv, tail);
        return f1.bp * e * 1.6f;
    }

    float sr = 48000, vel = 1, gain = 1, lastLevel = -1;
    bool dirty = true, choked = false;
    Rng rng;
    SVF f1, f2;
    float ph[6] {}, inc[6] {};
    float env = 0, penv = 0, nenv = 0, menv = 0, benv = 0, tail = 0;
    float aCoef = 0, pCoef = 0, nCoef = 0, mCoef = 0, bCoef = 0, cCoef = 0, dcCoef = 0;
    float f0 = 100, pAmt = 0, drive = 1, norm = 1, ratio = 1;
    float declick = 0, last = 0;
    int spread = 400;
    int64_t t = 0;
};

/* ---------- Engine ---------- */
class Engine
{
public:
    void prepare (double sampleRate)
    {
        for (int i = 0; i < kVoices; ++i) voices[i].init (i, (float) sampleRate);
    }
    void setVoice (int v, const float* knobs, float level) { voices[v].setKnobs (knobs, level); }
    void trigger (int v, float vel)
    {
        if (v == HatClosed) voices[HatOpen].choke();
        voices[v].trigger (vel);
    }
    // Jede Stimme in ihren eigenen Puffer (Mono) schreiben, ab Position start.
    void render (float* const* outs, int start, int n)
    {
        for (int v = 0; v < kVoices; ++v)
        {
            float* o = outs[v] + start;
            for (int i = 0; i < n; ++i) o[i] = voices[v].process();
        }
    }
    std::array<Voice, kVoices> voices;
};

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

inline float velocityFor (bool accent, float accentAmount) { return accent ? 1.0f : 1.0f - 0.55f * accentAmount; }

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
            case Kick:      p = s == 0 ? 0.95f : quarter ? 0.6f : eighth ? 0.22f : 0.12f; break;
            case Snare:     p = backbeat ? 0.9f : quarter ? 0.05f : 0.1f; break;
            case HatClosed: p = eighth ? 0.8f : 0.35f; break;
            case HatOpen:   p = offbeat ? 0.4f : 0.03f; break;
            case Clap:      p = backbeat ? 0.55f : 0.06f; break;
            case Multi:     p = eighth ? 0.12f : 0.25f; break;
            case Drum1:
            case Drum2:     p = quarter ? 0.12f : 0.2f; break;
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

inline Pattern defaultPattern()
{
    Pattern p;
    auto set = [&p] (int v, std::initializer_list<int> steps, std::initializer_list<int> acc = {})
    {
        for (int s : steps) p.bits[v] |= 1u << s;
        for (int s : acc)   p.bits[v] |= (1u << s) | (1u << (16 + s));
    };
    set (Kick, { 0, 4, 8, 12, 14 }, { 0, 8 });
    set (Snare, { 4, 12 }, { 12 });
    set (HatClosed, { 0, 2, 4, 6, 8, 10, 12, 3, 11 }, { 2, 10 });
    set (HatOpen, { 14 });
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
    Pattern pattern;
    float knobs[kVoices][kKnobs] {};
    float level[kVoices] {};
};

// Rendert jede Spur einzeln (Mono). Der Ausklang nach dem Loop wird an den Anfang
// gefaltet, damit die Dateien nahtlos loopen.
inline std::vector<std::vector<float>> renderStems (const RenderSettings& rs)
{
    Engine e;
    e.prepare (rs.sampleRate);
    for (int v = 0; v < kVoices; ++v) e.setVoice (v, rs.knobs[v], rs.level[v]);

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
                    const int s = stepFor (tick, rs.pattern.len[v]);
                    if (stepOn (rs.pattern.bits[v], s))
                        e.trigger (v, velocityFor (stepAcc (rs.pattern.bits[v], s), rs.accent));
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
