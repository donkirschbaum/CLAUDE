// GLUTKASTEN – Daten, Parameter, Presets und Zufall (ohne JUCE, auch als WebAssembly)
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace glut {
constexpr int NPART = 12, NSTEP = 128, NF = 5, NPRESET = 200;
enum Field { fON, fNOTE, fGATE, fMOT, fROLL };
enum Global { gBPM, gHOST, gTUNE, gROOT, gSCALE, gSWING, gLEN, gMASTER, gDRIVE, gDTIME, gDFB, gRSIZE, gCHORUS, gCRUSH, gACCENT, NG };
enum PartP { pMODEL, pTUNE, pDECAY, pCUT, pRES, pENV, pDRIVE, pLEVEL, pPAN, pDLY, pREV, pCOLOR, pMUTE, pSOLO, NPP };
constexpr int NP = NG + NPART * NPP, NS = NPART * NSTEP * NF;
inline int PI (int part, int p) { return NG + part * NPP + p; }

static const char* const kPartName[NPART] = { "Kick", "Snare", "Closed Hat", "Open Hat", "Crash", "Clap", "Perc 1", "Perc 2", "Perc 3", "Synth 1", "Synth 2", "Slice" };
static const char* const kScales[] = { "Chromatic", "Major", "Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Harmonic Minor", "Minor Pentatonic", "Major Pentatonic", "Blues" };
constexpr int NSCALE = 11;
static const int kSteps[NSCALE][13] = { // Länge, dann Halbtöne
    { 12,0,1,2,3,4,5,6,7,8,9,10,11 }, { 7,0,2,4,5,7,9,11 }, { 7,0,2,3,5,7,8,10 }, { 7,0,2,3,5,7,9,10 }, { 7,0,1,3,5,7,8,10 }, { 7,0,2,4,6,7,9,11 },
    { 7,0,2,4,5,7,9,10 }, { 7,0,2,3,5,7,8,11 }, { 5,0,3,5,7,10 }, { 5,0,2,4,7,9 }, { 6,0,3,5,6,7,10 } };
inline int degree (int scale, int d)
{
    const int* s = kSteps[std::max (0, std::min (NSCALE - 1, scale))]; const int n = s[0]; const int o = (d >= 0 ? d : d - n + 1) / n;
    return o * 12 + s[1 + d - o * n];
}

struct Meta { const char* id; const char* name; float min, max, def, step; const char* choices; };
static const Meta kGlobal[NG] = {
    { "bpm", "BPM", 40, 240, 124, 0.1f, "" }, { "host", "Host Sync", 0, 1, 1, 1, "" }, { "tune", "Global Tune", -24, 24, 0, 1, "" },
    { "root", "Root Key", 0, 11, 0, 1, "C|C#|D|D#|E|F|F#|G|G#|A|A#|B" }, { "scale", "Scale", 0, NSCALE - 1, 2, 1, "Chromatic|Major|Minor|Dorian|Phrygian|Lydian|Mixolydian|Harmonic Minor|Minor Pentatonic|Major Pentatonic|Blues" },
    { "swing", "Swing", 0, 1, 0, 0, "" }, { "len", "Steps", 1, NSTEP, 16, 1, "" }, { "master", "Master", 0, 1, 0.75f, 0, "" }, { "drive", "Tube Drive", 0, 1, 0.25f, 0, "" },
    { "dtime", "Delay Time", 0, 5, 3, 1, "1/32|1/16|1/8|3/16|1/4|3/8" }, { "dfb", "Delay Feedback", 0, 0.9f, 0.35f, 0, "" }, { "rsize", "Reverb Size", 0, 1, 0.5f, 0, "" },
    { "chorus", "Chorus", 0, 1, 0, 0, "" }, { "crush", "Decimator", 0, 1, 0, 0, "" }, { "accent", "Accent", 0, 1, 0.5f, 0, "" } };
static const Meta kPart[NPP] = {
    { "model", "Model", 0, 7, 0, 1, "1|2|3|4|5|6|7|8" }, { "tune", "Pitch", -24, 24, 0, 1, "" }, { "decay", "Decay", 0, 1, 0.45f, 0, "" }, { "cut", "Cutoff", 0, 1, 1, 0, "" },
    { "res", "Resonance", 0, 1, 0.1f, 0, "" }, { "env", "Filter Env", -1, 1, 0, 0, "" }, { "drive", "Drive", 0, 1, 0.1f, 0, "" }, { "level", "Level", 0, 1, 0.75f, 0, "" },
    { "pan", "Pan", -1, 1, 0, 0, "" }, { "dly", "Delay Send", 0, 1, 0, 0, "" }, { "rev", "Reverb Send", 0, 1, 0, 0, "" }, { "color", "Color", 0, 1, 0.5f, 0, "" },
    { "mute", "Mute", 0, 1, 0, 1, "" }, { "solo", "Solo", 0, 1, 0, 1, "" } };
inline const Meta& meta (int i) { return i < NG ? kGlobal[i] : kPart[(i - NG) % NPP]; }
inline float clampP (int i, float v) { const auto& m = meta (i); v = std::max (m.min, std::min (m.max, v)); return m.step >= 1 ? std::round (v) : v; }

struct State
{
    float P[NP]; float S[NS];
    float& s (int part, int step, int f) { return S[(part * NSTEP + step) * NF + f]; }
    float s (int part, int step, int f) const { return S[(part * NSTEP + step) * NF + f]; }
};

struct Rng
{
    uint32_t x; explicit Rng (uint32_t seed) : x (seed * 2654435761u + 0x9e3779b9u) { for (int i = 0; i < 4; ++i) next(); }
    uint32_t next() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
    float f() { return (next() >> 8) / 16777216.f; }
    float r (float a, float b) { return a + (b - a) * f(); }
    int i (int n) { return (int) (next() % (uint32_t) n); }
    bool p (float c) { return f() < c; }
};

constexpr int NSTYLE = 10;
static const char* const kStyle[NSTYLE] = { "House", "Techno", "Electro", "Hip Hop", "Drum & Bass", "Trance", "Breakbeat", "Dub", "Minimal", "Acid" };
static const float kTempo[NSTYLE] = { 124, 134, 128, 90, 172, 138, 132, 122, 126, 130 };
static const char* const kWordA[20] = { "Amber","Copper","Night","Neon","Velvet","Rust","Chrome","Solar","Deep","Hollow","Static","Magma","Cobalt","Ivory","Smoke","Wire","Ember","Glass","Iron","Lunar" };
static const char* const kWordB[20] = { "Drive","Pulse","Room","Signal","Engine","Valve","Circuit","Tide","Motor","Field","Coil","Ritual","Shift","Cellar","Arc","Bloom","Freight","Mirror","Orbit","Furnace" };
inline std::string presetName (bool seq, int n)
{
    const int st = n / 20, k = n % 20;
    return std::string (kStyle[st]) + " " + kWordA[(k + st * 3 + (seq ? 7 : 0)) % 20] + " " + kWordB[(k * 7 + st + (seq ? 4 : 0)) % 20];
}

// ---------- Klang-Kit: nur Part-Parameter und Effekte, Tempo/Tonart bleiben
inline void makeKit (float* P, Rng& r, int st)
{
    const bool hard = st == 1 || st == 2 || st == 9, soft = st == 3 || st == 7 || st == 8;
    for (int t = 0; t < NPART; ++t)
    {
        auto set = [&] (int p, float v) { P[PI (t, p)] = clampP (PI (t, p), v); };
        for (int p = 0; p < NPP; ++p) set (p, kPart[p].def);
        set (pMODEL, (float) r.i (8)); set (pCOLOR, r.f()); set (pDRIVE, r.r (0, hard ? .6f : .25f));
        switch (t)
        {
            case 0: set (pDECAY, r.r (.3f, hard ? .6f : .75f)); set (pLEVEL, .9f); break;
            case 1: case 5: set (pDECAY, r.r (.25f, .55f)); set (pTUNE, (float) (r.i (9) - 4)); set (pREV, r.r (0, .35f)); set (pLEVEL, .7f); break;
            case 2: set (pDECAY, r.r (.08f, .25f)); set (pLEVEL, r.r (.4f, .6f)); set (pPAN, r.r (-.3f, .3f)); set (pTUNE, (float) (r.i (9) - 4)); break;
            case 3: set (pDECAY, r.r (.3f, .6f)); set (pLEVEL, r.r (.35f, .55f)); set (pPAN, r.r (-.3f, .3f)); break;
            case 4: set (pDECAY, r.r (.6f, .9f)); set (pLEVEL, .35f); set (pREV, r.r (.1f, .4f)); break;
            case 6: case 7: case 8: set (pTUNE, (float) (r.i (25) - 12)); set (pDECAY, r.r (.1f, .5f)); set (pPAN, r.r (-.7f, .7f)); set (pLEVEL, r.r (.35f, .65f)); set (pDLY, r.p (.4f) ? r.r (.1f, .45f) : 0); set (pREV, r.r (0, .3f)); break;
            case 9:  set (pMODEL, (float) (st == 9 ? r.i (2) : r.i (7))); set (pCUT, r.r (.25f, .6f)); set (pRES, r.r (.1f, st == 9 ? .9f : .55f)); set (pENV, r.r (.1f, .7f)); set (pDECAY, r.r (.2f, .6f)); set (pLEVEL, .65f); break;
            case 10: set (pMODEL, (float) r.i (7)); set (pTUNE, r.p (.6f) ? 12.f : 0.f); set (pCUT, r.r (.4f, .85f)); set (pRES, r.r (0, .45f)); set (pENV, r.r (-.2f, .6f)); set (pDECAY, r.r (.2f, .7f)); set (pLEVEL, .45f); set (pDLY, r.r (.1f, .5f)); set (pREV, r.r (.05f, .4f)); set (pPAN, r.r (-.25f, .25f)); break;
            case 11: set (pDECAY, r.r (.4f, .9f)); set (pLEVEL, .5f); set (pCUT, r.r (.6f, 1)); set (pTUNE, soft ? (float) -r.i (4) : 0.f); break;
        }
    }
    P[gDRIVE] = r.r (.1f, hard ? .65f : .35f); P[gDTIME] = (float) (1 + r.i (5)); P[gDFB] = r.r (.2f, st == 7 ? .7f : .5f); P[gRSIZE] = r.r (.25f, st == 7 ? .85f : .65f);
    P[gCHORUS] = r.p (.3f) ? r.r (.15f, .6f) : 0; P[gCRUSH] = r.p (.12f) ? r.r (.1f, .35f) : 0; P[gACCENT] = r.r (.35f, .75f);
}

// ---------- Sequenz für eine Spur
inline void makePart (State& a, Rng& r, int st, int t)
{
    for (int i = 0; i < NSTEP; ++i) { a.s (t, i, fON) = 0; a.s (t, i, fNOTE) = 0; a.s (t, i, fGATE) = .7f; a.s (t, i, fMOT) = 0; a.s (t, i, fROLL) = 1; }
    const int len = (int) a.P[gLEN];
    const int variant = r.i (4), density = r.i (3);
    int motif[16], on[16] = {}; for (int i = 0; i < 16; ++i) motif[i] = r.p (.5f) ? 0 : (int) (r.i (9)) - 3;
    auto hit = [&] (int i, int v = 1) { on[i & 15] = std::max (on[i & 15], v); };
    const bool four = st == 0 || st == 1 || st == 5 || st == 7 || st == 8 || st == 9;
    switch (t)
    {
        case 0: if (four) { for (int i = 0; i < 16; i += 4) hit (i, 2); if (r.p (.25f)) hit (14); }
                else if (st == 4) { hit (0, 2); hit (10, 2); if (variant > 1) hit (11); }
                else { hit (0, 2); hit (st == 3 ? 7 : 6); hit (10, 2); if (r.p (.5f)) hit (variant * 4 + 3); } break;
        case 1: if (! four || st == 0) { hit (4, 2); hit (12, 2); if (st == 4 || st == 6) { if (r.p (.7f)) hit (7); if (r.p (.6f)) hit (9); if (r.p (.5f)) hit (15); } } else if (r.p (.3f)) hit (12); break;
        case 2: for (int i = 0; i < 16; ++i) if (density == 2 ? true : density == 1 ? i % 2 == 0 : i % 4 == 2) hit (i, i % 4 == 2 ? 2 : 1); if (r.p (.4f)) on[r.i (16)] = 0; break;
        case 3: if (four) { for (int i = 2; i < 16; i += 4) if (variant != 0 || i == 14) hit (i); } else if (r.p (.6f)) hit (r.p (.5f) ? 10 : 14); break;
        case 4: if (r.p (.35f)) hit (0); break;
        case 5: if (four && st != 0) { hit (4, 2); hit (12, 2); } else if (r.p (.3f)) { hit (12); if (r.p (.4f)) hit (15); } break;
        case 6: case 7: case 8: { const float d = t == 6 ? .22f : t == 7 ? .14f : .08f; for (int i = 0; i < 16; ++i) if (i % 4 != 0 && r.p (st == 8 ? d * .7f : d)) hit (i); } break;
        case 9:  for (int i = 0; i < 16; ++i) if (st == 9 ? r.p (.75f) : (i % 4 == 2 && four) || r.p (four ? .18f : .25f)) hit (i, r.p (.2f) ? 2 : 1); if (! four) hit (0, 2); break;
        case 10: if (r.p (.75f)) { if (st == 5) { for (int i = 0; i < 16; ++i) if (i % 3 == 0 || r.p (.2f)) hit (i); } else for (int i = 0; i < 16; ++i) if (r.p (st == 8 ? .08f : .16f)) hit (i); } break;
        case 11: if (st == 6 || st == 3 || (st == 4 && r.p (.5f)) || r.p (.15f)) for (int i = 0; i < 16; i += 2) if (r.p (.8f)) hit (i); break;
    }
    const float gate = t == 10 && r.p (.4f) ? 2.5f : .7f;
    for (int i = 0; i < len && i < NSTEP; ++i)
    {
        const int k = i % 16, bar = i / 16; int v = on[k];
        if (bar % 4 == 3 && k >= 12 && (t == 1 || t >= 6) && t < 9 && r.p (.25f)) v = 1;   // Fill
        if (! v) continue;
        a.s (t, i, fON) = (float) v; a.s (t, i, fGATE) = gate;
        if (t == 9)  { a.s (t, i, fNOTE) = (float) (st == 9 ? motif[k] + (r.p (.15f) ? 7 : 0) : (motif[k] > 2 || k % 4 == 0 ? 0 : motif[k])); if (st == 9 && r.p (.25f)) a.s (t, i, fGATE) = 1.4f; a.s (t, i, fMOT) = st == 9 ? r.r (-.25f, .35f) : 0; }
        if (t == 10) a.s (t, i, fNOTE) = (float) (motif[(k + 5) % 16] + 2);
        if (t == 11) a.s (t, i, fNOTE) = (float) (r.p (.7f) ? k : r.i (16));
        if (t == 2 && r.p (.05f)) a.s (t, i, fROLL) = (float) (2 + r.i (2));
    }
}
inline void makeSeq (State& a, Rng& r, int st) { for (int t = 0; t < NPART; ++t) makePart (a, r, st, t); }

// Freier Zufall ohne Stilvorlagen: jede Spur bekommt ihr eigenes Rhythmusprinzip
inline void wildPart (State& a, Rng& r, int t)
{
    for (int i = 0; i < NSTEP; ++i) { a.s (t, i, fON) = 0; a.s (t, i, fNOTE) = 0; a.s (t, i, fGATE) = .7f; a.s (t, i, fMOT) = 0; a.s (t, i, fROLL) = 1; }
    const int len = std::max (1, std::min (NSTEP, (int) a.P[gLEN]));
    const bool synth = t == 9 || t == 10;
    const int cycle = t == 0 || t == 1 ? 16 : r.p (.65f) ? 16 : 3 + r.i (14);       // ungerade Zyklen verschieben sich gegen den Takt
    const float dens = t == 0 ? r.r (.15f, .4f) : t == 1 || t == 5 ? r.r (.06f, .25f) : t == 2 ? r.r (.25f, .95f) : t == 4 ? r.r (0, .08f) : synth ? r.r (.15f, t == 9 ? .75f : .45f) : r.r (.05f, .35f);
    const bool euclid = r.p (.5f); const int hits = std::max (1, (int) (dens * cycle + .5f)), rot = r.i (cycle);
    int on[16] = {}, note[16] = {};
    int walk = r.i (5) - 2;
    for (int i = 0; i < cycle; ++i)
    {
        on[i] = (euclid ? ((i + rot) * hits) % cycle < hits : r.p (dens)) ? (r.p (.22f) ? 2 : 1) : 0;
        walk = std::max (-7, std::min (9, walk + r.i (5) - 2)); note[i] = r.p (.3f) ? 0 : walk;
    }
    if (t == 0) on[0] = 2;
    if (t == 1 && r.p (.7f)) { on[4] = 2; on[12] = 2; }
    if (t == 4) for (int i = 1; i < cycle; ++i) on[i] = 0;
    const float gate = synth ? (r.p (.3f) ? r.r (1, 3) : r.r (.3f, 1)) : .7f, motion = synth && r.p (.6f) ? r.r (.1f, .4f) : 0;
    for (int i = 0; i < len; ++i)
    {
        const int k = i % cycle; int v = on[k]; const bool vary = i >= 16 && r.p (.08f);
        if (vary && t != 0) v = v ? 0 : 1;
        if (! v) continue;
        a.s (t, i, fON) = (float) v; a.s (t, i, fGATE) = std::round (gate * 4) / 4;
        if (synth) { a.s (t, i, fNOTE) = (float) std::max (-14, std::min (14, note[k] + (vary ? r.i (5) - 2 : 0) + (r.p (.06f) ? 7 : 0))); a.s (t, i, fMOT) = r.r (-motion, motion); }
        if (t == 11) a.s (t, i, fNOTE) = (float) (r.p (.6f) ? i % 16 : r.i (16));
        if ((t == 2 || t >= 6) && t < 9 && r.p (.05f)) a.s (t, i, fROLL) = (float) (2 + r.i (3));
    }
}
inline void wildSeq (State& a, Rng& r)
{
    const float q = r.f(); a.P[gLEN] = q < .4f ? 16.f : q < .8f ? 32.f : 64.f;
    a.P[gSWING] = r.p (.3f) ? r.r (.1f, .5f) : 0;
    for (int t = 0; t < NPART; ++t) wildPart (a, r, t);
    if (r.p (.35f)) for (int s = 0; s < NSTEP; ++s) a.s (11, s, fON) = 0;
}

inline void loadKit (State& a, int n) { n = std::max (0, std::min (NPRESET - 1, n)); Rng r (1000u + (uint32_t) n); makeKit (a.P, r, n / 20); }
inline void loadSeq (State& a, int n)
{
    n = std::max (0, std::min (NPRESET - 1, n)); Rng r (9000u + (uint32_t) n); const int st = n / 20;
    a.P[gLEN] = (float) ((n % 20) % 5 == 4 ? 64 : (n % 20) % 5 >= 2 ? 32 : 16);
    a.P[gBPM] = kTempo[st] + (float) (r.i (7) - 3); a.P[gSWING] = st == 3 ? r.r (.25f, .6f) : st == 0 ? r.r (0, .3f) : 0;
    makeSeq (a, r, st);
}
inline void initState (State& a)
{
    for (int i = 0; i < NP; ++i) a.P[i] = meta (i).def;
    std::memset (a.S, 0, sizeof a.S); loadKit (a, 0); loadSeq (a, 0);
}

// Befehle der Oberfläche, die Plugin und Browser gleich behandeln
enum Op { opSET, opSTEP, opKIT, opSEQ, opRNDALL, opRNDSEQ, opRNDKIT, opCLEAR, opRNDPART, opCOPYPAGE };
inline void command (State& a, int op, int i, int j, int k, float v, uint32_t seed)
{
    Rng r (seed);
    if (op == opSET && i >= 0 && i < NP) a.P[i] = clampP (i, v);
    else if (op == opSTEP && i >= 0 && i < NPART && j >= 0 && j < NSTEP && k >= 0 && k < NF) a.s (i, j, k) = v;
    else if (op == opKIT) { loadKit (a, i); loadSeq (a, i); }     // jedes Sound-Preset hat seine eigene Sequenz
    else if (op == opSEQ) loadSeq (a, i);
    else if (op == opRNDALL) { const int st = r.i (NSTYLE); makeKit (a.P, r, st); wildSeq (a, r); }
    else if (op == opRNDSEQ) wildSeq (a, r);
    else if (op == opRNDKIT) makeKit (a.P, r, r.i (NSTYLE));
    else if (op == opCLEAR) { for (int t = 0; t < NPART; ++t) if (i < 0 || i == t) for (int s = 0; s < NSTEP; ++s) a.s (t, s, fON) = 0; }
    else if (op == opRNDPART && i >= 0 && i < NPART) wildPart (a, r, i);
    else if (op == opCOPYPAGE) { for (int t = 0; t < NPART; ++t) for (int s = 16; s < NSTEP; ++s) for (int f = 0; f < NF; ++f) a.s (t, s, f) = a.s (t, s % 16, f); }
}

inline std::string metaJson()
{
    std::string o = "{\"ng\":" + std::to_string (NG) + ",\"npp\":" + std::to_string (NPP) + ",\"params\":[";
    for (int i = 0; i < NG + NPP; ++i)
    {
        const auto& m = i < NG ? kGlobal[i] : kPart[i - NG]; char b[320];
        std::snprintf (b, sizeof b, "%s{\"id\":\"%s\",\"name\":\"%s\",\"min\":%g,\"max\":%g,\"def\":%g,\"step\":%g,\"choices\":\"%s\"}", i ? "," : "", m.id, m.name, m.min, m.max, m.def, m.step, m.choices); o += b;
    }
    o += "],\"parts\":["; for (int t = 0; t < NPART; ++t) o += std::string (t ? "," : "") + "\"" + kPartName[t] + "\"";
    for (int q = 0; q < 2; ++q) { o += q ? "],\"seqs\":[" : "],\"kits\":["; for (int n = 0; n < NPRESET; ++n) o += std::string (n ? "," : "") + "\"" + presetName (q == 1, n) + "\""; }
    o += "],\"scales\":["; for (int s = 0; s < NSCALE; ++s) { o += s ? ",[" : "["; for (int n = 0; n < kSteps[s][0]; ++n) o += std::string (n ? "," : "") + std::to_string (kSteps[s][n + 1]); o += "]"; }
    return o + "]}";
}
}
