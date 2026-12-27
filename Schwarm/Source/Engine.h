// SCHWARM Klangerzeugung: 4 Layer (granular oder Oszillator), FM zwischen Layern, Filter, Hüllkurven, LFOs.
// Ohne JUCE, keine Speicheranforderung im Audiopfad.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace schwarm
{
constexpr int kLayers = 4, kVoices = 8, kGrains = 24, kSources = 6, kAlgos = 6;
constexpr double kPi = 3.14159265358979323846;

struct Sample { std::vector<float> l, r; double rate = 48000; int size() const { return (int) l.size(); } };

struct Rng
{
    uint32_t s = 0x12345678u;
    float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); }
    float bi() { return uni() * 2.0f - 1.0f; }
};

// Werksklänge: werden berechnet, Grundton jeweils C (261,63 Hz), 4 Sekunden.
inline Sample makeSource (int which, double rate = 48000)
{
    Sample s; s.rate = rate; const int n = (int) (rate * 4); s.l.assign ((size_t) n, 0); s.r = s.l;
    const double f = 261.6256; Rng rng; rng.s = 7u + (uint32_t) which * 1013u;
    auto add = [&] (double freq, double amp, double phase, double pan, auto env)
    {
        for (int i = 0; i < n; ++i)
        {
            const double t = i / rate, v = amp * env (t / 4.0, t) * std::sin (2 * kPi * freq * t + phase);
            s.l[(size_t) i] += (float) (v * (1 - pan)); s.r[(size_t) i] += (float) (v * pan);
        }
    };
    if (which == 0)      // Glas: inharmonische Teiltöne, die nacheinander aufblühen
    {
        const double ratios[] = { 1, 2.0, 2.76, 4.07, 5.40, 8.93 };
        for (int k = 0; k < 6; ++k)
            add (f * ratios[k], 1.0 / (1 + k), k, 0.2 + 0.12 * k, [k] (double x, double) { return 0.35 + 0.65 * std::pow (std::sin (kPi * std::fmod (x * (1 + k % 3) + k * 0.17, 1.0)), 2); });
    }
    else if (which == 1) // Chor: verstimmte Obertöne mit wandernden Formanten
    {
        for (int h = 1; h <= 14; ++h)
            for (int d = -1; d <= 1; ++d)
                add (f * h * (1 + d * 0.004), 1.0 / h, rng.uni() * 6.28, 0.5 + 0.35 * d,
                     [h, f] (double x, double) { const double fm = 500 + 900 * (0.5 - 0.5 * std::cos (2 * kPi * x)); const double q = (h * f - fm) / 350.0, p = (h * f - 2600) / 500.0; return 0.08 + std::exp (-q * q) + 0.4 * std::exp (-p * p); });
    }
    else if (which == 2) // Saite: wiederholt angeschlagen, Helligkeit fällt ab
    {
        for (int h = 1; h <= 24; ++h)
            add (f * h * (1 + 0.0002 * h * h), 1.0 / h, 0, 0.5 + (h % 2 ? 0.15 : -0.15), [h] (double, double t) { const double u = std::fmod (t, 1.0); return std::min (1.0, u * 300) * std::exp (-u * (0.8 + h * 0.35)); });
    }
    else if (which == 3) // Wind: gestimmtes Rauschen
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& out = ch ? s.r : s.l; double low[3] = {}, band[3] = {};
            for (int i = 0; i < n; ++i)
            {
                const double x = i / (double) n, in = rng.bi(); double v = 0;
                for (int b = 0; b < 3; ++b)
                {
                    const double g = 2 * std::sin (kPi * f * (1 << b) * (1 + 0.02 * std::sin (2 * kPi * x * (b + 1))) / rate);
                    low[b] += g * band[b]; const double high = in - low[b] - 0.02 * band[b]; band[b] += g * high; v += band[b] / (b + 1);
                }
                out[(size_t) i] = (float) v;
            }
        }
    }
    else if (which == 4) // Metall: FM mit wachsendem Index
    {
        for (int i = 0; i < n; ++i)
        {
            const double t = i / rate, idx = 0.5 + 5 * (0.5 - 0.5 * std::cos (2 * kPi * t / 4));
            s.l[(size_t) i] = (float) std::sin (2 * kPi * f * t + idx * std::sin (2 * kPi * f * 1.414 * t));
            s.r[(size_t) i] = (float) std::sin (2 * kPi * f * t + idx * std::sin (2 * kPi * f * 1.417 * t + 1));
        }
    }
    else                 // Puls: rhythmische Klicks und Töne
    {
        for (int i = 0; i < n; ++i)
        {
            const int step = (int) (i / (rate / 8)); const double u = std::fmod (i / rate, 0.125);
            const double mul[] = { 1, 2, 1, 3, 0.5, 4, 2, 1.5 };
            const double tone = std::sin (2 * kPi * f * mul[step % 8] * u) * std::exp (-u * 30);
            const double click = rng.bi() * std::exp (-u * 400);
            s.l[(size_t) i] = (float) (tone + (step % 2 ? 0.2 : 0.7) * click);
            s.r[(size_t) i] = (float) (tone + (step % 2 ? 0.7 : 0.2) * click);
        }
    }
    float peak = 1e-6f;
    for (int i = 0; i < n; ++i) peak = std::max ({ peak, std::abs (s.l[(size_t) i]), std::abs (s.r[(size_t) i]) });
    for (int i = 0; i < n; ++i) { s.l[(size_t) i] *= 0.9f / peak; s.r[(size_t) i] *= 0.9f / peak; }
    return s;
}

