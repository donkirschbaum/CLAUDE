#pragma once
// Alle Regler in einer Tabelle. Plugin, Browser und Preset-Werkzeug lesen dieselbe Liste.
#include <cmath>
#include <string>
#include <cstdio>
#include <algorithm>

namespace sg {

enum Kind { Lin, Exp, Quad, Cubic, Int, Choice, Toggle };   // Quad: 0..max, Cubic: symmetrisch um 0

struct Param { const char* id; const char* name; const char* group; Kind kind; float min, max, def; const char* unit; const char* choices; };

#define SG_DIVS "4 Bars|2 Bars|1 Bar|1/2|1/2T|1/4D|1/4|1/4T|1/8D|1/8|1/8T|1/16D|1/16|1/16T|1/32|1/32T|1/64"
#define SG_TARGETS "Off|Position|Spray|Size|Density|Pitch|Pitch Spray|Pan|Cutoff|Resonance|Level"
#define SG_SHAPES "Sine|Triangle|Saw|Square|Random|Drift"
#define SG_SCALES "Major|Minor|Dorian|Phrygian|Lydian|Mixolydian|Locrian|Harmonic Minor|Melodic Minor|Major Pentatonic|Minor Pentatonic|Blues|Whole Tone|Diminished|Hungarian Minor|Phrygian Dominant|Hirajoshi|In Sen|Double Harmonic|Root + Fifth"

static const Param kParams[] = {
    { "pos",      "Position",      "grain",   Lin,    0, 1, .25f, "%", "" },
    { "spray",    "Spray",         "grain",   Quad,   0, 1, .03f, "%", "" },
    { "density",  "Density",       "grain",   Exp,    .1f, 1000, 24, "Hz", "" },
    { "size",     "Size",          "grain",   Exp,    5, 5000, 180, "ms", "" },
    { "scan",     "Scan",          "grain",   Cubic, -4, 4, 0, "x", "" },
    { "shape",    "Shape",         "grain",   Lin,    0, 1, .9f, "%", "" },
    { "skew",     "Skew",          "grain",   Lin,   -1, 1, 0, "", "" },
    { "gsync",    "Grain Sync",    "grain",   Toggle, 0, 1, 0, "", "" },
    { "gdiv",     "Grain Rate",    "grain",   Choice, 0, 16, 12, "", SG_DIVS },

    { "pspray",   "Pitch Spray",   "scatter", Quad,   0, 24, 0, "st", "" },
    { "ospray",   "Octave Spray",  "scatter", Lin,    0, 1, 0, "%", "" },
    { "panspray", "Pan Spray",     "scatter", Lin,    0, 1, .5f, "%", "" },
    { "lspray",   "Level Spray",   "scatter", Lin,    0, 1, .2f, "%", "" },
    { "reverse",  "Reverse",       "scatter", Lin,    0, 1, 0, "%", "" },
    { "jitter",   "Jitter",        "scatter", Lin,    0, 1, .3f, "%", "" },

    { "tune",     "Tune",          "pitch",   Int,  -36, 36, 0, "st", "" },
    { "fine",     "Fine",          "pitch",   Lin, -100, 100, 0, "ct", "" },
    { "glide",    "Glide",         "pitch",   Quad,   0, 2000, 0, "ms", "" },
    { "sub",      "Sub",           "pitch",   Quad,   0, 1, 0, "%", "" },
    { "suboct",   "Sub Octave",    "pitch",   Choice, 0, 2, 1, "", "0|-1|-2" },

    { "ftype",    "Filter Type",   "filter",  Choice, 0, 4, 0, "", "LP 12|LP 24|BP|HP|Notch" },
    { "cutoff",   "Cutoff",        "filter",  Exp,    30, 18000, 12000, "Hz", "" },
    { "reso",     "Resonance",     "filter",  Lin,    0, 1, .1f, "%", "" },
    { "fdrive",   "Filter Drive",  "filter",  Lin,    0, 1, 0, "%", "" },
    { "fenv",     "Env Amount",    "filter",  Lin,   -1, 1, 0, "", "" },
    { "fkey",     "Key Track",     "filter",  Lin,    0, 1, .3f, "%", "" },

    { "a1",       "Amp Attack",    "amp",     Exp,    1, 10000, 20, "ms", "" },
    { "d1",       "Amp Decay",     "amp",     Exp,    5, 10000, 500, "ms", "" },
    { "s1",       "Amp Sustain",   "amp",     Lin,    0, 1, .8f, "%", "" },
    { "r1",       "Amp Release",   "amp",     Exp,    5, 15000, 600, "ms", "" },
    { "vel",      "Velocity",      "amp",     Lin,    0, 1, .5f, "%", "" },
    { "level",    "Level",         "amp",     Quad,   0, 6, 1, "x", "" },

    { "a2",       "Mod Attack",    "mod",     Exp,    1, 10000, 5, "ms", "" },
    { "d2",       "Mod Decay",     "mod",     Exp,    5, 10000, 600, "ms", "" },
    { "s2",       "Mod Sustain",   "mod",     Lin,    0, 1, .2f, "%", "" },
    { "r2",       "Mod Release",   "mod",     Exp,    5, 15000, 600, "ms", "" },
    { "e2tgt",    "Mod Env Target","mod",     Choice, 0, 10, 0, "", SG_TARGETS },
    { "e2amt",    "Mod Env Amount","mod",     Lin,   -1, 1, 0, "", "" },

#define SG_LFO(n, r) \
    { "l" n "tgt",  "LFO " n " Target", "lfo" n, Choice, 0, 10, 0, "", SG_TARGETS }, \
    { "l" n "shape","LFO " n " Shape",  "lfo" n, Choice, 0, 5, 0, "", SG_SHAPES }, \
    { "l" n "rate", "LFO " n " Rate",   "lfo" n, Exp, .01f, 30, r, "Hz", "" }, \
    { "l" n "sync", "LFO " n " Sync",   "lfo" n, Toggle, 0, 1, 0, "", "" }, \
    { "l" n "div",  "LFO " n " Division","lfo" n, Choice, 0, 16, 6, "", SG_DIVS }, \
    { "l" n "amt",  "LFO " n " Amount", "lfo" n, Lin, -1, 1, 0, "", "" },
    SG_LFO("1", .2f) SG_LFO("2", 1) SG_LFO("3", 5)

    { "whtgt",    "Wheel Target",  "wheel",   Choice, 0, 10, 8, "", SG_TARGETS },
    { "whamt",    "Wheel Amount",  "wheel",   Lin,   -1, 1, -.4f, "", "" },

    { "arp",      "Arp",           "arp",     Toggle, 0, 1, 0, "", "" },
    { "arpmode",  "Arp Mode",      "arp",     Choice, 0, 5, 0, "", "Up|Down|Up/Down|Random|Played|Chord" },
    { "arpdiv",   "Arp Rate",      "arp",     Choice, 0, 16, 12, "", SG_DIVS },
    { "arpoct",   "Arp Octaves",   "arp",     Int,    1, 4, 1, "", "" },
    { "arpgate",  "Arp Gate",      "arp",     Lin,    .05f, 1, .6f, "%", "" },
    { "arpswing", "Arp Swing",     "arp",     Lin,    0, 1, 0, "%", "" },
    { "arpprob",  "Arp Chance",    "arp",     Lin,    0, 1, 1, "%", "" },

    { "drive",    "Drive",         "fx",      Lin,    0, 1, 0, "%", "" },
    { "crush",    "Crush",         "fx",      Lin,    0, 1, 0, "%", "" },
    { "chorus",   "Chorus",        "fx",      Lin,    0, 1, 0, "%", "" },
    { "dmix",     "Delay",         "delay",   Lin,    0, 1, .15f, "%", "" },
    { "dfb",      "Feedback",      "delay",   Lin,    0, .95f, .4f, "%", "" },
    { "dtime",    "Delay Time",    "delay",   Exp,    10, 2000, 380, "ms", "" },
    { "dsync",    "Delay Sync",    "delay",   Toggle, 0, 1, 1, "", "" },
    { "ddiv",     "Delay Division","delay",   Choice, 0, 16, 8, "", SG_DIVS },
    { "dtone",    "Delay Tone",    "delay",   Lin,    0, 1, .6f, "%", "" },
    { "rmix",     "Reverb",        "reverb",  Lin,    0, 1, .25f, "%", "" },
    { "rsize",    "Reverb Size",   "reverb",  Lin,    0, 1, .6f, "%", "" },
    { "rtone",    "Reverb Tone",   "reverb",  Lin,    0, 1, .6f, "%", "" },

    // ab hier: gehoert nicht zum Preset
    { "volume",   "Volume",        "global",  Quad,   0, 1, .6f, "%", "" },
    { "bpm",      "BPM",           "global",  Lin,    40, 240, 120, "", "" },
    { "scaleon",  "Scale",         "global",  Toggle, 0, 1, 0, "", "" },
    { "root",     "Root Key",      "global",  Choice, 0, 11, 0, "", "C|C#|D|D#|E|F|F#|G|G#|A|A#|B" },
    { "scale",    "Scale Type",    "global",  Choice, 0, 19, 1, "", SG_SCALES },
    { "hold",     "Hold",          "global",  Toggle, 0, 1, 0, "", "" },
};

enum P { pPos, pSpray, pDensity, pSize, pScan, pShape, pSkew, pGsync, pGdiv, pPspray, pOspray, pPanspray, pLspray, pReverse, pJitter,
         pTune, pFine, pGlide, pSub, pSuboct, pFtype, pCutoff, pReso, pFdrive, pFenv, pFkey, pA1, pD1, pS1, pR1, pVel, pLevel,
         pA2, pD2, pS2, pR2, pE2tgt, pE2amt, pL1, pL2 = pL1 + 6, pL3 = pL2 + 6, pWhtgt = pL3 + 6, pWhamt,
         pArp, pArpmode, pArpdiv, pArpoct, pArpgate, pArpswing, pArpprob, pDrive, pCrush, pChorus, pDmix, pDfb, pDtime, pDsync, pDdiv, pDtone,
         pRmix, pRsize, pRtone, pVolume, pBpm, pScaleon, pRoot, pScale, pHold, kNumParams };
static_assert (sizeof (kParams) / sizeof (Param) == kNumParams, "Tabelle und Aufzaehlung passen nicht zusammen");
static constexpr int kPresetParams = pVolume;

inline float toValue (int i, float n)
{
    const auto& p = kParams[i]; n = std::min (1.f, std::max (0.f, n));
    switch (p.kind)
    {
        case Exp:   return p.min * std::pow (p.max / p.min, n);
        case Quad:  return p.max * n * n;
        case Cubic: { const float b = n * 2 - 1; return p.max * b * b * b; }
        case Int: case Choice: case Toggle: return std::round (p.min + (p.max - p.min) * n);
        default:    return p.min + (p.max - p.min) * n;
    }
}
inline float toNorm (int i, float v)
{
    const auto& p = kParams[i]; v = std::min (p.max, std::max (p.min, v));
    switch (p.kind)
    {
        case Exp:   return std::log (v / p.min) / std::log (p.max / p.min);
        case Quad:  return std::sqrt (v / p.max);
        case Cubic: return std::cbrt (v / p.max) * .5f + .5f;
        default:    return (v - p.min) / (p.max - p.min);
    }
}
inline std::string specJson()
{
    std::string s = "[";
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& p = kParams[i]; char b[256];
        std::snprintf (b, sizeof b, "%s{\"id\":\"%s\",\"name\":\"%s\",\"g\":\"%s\",\"k\":%d,\"min\":%g,\"max\":%g,\"def\":%.5f,\"u\":\"%s\",\"c\":\"", i ? "," : "", p.id, p.name, p.group, (int) p.kind, p.min, p.max, toNorm (i, p.def), p.unit);
        s += b; s += p.choices; s += "\"}";
    }
    return s + "]";
}
} // namespace sg
