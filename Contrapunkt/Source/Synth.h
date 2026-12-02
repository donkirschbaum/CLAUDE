// Contrapunkt – small built-in polyphonic synth so the plugin makes sound in any DAW
#pragma once

#include <array>
#include <cmath>
#include "Sequencer.h"

namespace cp
{

class SimpleSynth
{
public:
    void prepare (double sampleRate) { sr = sampleRate; for (auto& v : voices) v.active = false; }

    void setParams (float brightness, float releaseSeconds, float gain)
    {
        bright = brightness;
        releaseCoef = (float) std::exp (-1.0 / (std::max (0.005f, releaseSeconds) * sr / 6.9));
        outGain = gain;
    }

    void setPan (int playhead, float pan) { pans[(size_t) playhead] = std::clamp (pan, -1.0f, 1.0f); }

    void handle (const SeqEvent& e)
    {
        if (e.velocity > 0.0f)
        {
            Voice* v = nullptr;
            for (auto& x : voices) if (! x.active) { v = &x; break; }
            if (v == nullptr) // steal the quietest
            {
                v = &voices[0];
                for (auto& x : voices) if (x.env < v->env) v = &x;
            }
            v->active = true;
            v->releasing = false;
            v->playhead = e.playhead;
            v->pitch = e.pitch;
            v->channel = e.channel;
            v->phase = 0.0;
            v->inc = 440.0 * std::pow (2.0, (e.pitch - 69) / 12.0) / sr;
            v->vel = e.velocity;
            v->env = 0.0f;
            v->attackDone = false;
            const float pan = pans[(size_t) e.playhead];
            v->gl = std::cos ((pan + 1.0f) * 0.25f * 3.14159265f);
            v->gr = std::sin ((pan + 1.0f) * 0.25f * 3.14159265f);
        }
        else
        {
            for (auto& x : voices)
                if (x.active && ! x.releasing && x.playhead == e.playhead && x.pitch == e.pitch && x.channel == e.channel)
                {
                    x.releasing = true;
                    break;
                }
        }
    }

    void render (float* left, float* right, int start, int num)
    {
        const float attackInc = (float) (1.0 / (0.004 * sr));
        const float decayCoef = (float) std::exp (-1.0 / (0.6 * sr / 6.9));
        const float sustain = 0.45f;
        const float b = bright;

        for (auto& v : voices)
        {
            if (! v.active) continue;
            for (int i = start; i < start + num; ++i)
            {
                if (! v.attackDone)
                {
                    v.env += attackInc;
                    if (v.env >= 1.0f) { v.env = 1.0f; v.attackDone = true; }
                }
                else if (v.releasing)
                {
                    v.env *= releaseCoef;
                    if (v.env < 1.0e-4f) { v.active = false; break; }
                }
                else
                {
                    v.env = sustain + (v.env - sustain) * decayCoef;
                }

                const double ph = v.phase * 6.283185307179586;
                const float s = (float) (std::sin (ph)
                                        + b * (0.5 * std::sin (2 * ph) + 0.28 * std::sin (3 * ph) + 0.15 * std::sin (4 * ph)));
                v.phase += v.inc;
                if (v.phase >= 1.0) v.phase -= 1.0;

                const float out = s * v.env * v.vel * outGain * 0.18f;
                left[i]  += out * v.gl;
                right[i] += out * v.gr;
            }
        }
    }

    void allOff() { for (auto& v : voices) v.releasing = true; }

private:
    struct Voice
    {
        bool   active = false, releasing = false, attackDone = false;
        int    playhead = 0, pitch = 0, channel = 1;
        double phase = 0, inc = 0;
        float  env = 0, vel = 0, gl = 0.7f, gr = 0.7f;
    };

    double sr = 44100.0;
    float  bright = 0.4f, releaseCoef = 0.999f, outGain = 0.8f;
    std::array<Voice, 32> voices {};
    std::array<float, kNumPlayheads> pans { -0.4f, 0.4f, -0.15f, 0.15f };
};

} // namespace cp