struct LayerParams
{
    int on = 0, mode = 0, wave = 0, filter = 0;
    float position = 0.3f, scan = 0, size = 90, density = 20, spray = 0.05f, detune = 0, shape = 0.5f, reverse = 0, width = 0.5f;
    float coarse = 0, fine = 0, level = 0.7f, pan = 0, fm = 0.2f;
    float cutoff = 20000, reso = 0.1f, filterEnv = 0;
    float attack = 0.01f, decay = 0.3f, sustain = 0.8f, release = 0.4f;
};
struct LfoParams { float rate = 0.5f, depth = 0; int shape = 0, target = 0, layer = 0; };
struct Params { std::array<LayerParams, kLayers> layer; std::array<LfoParams, 2> lfo; int algo = 0; };

// LFO-Ziele
enum Target { tNone, tPosition, tSize, tDensity, tPitch, tCutoff, tLevel, tPan, tFm };

// Wer moduliert wen: mods[a][i] = Bitmaske der Layer, die Layer i modulieren.
inline int modMask (int algo, int i)
{
    static const int m[kAlgos][kLayers] = { { 0, 0, 0, 0 }, { 2, 0, 0, 0 }, { 2, 0, 8, 0 }, { 2, 4, 8, 0 }, { 14, 0, 0, 0 }, { 2, 4, 0, 0 } };
    return m[algo][i];
}
inline bool isModulator (int algo, int i) { for (int k = 0; k < kLayers; ++k) if (modMask (algo, k) & (1 << i)) return true; return false; }

struct Envelope
{
    float v = 0; int stage = 0; // 0 aus, 1 Attack, 2 Decay/Sustain, 3 Release
    float next (float a, float d, float s, float r)
    {
        if (stage == 1) { v += a; if (v >= 1) { v = 1; stage = 2; } }
        else if (stage == 2) v += (s - v) * d;
        else if (stage == 3) { v -= v * r; if (v < 1e-4f) { v = 0; stage = 0; } }
        return v;
    }
};

struct Grain { bool on = false; double pos = 0, inc = 1; int age = 0, len = 1; float gl = 0, gr = 0; };

struct Svf
{
    float a = 0, b = 0;
    float run (float x, float g, float k, int type)
    {
        const float a1 = 1 / (1 + g * (g + k)), a2 = g * a1, v3 = x - b;
        const float v1 = a1 * a + a2 * v3, v2 = b + a2 * a + g * a2 * v3;
        a = 2 * v1 - a; b = 2 * v2 - b;
        return type == 1 ? v2 : type == 2 ? v1 * k : x - k * v1 - v2;
    }
};

struct LayerVoice
{
    std::array<Grain, kGrains> grains; Envelope env; Svf fl, fr;
    double timer = 0, scanned = 0, phase = 0;
    float g = 0.5f, k = 1, gain = 0, gl = 0.7f, gr = 0.7f, lastMod = 0;
    float pos = 0, size = 90, density = 20, pitch = 0, fm = 0;
};

