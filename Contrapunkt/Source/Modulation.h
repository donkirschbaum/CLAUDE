// LFOs and modulation matrix (JUCE-independent, shared by live playback and MIDI export)
#pragma once

#include "Sequencer.h"

namespace cp
{

constexpr int kNumLfos = 4;
enum ModTarget { ModRate = 0, ModTranspose, ModVelocity, ModPan, kNumTargets };
enum LfoShape  { Sine = 0, Triangle, SawUp, SawDown, Square, Random };

struct LfoSettings
{
    bool   sync   = true;
    double hz     = 0.5;   // free running
    double beats  = 4.0;   // synced period in quarter notes
    int    shape  = Sine;
    double offset = 0.0;   // -1..1, added to the wave
    double phase  = 0.0;   // 0..1, start position
};

inline double lfoValue (const LfoSettings& l, int index, double ppq, double seconds)
{
    const double x = (l.sync ? ppq / std::max (0.001, l.beats) : seconds * l.hz) + l.phase;
    const double cycle = std::floor (x + 1.0e-9);
    const double p = std::max (0.0, x - cycle);
    double v = 0.0;
    switch (l.shape)
    {
        case Sine:     v = std::sin (p * 6.283185307179586); break;
        case Triangle: v = p < 0.25 ? 4 * p : p < 0.75 ? 2 - 4 * p : 4 * p - 4; break;
        case SawUp:    v = 2 * p - 1; break;
        case SawDown:  v = 1 - 2 * p; break;
        case Square:   v = p < 0.5 ? 1 : -1; break;
        case Random:
        {
            // sample & hold: same value for the same cycle, so export matches playback
            uint32_t h = (uint32_t) (int64_t) cycle * 2654435761u + (uint32_t) (index + 1) * 40503u;
            h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
            v = (double) (h % 20001u) / 10000.0 - 1.0;
            break;
        }
        default: break;
    }
    return std::clamp (v + l.offset, -1.0, 1.0);
}

struct ModSetup
{
    std::array<PlayheadSettings, kNumPlayheads> heads {};
    std::array<float, kNumPlayheads> pan {};
    std::array<LfoSettings, kNumLfos> lfo {};
    float amount[kNumLfos][kNumPlayheads][kNumTargets] {};
};

struct ModResult
{
    std::array<PlayheadSettings, kNumPlayheads> heads {};
    std::array<float, kNumPlayheads> pan {};
    std::array<float, kNumLfos> lfo {};
};

// Full amount: rate +-2 octaves, transpose +-12, velocity +-1, pan +-1
inline ModResult modulate (const ModSetup& s, double ppq, double seconds)
{
    ModResult r;
    for (int l = 0; l < kNumLfos; ++l)
        r.lfo[(size_t) l] = (float) lfoValue (s.lfo[(size_t) l], l, ppq, seconds);

    for (int h = 0; h < kNumPlayheads; ++h)
    {
        double sum[kNumTargets] {};
        bool rateAssigned = false;
        for (int l = 0; l < kNumLfos; ++l)
        {
            for (int t = 0; t < kNumTargets; ++t)
                sum[t] += s.amount[l][h][t] * r.lfo[(size_t) l];
            rateAssigned = rateAssigned || s.amount[l][h][ModRate] != 0.0f;
        }
        auto p = s.heads[(size_t) h];
        p.rateModulated = rateAssigned;
        p.rateMod   = rateAssigned ? std::pow (2.0, std::clamp (2.0 * sum[ModRate], -3.0, 3.0)) : 1.0;
        p.transpose = std::clamp (p.transpose + (int) std::lround (12.0 * sum[ModTranspose]), -36, 36);
        p.velScale  = std::clamp (p.velScale + (float) sum[ModVelocity], 0.0f, 2.0f);
        r.heads[(size_t) h] = p;
        r.pan[(size_t) h] = std::clamp (s.pan[(size_t) h] + (float) sum[ModPan], -1.0f, 1.0f);
    }
    return r;
}

} // namespace cp
