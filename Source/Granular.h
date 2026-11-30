#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <cmath>
#include <vector>

namespace pf
{
    // Real-time granular engine: continuously records the input into a ring buffer
    // and plays back overlapping, windowed grains with pitch, spray, reverse and stereo spread.
    class GranularEngine
    {
    public:
        struct Params
        {
            float sizeMs     = 80.0f;   // grain length
            float density    = 12.0f;   // grains per second
            float pitch      = 0.0f;    // semitones
            float jitter     = 0.0f;    // random pitch deviation, semitones
            float spray      = 0.2f;    // random start position, 0..1 (up to 750 ms)
            float positionMs = 50.0f;   // how far behind "now" the grains start
            float reverse    = 0.0f;    // probability of a reversed grain
            float spread     = 0.5f;    // random stereo placement
            bool  freeze     = false;   // stop recording, keep scanning the frozen buffer
        };

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            size = (int) (sampleRate * 5.0) + 8;
            bufL.assign ((size_t) size, 0.0f);
            bufR.assign ((size_t) size, 0.0f);
            for (int i = 0; i < kWindowSize; ++i)
            {
                const double x = (double) i / (double) (kWindowSize - 1);
                window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * x));
            }
            reset();
        }

        void reset()
        {
            std::fill (bufL.begin(), bufL.end(), 0.0f);
            std::fill (bufR.begin(), bufR.end(), 0.0f);
            for (auto& g : grains) g.active = false;
            writePos = 0;
            countdown = 0.0;
        }

        void setParams (const Params& p)
        {
            params = p;
            const float overlap = p.density * p.sizeMs * 0.001f;
            norm = 1.0f / std::sqrt (std::max (1.0f, overlap));
        }

        inline void process (float inL, float inR, float& outL, float& outR)
        {
            if (! params.freeze)
            {
                bufL[(size_t) writePos] = inL;
                bufR[(size_t) writePos] = inR;
                if (++writePos >= size) writePos = 0;
            }

            countdown -= 1.0;
            if (countdown <= 0.0)
            {
                spawn();
                const double interval = sr / std::max (0.5, (double) params.density);
                countdown += interval * (0.75 + 0.5 * rnd.nextDouble());
            }

            float sl = 0.0f, sr_ = 0.0f;
            for (auto& g : grains)
            {
                if (! g.active) continue;

                const float phase = (float) g.age / (float) g.length;
                const float wpos  = phase * (float) (kWindowSize - 1);
                const int   wi    = juce::jlimit (0, kWindowSize - 2, (int) wpos);
                const float w     = window[(size_t) wi] + (wpos - (float) wi) * (window[(size_t) wi + 1] - window[(size_t) wi]);

                double p = g.pos;
                if (p < 0.0) p += size;
                if (p >= size) p -= size;
                const int   i0 = (int) p;
                const int   i1 = (i0 + 1 >= size) ? 0 : i0 + 1;
                const float fr = (float) (p - i0);
                const float vl = bufL[(size_t) i0] + fr * (bufL[(size_t) i1] - bufL[(size_t) i0]);
                const float vr = bufR[(size_t) i0] + fr * (bufR[(size_t) i1] - bufR[(size_t) i0]);

                sl  += w * (vl * g.gLL + vr * g.gRL);
                sr_ += w * (vr * g.gRR + vl * g.gLR);

                g.pos = p + g.inc;
                if (++g.age >= g.length) g.active = false;
            }

            outL = sl * norm;
            outR = sr_ * norm;
        }

    private:
        static constexpr int kMaxGrains  = 48;
        static constexpr int kWindowSize = 2048;

        struct Grain
        {
            bool   active = false;
            double pos = 0.0, inc = 1.0;
            int    length = 1, age = 0;
            float  gLL = 1.0f, gRL = 0.0f, gRR = 1.0f, gLR = 0.0f;
        };

        void spawn()
        {
            Grain* g = nullptr;
            for (auto& c : grains)
                if (! c.active) { g = &c; break; }
            if (g == nullptr) return;

            const int    len   = std::max (16, (int) (params.sizeMs * 0.001 * sr));
            const double semis = params.pitch + params.jitter * (rnd.nextDouble() * 2.0 - 1.0);
            const double ratio = std::pow (2.0, semis / 12.0);
            const bool   rev   = rnd.nextFloat() < params.reverse;

            double back = 2.0 + params.positionMs * 0.001 * sr
                              + params.spray * rnd.nextDouble() * 0.75 * sr;
            if (! rev && ratio > 1.0)
                back += len * (ratio - 1.0);          // never overtake the write head
            if (rev)
                back = std::max (back, 2.0);
            back = std::min (back + (rev ? len * ratio : 0.0), (double) size - 4.0);

            double start = (double) writePos - back + (rev ? len * ratio : 0.0);
            while (start < 0.0) start += size;

            // stereo placement: equal-power pan with optional channel blending
            const float pan   = params.spread * (rnd.nextFloat() * 2.0f - 1.0f);   // -1..1
            const float theta = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            const float gl    = std::cos (theta) * juce::MathConstants<float>::sqrt2;
            const float gr    = std::sin (theta) * juce::MathConstants<float>::sqrt2;

            g->active = true;
            g->pos    = start;
            g->inc    = rev ? -ratio : ratio;
            g->length = len;
            g->age    = 0;
            // keep own channel, blend the other side in when panned
            g->gLL = std::min (1.0f, gl);
            g->gRR = std::min (1.0f, gr);
            g->gLR = std::max (0.0f, gr - 1.0f);   // left signal into right when panned right
            g->gRL = std::max (0.0f, gl - 1.0f);   // right signal into left when panned left
        }

        double sr = 44100.0;
        int size = 1;
        std::vector<float> bufL, bufR;
        int writePos = 0;
        double countdown = 0.0;
        float norm = 1.0f;
        Params params;
        std::array<Grain, kMaxGrains> grains {};
        std::array<float, kWindowSize> window {};
        juce::Random rnd { 0x5eed };
    };
}
