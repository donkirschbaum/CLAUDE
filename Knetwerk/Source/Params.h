// KNETWERK - parameter table shared by plug-in, browser version and presets
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>
namespace kw {
constexpr int kTracks = 4, kMods = 4, kSteps = 16, kLib = 64, kUser = kLib;
struct Def { const char* id; const char* name; float lo, hi, def, curve; const char* opts; const char* unit; };
// sections of a track
enum Sec { SOURCE, GRAIN, FILTER, COLOR, SPACE, MIXER, SEQ, MOD1, MOD2, MOD3, MOD4, kSecs };
enum G { BPM, MASTER, KEYON, ROOT, SCALE, SWING, MIDITO, kGlobal };
enum T {
    MODE, SMP, SYNC, BEATS, PITCH, SPEED, START, LEN, ATK, REL, FADE, DRIFT, LOOP,
    GON, GSYNC, GMIX, SIZE, RATE, GPITCH, POS, SPRAY, REV, SPARK, SPREAD, FREEZE,
    FON, FTYPE, CUT, RES, SHAPE, FOLLOW, WIDE, FMIX,
    CON, CTYPE, DRIVE, CRUSH, DOWN, TONE, NOISE, SQUASH, CMIX,
    SON, DTIME, DMIX, FDBK, PING, RMIX, RSIZE, DAMP, SHIM,
    LEVEL, PAN, MUTE, SOLO,
    QON, QRATE, QDIR, QLEN, GATE, PROB, QOCT,
    M1, kMod = 6, kTrack = M1 + kMod * kMods };
enum ModP { MTYPE, MDEST, MSYNC, MRATE, MDEPTH, MSHAPE };
constexpr int kParams = kGlobal + kTracks * kTrack;
inline int pid (int t, int p) { return kGlobal + t * kTrack + p; }

#define KW_SCALES "Major|Minor|Dorian|Phrygian|Lydian|Mixolydian|Locrian|Harmonic Minor|Melodic Minor|Major Pentatonic|Minor Pentatonic|Blues|Whole Tone|Phrygian Dominant|Hungarian Minor|Hirajoshi|In Sen|Chromatic"
static const int kScaleMask[18] = { 0xAB5, 0x5AD, 0x6AD, 0x5AB, 0xAD5, 0x6B5, 0x56B, 0x9AD, 0xAAD, 0x295, 0x4A9, 0x4E9, 0x555, 0x5B3, 0x9CD, 0x18D, 0x4A3, 0xFFF };
#define KW_DIV "1/16|1/8|1/4|1/2|1 bar|2 bars|4 bars|8 bars"
static const Def gdef[kGlobal] = {
    { "bpm", "Master BPM", 40, 220, 120, 1, "", "bpm" }, { "master", "Master Volume", 0, 1, .8f, 1, "", "%" }, { "key", "Key Lock", 0, 1, 1, 1, "Off|On", "" },
    { "root", "Root Key", 0, 11, 0, 1, "C|C#|D|D#|E|F|F#|G|G#|A|A#|B", "" }, { "scale", "Scale", 0, 17, 1, 1, KW_SCALES, "" }, { "swing", "Swing", 0, 1, 0, 1, "", "%" },
    { "midito", "MIDI To", 0, 2, 0, 1, "Selected track|Channel 1-4|All tracks", "" } };
static const Def tdef[M1] = {
    { "mode", "Mode", 0, 2, 0, 1, "Tape|Poly|Input", "" }, { "sample", "Sample", 0, kLib, 0, 1, "#", "" }, { "sync", "Loop Sync", 0, 2, 0, 1, "Free|Retrigger|Repitch", "" }, { "beats", "Loop Beats", 0, 7, 5, 1, "1/4|1/2|1|2|4|8|16|32", "" },
    { "pitch", "Pitch", -24, 24, 0, 1, "", "st" }, { "speed", "Speed", -2, 2, 1, 1, "", "x" }, { "start", "Start", 0, .95f, 0, 1, "", "%" }, { "length", "Length", .01f, 1, 1, 1.5f, "", "%" },
    { "attack", "Attack", .001f, 4, .003f, 3, "", "s" }, { "release", "Release", .01f, 8, .4f, 3, "", "s" }, { "fade", "Loop Fade", 0, 1, .3f, 1, "", "%" }, { "drift", "Drift", 0, 1, 0, 1, "", "%" }, { "loop", "Loop", 0, 1, 1, 1, "Off|On", "" },
    { "g.on", "Grain", 0, 1, 0, 1, "Off|On", "" }, { "g.sync", "Grain Sync", 0, 6, 0, 1, "Free|1/4|1/8|1/8T|1/16|1/16T|1/32", "" }, { "g.mix", "Mix", 0, 1, .6f, 1, "", "%" }, { "g.size", "Size", .01f, .8f, .15f, 2, "", "s" }, { "g.rate", "Rate", .5f, 80, 16, 2.5f, "", "hz" },
    { "g.pitch", "Pitch", -24, 24, 0, 1, "", "st" }, { "g.pos", "Position", 0, 1, .05f, 1, "", "%" }, { "g.spray", "Spray", 0, 1, .2f, 1.5f, "", "%" }, { "g.rev", "Reverse", 0, 1, 0, 1, "", "%" }, { "g.spark", "Sparkle", 0, 1, 0, 1, "", "%" }, { "g.spread", "Spread", 0, 1, .6f, 1, "", "%" }, { "g.freeze", "Freeze", 0, 1, 0, 1, "Off|On", "" },
    { "f.on", "Filter", 0, 1, 0, 1, "Off|On", "" }, { "f.type", "Type", 0, 6, 0, 1, "Low pass|Band pass|High pass|Notch|Vowel|Resonator|Comb", "" }, { "f.cut", "Cutoff", 0, 1, .7f, 1, "", "cut" }, { "f.res", "Resonance", 0, 1, .2f, 1, "", "%" }, { "f.shape", "Shape", 0, 1, .3f, 1, "", "%" }, { "f.follow", "Follow", -1, 1, 0, 1, "", "%" }, { "f.wide", "Wide", 0, 1, 0, 1, "", "%" }, { "f.mix", "Mix", 0, 1, 1, 1, "", "%" },
    { "c.on", "Color", 0, 1, 0, 1, "Off|On", "" }, { "c.type", "Type", 0, 4, 0, 1, "Tape|Tube|Fold|Clip|Rectify", "" }, { "c.drive", "Drive", 0, 1, .3f, 1, "", "%" }, { "c.crush", "Crush", 0, 1, 0, 1, "", "%" }, { "c.down", "Downsample", 0, 1, 0, 1, "", "%" }, { "c.tone", "Tone", -1, 1, 0, 1, "", "%" }, { "c.noise", "Noise", 0, 1, 0, 2, "", "%" }, { "c.squash", "Squash", 0, 1, 0, 1, "", "%" }, { "c.mix", "Mix", 0, 1, 1, 1, "", "%" },
    { "s.on", "Space", 0, 1, 1, 1, "Off|On", "" }, { "s.time", "Delay Time", 0, 9, 4, 1, "1/32|1/16|1/16D|1/8|1/8D|1/4|1/4D|1/2|1/2D|1 bar", "" }, { "s.dmix", "Delay", 0, 1, 0, 1, "", "%" }, { "s.fdbk", "Feedback", 0, 1.05f, .4f, 1, "", "%" }, { "s.ping", "Ping-Pong", 0, 1, .7f, 1, "", "%" }, { "s.rmix", "Reverb", 0, 1, .2f, 1, "", "%" }, { "s.size", "Decay", .2f, 30, 2.5f, 3, "", "s" }, { "s.damp", "Damping", 0, 1, .4f, 1, "", "%" }, { "s.shim", "Shimmer", 0, 1, 0, 1, "", "%" },
    { "level", "Level", 0, 1.5f, .8f, 1, "", "%" }, { "pan", "Pan", -1, 1, 0, 1, "", "pan" }, { "mute", "Mute", 0, 1, 0, 1, "Off|On", "" }, { "solo", "Solo", 0, 1, 0, 1, "Off|On", "" },
    { "q.on", "Sequencer", 0, 1, 0, 1, "Off|On", "" }, { "q.rate", "Step", 0, 7, 3, 1, "1/4|1/8|1/8T|1/16|1/16T|1/32|1/2|1 bar", "" }, { "q.dir", "Direction", 0, 3, 0, 1, "Forward|Reverse|Ping-pong|Random", "" }, { "q.len", "Steps", 1, 16, 16, 1, "", "int" }, { "q.gate", "Gate", .05f, 1.5f, .6f, 1, "", "%" }, { "q.prob", "Chance", 0, 1, 1, 1, "", "%" }, { "q.oct", "Octave", -2, 2, 0, 1, "", "int" } };
// modulation targets
static const int kDest[] = { -1, PITCH, SPEED, START, LEN, DRIFT, GMIX, SIZE, RATE, GPITCH, POS, SPRAY, REV, SPARK, SPREAD, CUT, RES, SHAPE, WIDE, FMIX, DRIVE, CRUSH, DOWN, TONE, NOISE, SQUASH, DMIX, FDBK, RMIX, RSIZE, DAMP, SHIM, LEVEL, PAN, GATE, PROB };
constexpr int kDests = (int) (sizeof kDest / sizeof kDest[0]);
#define KW_DESTS "None|Source Pitch|Source Speed|Source Start|Source Length|Source Drift|Grain Mix|Grain Size|Grain Rate|Grain Pitch|Grain Position|Grain Spray|Grain Reverse|Grain Sparkle|Grain Spread|Filter Cutoff|Filter Resonance|Filter Shape|Filter Wide|Filter Mix|Color Drive|Color Crush|Color Downsample|Color Tone|Color Noise|Color Squash|Space Delay|Space Feedback|Space Reverb|Space Decay|Space Damping|Space Shimmer|Mixer Level|Mixer Pan|Seq Gate|Seq Chance"
static const Def mdef[kMod] = {
    { "type", "Type", 0, 7, 0, 1, "Sine|Triangle|Saw|Square|Random|Drift|Envelope|Follower", "" }, { "dest", "Target", 0, kDests - 1, 0, 1, KW_DESTS, "" }, { "sync", "Rate Sync", 0, 8, 0, 1, "Free|" KW_DIV, "" },
    { "rate", "Rate", .01f, 20, .3f, 3, "", "hz" }, { "depth", "Depth", -1, 1, .3f, 1, "", "%" }, { "shape", "Shape", 0, 1, 0, 1, "", "%" } };
static const float kDiv[8] = { .25f, .5f, 1, 2, 4, 8, 16, 32 }, kGrainDiv[7] = { 0, 1, .5f, 1.f / 3, .25f, 1.f / 6, .125f }, kSeqDiv[8] = { 1, .5f, 1.f / 3, .25f, 1.f / 6, .125f, 2, 4 }, kDelDiv[10] = { .125f, .25f, .375f, .5f, .75f, 1, 1.5f, 2, 3, 4 };

inline const Def& def (int i) { if (i < kGlobal) return gdef[i]; const int p = (i - kGlobal) % kTrack; return p < M1 ? tdef[p] : mdef[(p - M1) % kMod]; }
inline bool isOpt (const Def& d) { return d.opts[0] != 0; }
inline bool isInt (const Def& d) { return isOpt (d) || d.unit[0] == 'i'; }
inline float toVal (const Def& d, float n) { n = n < 0 ? 0 : n > 1 ? 1 : n; const float v = d.lo + (d.hi - d.lo) * (d.curve == 1 ? n : std::pow (n, d.curve)); return isInt (d) ? std::floor (v + .5f) : v; }
inline float toNorm (const Def& d, float v) { float n = (v - d.lo) / (d.hi - d.lo); n = n < 0 ? 0 : n > 1 ? 1 : n; return d.curve == 1 ? n : std::pow (n, 1 / d.curve); }
inline std::string idOf (int i) { if (i < kGlobal) return gdef[i].id; const int t = (i - kGlobal) / kTrack, p = (i - kGlobal) % kTrack; std::string s = "t" + std::to_string (t + 1) + "."; if (p < M1) return s + tdef[p].id; return s + "m" + std::to_string ((p - M1) / kMod + 1) + "." + mdef[(p - M1) % kMod].id; }
inline int secOf (int p) { return p < GON ? SOURCE : p < FON ? GRAIN : p < CON ? FILTER : p < SON ? COLOR : p < LEVEL ? SPACE : p < QON ? MIXER : p < M1 ? SEQ : MOD1 + (p - M1) / kMod; }
static const char* const kSecName[kSecs] = { "Source", "Grain", "Filter", "Color", "Space", "Mixer", "Sequencer", "Mod 1", "Mod 2", "Mod 3", "Mod 4" };
inline std::string nameOf (int i) { if (i < kGlobal) return gdef[i].name; const int t = (i - kGlobal) / kTrack, p = (i - kGlobal) % kTrack, s = secOf (p); const std::string d = def (i).name; std::string r = "T" + std::to_string (t + 1) + " " + kSecName[s]; return d == kSecName[s] ? r + " On" : r + " " + d; }

struct Rng { uint32_t s; explicit Rng (uint32_t x = 1) { seed (x); } void seed (uint32_t x) { s = x * 2654435761u ^ 0x9E3779B9u; if (! s) s = 1; for (int i = 0; i < 4; ++i) next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (float) (next() >> 8) / 16777216.f; } float bi() { return f() * 2 - 1; } float r (float a, float b) { return a + (b - a) * f(); } int i (int n) { return (int) (next() >> 4) % n; } bool p (float c) { return f() < c; } };
struct Step { int8_t on = 0, note = 0; uint8_t vel = 100; };
}
