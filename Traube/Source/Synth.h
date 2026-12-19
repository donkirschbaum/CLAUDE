#pragma once
// Kleiner polyphoner Akkord-Synth: Stab, Orgel, E-Piano, Fläche. Ohne JUCE.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace traube
{
class Synth
{
public:
    enum Sound { Stab, Organ, EPiano, Pad };
    struct Params { int sound = Stab; float cutoff = 0.55f, decay = 0.4f, release = 0.2f, chorus = 0.3f, volume = 0.7f; };

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (auto& v : voices) v = {};
        line.assign ((size_t) (sr * 0.05f) + 4, 0.0f);
        write = 0; lfo = 0; gain = 0;
    }
    void setParams (const Params& q) { p = q; }

    void noteOn (int note, int velocity)
    {
        Voice* v = nullptr;
        for (auto& c : voices) if (! c.on && c.env < 1e-4f) { v = &c; break; }
        if (v == nullptr)
            v = &*std::min_element (voices.begin(), voices.end(), [] (auto& a, auto& b)
                                    { return a.env + (a.on ? 1.0f : 0.0f) < b.env + (b.on ? 1.0f : 0.0f); });
        const float keep = v->env;          // beim Stehlen kein Sprung in der Hüllkurve
        *v = {};
        v->env = keep; v->on = true; v->attack = true; v->note = note; v->sound = p.sound;
        v->vel = (float) velocity / 127.0f;
        v->inc = 440.0f * std::pow (2.0f, (float) (note - 69) / 12.0f) / sr;
        for (size_t i = 0; i < v->phase.size(); ++i) v->phase[i] = std::fmod (0.37f * (float) (i + 1) * (float) (note % 7 + 1), 1.0f);
        if (p.sound == EPiano || p.sound == Organ) v->phase = {};
        const float pan = note < 52 ? 0.5f : 0.5f + 0.22f * (note % 2 ? 1.0f : -1.0f);
        v->left = std::cos (pan * 1.5708f); v->right = std::sin (pan * 1.5708f);
    }
    void noteOff (int note) { for (auto& v : voices) if (v.on && v.note == note) v.on = false; }
    void allOff()           { for (auto& v : voices) v.on = false; }

    void render (float* l, float* r, int n)      // addiert
    {
        const float relTime = 0.02f + p.release * p.release * 3.0f, decTime = 0.08f + p.decay * p.decay * 4.0f;
        const float rel = coef (relTime), dec = coef (decTime), fdec = coef (decTime * 0.45f);
        const float smooth = coef (0.02f);
        for (int i = 0; i < n; ++i)
        {
            float L = 0, R = 0;
            for (auto& v : voices)
            {
                if (! v.on && v.env < 1e-4f) { v.env = 0; continue; }
                const float s = tick (v, rel, dec, fdec);
                L += s * v.left; R += s * v.right;
            }
            // Chorus: ein modulierter Abgriff je Seite
            line[write] = (L + R) * 0.5f;
            lfo += 0.6f / sr; if (lfo >= 1) lfo -= 1;
            const float m = std::sin (6.28318f * lfo) * 0.003f;
            L += tap (0.012f + m) * p.chorus; R += tap (0.015f - m) * p.chorus;
            write = (write + 1) % line.size();
            gain += (p.volume * p.volume - gain) * smooth;
            l[i] += std::tanh (L * gain); r[i] += std::tanh (R * gain);
        }
    }

private:
    struct Voice
    {
        bool on = false, attack = false; int note = 0, sound = 0;
        float vel = 0, inc = 0, env = 0, fenv = 1, s1 = 0, s2 = 0, left = 0.7f, right = 0.7f;
        std::array<float, 4> phase {};
    };
    float coef (float seconds) const { return 1.0f - std::exp (-1.0f / (seconds * sr)); }
    float tap (float seconds) const
    {
        const float d = seconds * sr; const int a = (int) d; const float f = d - (float) a;
        const size_t N = line.size();
        return line[(write + N - (size_t) a) % N] * (1 - f) + line[(write + N - (size_t) a - 1) % N] * f;
    }
    static float adv (float& ph, float inc) { const float o = ph; ph += inc; ph -= std::floor (ph); return o; }
    static float saw (float& ph, float dt)      // PolyBLEP
    {
        const float t = adv (ph, dt); float y = 2 * t - 1;
        if (t < dt) { const float x = t / dt; y -= x + x - x * x - 1; }
        else if (t > 1 - dt) { const float x = (t - 1) / dt; y -= x * x + x + x + 1; }
        return y;
    }
    static float sine (float x) { return std::sin (6.28318530718f * x); }

    float tick (Voice& v, float rel, float dec, float fdec)
    {
        const bool pad = v.sound == Pad;
        if (! v.on) v.env -= v.env * rel;
        else if (v.attack) { v.env += (1.05f - v.env) * coefAttack (pad); if (v.env >= 1) { v.env = 1; v.attack = false; } }
        else
        {
            const float sustain = v.sound == Stab ? 0.45f : v.sound == EPiano ? 0.0f : 1.0f;
            v.env += (sustain - v.env) * dec;
        }
        v.fenv -= v.fenv * fdec;

        float x = 0, q = 0.9f, track = 1;
        auto& ph = v.phase;
        switch (v.sound)
        {
            case Stab:   x = 0.34f * (saw (ph[0], v.inc * 0.9965f) + saw (ph[1], v.inc * 1.0035f)); q = 2.2f; track = 1 + 5 * v.fenv * v.vel; break;
            case Pad:    x = 0.26f * (saw (ph[0], v.inc * 0.994f) + saw (ph[1], v.inc) + saw (ph[2], v.inc * 1.006f)); track = 1.2f; break;
            case Organ:  x = 0.42f * sine (adv (ph[0], v.inc)) + 0.22f * sine (adv (ph[1], v.inc * 2)) + 0.12f * sine (adv (ph[2], v.inc * 3)); track = 4; break;
            default:     { const float mod = sine (adv (ph[1], v.inc * 2)) * 0.16f * v.vel * (0.25f + v.fenv);
                           const float bell = sine (adv (ph[2], v.inc * 7)) * 0.05f * v.vel * v.fenv * v.fenv;
                           x = 0.6f * sine (adv (ph[0], v.inc) + mod) + bell; track = 5; }
        }
        // TPT-Tiefpass (zustandsvariabel)
        const float fc = std::min (90.0f * std::pow (2.0f, p.cutoff * 6.5f) * track + v.inc * sr * 0.5f, sr * 0.42f);
        const float g = std::tan (3.14159265f * fc / sr), k = 1 / q, a1 = 1 / (1 + g * (g + k));
        const float bp = a1 * (v.s1 + g * (x - v.s2)), lp = v.s2 + g * bp;
        v.s1 = 2 * bp - v.s1; v.s2 = 2 * lp - v.s2;
        return lp * v.env * (0.25f + 0.75f * v.vel * v.vel) * 0.42f;
    }
    float coefAttack (bool pad) const { return pad ? 1.0f / (0.12f * sr) : 1.0f / (0.0012f * sr); }

    Params p;
    float sr = 44100, lfo = 0, gain = 0;
    std::array<Voice, 28> voices {};
    std::vector<float> line;
    size_t write = 0;
};
}
