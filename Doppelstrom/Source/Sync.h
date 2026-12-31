// Note divisions, in quarter-note beats.
#pragma once
#include <algorithm>
#include <cmath>

namespace ds
{
struct Division { const char* name; float beats; };

// Slow to fast, so that the LFO knob turns the same way as in Hz mode.
constexpr Division lfoDivisions[] {
    { "8/1", 32 }, { "4/1", 16 }, { "2/1", 8 }, { "1/1", 4 }, { "1/2D", 3 }, { "1/2", 2 }, { "1/4D", 1.5f }, { "1/2T", 4.0f / 3 },
    { "1/4", 1 }, { "1/8D", 0.75f }, { "1/4T", 2.0f / 3 }, { "1/8", 0.5f }, { "1/16D", 0.375f }, { "1/8T", 1.0f / 3 }, { "1/16", 0.25f },
    { "1/16T", 1.0f / 6 }, { "1/32", 0.125f }, { "1/64", 0.0625f } };
constexpr int numLfoDivisions = (int) (sizeof (lfoDivisions) / sizeof (Division));

// Short to long, like the free delay time.
constexpr Division delayDivisions[] {
    { "1/64", 0.0625f }, { "1/32", 0.125f }, { "1/16T", 1.0f / 6 }, { "1/16", 0.25f }, { "1/8T", 1.0f / 3 }, { "1/16D", 0.375f }, { "1/8", 0.5f },
    { "1/4T", 2.0f / 3 }, { "1/8D", 0.75f }, { "1/4", 1 }, { "1/2T", 4.0f / 3 }, { "1/4D", 1.5f }, { "1/2", 2 }, { "1/2D", 3 }, { "1/1", 4 } };
constexpr int numDelayDivisions = (int) (sizeof (delayDivisions) / sizeof (Division));

constexpr float maxSyncedDelay = 4.0f;   // seconds

inline int delayDivisionIndex (float para) { return std::clamp ((int) std::lround (para * (float) (numDelayDivisions - 1)), 0, numDelayDivisions - 1); }
inline float delayParaFor (int index) { return (float) index / (float) (numDelayDivisions - 1); }
// At very slow tempi a long note may not fit; halving keeps it on the grid.
inline float syncedDelay (float para, float bpm)
{
    float t = delayDivisions[delayDivisionIndex (para)].beats * 60.0f / bpm;
    while (t > maxSyncedDelay) t *= 0.5f;
    return t;
}
inline float syncedLfoHz (int index, float bpm) { return bpm / (60.0f * lfoDivisions[std::clamp (index, 0, numLfoDivisions - 1)].beats); }
} // namespace ds
