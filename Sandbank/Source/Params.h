// SANDBANK - alle Parameter und das Pattern-Format
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace sb {
enum Kind { Lin, Log, Int, Pick };
struct Par { const char* id; const char* sec; const char* name; float lo, hi, def; Kind kind; const char* opt; };
#define SB_SYNC "Free|4 bars|2 bars|1 bar|1/2 D|1/2|1/2 T|1/4 D|1/4|1/4 T|1/8 D|1/8|1/8 T|1/16 D|1/16|1/16 T|1/32"
#define SB_LFO(n, sc) \
  { "l" n "shape", sc, "Shape", 0, 5, 1, Lin, "" }, { "l" n "rate", sc, "Rate", .02f, 60, 1, Log, "Hz" }, { "l" n "sync", sc, "Sync", 0, 16, 0, Pick, SB_SYNC }, \
  { "l" n "retrig", sc, "Retrigger", 0, 1, 0, Pick, "Off|On" }, { "l" n "one", sc, "One shot", 0, 1, 0, Pick, "Off|On" }, \
  { "l" n "pitch", sc, "To pitch", -1, 1, 0, Lin, "%" }, { "l" n "color", sc, "To color", -1, 1, 0, Lin, "%" }, { "l" n "cut", sc, "To cutoff", -1, 1, 0, Lin, "%" }, { "l" n "amp", sc, "To level", -1, 1, 0, Lin, "%" }
#define SB_BAND(n, hz) { "b" n, "bank", "Band " hz, 0, 1, .8f, Lin, "%" }
inline const Par table[] = {
  { "wave", "osc", "Wave", 0, 55, 0, Int, "" }, { "color", "osc", "Color", 0, 1, .3f, Lin, "%" }, { "oct", "osc", "Octave", -3, 3, 0, Int, "" }, { "fine", "osc", "Fine", -100, 100, 0, Lin, "ct" },
  { "detune", "osc", "Detune", 0, 1, 0, Lin, "%" }, { "glide", "osc", "Glide", 0, 1, 0, Lin, "%" }, { "voice", "osc", "Voices", 0, 2, 0, Pick, "Poly|Mono|Unison" },
  { "scale", "osc", "Scale", 0, 15, 0, Pick, "Chromatic|Major|Minor|Harmonic minor|Dorian|Phrygian|Lydian|Mixolydian|Locrian|Major pentatonic|Minor pentatonic|Blues|Whole tone|Hirajoshi|Double harmonic|Fifths" },
  { "root", "osc", "Root", 0, 11, 0, Pick, "C|C#|D|D#|E|F|F#|G|G#|A|A#|B" },
  { "oscl", "mix", "Oscillator", 0, 1, .8f, Lin, "%" }, { "noise", "mix", "Noise", 0, 1, 0, Lin, "%" }, { "noised", "mix", "Noise direct", 0, 1, 0, Lin, "%" }, { "input", "mix", "Audio in", 0, 1, 0, Lin, "%" },
  { "att", "env", "Attack", .001f, 8, .004f, Log, "s" }, { "dec", "env", "Decay", .005f, 12, .4f, Log, "s" }, { "sus", "env", "Sustain", 0, 1, .7f, Lin, "%" }, { "rel", "env", "Release", .005f, 12, .3f, Log, "s" },
  { "velo", "env", "Velocity", 0, 1, .5f, Lin, "%" }, { "ecut", "env", "To cutoff", -1, 1, 0, Lin, "%" }, { "ecolor", "env", "To color", -1, 1, 0, Lin, "%" },
  { "cut", "bank", "Cutoff", 0, 1, .6f, Lin, "%" }, { "type", "bank", "Filter type", 0, 7, 7, Lin, "" }, { "mix", "bank", "Filter / Steps", 0, 1, 0, Lin, "" }, { "reso", "bank", "Resonance", 0, 1, .25f, Lin, "%" }, { "spread", "bank", "Stereo spread", 0, 1, .4f, Lin, "%" },
  SB_BAND("1", "70 Hz"), SB_BAND("2", "130 Hz"), SB_BAND("3", "240 Hz"), SB_BAND("4", "350 Hz"), SB_BAND("5", "500 Hz"), SB_BAND("6", "700 Hz"), SB_BAND("7", "1 kHz"), SB_BAND("8", "1.4 kHz"), SB_BAND("9", "2 kHz"), SB_BAND("10", "2.8 kHz"), SB_BAND("11", "3.9 kHz"), SB_BAND("12", "5.6 kHz+"),
  SB_LFO("1", "lfo1"), SB_LFO("2", "lfo2"),
  { "keyrun", "seq", "Keys start steps", 0, 1, 1, Pick, "Off|On" }, { "notes", "seq", "Note track", 0, 2, 1, Pick, "Off|With Play|Play + keys" }, { "swing", "seq", "Swing", 0, 1, 0, Lin, "%" }, { "gate", "seq", "Note length", .05f, 1, .6f, Lin, "%" },
  { "ta", "seq", "Step attack", .001f, 2, .003f, Log, "s" }, { "tr", "seq", "Step release", .01f, 4, .25f, Log, "s" }, { "rnd", "seq", "Random level", 0, 1, 0, Lin, "%" }, { "chance", "seq", "Chance", 0, 1, 1, Lin, "%" },
  { "arp", "arp", "Mode", 0, 6, 0, Pick, "Off|Up|Down|Up-Down|Up-Down +|As played|Random" }, { "arate", "arp", "Rate", 0, 6, 3, Pick, "1/4|1/8|1/8 T|1/16|1/16 T|1/32|1/8 D" }, { "aoct", "arp", "Octaves", 1, 4, 1, Int, "" }, { "agate", "arp", "Length", .05f, 1, .5f, Lin, "%" }, { "hold", "arp", "Hold", 0, 1, 0, Pick, "Off|On" },
  { "drive", "fx", "Drive", 0, 1, 0, Lin, "%" }, { "chorus", "fx", "Chorus", 0, 1, 0, Lin, "%" }, { "delay", "fx", "Delay", 0, 1, 0, Lin, "%" }, { "dtime", "fx", "Delay time", 0, 6, 3, Pick, "1/16|1/8 T|1/8|1/8 D|1/4|1/4 D|1/2" }, { "dfb", "fx", "Feedback", 0, .95f, .4f, Lin, "%" }, { "verb", "fx", "Reverb", 0, 1, 0, Lin, "%" }, { "size", "fx", "Reverb size", 0, 1, .5f, Lin, "%" },
  { "level", "main", "Preset level", 0, 1, .5f, Lin, "%" }, { "volume", "main", "Volume", 0, 1, .8f, Lin, "%" }, { "bpm", "main", "BPM", 40, 240, 110, Lin, "BPM" }, { "tune", "main", "Tune", -24, 24, 0, Int, "st" }, { "follow", "main", "Host sync", 0, 1, 0, Pick, "Off|On" }
};
enum Id { wave, color, oct, fine, detune, glide, voice, scale, root, oscl, noise, noised, input, att, dec, sus, rel, velo, ecut, ecolor, cut, type, mix, reso, spread, b1, b12 = b1 + 11,
  l1shape, l1rate, l1sync, l1retrig, l1one, l1pitch, l1color, l1cut, l1amp, l2shape, l2rate, l2sync, l2retrig, l2one, l2pitch, l2color, l2cut, l2amp,
  keyrun, notes, swing, gate, ta, tr, rnd, chance, arp, arate, aoct, agate, hold, drive, chorus, delay, dtime, dfb, verb, size, level, volume, bpm, tune, follow, NumPar };
static_assert (sizeof (table) / sizeof (table[0]) == NumPar, "Tabelle und Id passen nicht zusammen");
template <class T> inline T lim (T v, T a, T b) { return v < a ? a : v > b ? b : v; }
inline float clampPar (int i, float v) { const auto& t = table[i]; if (! (v == v)) v = t.def; v = lim (v, t.lo, t.hi); return t.kind == Int || t.kind == Pick ? std::floor (v + .5f) : v; }

// Pattern: 15 Spuren (0 Noten, 1 Audio-Eingang, 2 Rauschen, 3..14 Baender) mit je bis zu 64 Schritten.
// Je Spur: an, Laenge, Teiler, 64 x Staerke (0 = Pause). Danach 64 x 4 Noten (0 = keine, sonst Halbton + 64) und 64 x Bindung.
constexpr int Tracks = 15, Steps = 64, TrackLen = 3 + Steps, NoteAt = Tracks * TrackLen, TieAt = NoteAt + Steps * 4, PatLen = TieAt + Steps;
inline const float stepBeats[] = { 1.f, .5f, 1.f / 3, .25f, 1.f / 6, .125f, .75f };
struct Pattern {
  uint8_t d[PatLen];
  Pattern() { clear(); }
  void clear() { std::memset (d, 0, sizeof d); for (int t = 0; t < Tracks; ++t) { d[t * TrackLen] = 1; d[t * TrackLen + 1] = 16; d[t * TrackLen + 2] = 3; } }
  void put (int i, int v) { if (i < 0 || i >= PatLen) return; if (i < NoteAt) { const int k = i % TrackLen; v = k == 0 ? lim (v, 0, 1) : k == 1 ? lim (v, 1, Steps) : k == 2 ? lim (v, 0, 6) : lim (v, 0, 127); } else if (i < TieAt) v = lim (v, 0, 127); else v = lim (v, 0, 1); d[i] = (uint8_t) v; }
  bool on (int t) const { return d[t * TrackLen] != 0; } int len (int t) const { return lim ((int) d[t * TrackLen + 1], 1, Steps); } float beats (int t) const { return stepBeats[d[t * TrackLen + 2] % 7]; }
  int vel (int t, int s) const { return d[t * TrackLen + 3 + s]; } int note (int s, int k) const { return d[NoteAt + s * 4 + k]; } bool tie (int s) const { return d[TieAt + s] != 0; }
};
inline const char* waveNames[] = {
  "Sine Fold", "Triangle Fold", "Cubic Fold", "Bent Fold", "Phase Saw", "Phase Square", "Phase Pulse", "Phase Reso", "Sync Saw", "Sync Sine", "Sync Square", "Sync Triangle",
  "FM Even", "FM Octave", "FM Fifth", "FM Double", "Vowel Low", "Vowel High", "Vowel Choir", "Vowel Growl", "Organ Full", "Organ Flute", "Organ Reed", "Organ Glass",
  "Bell Small", "Bell Large", "Chime", "Tine", "Comb Slow", "Comb Fast", "Comb Odd", "Comb Hollow", "Peak Sweep", "Twin Peaks", "Low Sweep", "High Sweep",
  "Bit Sine", "Bit Saw", "Stair Steps", "Logic Mix", "Drift One", "Drift Two", "Drift Three", "Drift Four", "Stack Major", "Stack Minor", "Stack Fifths", "Stack Sevenths",
  "Pulse Width", "Saw", "FM 1:1", "FM 1:2", "FM 1:3.5", "FM 1:1.41", "Saw Swarm", "Square Pair" };
inline const char* typeNames[] = { "High pass", "Band narrow", "Band medium", "Band wide", "Notch", "Low + band", "Low + high", "Low pass" };
}