struct Voice
{
    bool active = false, held = false, sustained = false; int note = 60; float velocity = 1; uint64_t order = 0;
    std::array<LayerVoice, kLayers> layer;
};

class Engine
{
public:
    Params params;
    std::array<const Sample*, kLayers> sample {};
    // Für die Anzeige: Kornpositionen (0..1) der zuletzt gespielten Stimme, -1 = leer
    std::array<std::array<std::atomic<float>, kGrains>, kLayers> display;

    Engine() { clearDisplay(); }
    void prepare (double sr) { rate = sr; rise (0); reset(); }
    void reset() { for (auto& v : voices) v = {}; pedal = false; bend = 0; lfoPhase = {}; counter = 0; clearDisplay(); }

    void noteOn (int note, float velocity)
    {
        Voice* v = nullptr;
        for (auto& x : voices) if (x.active && x.note == note) { v = &x; break; }
        if (! v) for (auto& x : voices) if (! x.active) { v = &x; break; }
        if (! v) { for (auto& x : voices) if (! x.held && (! v || x.order < v->order)) v = &x; }
        if (! v) { v = &voices[0]; for (auto& x : voices) if (x.order < v->order) v = &x; }
        const bool retrigger = v->active && v->note == note;
        if (! retrigger) *v = {};
        v->active = v->held = true; v->sustained = false; v->note = note; v->velocity = velocity; v->order = ++clock;
        for (auto& l : v->layer) { l.env.stage = 1; l.scanned = 0; l.timer = 0; }
        counter = 0; // Steuerwerte sofort berechnen
    }
    void noteOff (int note)
    {
        for (auto& v : voices) if (v.active && v.held && v.note == note) { v.held = false; if (pedal) v.sustained = true; else release (v); }
    }
    void setPedal (bool down) { pedal = down; if (! down) for (auto& v : voices) if (v.sustained) { v.sustained = false; release (v); } }
    void setBend (float semitones) { bend = semitones; }
    void setModWheel (float x) { wheel = x; }
    void allOff() { for (auto& v : voices) { v.held = v.sustained = false; release (v); } }
    int activeVoices() const { int n = 0; for (auto& v : voices) n += v.active; return n; }

    void process (float* left, float* right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (counter-- <= 0) { counter = 31; control(); }
            float l = 0, r = 0;
            for (auto& v : voices) if (v.active) render (v, l, r);
            left[i] = l * 0.5f; right[i] = r * 0.5f;
        }
    }

