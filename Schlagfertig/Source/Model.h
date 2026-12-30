// SCHLAGFERTIG - Datenmodell: Pads, Gruppen, Patterns, Szenen, Song
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace sf {
constexpr int kGroups = 4, kPads = 12, kPat = 32, kScenes = 32, kSong = 64, kMaxBars = 16, kPPQ = 96, kBar = 384;
constexpr double kPi = 3.14159265358979323846;

// ---- Pad-Parameter ----
enum P { VOL, PAN, PITCH, FINE, START, END, ATK, REL, CUT, RES, DRIVE, MODE, STRETCH, MUTEGRP, VELS, REV, NP };
enum Mode { ONESHOT, GATE, LEGATO, LOOP, NMODES };
struct ParamDef { const char* name; float lo, hi, def; bool isInt; };
inline const ParamDef& def (int p) {
    static const ParamDef d[NP] = { {"Pegel",0,1,.75f,false},{"Panorama",-1,1,0,false},{"Tonhöhe",-24,24,0,true},{"Fein",-1,1,0,false},{"Start",0,1,0,false},{"Ende",0,1,1,false},
        {"Attack",0,1,0,false},{"Release",0,1,.25f,false},{"Filter",-1,1,0,false},{"Resonanz",0,1,.1f,false},{"Zerre",0,1,0,false},{"Spielart",0,NMODES-1,0,true},
        {"Dehnung",0,6,0,true},{"Stummgruppe",0,8,0,true},{"Dynamik",0,1,.7f,false},{"Rückwärts",0,1,0,true} };
    return d[p];
}
inline float clampP (int p, float v) { const auto& d = def (p); v = std::min (d.hi, std::max (d.lo, v)); return d.isInt ? std::floor (v + .5f) : v; }
inline const float* stretchBars() { static const float b[7] = {0,-1,.5f,1,2,4,8}; return b; }        // -1 = Tempo des Samples uebernehmen

struct Sample {
    std::string name, cat; std::vector<float> l, r; int frames = 0; double sr = 44100, bpm = 0; int numSlices = 16, slices[65] {}; int factory = -1; std::string blob;   // blob: 16 Bit, Base64 (nur eigene)
    void gridSlices (int n) { numSlices = std::max (1, std::min (64, n)); for (int i = 0; i <= numSlices; ++i) slices[i] = (int) ((int64_t) frames * i / numSlices); }
    std::vector<int> transients (int want) const {          // staerkste Energieanstiege, hoechstens want Stueck
        const int h = std::max (16, (int) (sr * .005)); std::vector<float> e; for (int i = 0; i + h <= frames; i += h) { float s = 0; for (int k = 0; k < h; ++k) { const float x = l[(size_t) (i + k)]; s += x * x; } e.push_back (std::log10 (s / (float) h + 1e-6f)); }
        std::vector<std::pair<float, int>> c; const int gap = (int) (sr * .07) / h; for (int i = 2; i < (int) e.size(); ++i) { const float up = e[(size_t) i] - std::min (e[(size_t) i - 1], e[(size_t) i - 2]); if (up > .35f && e[(size_t) i] > -4.f) c.push_back ({ up, i }); }
        std::sort (c.begin(), c.end(), [] (const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; }); std::vector<int> o { 0 };
        for (const auto& x : c) { if ((int) o.size() >= want) break; bool ok = x.second > gap; for (int y : o) ok = ok && std::abs (y - x.second) > gap; if (ok) o.push_back (x.second); }
        std::sort (o.begin(), o.end()); for (auto& x : o) x = std::max (0, x * h - (int) (sr * .002)); return o;
    }
};
using SamplePtr = std::shared_ptr<Sample>;

struct Pad { SamplePtr smp; float v[NP]; Pad() { for (int p = 0; p < NP; ++p) v[p] = def (p).def; } };
struct Ev { int16_t tick = 0, len = 24; uint8_t pad = 0; int8_t note = 0; uint8_t vel = 100; };
struct Au { int16_t step = 0; uint8_t par = 0; float v = 0; };
struct Pattern { int bars = 1; std::vector<Ev> ev; std::vector<Au> au; bool empty() const { return ev.empty() && au.empty(); } int ticks() const { return bars * kBar; } };
struct Scene { int8_t pat[kGroups] = {0,0,0,0}; };          // -1 = Pause
struct SongRow { int8_t scene = 0; int8_t reps = 0; };

// ---- Regler, die auch die DAW automatisiert ----
enum Fader { F_LEVEL, F_PITCH, F_TIME, F_LP, F_HP, F_SEND, F_ATK, F_REL, F_PAN, F_TUNE, F_VEL, F_MOD, NF };
inline const char* const* faderNames() { static const char* const n[NF] = {"Pegel","Tonhöhe","Zeit","Tiefpass","Hochpass","FX-Weg","Attack","Release","Panorama","Stimmung","Anschlag","Vibrato"}; return n; }
inline float faderDef (int f) { static const float d[NF] = {.8f,.5f,.5f,1,0,0,0,.5f,.5f,.5f,.5f,0}; return d[f]; }
enum FxT { FX_DELAY, FX_REVERB, FX_DIST, FX_CHORUS, FX_FILTER, FX_COMP, NFX };
inline const char* const* fxNames() { static const char* const n[NFX] = {"Delay","Reverb","Distortion","Chorus","Filter","Kompressor"}; return n; }
inline const char* fxLabel (int f, int k) { static const char* const n[NFX][2] = {{"Zeit","Feedback"},{"Länge","Farbe"},{"Drive","Farbe"},{"Tempo","Feedback"},{"Cutoff","Resonanz"},{"Drive","Tempo"}}; return n[f][k]; }
inline const float* fxDef() { static const float d[12] = {.5f,.45f,.45f,.5f,.4f,.5f,.35f,.3f,.25f,.35f,.5f,.4f}; return d; }
constexpr int NPUNCH = 12;
inline const char* const* punchNames() { static const char* const n[NPUNCH] = {"Stotter 1/8","Stotter 1/16","Stotter 1/32","Triole","Tiefpass","Hochpass","Bandstopp","Rückwärts","Oktave","Bitcrush","Gate","Echowurf"}; return n; }
enum Host { H_MASTER = 0, H_FADER = 1, H_MUTE = 49, H_FX = 53, H_PUNCH = 65, H_CDRV = 77, H_CSPD = 78, NH = 79 };
inline float hostDef (int i) { if (i == 0) return .8f; if (i < H_MUTE) return faderDef ((i - 1) % NF); if (i < H_FX) return 0; if (i < H_PUNCH) return fxDef()[i - H_FX]; if (i < H_CDRV) return 0; return i == H_CDRV ? .25f : .4f; }

struct Project {
    std::string name = "Neu"; float bpm = 120, swing = 0, gain = 1; int root = 0, scale = 0, scene = 0;
    Pad pad[kGroups][kPads]; Pattern pat[kGroups][kPat]; Scene scenes[kScenes]; SongRow song[kSong]; int fx[kGroups] = {FX_COMP, FX_DIST, FX_REVERB, FX_DELAY};
    bool scOn = false; int scGroup = 0, scPad = 0, scMask = 14; float scLen = .5f, scShape = .5f;
    Project() { for (int i = 1; i < kScenes; ++i) for (auto& p : scenes[i].pat) p = -1; }
};
constexpr int kScales = 12;
struct ScaleDef { const char* name; int n; int s[12]; };
inline const ScaleDef* scales() { static const ScaleDef s[kScales] = {{"Moll",7,{0,2,3,5,7,8,10}},{"Dur",7,{0,2,4,5,7,9,11}},{"Pentatonik Moll",5,{0,3,5,7,10}},{"Pentatonik Dur",5,{0,2,4,7,9}},{"Chromatisch",12,{0,1,2,3,4,5,6,7,8,9,10,11}},{"Dorisch",7,{0,2,3,5,7,9,10}},{"Phrygisch",7,{0,1,3,5,7,8,10}},{"Lydisch",7,{0,2,4,6,7,9,11}},{"Mixolydisch",7,{0,2,4,5,7,9,10}},{"Blues",6,{0,3,5,6,7,10}},{"Harmonisch Moll",7,{0,2,3,5,7,8,11}},{"Ganzton",6,{0,2,4,6,8,10}}}; return s; }
} // namespace sf
