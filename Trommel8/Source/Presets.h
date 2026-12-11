// TROMMEL-8 – Werks-Presets: 10 Genres x 20 Presets, regelbasiert erzeugt
// (Klang-Rollen je Kanal + genretypische Muster, mit festem Zufallssamen -> immer gleich).
#pragma once
#include "DrumEngine.h"
#include <string>
#include <vector>

namespace t8
{
struct PresetData
{
    std::string name, genre;
    float knobs[kVoices][kKnobs] {};
    float vol[kVoices] {};
    float pan[kVoices] {};
    bool open[kVoices] {};
    uint32_t bits[kVoices] {};
    int len[kVoices] {};
    float swing = 0.5f, accent = 0.5f, bpm = 124.0f;
    bool choke = true;
};

// Grundeinstellung (entspricht einem frisch geladenen Plugin)
inline PresetData initPreset()
{
    PresetData p;
    p.name = "Init"; p.genre = "Init";
    const auto pat = defaultPattern();
    for (int v = 0; v < kVoices; ++v)
    {
        for (int k = 0; k < kKnobs; ++k) p.knobs[v][k] = knobDefault (v, k);
        p.vol[v] = kLevelDefault; p.pan[v] = 0.5f; p.open[v] = v == Hat2;
        p.bits[v] = pat.bits[(size_t) v]; p.len[v] = pat.len[(size_t) v];
    }
    p.bpm = 120.0f;
    return p;
}

namespace presets
{
using K7 = std::array<float, kKnobs>;

// --- Klang-Rollen (Reglerwerte in der Reihenfolge des jeweiligen Kanals) ---
// Drum 1 / Drum 2: Decay, Pitch, Bend, Attack, FM Int, FM Freq, Wave
enum DrumRole { TomLow, Conga, Bongo, Wood, MetalPerc, Rumble, Blip, ZapPerc, Tom808, NumDrumRoles };
inline K7 drumRole (int r)
{
    static const K7 t[NumDrumRoles] = {
        K7 { .60f, .30f, .62f, .30f, .00f, .50f, .05f },
        K7 { .45f, .50f, .56f, .50f, .00f, .50f, .10f },
        K7 { .38f, .62f, .55f, .55f, .00f, .50f, .10f },
        K7 { .25f, .75f, .50f, .75f, .00f, .50f, .30f },
        K7 { .40f, .55f, .50f, .40f, .55f, .82f, .00f },
        K7 { .72f, .12f, .55f, .10f, .15f, .20f, .35f },
        K7 { .30f, .80f, .65f, .40f, .10f, .60f, .05f },
        K7 { .45f, .55f, .92f, .30f, .00f, .50f, .20f },
        K7 { .50f, .40f, .60f, .35f, .00f, .50f, .00f } };
    return t[r];
}
// Multi: Decay, Pitch, Bend, Attack, Pitch 2, Pitch 3, Highpass
enum MultiRole { Cowbell, ChordMinor, ChordStab, DubFifth, MZap, MBlip, MMetal, Laser, NumMultiRoles };
inline K7 multiRole (int r)
{
    static const K7 t[NumMultiRoles] = {
        K7 { .60f, .61f, .50f, .20f, .72f, .00f, .30f },
        K7 { .55f, .40f, .50f, .10f, .875f, .708f, .25f },
        K7 { .42f, .45f, .50f, .15f, .875f, .708f, .35f },
        K7 { .62f, .32f, .50f, .05f, .708f, .00f, .20f },
        K7 { .40f, .60f, .90f, .30f, .00f, .00f, .30f },
        K7 { .30f, .75f, .55f, .50f, .00f, .00f, .45f },
        K7 { .45f, .70f, .50f, .30f, .93f, .61f, .50f },
        K7 { .50f, .70f, .95f, .20f, .85f, .00f, .40f } };
    return t[r];
}
// Snare: Dec Rev, Reverb, Dec Noise, Noise, Attack, Reso, Filter
enum SnareRole { Snare808, SnareTight, Rim, DubSnare, SnapClick, NumSnareRoles };
inline K7 snareRole (int r)
{
    static const K7 t[NumSnareRoles] = {
        K7 { .40f, .15f, .60f, .60f, .60f, .75f, .21f },
        K7 { .30f, .10f, .45f, .65f, .55f, .70f, .28f },
        K7 { .30f, .10f, .25f, .10f, .80f, .88f, .60f },
        K7 { .70f, .55f, .55f, .50f, .55f, .75f, .22f },
        K7 { .30f, .05f, .20f, .40f, .70f, .60f, .45f } };
    return t[r];
}
// Clap: Dec Rev, Reverb, Clap, Color, Noise, Reso, Filter
enum ClapRole { ClapStd, ClapBig, ClapTight, ClapSnap, ClapDub, NumClapRoles };
inline K7 clapRole (int r)
{
    static const K7 t[NumClapRoles] = {
        K7 { .35f, .25f, .60f, .60f, .50f, .30f, .50f },
        K7 { .60f, .45f, .70f, .50f, .60f, .35f, .45f },
        K7 { .25f, .10f, .45f, .70f, .30f, .25f, .55f },
        K7 { .20f, .10f, .00f, .80f, .20f, .40f, .62f },
        K7 { .75f, .60f, .60f, .40f, .50f, .30f, .40f } };
    return t[r];
}
// Hi-Hat: Decay, Filter, Bend, Attack, Reso, Mix, Pitch
enum HatRole { Hat808, HatBright, Shaker, HatDark, Ride, HatMetal, NumHatRoles };
inline K7 hatRole (int r)
{
    static const K7 t[NumHatRoles] = {
        K7 { .40f, .78f, .50f, .30f, .20f, .55f, .50f },
        K7 { .35f, .88f, .50f, .40f, .30f, .60f, .60f },
        K7 { .30f, .68f, .50f, .10f, .10f, .12f, .50f },
        K7 { .45f, .65f, .50f, .20f, .15f, .50f, .40f },
        K7 { .70f, .80f, .55f, .30f, .25f, .70f, .55f },
        K7 { .40f, .82f, .50f, .40f, .35f, .85f, .65f } };
    return t[r];
}

struct Genre
{
    const char* name;
    float bpmLo, bpmHi, swingLo, swingHi, accent;
    K7 kick;
    std::vector<int> drum1, drum2, multi, snare, clap, hat1, hat2;
    const char* wordsA[8];
    const char* wordsB[8];
    int id;
};

enum GenreId { TechHouse, DeepHouse, DubTechno, MicroHouse, Minimal, Rominimal, Techno, Electro, Breaks, Downtempo, NumGenres };

inline const std::vector<Genre>& genres()
{
    static const std::vector<Genre> g = {
        { "Tech House", 124, 128, .54f, .60f, .45f, K7 { .55f, .32f, .45f, .45f, .15f, .20f, .45f },
          { Conga, Bongo, Wood, Tom808 }, { Bongo, Wood, MetalPerc }, { Cowbell, MBlip, ChordStab }, { Rim, SnareTight }, { ClapStd, ClapTight },
          { Hat808, HatBright, Shaker }, { Hat808, HatBright },
          { "Warehouse", "Groove", "Jackin", "Basement", "Sunset", "Rolling", "Tight", "Bumpin" },
          { "Bounce", "Shuffle", "Tool", "Swing", "Jam", "Workout", "Motion", "Drive" }, TechHouse },
        { "Deep House", 118, 124, .55f, .62f, .35f, K7 { .60f, .28f, .35f, .55f, .05f, .10f, .25f },
          { Conga, Bongo, TomLow }, { Bongo, Wood }, { ChordMinor, ChordStab, DubFifth }, { Rim, Snare808 }, { ClapBig, ClapStd },
          { Shaker, HatDark, Hat808 }, { HatDark, Hat808, Ride },
          { "Velvet", "Midnight", "Soft", "Late", "Warm", "Hazy", "Lagoon", "Amber" },
          { "Lounge", "Glow", "Pulse", "Drift", "Hours", "Session", "Tides", "Dreams" }, DeepHouse },
        { "Dub Techno", 118, 128, .50f, .54f, .30f, K7 { .70f, .25f, .35f, .55f, .10f, .05f, .20f },
          { Rumble, TomLow }, { Wood, MetalPerc, Blip }, { DubFifth, ChordMinor, ChordStab }, { DubSnare, Rim }, { ClapDub, ClapBig },
          { HatDark, Shaker }, { HatDark, Ride },
          { "Fog", "Echo", "Concrete", "Distant", "Deep", "Grey", "Harbor", "Static" },
          { "Chamber", "Stab", "Space", "Signal", "Dub", "Haze", "Station", "Current" }, DubTechno },
        { "Micro House", 120, 126, .56f, .65f, .50f, K7 { .40f, .35f, .50f, .35f, .10f, .30f, .60f },
          { Blip, Wood, Bongo }, { Wood, Blip, MetalPerc }, { MBlip, MZap, Cowbell }, { SnapClick, Rim }, { ClapSnap, ClapTight },
          { HatBright, Shaker, HatMetal }, { Hat808, HatBright },
          { "Tiny", "Click", "Crumb", "Pixel", "Glitch", "Fizzy", "Nano", "Pocket" },
          { "Clicks", "Bits", "Shuffle", "Sprinkle", "Jitter", "Pops", "Funk", "Dots" }, MicroHouse },
        { "Minimal", 124, 130, .50f, .56f, .40f, K7 { .45f, .33f, .45f, .40f, .10f, .20f, .55f },
          { Wood, Blip, MetalPerc }, { MetalPerc, Blip, Wood }, { MBlip, MMetal, Cowbell }, { SnapClick, Rim }, { ClapSnap, ClapTight },
          { Hat808, HatMetal, Shaker }, { Hat808, HatDark },
          { "Bare", "Clean", "Thin", "Linear", "Mono", "Dry", "Lean", "Reduced" },
          { "Loop", "Line", "Grid", "Cycle", "Frame", "Pulse", "Step", "Form" }, Minimal },
        { "Rominimal", 124, 128, .56f, .64f, .35f, K7 { .50f, .30f, .40f, .45f, .05f, .15f, .40f },
          { Conga, Bongo, Wood }, { Wood, TomLow, Bongo }, { MBlip, ChordStab, Cowbell }, { Rim, SnapClick }, { ClapStd, ClapSnap },
          { Shaker, Hat808 }, { HatDark, Hat808 },
          { "Carpathian", "Danube", "Forest", "Rolling", "Sunday", "Slow", "Wooden", "Twisted" },
          { "Roll", "Groove", "Walk", "Swing", "Tale", "Path", "Hypnosis", "Wander" }, Rominimal },
        { "Techno", 128, 138, .50f, .52f, .55f, K7 { .55f, .30f, .55f, .45f, .35f, .25f, .55f },
          { Rumble, TomLow }, { MetalPerc, Wood }, { MMetal, MZap, Laser }, { SnareTight, Snare808 }, { ClapStd, ClapBig },
          { Hat808, HatBright, HatMetal }, { Hat808, Ride },
          { "Steel", "Iron", "Black", "Raw", "Heavy", "Tunnel", "Industrial", "Night" },
          { "Machine", "Drive", "Rumble", "Hammer", "Engine", "Pressure", "Force", "Plant" }, Techno },
        { "Electro", 118, 130, .50f, .52f, .55f, K7 { .65f, .27f, .55f, .60f, .20f, .10f, .40f },
          { Tom808, ZapPerc }, { ZapPerc, Blip }, { MZap, Laser, Cowbell }, { Snare808, SnareTight }, { ClapStd, ClapTight },
          { Hat808, HatBright }, { Hat808, HatMetal },
          { "Robot", "Chrome", "Neon", "Cyber", "Laser", "Vector", "Orbit", "Circuit" },
          { "Funk", "Breaker", "Pulse", "Bounce", "Signal", "Beam", "Lock", "Wave" }, Electro },
        { "Breaks", 126, 138, .50f, .56f, .50f, K7 { .50f, .33f, .45f, .45f, .25f, .30f, .50f },
          { Tom808, Conga }, { Bongo, Wood }, { Cowbell, MZap, MBlip }, { SnareTight, Snare808 }, { ClapStd, ClapTight },
          { Hat808, HatBright, Shaker }, { Hat808, Ride },
          { "Broken", "Street", "Chopped", "Funky", "Loose", "Skippy", "Rough", "Dusty" },
          { "Break", "Beat", "Breaker", "Groove", "Skip", "Shuffle", "Cut", "Loop" }, Breaks },
        { "Downtempo", 84, 100, .58f, .66f, .40f, K7 { .60f, .30f, .40f, .50f, .20f, .20f, .30f },
          { Conga, TomLow, Bongo }, { Bongo, Wood }, { ChordMinor, DubFifth, MBlip }, { Snare808, DubSnare, Rim }, { ClapBig, ClapStd },
          { Shaker, HatDark }, { HatDark, Ride },
          { "Lazy", "Smoky", "Rainy", "Mellow", "Velour", "Sleepy", "Hazy", "Vinyl" },
          { "Afternoon", "Sway", "Nod", "Haze", "Walk", "Ritual", "Bloom", "Dusk" }, Downtempo } };
    return g;
}

inline float clamp01 (float x) { return std::max (0.0f, std::min (1.0f, x)); }

// --- Muster je Genre ---
inline void makePattern (int g, Rng& r, PresetData& p)
{
    for (auto& b : p.bits) b = 0;
    for (auto& l : p.len) l = kSteps;
    auto S = [&] (int v, int s, bool acc = false) { p.bits[v] |= 1u << s; if (acc) p.bits[v] |= 1u << (16 + s); };
    auto P = [&] (int v, int s, float prob, float accProb = 0.0f) { if (r.uni() < prob) S (v, s, r.uni() < accProb); };
    auto four = [&] { S (Kick, 0, true); S (Kick, 4); S (Kick, 8, true); S (Kick, 12); };
    auto offHats = [&] (int v) { for (int s : { 2, 6, 10, 14 }) S (v, s); };
    auto pick = [&] (std::initializer_list<int> l) { std::vector<int> v (l); return v[(size_t) (r.uni() * (float) v.size()) % v.size()]; };

    switch (g)
    {
        case TechHouse:
            four(); P (Kick, 14, .2f); P (Kick, 15, .1f);
            S (Clap, 4); S (Clap, 12, true); P (Clap, 15, .15f);
            for (int s : { 3, 7, 10, 14 }) P (Snare, s, .3f);
            offHats (Hat2);
            for (int s = 0; s < 16; ++s) P (Hat1, s, s % 2 ? .7f : .35f, s % 4 == 3 ? .5f : 0.f);
            for (int s : { 3, 6, 9, 11, 13 }) P (Drum1, s, .45f, .3f);
            for (int s : { 1, 7, 10, 15 }) P (Drum2, s, .3f);
            P (Multi, 7, .3f); P (Multi, 15, .2f); P (Multi, 10, .15f);
            if (r.uni() < .25f) p.len[Drum2] = 12;
            break;
        case DeepHouse:
            four();
            S (Clap, 4); S (Clap, 12);
            P (Snare, 7, .35f); P (Snare, 15, .35f); P (Snare, 10, .2f);
            offHats (Hat2);
            for (int s = 0; s < 16; ++s) P (Hat1, s, .75f, s % 4 == 2 ? .6f : 0.f);
            { int n = 0; for (int s : { 3, 6, 10, 11, 14 }) if (r.uni() < .45f && n < 3) { S (Multi, s, n == 0); ++n; } if (n == 0) S (Multi, 6); }
            for (int s : { 3, 11, 14 }) P (Drum1, s, .4f);
            for (int s = 1; s < 16; s += 2) P (Drum2, s, .15f);
            if (r.uni() < .3f) p.len[Multi] = 14;   // Stab-Loop über 14 Steps
            break;
        case DubTechno:
            four();
            offHats (Hat2);
            for (int s = 1; s < 16; s += 2) P (Hat1, s, .5f);
            {
                const int st = pick ({ 3, 2, 7, 10, 6 });
                S (Multi, st, true);
                if (st + 3 < 16) P (Multi, st + 3, .7f);
                if (st + 6 < 16) P (Multi, st + 6, .45f);
                p.len[Multi] = pick ({ 16, 12, 14, 16, 10 });
            }
            P (Snare, 12, .5f); P (Snare, 15, .15f);
            P (Clap, 4, .3f); P (Clap, 12, .5f);
            for (int s = 1; s < 16; s += 2) P (Drum1, s, .2f);
            for (int s = 0; s < 16; ++s) P (Drum2, s, .08f);
            if (r.uni() < .4f) p.len[Drum2] = pick ({ 7, 11, 13 });
            break;
        case MicroHouse:
            S (Kick, 0, true); S (Kick, 8); P (Kick, 4, .7f); P (Kick, 12, .7f);
            for (int s : { 7, 10, 14 }) P (Kick, s, .2f);
            P (Snare, 4, .6f); P (Snare, 12, .6f, .5f);
            for (int s = 1; s < 16; s += 2) P (Snare, s, .15f);
            P (Clap, 12, .5f);
            for (int s = 0; s < 16; ++s) P (Hat1, s, .55f, .3f);
            for (int s : { 2, 6, 10, 14 }) P (Hat2, s, .3f);
            for (int s = 0; s < 16; ++s) { P (Drum1, s, .3f, .3f); P (Drum2, s, .25f); P (Multi, s, .15f); }
            for (int v : { Drum1, Drum2, Multi, Hat1 }) if (r.uni() < .35f) p.len[v] = pick ({ 12, 14, 15, 10, 13 });
            break;
        case Minimal:
            four();
            if (r.uni() < .5f) S (Clap, 12); else { S (Snare, 4); S (Snare, 12, true); }
            if (r.uni() < .6f) offHats (Hat1); else for (int s = 0; s < 16; ++s) P (Hat1, s, .45f);
            for (int s : { 2, 6, 10, 14 }) P (Hat2, s, .4f);
            for (int s = 0; s < 16; ++s) { P (Drum1, s, .22f, .3f); P (Drum2, s, .18f); P (Multi, s, .12f); }
            p.len[Drum1] = pick ({ 12, 14, 7, 16 });
            p.len[Multi] = pick ({ 10, 12, 13, 16 });
            if (r.uni() < .3f) p.len[Drum2] = pick ({ 9, 11, 15 });
            break;
        case Rominimal:
            S (Kick, 0, true); P (Kick, 4, .8f); S (Kick, 8); P (Kick, 12, .75f);
            P (Kick, 10, .3f); P (Kick, 14, .25f); P (Kick, 7, .15f);
            for (int s = 0; s < 16; ++s) P (Hat1, s, .6f, s % 4 == 2 ? .4f : 0.f);
            for (int s : { 2, 6, 10, 14 }) P (Hat2, s, .6f);
            for (int s : { 3, 7, 11, 13 }) P (Snare, s, .3f);
            P (Clap, 4, .4f); P (Clap, 12, .6f);
            for (int s = 0; s < 16; ++s) { P (Drum1, s, .3f, .25f); P (Drum2, s, .2f); P (Multi, s, .12f); }
            for (int v : { Drum1, Drum2, Multi }) if (r.uni() < .5f) p.len[v] = pick ({ 13, 15, 11, 14 });
            break;
        case Techno:
            S (Kick, 0, true); S (Kick, 4, true); S (Kick, 8, true); S (Kick, 12, true);
            if (r.uni() < .5f) offHats (Hat1); else for (int s = 0; s < 16; ++s) P (Hat1, s, .6f, s % 4 == 2 ? .6f : 0.f);
            offHats (Hat2);
            P (Clap, 4, .8f); P (Clap, 12, .8f);
            for (int s = 0; s < 16; ++s) if (s % 4 == 2 || s % 4 == 3) P (Drum1, s, .5f);
            for (int s = 0; s < 16; ++s) { P (Drum2, s, .2f); P (Multi, s, .1f); }
            P (Snare, 12, .3f);
            if (r.uni() < .3f) p.len[Drum2] = pick ({ 12, 6, 10 });
            break;
        case Electro:
            S (Kick, 0, true); P (Kick, 6, .7f); P (Kick, 10, .6f); P (Kick, 3, .3f); P (Kick, 11, .3f);
            S (Snare, 4); S (Snare, 12, true);
            P (Clap, 12, .5f);
            for (int s = 0; s < 16; ++s) P (Hat1, s, .85f, s % 2 == 0 ? .5f : 0.f);
            P (Hat2, 14, .4f); P (Hat2, 6, .2f);
            for (int s : { 13, 14, 15 }) P (Drum1, s, .3f);
            for (int s = 0; s < 16; ++s) { P (Drum2, s, .15f); P (Multi, s, .2f); }
            break;
        case Breaks:
            S (Kick, 0, true); S (Kick, 10, true); P (Kick, 7, .4f); P (Kick, 2, .2f);
            S (Snare, 4); S (Snare, 12, true);
            for (int s = 1; s < 16; s += 2) P (Snare, s, .15f);
            P (Snare, 7, .3f); P (Snare, 15, .3f);
            for (int s = 0; s < 16; s += 2) S (Hat1, s, s % 4 == 2);
            for (int s = 1; s < 16; s += 2) P (Hat1, s, .3f);
            P (Hat2, 14, .3f); P (Hat2, 6, .2f);
            P (Clap, 12, .3f);
            for (int s = 0; s < 16; ++s) { P (Drum1, s, .15f); P (Drum2, s, .15f); P (Multi, s, .1f); }
            break;
        case Downtempo:
        default:
            S (Kick, 0, true); P (Kick, 7, .5f); P (Kick, 10, .6f); P (Kick, 3, .2f);
            S (Snare, 8, true); P (Snare, 15, .2f);
            P (Clap, 8, .5f);
            for (int s = 0; s < 16; ++s) P (Hat1, s, s % 2 == 0 ? .8f : .3f);
            P (Hat2, 6, .3f); P (Hat2, 14, .4f);
            for (int s = 0; s < 16; ++s) { P (Drum1, s, .2f); P (Drum2, s, .2f); P (Multi, s, .15f); }
            break;
    }
    if ((p.bits[Kick] & 0xFFFFu) == 0) S (Kick, 0, true);
}

inline PresetData makePreset (const Genre& g, int index)
{
    Rng r; r.s = 0x51ED270Bu + 104729u * (uint32_t) g.id + 7907u * (uint32_t) index;
    for (int i = 0; i < 4; ++i) r.uni();
    PresetData p;
    p.genre = g.name;
    p.bpm = std::round (g.bpmLo + (g.bpmHi - g.bpmLo) * r.uni());
    p.swing = g.swingLo + (g.swingHi - g.swingLo) * r.uni();
    p.accent = clamp01 (g.accent + 0.1f * r.bi());
    p.choke = true;

    auto pickRole = [&r] (const std::vector<int>& l) { return l[(size_t) (r.uni() * (float) l.size()) % l.size()]; };
    auto apply = [&] (int v, const K7& base, float spread, float pitchSpread)
    {
        for (int k = 0; k < kKnobs; ++k)
        {
            const bool isPitch = (v != Snare && v != Clap && v != Hat1 && v != Hat2 && k == 1) || ((v == Hat1 || v == Hat2) && k == 6);
            p.knobs[v][k] = clamp01 (base[(size_t) k] + r.bi() * (isPitch ? pitchSpread : spread));
        }
    };
    apply (Kick, g.kick, 0.05f, 0.04f);
    apply (Drum1, drumRole (pickRole (g.drum1)), 0.06f, 0.12f);
    apply (Drum2, drumRole (pickRole (g.drum2)), 0.06f, 0.12f);
    apply (Multi, multiRole (pickRole (g.multi)), 0.05f, 0.10f);
    apply (Snare, snareRole (pickRole (g.snare)), 0.05f, 0.0f);
    apply (Clap, clapRole (pickRole (g.clap)), 0.05f, 0.0f);
    apply (Hat1, hatRole (pickRole (g.hat1)), 0.05f, 0.08f);
    apply (Hat2, hatRole (pickRole (g.hat2)), 0.05f, 0.08f);
    // Bend-Regler der Akkorde nicht verbiegen
    if (p.knobs[Multi][4] > 0.8f && p.knobs[Multi][5] > 0.6f) p.knobs[Multi][2] = 0.5f;

    static const float vol[kVoices] = { .82f, .62f, .56f, .52f, .66f, .56f, .54f, .66f };
    static const float pan[kVoices] = { .50f, .40f, .62f, .50f, .50f, .44f, .58f, .50f };
    for (int v = 0; v < kVoices; ++v)
    {
        p.vol[v] = clamp01 ((vol[v] + 0.04f * r.bi()) * (g.id == MicroHouse || g.id == Minimal ? 0.88f : 1.0f));
        p.pan[v] = v == Kick ? 0.5f : clamp01 (pan[v] + 0.06f * r.bi());
        p.open[v] = v == Hat2;
    }
    makePattern (g.id, r, p);

    p.name = std::string (g.wordsA[0]); // wird in factory() eindeutig gesetzt
    return p;
}
} // namespace presets

// Alle 200 Werks-Presets (einmalig erzeugt)
inline const std::vector<PresetData>& factoryPresets()
{
    static const std::vector<PresetData> all = []
    {
        std::vector<PresetData> out;
        for (const auto& g : presets::genres())
        {
            // 20 verschiedene Namenspaare aus 8 x 8 Wörtern
            Rng nr; nr.s = 0xC0FFEEu + 31u * (uint32_t) g.id;
            std::vector<int> combos;
            for (int i = 0; i < 64; ++i) combos.push_back (i);
            for (int i = 63; i > 0; --i) std::swap (combos[(size_t) i], combos[(size_t) ((int) (nr.uni() * (float) (i + 1)) % (i + 1))]);
            for (int i = 0; i < 20; ++i)
            {
                auto p = presets::makePreset (g, i);
                const int c = combos[(size_t) i];
                p.name = std::string (g.wordsA[c / 8]) + " " + g.wordsB[c % 8];
                out.push_back (p);
            }
        }
        return out;
    }();
    return all;
}

inline std::vector<std::string> genreNames()
{
    std::vector<std::string> n;
    for (const auto& g : presets::genres()) n.push_back (g.name);
    return n;
}
} // namespace t8
