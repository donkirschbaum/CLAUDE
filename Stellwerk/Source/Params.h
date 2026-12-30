#pragma once
// STELLWERK - Parameter. Reihenfolge = Automationsnummer und Speicherformat, nur hinten anfuegen.
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>
namespace sw {
enum { AU = 1, BU = 2, SE = 4, MI = 8, ALL = 15 };
enum P { MACH, SMP, TUNE, START, STOP, LOOP, M1, M2, M3, M4, POLY, GLIDE, FTYPE, CUT, RES, FENV, FA, FD, FS, FR, KEYT, EA, ED, ES, ER, VELS,
         L1W, L1R, L1D, L1T, L1S, L2W, L2R, L2D, L2T, L2S, X1T, X1A, X1B, X1M, X2T, X2A, X2B, X2M, ROUTE, SD1, SD2, SD3, PAN, VOL, MUTE, SOLO, ARP, ARPR, ARPO, CHORD, NPT };
enum G { BPM, SWING, MASTER, KEY, SCALE, SONG, MIDIM, FILL, NG };
enum S { S_SMP, S_TUNE, S_DEC, S_CUT, S_DRV, S_PAN, S_VOL, S_SD1, S_SD2, S_MUTE, S_CHOKE, S_START, NSP };
constexpr int NT = 16, NA = 8, NP = NT * NPT + NG, NFMAX = 256, NUSER = 32, NLANE = 80, NSTEP = 256, NPAT = 8;
enum { K_FLOAT, K_INT, K_CHOICE, K_SWITCH };
struct Def { const char* id; const char* name; float lo, hi, def; int kind; const char* choices; int use; };
#define SW_LFOW "Sine|Triangle|Saw|Square|Steps|Drift|Ramp"
#define SW_LFOT "Off|Tune|Filter|Resonance|Volume|Pan|Start|Macro 1|Macro 2|Macro 3|Macro 4|FX1 A|FX1 B|FX1 Mix|FX2 A|FX2 B|FX2 Mix|Send 1|Send 2|Send 3"
#define SW_FX "Off|Drive|Crush|Chorus|Phaser|Flanger|Echo|Hall|Cloud|Comp|Duck|Ring|Comb|Gate|Tape|Tilt|Width"
inline const Def defs[NPT] = {
 {"mach","Machine",0,5,0,K_CHOICE,"Single|Multi|Kit|Grain|Swarm|Stretch",AU}, {"smp","Sample",0,NFMAX+NUSER-1,0,K_INT,"",AU}, {"tune","Tune",-24,24,0,K_FLOAT,"",AU},
 {"start","Start",0,1,0,K_FLOAT,"",AU}, {"stop","End",0,1,1,K_FLOAT,"",AU}, {"loop","Loop",0,3,0,K_CHOICE,"Auto|Loop|Ping-pong|Reverse",AU},
 {"m1","Macro 1",0,1,0,K_FLOAT,"",AU}, {"m2","Macro 2",0,1,.5f,K_FLOAT,"",AU}, {"m3","Macro 3",0,1,0,K_FLOAT,"",AU}, {"m4","Macro 4",0,1,0,K_FLOAT,"",AU},
 {"poly","Voices",0,2,0,K_CHOICE,"Poly|Mono|Legato",AU}, {"glide","Glide",0,1,0,K_FLOAT,"",AU},
 {"ftype","Filter",0,7,0,K_CHOICE,"Off|Low 24|Low 12|Band|High 12|High 24|Notch|Vowel",ALL}, {"cut","Cutoff",0,1,1,K_FLOAT,"",ALL}, {"res","Resonance",0,1,.1f,K_FLOAT,"",ALL}, {"fenv","Filter Env",-1,1,0,K_FLOAT,"",AU},
 {"fa","F Attack",0,1,0,K_FLOAT,"",AU}, {"fd","F Decay",0,1,.4f,K_FLOAT,"",AU}, {"fs","F Sustain",0,1,0,K_FLOAT,"",AU}, {"fr","F Release",0,1,.35f,K_FLOAT,"",AU}, {"keyt","Key Track",0,1,0,K_FLOAT,"",AU},
 {"ea","Attack",0,1,0,K_FLOAT,"",AU}, {"ed","Decay",0,1,.6f,K_FLOAT,"",AU}, {"es","Sustain",0,1,1,K_FLOAT,"",AU}, {"er","Release",0,1,.3f,K_FLOAT,"",AU}, {"vels","Velocity",0,1,.6f,K_FLOAT,"",AU},
 {"l1w","LFO1 Wave",0,6,0,K_CHOICE,SW_LFOW,ALL}, {"l1r","LFO1 Rate",0,1,.4f,K_FLOAT,"",ALL}, {"l1d","LFO1 Depth",-1,1,0,K_FLOAT,"",ALL}, {"l1t","LFO1 Target",0,19,0,K_CHOICE,SW_LFOT,ALL}, {"l1s","LFO1 Sync",0,1,0,K_SWITCH,"",ALL},
 {"l2w","LFO2 Wave",0,6,0,K_CHOICE,SW_LFOW,ALL}, {"l2r","LFO2 Rate",0,1,.3f,K_FLOAT,"",ALL}, {"l2d","LFO2 Depth",-1,1,0,K_FLOAT,"",ALL}, {"l2t","LFO2 Target",0,19,0,K_CHOICE,SW_LFOT,ALL}, {"l2s","LFO2 Sync",0,1,0,K_SWITCH,"",ALL},
 {"x1t","FX1",0,16,0,K_CHOICE,SW_FX,ALL}, {"x1a","FX1 A",0,1,.5f,K_FLOAT,"",ALL}, {"x1b","FX1 B",0,1,.5f,K_FLOAT,"",ALL}, {"x1m","FX1 Mix",0,1,.5f,K_FLOAT,"",ALL},
 {"x2t","FX2",0,16,0,K_CHOICE,SW_FX,ALL}, {"x2a","FX2 A",0,1,.5f,K_FLOAT,"",ALL}, {"x2b","FX2 B",0,1,.5f,K_FLOAT,"",ALL}, {"x2m","FX2 Mix",0,1,.5f,K_FLOAT,"",ALL},
 {"route","Route",0,4,0,K_CHOICE,"Mix|Bus 1|Bus 2|Bus 3|Bus 4",AU}, {"sd1","Send 1",0,1,0,K_FLOAT,"",AU|BU}, {"sd2","Send 2",0,1,0,K_FLOAT,"",AU|BU|SE}, {"sd3","Send 3",0,1,0,K_FLOAT,"",AU|BU|SE},
 {"pan","Pan",-1,1,0,K_FLOAT,"",ALL}, {"vol","Volume",0,1,.75f,K_FLOAT,"",ALL}, {"mute","Mute",0,1,0,K_SWITCH,"",AU|BU|SE}, {"solo","Solo",0,1,0,K_SWITCH,"",AU},
 {"arp","Arp",0,5,0,K_CHOICE,"Off|Up|Down|Up-down|Random|As played",AU}, {"arpr","Arp Rate",0,6,3,K_CHOICE,"1/4|1/8|1/8T|1/16|1/16T|1/32|1/8.",AU}, {"arpo","Arp Octaves",1,4,1,K_INT,"",AU},
 {"chord","Chord",0,11,0,K_CHOICE,"Off|Octave|Fifth|Major|Minor|Sus2|Sus4|Major 7|Minor 7|Minor 9|Fourths|Wide minor",AU} };
inline const Def gdefs[NG] = { {"bpm","Tempo",40,240,120,K_FLOAT,"",0}, {"swing","Swing",50,75,50,K_FLOAT,"",0}, {"master","Master",0,1,.75f,K_FLOAT,"",0}, {"key","Key",0,11,0,K_CHOICE,"C|C#|D|D#|E|F|F#|G|G#|A|A#|B",0},
 {"scale","Scale",0,9,1,K_CHOICE,"Major|Minor|Dorian|Phrygian|Lydian|Mixolydian|Harmonic minor|Minor pentatonic|Major pentatonic|Chromatic",0}, {"song","Song Mode",0,1,0,K_SWITCH,"",0}, {"midim","MIDI Input",0,1,0,K_CHOICE,"Selected track|Channel = track",0}, {"fill","Fill",0,1,0,K_SWITCH,"",0} };
inline const Def sdefs[NSP] = { {"ssmp","Sample",0,NFMAX+NUSER-1,0,K_INT,"",0}, {"stune","Tune",-24,24,0,K_FLOAT,"",0}, {"sdec","Decay",0,1,1,K_FLOAT,"",0}, {"scut","Filter",-1,1,0,K_FLOAT,"",0}, {"sdrv","Drive",0,1,0,K_FLOAT,"",0}, {"span","Pan",-1,1,0,K_FLOAT,"",0},
 {"svol","Volume",0,1,.75f,K_FLOAT,"",0}, {"ssd1","Send 1",0,1,0,K_FLOAT,"",0}, {"ssd2","Send 2",0,1,0,K_FLOAT,"",0}, {"smute","Mute",0,1,0,K_SWITCH,"",0}, {"schoke","Choke",0,3,0,K_CHOICE,"Off|A|B|C",0}, {"sstart","Start",0,1,0,K_FLOAT,"",0} };
inline int cls (int t) { return t < 8 ? AU : t < 12 ? BU : t < 15 ? SE : MI; }
inline const Def& defOf (int i) { return i < NT * NPT ? defs[i % NPT] : gdefs[i - NT * NPT]; }
inline bool usable (int i) { return i >= NT * NPT || (defs[i % NPT].use & cls (i / NPT)); }
inline float defaultOf (int i) { if (i >= NT * NPT) return gdefs[i - NT * NPT].def; const int t = i / NPT, p = i % NPT; if (t == 12 && p == X1T) return 6; if (t == 13 && p == X1T) return 7; if (t == 14 && p == X1T) return 3; if (t >= 12 && t < 15 && p == X1M) return 1; return defs[p].def; }
inline const char* trackName (int t) { static const char* n[NT] = { "Track 1","Track 2","Track 3","Track 4","Track 5","Track 6","Track 7","Track 8","Bus 1","Bus 2","Bus 3","Bus 4","Send 1","Send 2","Send 3","Mix" }; return n[t]; }
constexpr int NRATE = 8; inline const float rates[NRATE] = { .125f, .25f, .5f, .75f, 1, 1.5f, 2, 4 };
inline const int scales[10][13] = { {7,0,2,4,5,7,9,11}, {7,0,2,3,5,7,8,10}, {7,0,2,3,5,7,9,10}, {7,0,1,3,5,7,8,10}, {7,0,2,4,6,7,9,11}, {7,0,2,4,5,7,9,10}, {7,0,2,3,5,7,8,11}, {5,0,3,5,7,10}, {5,0,2,4,7,9}, {12,0,1,2,3,4,5,6,7,8,9,10,11} };

struct Step { uint8_t on = 0, vel = 100, len = 2, chance = 100, ret = 1; int8_t micro = 0; uint8_t cond = 0, nn = 0, note[6] = {}, nl = 0, pad = 0; struct { uint8_t p, v; } lock[8] = {}; };   // on: 1 = Note, 2 = nur Locks; len in halben Steps
static_assert (sizeof (Step) == 32, "Step");
struct Lane { uint16_t len = 16; uint8_t rate = 4, dir = 0; };
struct Project
{
    float p[NP]; float sp[NA][8][NSP]; char name[48]; char tn[NT][24]; uint16_t plen[NPAT]; uint8_t song[66]; Lane lane[NPAT][NLANE]; Step st[NPAT][NLANE][NSTEP];
    Project() { reset(); }
    void reset() { for (int i = 0; i < NP; ++i) p[i] = defaultOf (i); for (auto& t : sp) for (auto& s : t) for (int k = 0; k < NSP; ++k) s[k] = sdefs[k].def; std::memset (name, 0, sizeof name); std::memset (tn, 0, sizeof tn); std::memset (song, 0, sizeof song); song[0] = 1; song[3] = 1; for (auto& x : plen) x = 16; for (auto& a : lane) for (auto& l : a) l = Lane(); for (auto& a : st) for (auto& l : a) for (auto& s : l) s = Step(); }
    float& at (int t, int k) { return p[t * NPT + k]; } float& g (int k) { return p[NT * NPT + k]; }
    // Speicherformat (little endian), wird von der Oberflaeche genauso gelesen
    static constexpr int HEAD = 4 + NP * 4 + NA * 8 * NSP * 4 + 48 + NT * 24 + NPAT * 2 + 66 + 2 + NPAT * NLANE * 4 + 4;
    int size() const { int n = 0; for (auto& a : st) for (auto& l : a) for (auto& s : l) n += s.on != 0; return HEAD + n * 36; }
    void save (uint8_t* o) const
    {
        uint8_t* b = o; auto w = [&] (const void* d, size_t n) { std::memcpy (b, d, n); b += n; }; w ("STW1", 4); w (p, sizeof p); w (sp, sizeof sp); w (name, 48); w (tn, sizeof tn); w (plen, sizeof plen); w (song, 66); uint16_t z = 0; w (&z, 2); w (lane, sizeof lane);
        uint32_t n = 0; for (auto& a : st) for (auto& l : a) for (auto& s : l) n += s.on != 0; w (&n, 4);
        for (int a = 0; a < NPAT; ++a) for (int l = 0; l < NLANE; ++l) for (int i = 0; i < NSTEP; ++i) if (st[a][l][i].on) { uint8_t h[4] = { (uint8_t) a, (uint8_t) l, (uint8_t) i, 0 }; w (h, 4); w (&st[a][l][i], 32); }
    }
    bool load (const uint8_t* b, int size)
    {
        if (size < HEAD || std::memcmp (b, "STW1", 4) != 0) return false; reset(); const uint8_t* e = b + size; b += 4; auto r = [&] (void* d, size_t n) { std::memcpy (d, b, n); b += n; };
        r (p, sizeof p); r (sp, sizeof sp); r (name, 48); r (tn, sizeof tn); r (plen, sizeof plen); r (song, 66); b += 2; r (lane, sizeof lane); uint32_t n; r (&n, 4); clean();
        for (; n > 0 && b + 36 <= e; --n, b += 36) if (b[0] < NPAT && b[1] < NLANE) { Step& s = st[b[0]][b[1]][b[2]]; std::memcpy (&s, b + 4, 32); fix (s); } return true;
    }
    static void fix (Step& s) { s.nn = std::min<uint8_t> (s.nn, 6); s.nl = std::min<uint8_t> (s.nl, 8); s.ret = std::max<uint8_t> (1, std::min<uint8_t> (s.ret, 8)); s.len = std::max<uint8_t> (1, s.len); s.micro = (int8_t) std::max (-49, std::min (49, (int) s.micro)); for (auto& x : s.note) x &= 127; }
    void clean()
    {
        for (int i = 0; i < NP; ++i) { const auto& d = defOf (i); if (! (p[i] >= d.lo)) p[i] = d.lo; if (p[i] > d.hi) p[i] = d.hi; } for (auto& t : sp) for (auto& s : t) for (int k = 0; k < NSP; ++k) { if (! (s[k] >= sdefs[k].lo)) s[k] = sdefs[k].lo; if (s[k] > sdefs[k].hi) s[k] = sdefs[k].hi; }
        name[47] = 0; for (auto& n : tn) n[23] = 0; for (auto& x : plen) x = (uint16_t) std::max (1, std::min ((int) x, NSTEP)); for (auto& a : lane) for (auto& l : a) { l.len = (uint16_t) std::max (1, std::min ((int) l.len, NSTEP)); l.rate = std::min<uint8_t> (l.rate, NRATE - 1); l.dir &= 3; } song[0] = (uint8_t) std::max (1, std::min ((int) song[0], 32)); for (int i = 0; i < 32; ++i) { song[2 + i * 2] &= 7; if (! song[3 + i * 2]) song[3 + i * 2] = 1; }
    }
};
}
