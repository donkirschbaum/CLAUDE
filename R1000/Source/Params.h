#pragma once
// R1000 - all parameters. Plugin, browser and engine share this table.
#include <cmath>
namespace r1 {
enum Kind { Lin, Int, Log, Pick };
struct Par { const char* id; const char* sec; const char* name; float lo, hi, def; Kind kind; const char* opt; };
constexpr int NT = 10, NPat = 8, NS = 64;
inline const char* const trackName[NT] = { "BD", "SD", "LT", "HT", "RS", "HC", "CH", "OH", "CC", "RC" };
#define R1_MODELS "Deep Kick|Punch Kick|Hard Kick|FM Kick|Sub Boom|Dust Kick|Snap Snare|Crack Snare|Brush Snare|FM Snare|Gate Snare|Rattle Snare|Round Tom|Tight Tom|Conga|Skin Tom|Zap Tom|Rim Click|Side Stick|Claves|Wood Block|Room Clap|Tight Clap|Finger Snap|Metal Hat|Air Hat|Digital Hat|Ring Hat|Crash|Ride|Ride Bell|Splash|Cowbell|Shaker|Maracas|Tambourine|Triangle|Agogo|Bongo|Saw Bass|Sub Bass|FM Bell|Stab|Pluck|Zap|Noise Sweep|Blip|Vox"
constexpr int NumModels = 48;
#define R1_DIV "1/32|1/16T|1/16|1/16D|1/8T|1/8|1/8D|1/4T|1/4|1/4D|1/2"
enum TP { model, tune, decay, macA, macB, macC, macD, engLev, smpLev, smpTune, smpStart, smpDec, smpMode, fType, cutoff, reso, fEnv, drive, crush, insType, insAmt, insCol, comp, attack, lfoRate, lfoAmt, lfoDest, duck, sendD, sendR, pan, level, mute, solo, choke, nudge, NTP };
inline const Par tpar[NTP] = {
 { "model", "Engine", "Model", 0, NumModels - 1, 0, Pick, R1_MODELS }, { "tune", "Engine", "Tune", -36, 36, 0, Lin, "st" }, { "decay", "Engine", "Decay", 0, 1, .5f, Lin, "%" },
 { "a", "Engine", "A", 0, 1, .5f, Lin, "%" }, { "b", "Engine", "B", 0, 1, .5f, Lin, "%" }, { "c", "Engine", "C", 0, 1, .5f, Lin, "%" }, { "d", "Engine", "D", 0, 1, .5f, Lin, "%" }, { "elev", "Engine", "Level", 0, 1, .8f, Lin, "%" },
 { "slev", "Sample", "Level", 0, 1, .8f, Lin, "%" }, { "stune", "Sample", "Tune", -36, 36, 0, Lin, "st" }, { "start", "Sample", "Start", 0, 1, 0, Lin, "%" }, { "sdec", "Sample", "Length", 0, 1, 1, Lin, "%" }, { "smode", "Sample", "Mode", 0, 4, 0, Pick, "One Shot|Reverse|Loop|Slice 8|Slice 16" },
 { "ftype", "Filter", "Type", 0, 3, 0, Pick, "Low Pass|Band Pass|High Pass|Notch" }, { "cut", "Filter", "Cutoff", 20, 20000, 20000, Log, "Hz" }, { "res", "Filter", "Resonance", 0, 1, .1f, Lin, "%" }, { "fenv", "Filter", "Envelope", -1, 1, 0, Lin, "%" },
 { "drive", "Color", "Drive", 0, 1, 0, Lin, "%" }, { "crush", "Color", "Crush", 0, 1, 0, Lin, "%" }, { "ins", "Color", "Insert FX", 0, 6, 0, Pick, "Off|Flanger|Ring Mod|Resonator|Wavefold|Slapback|Chorus" }, { "iamt", "Color", "Amount", 0, 1, .4f, Lin, "%" }, { "icol", "Color", "Color", 0, 1, .4f, Lin, "%" }, { "comp", "Color", "Punch", 0, 1, 0, Lin, "%" },
 { "att", "Motion", "Attack", 0, 1, 0, Lin, "%" }, { "lrate", "Motion", "LFO Rate", 0, 10, 8, Pick, R1_DIV }, { "lamt", "Motion", "LFO Depth", -1, 1, 0, Lin, "%" }, { "ldst", "Motion", "LFO Target", 0, 5, 1, Pick, "Tune|Cutoff|Level|Pan|A|Decay" }, { "duck", "Motion", "Duck", 0, 1, 0, Lin, "%" },
 { "sdly", "Mix", "Delay Send", 0, 1, 0, Lin, "%" }, { "srev", "Mix", "Reverb Send", 0, 1, 0, Lin, "%" }, { "pan", "Mix", "Pan", -1, 1, 0, Lin, "%" }, { "lev", "Mix", "Level", 0, 1, .75f, Lin, "%" }, { "mute", "Mix", "Mute", 0, 1, 0, Pick, "Off|On" }, { "solo", "Mix", "Solo", 0, 1, 0, Pick, "Off|On" }, { "choke", "Mix", "Choke Group", 0, 4, 0, Pick, "Off|1|2|3|4" }, { "nudge", "Mix", "Timing", -1, 1, 0, Lin, "%" } };
enum MP { bpm = NT * NTP, mtune, volume, swing, accent, human, morph, pattern, chainOn, fill, stutter, mCut, mRes, mDrive, mComp, mLofi, mWidth, dTime, dFb, dTone, dWide, dLev, rType, rSize, rTone, rPre, rLev, follow, outs, swD, swR = swD + NT, dSync = swR + NT, dMs, NumPar }; // new parameters go to the end, saved presets rely on the order
inline const Par mpar[NumPar - NT * NTP] = {
 { "bpm", "Master", "BPM", 40, 240, 124, Lin, "bpm" }, { "mtune", "Master", "Tune", -24, 24, 0, Lin, "st" }, { "vol", "Master", "Volume", 0, 1, .8f, Lin, "%" }, { "swing", "Master", "Swing", 0, 1, 0, Lin, "%" }, { "accent", "Master", "Accent", 0, 1, .5f, Lin, "%" }, { "human", "Master", "Humanize", 0, 1, 0, Lin, "%" }, { "morph", "Master", "Morph", 0, 1, 0, Lin, "%" },
 { "pat", "Pattern", "Pattern", 0, 7, 0, Pick, "A|B|C|D|E|F|G|H" }, { "chain", "Pattern", "Chain", 0, 1, 0, Pick, "Off|On" }, { "fill", "Pattern", "Fill", 0, 1, 0, Pick, "Off|On" }, { "roll", "Performance", "Roll", 0, 5, 0, Pick, "Off|1/4|1/8|1/16|1/32|1/64" },
 { "mcut", "Master FX", "Filter", -1, 1, 0, Lin, "%" }, { "mres", "Master FX", "Resonance", 0, 1, .2f, Lin, "%" }, { "mdrv", "Master FX", "Drive", 0, 1, 0, Lin, "%" }, { "mcomp", "Master FX", "Comp", 0, 1, .2f, Lin, "%" }, { "lofi", "Master FX", "Lo-Fi", 0, 1, 0, Lin, "%" }, { "width", "Master FX", "Width", 0, 1, .5f, Lin, "%" },
 { "dtime", "Delay", "Time", 0, 10, 6, Pick, R1_DIV }, { "dfb", "Delay", "Feedback", 0, 1, .4f, Lin, "%" }, { "dtone", "Delay", "Tone", 0, 1, .5f, Lin, "%" }, { "dwide", "Delay", "Ping Pong", 0, 1, .5f, Lin, "%" }, { "dlev", "Delay", "Level", 0, 1, .6f, Lin, "%" },
 { "rtype", "Reverb", "Type", 0, 3, 0, Pick, "Room|Hall|Plate|Gated" }, { "rsize", "Reverb", "Decay", 0, 1, .4f, Lin, "%" }, { "rtone", "Reverb", "Tone", 0, 1, .5f, Lin, "%" }, { "rpre", "Reverb", "Pre-Delay", 0, 1, .1f, Lin, "%" }, { "rlev", "Reverb", "Level", 0, 1, .6f, Lin, "%" },
 { "host", "Host", "Host Sync", 0, 1, 1, Pick, "Off|On" }, { "outs", "Host", "Track Outs", 0, 1, 0, Pick, "Copy|Separate" },
 { "dsw0", "Delay", "BD", 0, 1, 1, Pick, "Off|On" }, { "dsw1", "Delay", "SD", 0, 1, 1, Pick, "Off|On" }, { "dsw2", "Delay", "LT", 0, 1, 1, Pick, "Off|On" }, { "dsw3", "Delay", "HT", 0, 1, 1, Pick, "Off|On" }, { "dsw4", "Delay", "RS", 0, 1, 1, Pick, "Off|On" }, { "dsw5", "Delay", "HC", 0, 1, 1, Pick, "Off|On" }, { "dsw6", "Delay", "CH", 0, 1, 1, Pick, "Off|On" }, { "dsw7", "Delay", "OH", 0, 1, 1, Pick, "Off|On" }, { "dsw8", "Delay", "CC", 0, 1, 1, Pick, "Off|On" }, { "dsw9", "Delay", "RC", 0, 1, 1, Pick, "Off|On" },
 { "rsw0", "Reverb", "BD", 0, 1, 1, Pick, "Off|On" }, { "rsw1", "Reverb", "SD", 0, 1, 1, Pick, "Off|On" }, { "rsw2", "Reverb", "LT", 0, 1, 1, Pick, "Off|On" }, { "rsw3", "Reverb", "HT", 0, 1, 1, Pick, "Off|On" }, { "rsw4", "Reverb", "RS", 0, 1, 1, Pick, "Off|On" }, { "rsw5", "Reverb", "HC", 0, 1, 1, Pick, "Off|On" }, { "rsw6", "Reverb", "CH", 0, 1, 1, Pick, "Off|On" }, { "rsw7", "Reverb", "OH", 0, 1, 1, Pick, "Off|On" }, { "rsw8", "Reverb", "CC", 0, 1, 1, Pick, "Off|On" }, { "rsw9", "Reverb", "RC", 0, 1, 1, Pick, "Off|On" },
 { "dsync", "Delay", "Sync", 0, 1, 1, Pick, "Off|On" }, { "dms", "Delay", "Free Time", 5, 2000, 350, Log, "ms" } };
inline const Par& par (int i) { return i < NT * NTP ? tpar[i % NTP] : mpar[i - NT * NTP]; }
inline float lim (float v, float a, float b) { return v < a ? a : v > b ? b : v == v ? v : a; }
inline float clampPar (int i, float v) { const auto& p = par (i); v = lim (v, p.lo, p.hi); return p.kind == Int || p.kind == Pick ? std::floor (v + .5f) : v; }
inline float toVal (const Par& p, float x) { x = lim (x, 0, 1); const float v = p.kind == Log ? p.lo * std::pow (p.hi / p.lo, x) : p.lo + (p.hi - p.lo) * x; return p.kind == Int || p.kind == Pick ? std::floor (v + .5f) : v; }
inline float toNorm (const Par& p, float v) { return p.kind == Log ? std::log (v / p.lo) / std::log (p.hi / p.lo) : (v - p.lo) / (p.hi - p.lo); }
// BD, SD, LT ... start with a sensible model each
inline float defVal (int i) { static const int m[NT] = { 0, 6, 12, 13, 17, 21, 24, 24, 28, 29 }; static const float dc[NT] = { .5f, .4f, .5f, .4f, .4f, .4f, .2f, .6f, .6f, .6f }; if (i < NT * NTP) { const int k = i % NTP, t = i / NTP; if (k == model) return (float) m[t]; if (k == decay) return dc[t]; if (k == choke && (t == 6 || t == 7)) return 1; } return par (i).def; }

// Pattern memory: raw bytes, the same layout in C++ and JavaScript
constexpr int StepB = 24, Locks = 6;                 // step: vel, chance, sub, micro(+64), cond, spare, then 6 x (param+1, lo, hi)
constexpr int HdrAt = NPat * NT * NS * StepB;        // per pattern and track: length (0 = pattern length), rate, direction
constexpr int LenAt = HdrAt + NPat * NT * 3;         // per pattern: length
constexpr int ChainAt = LenAt + NPat;                // chain length, then 32 entries
constexpr int MemSize = ChainAt + 33;
inline int at (int p, int t, int s) { return ((p * NT + t) * NS + s) * StepB; }
#define R1_COND "Always|Fill|No Fill|First|Not First|1:2|2:2|1:3|2:3|3:3|1:4|2:4|3:4|4:4|1:8|8:8"
#define R1_RATE "1/4|1/8|1/8T|1/16|1/16T|1/32"
#define R1_DIR "Forward|Reverse|Ping Pong|Random"
}
