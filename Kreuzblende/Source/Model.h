// KREUZBLENDE - Datenmodell: Parameter, Steps, Szenen, Patterns, Projekt
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace kb {

constexpr int kTracks = 8, kSteps = 64, kPatterns = 16, kScenes = 16, kSlots = 128, kSongRows = 64;
constexpr float kNoLock = -9999.0f;
constexpr double kPi = 3.14159265358979323846;

enum P {
    SMP, MODE, PITCH, RATE, START, LEN, SLICE, STRETCH,          // Quelle
    ATK, HOLD, REL, VOL, PAN, RTRG, RTIM, RVOL,                  // Amp + Retrig
    FTYP, CUT, RES, FENV, FATK, FDEC, DRIVE, CRUSH,              // Filter + Zerre
    L1SPD, L1DEP, L1DST, L1SHP, L2SPD, L2DEP, L2DST, L2SHP, L3SPD, L3DEP, L3DST, L3SHP,
    X1TYP, X1A, X1B, X1C, X1MIX, X2TYP, X2A, X2B, X2C, X2MIX,
    NP
};
enum Mode { ONESHOT, LOOP, SLICED, BUFFER, LIVEIN, NMODES };
enum FxType { FX_OFF, FX_DELAY, FX_REVERB, FX_CHORUS, FX_FLANGER, FX_PHASER, FX_COMB, FX_DIST, FX_LOFI, FX_RING,
              FX_EQ, FX_COMP, FX_DJF, FX_GATE, FX_WIDTH, FX_REPEAT, NFX };

struct ParamDef { const char* id; const char* name; float lo, hi, def; bool isInt; };
inline const ParamDef& def (int p) {
    static const ParamDef d[NP] = {
        {"smp","SAMPLE",0,127,0,true},{"mode","MODUS",0,NMODES-1,0,true},{"pitch","TONHÖHE",-24,24,0,false},{"rate","TEMPO",-2,2,1,false},
        {"start","START",0,1,0,false},{"len","LÄNGE",0,1,1,false},{"slice","SCHEIBE",0,63,0,true},{"stretch","STRETCH",0,1,0,true},
        {"atk","ATTACK",0,1,0,false},{"hold","HOLD",0,64,64,false},{"rel","RELEASE",0,1,.3f,false},{"vol","PEGEL",0,1,.75f,false},
        {"pan","PANORAMA",-1,1,0,false},{"rtrg","RETRIG",0,16,0,true},{"rtim","R-ZEIT",0,8,4,true},{"rvol","R-VERLAUF",-1,1,0,false},
        {"ftyp","FILTER",0,3,0,true},{"cut","CUTOFF",0,1,1,false},{"res","RESONANZ",0,1,.1f,false},{"fenv","ENV-TIEFE",-1,1,0,false},
        {"fatk","ENV-ATTACK",0,1,0,false},{"fdec","ENV-DECAY",0,1,.35f,false},{"drive","DRIVE",0,1,0,false},{"crush","CRUSH",0,1,0,false},
        {"l1spd","LFO1 RATE",0,13,5,true},{"l1dep","LFO1 TIEFE",-1,1,0,false},{"l1dst","LFO1 ZIEL",0,20,0,true},{"l1shp","LFO1 FORM",0,5,0,true},
        {"l2spd","LFO2 RATE",0,13,3,true},{"l2dep","LFO2 TIEFE",-1,1,0,false},{"l2dst","LFO2 ZIEL",0,20,0,true},{"l2shp","LFO2 FORM",0,5,0,true},
        {"l3spd","LFO3 RATE",0,13,7,true},{"l3dep","LFO3 TIEFE",-1,1,0,false},{"l3dst","LFO3 ZIEL",0,20,0,true},{"l3shp","LFO3 FORM",0,5,0,true},
        {"x1typ","FX1",0,NFX-1,0,true},{"x1a","FX1 A",0,1,.5f,false},{"x1b","FX1 B",0,1,.5f,false},{"x1c","FX1 C",0,1,.5f,false},{"x1mix","FX1 MIX",0,1,0,false},
        {"x2typ","FX2",0,NFX-1,0,true},{"x2a","FX2 A",0,1,.5f,false},{"x2b","FX2 B",0,1,.5f,false},{"x2c","FX2 C",0,1,.5f,false},{"x2mix","FX2 MIX",0,1,0,false},
    };
    return d[p];
}
inline float clampP (int p, float v) {
    const auto& d = def (p);
    v = std::min (d.hi, std::max (d.lo, v));
    return d.isInt ? std::floor (v + .5f) : v;
}

inline const char* const* modeNames()  { static const char* const n[] = {"One-Shot","Loop","Scheiben","Puffer","Live-In"}; return n; }
inline const char* const* fxNames()    { static const char* const n[] = {"Aus","Delay","Reverb","Chorus","Flanger","Phaser","Comb","Zerre","Lo-Fi","Ringmod","EQ","Kompressor","DJ-Filter","Gate","Breite","Repeat"}; return n; }
inline const char* fxLabel (int type, int k) {
    static const char* const n[NFX][3] = {{"A","B","C"},{"ZEIT","FEEDBACK","TON"},{"ABKLANG","DÄMPFUNG","LOWCUT"},{"RATE","TIEFE","BREITE"},
        {"RATE","TIEFE","FEEDBACK"},{"RATE","TIEFE","FEEDBACK"},{"TON","FEEDBACK","DÄMPFUNG"},{"DRIVE","TON","FALTUNG"},{"BITS","RATE","RAUSCHEN"},
        {"FREQUENZ","SPREIZUNG","WOBBLE"},{"TIEFEN","MITTEN","HÖHEN"},{"SCHWELLE","TEMPO","GAIN"},{"FILTER","RESONANZ","DRIVE"},
        {"RASTER","ÖFFNUNG","GLÄTTUNG"},{"BREITE","HAAS","BASS MONO"},{"LÄNGE","TONHÖHE","ABFALL"}};
    return n[type][k];
}
inline const char* const* filterNames(){ static const char* const n[] = {"LP 24","LP 12","HP 12","BP 12"}; return n; }
inline const char* const* shapeNames() { static const char* const n[] = {"Sinus","Dreieck","Säge","Rechteck","Zufall","Trig-Abfall"}; return n; }
// Raster in 16tel-Schritten
constexpr int kLfoN = 14;
inline const double* lfoSteps() { static const double s[kLfoN] = {128,64,32,16,12,8,6,4,3,2,1.5,1,.5,.25}; return s; }
inline const char* const* lfoNames() { static const char* const n[] = {"8 Takte","4 Takte","2 Takte","1/1","1/2.","1/2","1/4.","1/4","1/8.","1/8","1/16.","1/16","1/32","1/64"}; return n; }
inline const double* rtSteps() { static const double s[9] = {2,4./3,1,2./3,.5,1./3,.25,1./6,.125}; return s; }
inline const char* const* rtNames() { static const char* const n[] = {"1/8","1/8T","1/16","1/16T","1/32","1/32T","1/64","1/64T","1/128"}; return n; }
constexpr int kDivN = 11;
inline const double* divSteps() { static const double s[kDivN] = {.5,.75,1,1.5,2,3,4,6,8,12,16}; return s; }
inline const char* const* divNames() { static const char* const n[] = {"1/32","1/32.","1/16","1/16.","1/8","1/8.","1/4","1/4.","1/2","1/2.","1/1"}; return n; }
inline int divIndex (float a) { return std::min (kDivN - 1, std::max (0, (int) std::floor (a * (kDivN - 1) + .5f))); }

// LFO-Ziele
constexpr int kDstN = 21;
inline const int* lfoDst() { static const int d[kDstN] = {-1,PITCH,RATE,START,LEN,SLICE,VOL,PAN,CUT,RES,DRIVE,CRUSH,FENV,X1A,X1B,X1C,X1MIX,X2A,X2B,X2C,X2MIX}; return d; }

// Trig-Bedingungen
constexpr int kConds = 26;
inline const char* const* condNames() { static const char* const n[kConds] = {"Immer","10 %","25 %","33 %","50 %","67 %","75 %","90 %","1:2","2:2","1:3","2:3","3:3",
    "1:4","2:4","3:4","4:4","1:8","5:8","8:8","Fill","Kein Fill","Vorige ja","Vorige nein","Erstes Mal","Nicht 1. Mal"}; return n; }

struct Sample {
    std::string name, cat;
    std::vector<float> l, r;         // r leer = mono
    int frames = 0;
    double sr = 44100, bpm = 0;
    int slices[65] {};
    int numSlices = 16;
    int factory = -1;                // Index der Werksbibliothek, -1 = eigenes Sample
    std::vector<char> blob;          // FLAC fuer den Projektzustand (nur eigene Samples)

    void gridSlices (int n) { numSlices = std::max (1, std::min (64, n)); for (int i = 0; i <= numSlices; ++i) slices[i] = (int) ((int64_t) frames * i / numSlices); }
    void transientSlices (float sens = .5f) {
        // Energieanstieg in 5-ms-Fenstern
        const int h = std::max (16, (int) (sr * .005)); std::vector<float> e;
        for (int i = 0; i + h <= frames; i += h) { float s = 0; for (int k = 0; k < h; ++k) { float x = l[(size_t) (i + k)]; s += x * x; } e.push_back (std::log10 (s / h + 1e-7f)); }
        std::vector<int> cut { 0 }; const float thr = 1.4f - sens * 1.1f; const int gap = (int) (sr * .06);
        for (size_t i = 2; i < e.size(); ++i) {
            const float rise = e[i] - std::min (e[i-1], e[i-2]);
            const int pos = (int) i * h;
            if (rise > thr && e[i] > -4.5f && pos - cut.back() > gap && cut.size() < 64) cut.push_back (std::max (0, pos - 16));
        }
        numSlices = (int) cut.size();
        for (int i = 0; i < numSlices; ++i) slices[i] = cut[(size_t) i];
        slices[numSlices] = frames;
    }
};
using SamplePtr = std::shared_ptr<Sample>;

struct Step {
    uint8_t on = 0;                  // 0 leer, 1 Trig, 2 nur Locks
    uint8_t vel = 100;
    uint8_t cond = 0;
    int8_t micro = 0;                // -23..23 (1/48 Step)
    float lock[NP];
    Step() { clearLocks(); }
    void clearLocks() { for (auto& v : lock) v = kNoLock; }
    bool hasLocks() const { for (auto v : lock) if (v != kNoLock) return true; return false; }
};

struct Scene {
    float v[kTracks][NP];
    Scene() { clear(); }
    void clear() { for (auto& t : v) for (auto& x : t) x = kNoLock; }
    bool empty() const { for (auto& t : v) for (auto x : t) if (x != kNoLock) return false; return true; }
};

struct Pattern {
    Step steps[kTracks][kSteps];
    float kit[kTracks][NP];
    int len[kTracks];
    int speed[kTracks];              // Index in speedMul
    float swing = 0;                 // 0..1
    bool master8 = false;            // Spur 8 = Master-Kanalzug
    Scene scenes[kScenes];
    Pattern() { init(); }
    void initTrack (int t) {
        for (int p = 0; p < NP; ++p) kit[t][p] = def (p).def;
        kit[t][SMP] = (float) t; len[t] = 16; speed[t] = 3;
        for (auto& s : steps[t]) s = Step();
    }
    void init() { for (int t = 0; t < kTracks; ++t) initTrack (t); swing = 0; master8 = false; for (auto& s : scenes) s.clear(); }
    bool empty() const { for (auto& t : steps) for (auto& s : t) if (s.on) return false; return true; }
};
inline const double* speedMul() { static const double s[7] = {.125,.25,.5,1,1.5,2,.75}; return s; }
inline const char* const* speedNames() { static const char* const n[] = {"1/8x","1/4x","1/2x","1x","3/2x","2x","3/4x"}; return n; }

struct SongRow { int pattern = 0; int bars = 0; };   // bars 0 = Zeile leer

struct Project {
    std::string name = "Init";
    Pattern pat[kPatterns];
    SamplePtr slot[kSlots];
    SongRow song[kSongRows];
    float bpm = 120;
    float gain = 1;                  // Pegelausgleich der Werkspresets
    int sceneA = 0, sceneB = 1;
    int recSrc = 1, recLen = 16;     // Quelle: 0 Eingang, 1 Mix, 2..9 Spur; Laenge in Steps
    bool recLoop = false;
};
} // namespace kb