private:
    std::array<Voice, kVoices> voices;
    double rate = 48000; uint64_t clock = 0; int counter = 0; bool pedal = false; float bend = 0, wheel = 0;
    std::array<double, 2> lfoPhase {}; std::array<float, 2> lfoHold {}; Rng rng;

    void clearDisplay() { for (auto& a : display) for (auto& x : a) x.store (-1); }
    static void release (Voice& v) { for (auto& l : v.layer) if (l.env.stage) l.env.stage = 3; }
    static float clamp01 (float x) { return std::min (1.0f, std::max (0.0f, x)); }

    float lfoValue (int i) const
    {
        const float p = (float) lfoPhase[(size_t) i];
        switch (params.lfo[(size_t) i].shape)
        {
            case 1: return 1 - 4 * std::abs (p - 0.5f);
            case 2: return 1 - 2 * p;
            case 3: return p < 0.5f ? 1.0f : -1.0f;
            case 4: return lfoHold[(size_t) i];
            default: return (float) std::sin (2 * kPi * p);
        }
    }

    // alle 32 Samples: LFOs, Filterkoeffizienten, Tonhöhen
    void control()
    {
        for (size_t i = 0; i < 2; ++i)
        {
            lfoPhase[i] += params.lfo[i].rate * 32 / rate;
            if (lfoPhase[i] >= 1) { lfoPhase[i] -= std::floor (lfoPhase[i]); lfoHold[i] = rng.bi(); }
        }
        const Voice* newest = nullptr;
        for (auto& v : voices)
        {
            if (! v.active) continue;
            if (! newest || v.order > newest->order) newest = &v;
            for (int li = 0; li < kLayers; ++li)
            {
                const auto& p = params.layer[(size_t) li]; auto& s = v.layer[(size_t) li];
                float m[9] = {};
                for (int i = 0; i < 2; ++i)
                {
                    const auto& f = params.lfo[(size_t) i];
                    if (f.layer == 0 || f.layer == li + 1)
                        m[f.target] += lfoValue (i) * std::min (1.0f, f.depth + (i == 0 ? wheel : 0.0f));
                }
                s.pos = p.position + 0.5f * m[tPosition];
                s.size = std::min (1000.0f, std::max (4.0f, p.size * std::pow (2.0f, 2 * m[tSize])));
                s.density = std::min (200.0f, std::max (0.5f, p.density * std::pow (2.0f, 2 * m[tDensity])));
                s.pitch = (float) (v.note - 60) + p.coarse + p.fine / 100 + bend + 12 * m[tPitch];
                s.fm = clamp01 (p.fm + m[tFm]);
                const float overlap = p.mode == 0 ? std::max (1.0f, s.size * 0.001f * s.density * 0.5f) : 1.0f;
                s.gain = clamp01 (p.level + m[tLevel]) / std::sqrt (overlap) * (0.25f + 0.75f * v.velocity);
                const float pan = std::min (1.0f, std::max (-1.0f, p.pan + m[tPan]));
                s.gl = std::cos ((pan + 1) * (float) kPi / 4) * 1.414f; s.gr = std::sin ((pan + 1) * (float) kPi / 4) * 1.414f;
                const float hz = (float) std::min (rate * 0.45, std::max (20.0, (double) p.cutoff * std::pow (2.0, (double) (p.filterEnv * s.env.v * 7 + m[tCutoff] * 4))));
                s.g = (float) std::tan (kPi * hz / rate); s.k = 2 - 1.95f * p.reso;
            }
        }
        for (int li = 0; li < kLayers; ++li)
            for (int k = 0; k < kGrains; ++k)
            {
                float x = -1;
                const auto* sm = sample[(size_t) li];
                if (newest && sm && sm->size() > 0 && params.layer[(size_t) li].on && params.layer[(size_t) li].mode == 0)
                {
                    const auto& g = newest->layer[(size_t) li].grains[(size_t) k];
                    if (g.on) x = (float) (g.pos / sm->size());
                }
                display[(size_t) li][(size_t) k].store (x, std::memory_order_relaxed);
            }
    }

    static float blep (double t, double dt)
    {
        if (t < dt) { t /= dt; return (float) (t + t - t * t - 1); }
        if (t > 1 - dt) { t = (t - 1) / dt; return (float) (t * t + t + t + 1); }
        return 0;
    }

    void spawn (LayerVoice& s, const LayerParams& p, const Sample& sm)
    {
        Grain* g = nullptr;
        for (auto& x : s.grains) if (! x.on) { g = &x; break; }
        if (! g) return;
        const double n = sm.size();
        double start = s.pos + s.scanned + p.spray * 0.5f * rng.bi();
        start -= std::floor (start);
        const float cents = p.detune * rng.bi();
        double inc = std::pow (2.0, (s.pitch + cents / 100.0f) / 12.0) * sm.rate / rate;
        g->len = std::max (16, (int) (s.size * 0.001 * rate));
        g->pos = start * n;
        if (rng.uni() < p.reverse) { g->pos = std::fmod (g->pos + inc * g->len, n); inc = -inc; }
        g->inc = inc; g->age = 0; g->on = true;
        const float pan = 0.5f + 0.5f * p.width * rng.bi();
        g->gl = std::cos (pan * (float) kPi / 2) * 1.414f; g->gr = std::sin (pan * (float) kPi / 2) * 1.414f;
    }

    // sin²(pi*x/2) als Tabelle, spart Rechenzeit bei vielen Körnern
    static float rise (float x)
    {
        static const auto t = [] { std::array<float, 1026> a {}; for (int i = 0; i < 1026; ++i) { const double h = std::sin (kPi * 0.5 * std::min (i, 1024) / 1024.0); a[(size_t) i] = (float) (h * h); } return a; }();
        const float q = x * 1024; const int i = (int) q; return t[(size_t) i] + (q - (float) i) * (t[(size_t) i + 1] - t[(size_t) i]);
    }
    static float window (float x, float shape)
    {
        // 0 = scharfer Anschlag (perkussiv), 0.5 = Hann, 1 = fast rechteckig
        if (shape < 0.5f)
        {
            const float t = shape * 2, peak = 0.02f + 0.48f * t;
            const float u = x < peak ? 0.5f * x / peak : 0.5f + 0.5f * (x - peak) / (1 - peak);
            return rise (std::min (1.0f, std::max (0.0f, 1 - std::abs (2 * u - 1))));
        }
        const float ramp = 0.5f - 0.48f * (shape - 0.5f) * 2;
        const float e = std::min (1.0f, std::min (x, 1 - x) / ramp);
        return rise (std::max (0.0f, e));
    }

    void render (Voice& v, float& outL, float& outR)
    {
        bool alive = false;
        float mono[kLayers] = {};
        for (int li = kLayers - 1; li >= 0; --li) // Modulatoren haben immer die höhere Nummer
        {
            const auto& p = params.layer[(size_t) li]; auto& s = v.layer[(size_t) li];
            const float sr = (float) rate;
            const float env = s.env.next (1 / std::max (1.0f, p.attack * sr), 1 - std::exp (-5 / std::max (1.0f, p.decay * sr)),
                                          p.sustain, 1 - std::exp (-6 / std::max (1.0f, p.release * sr)));
            if (! p.on) continue;
            if (s.env.stage) alive = true; else continue;

            float mod = 0; const int mask = modMask (params.algo, li);
            for (int k = li + 1; k < kLayers; ++k) if (mask & (1 << k)) mod += mono[k];
            mod *= s.fm * s.fm * 2.0f;

            float l = 0, r = 0;
            const double freq = 261.6256 * std::pow (2.0, s.pitch / 12.0);
            if (p.mode == 1)
            {
                const double dt = std::min (0.45, freq / rate);
                double t = s.phase + mod; t -= std::floor (t);
                float x = 0;
                switch (p.wave)
                {
                    case 1: x = (float) (1 - 4 * std::abs (t - 0.5)); break;
                    case 2: x = (float) (2 * t - 1) - blep (t, dt); break;
                    case 3: x = (t < 0.5 ? 1.0f : -1.0f) + blep (t, dt) - blep (std::fmod (t + 0.5, 1.0), dt); break;
                    default: x = (float) std::sin (2 * kPi * t);
                }
                s.phase += dt; if (s.phase >= 1) s.phase -= 1;
                l = r = x * 0.6f;
            }
            else if (const auto* sm = sample[(size_t) li]; sm && sm->size() > 4)
            {
                const int n = sm->size();
                s.scanned += p.scan * sm->rate / rate / n; s.scanned -= std::floor (s.scanned);
                if ((s.timer -= 1) <= 0)
                {
                    spawn (s, p, *sm);
                    // etwas Zufall im Abstand verhindert starres Brummen
                    s.timer += rate / s.density * (1 + 0.3f * p.spray * rng.bi());
                }
                const double offset = mod * rate / freq * std::pow (2.0, s.pitch / 12.0); // FM = Phasenmodulation der Leseposition
                for (auto& g : s.grains)
                {
                    if (! g.on) continue;
                    double q = g.pos + offset;
                    q -= std::floor (q / n) * n;
                    const int i0 = std::min (n - 1, (int) q), i1 = i0 + 1 < n ? i0 + 1 : 0; const float f = (float) (q - i0);
                    const float w = window ((float) g.age / (float) g.len, p.shape);
                    l += w * g.gl * (sm->l[(size_t) i0] + f * (sm->l[(size_t) i1] - sm->l[(size_t) i0]));
                    r += w * g.gr * (sm->r[(size_t) i0] + f * (sm->r[(size_t) i1] - sm->r[(size_t) i0]));
                    g.pos += g.inc; if (g.pos >= n) g.pos -= n; else if (g.pos < 0) g.pos += n;
                    if (++g.age >= g.len) g.on = false;
                }
            }
            mono[li] = 0.5f * (l + r) * env;
            if (isModulator (params.algo, li)) continue; // Operator: nur hörbar über den Träger
            if (p.filter) { l = s.fl.run (l, s.g, s.k, p.filter); r = s.fr.run (r, s.g, s.k, p.filter); }
            outL += l * env * s.gain * s.gl; outR += r * env * s.gain * s.gr;
        }
        if (! alive) v.active = false;
    }
};
}
