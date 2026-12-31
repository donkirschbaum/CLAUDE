// GEZEITEN - 256 Presets: 16 Stile, jeder mit eigenem Rezept. Dasselbe Rezept speist auch den Zufall.
#pragma once
#include "Engine.h"
#include "Levels.h"

namespace gz
{
constexpr int kCats = 16, kPerCat = 16, kPresets = kCats * kPerCat;
inline const char* catName (int c)
{
    static const char* n[kCats] = { "Pure Filter", "Wobble", "Acid", "Dub", "Plucked", "Trance Gate", "Drum Loops", "Techno",
                                    "House", "Wide Spaces", "Metal", "Vowels", "Resonators", "Broken", "Ambient", "Playable (MIDI)" };
    return n[c];
}
inline const char* presetName (int i)
{
    static const char* n[kPresets] = {
        "Ebb", "High Tide", "Still Sea", "Horizon Line", "Warm Water", "Long Swell", "Shallows", "Water Level", "Clean Edge", "Amber", "Pebbles", "Tidal Creek", "Floodgate", "Foghorn", "Beacon", "Breakwater",
        "Rowing Boat", "Wave Motion", "Choppy Water", "Seasick", "Surf", "Wobbly Pier", "Countercurrent", "Jellyfish Dance", "Buoy", "Wake", "Listing", "Whirlpool", "Rolling Sea", "Gurgler", "Wave Rider", "Two Stroke",
        "Acid Bath", "Lemon Shark", "Caustic", "Silverfish", "Pliers", "Lime Peel", "Stickleback", "Battery", "Rhubarb", "Sulphur", "Sorrel", "Quicksilver", "Neon Tube", "Toxic Green", "Vinegar Fly", "Lye",
        "Harbour Echo", "Container Dub", "Rusty Quay", "North Chamber", "Underground Garage", "Night Ferry", "Echo Sounder", "Shipyard Fog", "Smoke Signal", "3 AM", "Warehouse", "Tar Barrel", "Floating Dock", "Long Breath", "Quay Wall", "Old Storehouse",
        "Harp Clip", "Dripstone", "Tweezers", "Kalimba Line", "Shell Lime", "String of Pearls", "Pinhead", "Toothpick", "Glass Marble", "Rain Gutter", "Pocket Knife", "Ticker", "Morse Key", "Fishbone", "Clip Monkey", "Thimble",
        "Slatted Frame", "Venetian Blind", "Strobe", "Escalator", "Zebra Crossing", "Timekeeper", "Treadmill", "Punch Card", "Mesh Fence", "Barrier", "Turnstile", "Zipper", "Turn Signal", "Bobbin", "Sewing Machine", "Rapid Fire",
        "Drum Fire", "Crate Knocker", "Wooden Shack", "Rattler", "Lumber Room", "Jackhammer", "Stomper", "Rattlesnake", "Bone Work", "Tin Can Alley", "Woodchopper", "Cobblestone", "Rubble", "Pacemaker", "Hammer Party", "Loud Neighbours",
        "Substation", "Boiler House", "Conveyor", "Turbine", "Shift Change", "Rolling Mill", "Concrete Mixer", "Boiler Room", "High Voltage", "Steel Girder", "North Curve", "Cooling Tower", "Twelve Cylinders", "Pressure Chamber", "Emergency Power", "Light Shaft",
        "Roof Terrace", "Sun Deck", "Old Town Street", "Mirror Ball", "Aperitif", "Beach Bar", "Summer Rain", "Gold Tooth", "Dance Floor", "Kitchen Party", "Convertible", "Roller Skate", "Corner Shop", "Back Yard", "Sunrise", "Encore",
        "Cathedral", "Glacier", "Ice Cave", "Observatory", "Mountain Lake", "Northern Lights", "Indoor Pool", "Mudflats", "Lookout Tower", "Tunnel Vision", "Quarry", "Milky Way", "Cable Car", "High Fog", "Vault", "Wide Country",
        "Tin Box", "Singing Bowl", "Anchor Chain", "Horseshoe", "Saw Blade", "Triangle Hit", "Railway", "Cast Iron", "Wire Rope", "Bell Tower", "Anvil", "Cutlery Box", "Bike Spoke", "Corrugated Iron", "Copper Kettle", "Bunch of Keys",
        "Ventriloquist", "Robot Choir", "Murmur", "Siren", "Ahoy", "Parrot", "Megaphone", "Harmonica", "Bullfrog", "Underwater Talk", "Yawn", "Vowel Swing", "Tongue Twister", "Larynx", "Loudhailer", "Yodeller",
        "Organ Pipe", "Glass Tube", "String Leap", "Didgeridoo", "Deep Well", "Message in a Bottle", "Wind Harp", "Tuning Fork", "Cavity", "Rainstick", "Double Bass", "Bamboo", "Humming Stone", "Zither", "Soundboard", "Clay Pipe",
        "Short Circuit", "Water Damage", "Tape Salad", "Loose Contact", "Total Loss", "Old Radio", "Rust Bucket", "Dead Zone", "Pile of Shards", "Cable Fire", "Bad Pressing", "Bulky Waste", "Fractions", "Jammer", "Pixel Mush", "Shipwreck",
        "Moonrise", "Driftwood", "Morning Haze", "Deep Sea", "Migrating Birds", "Snowfall", "Dreamcatcher", "Island World", "Blue Hour", "Floating Dust", "Seagrass", "Cloud Bank", "High Beam", "Midnight Sun", "Quiet Drift", "Skyline",
        "Whistle", "Sine Bass", "Glass Flute", "Pair of Fifths", "Double Star", "Metal Tongue", "Flute Kettle", "Bass Whistle", "Laser Pointer", "Cowbell", "Magic Wand", "Toad Call", "Ghost Wave", "Bubble Bass", "Wind Chime", "Sonar" };
    return n[i];
}

struct PresetData { std::array<float, kNumParams> p {}; float lane[kLanes][kSteps] {}; };

struct Rand
{
    uint32_t s; explicit Rand (uint32_t seed) : s (hash (seed) | 1) {}
    float f() { s = s * 1664525u + 1013904223u; return (float) (s >> 8) / 16777216.0f; }
    float r (float a, float b) { return a + (b - a) * f(); }
    float lg (float a, float b) { return a * std::pow (b / a, f()); }
    int i (int n) { return (int) (f() * (float) n) % n; }
    bool c (float prob) { return f() < prob; }
    float bi (float a, float b) { return c (0.5f) ? r (a, b) : -r (a, b); }
    int of (std::initializer_list<int> l) { return *(l.begin() + i ((int) l.size())); }
};

inline void euclid (float* out, int hits, int len, int rot) { for (int i = 0; i < kSteps; ++i) out[(i + rot) % kSteps] = ((i % len) * hits) % len < hits ? 1.0f : 0.0f; }

// Melodische bzw. rhythmische Lane: Motiv ueber "len" Steps mit Wiederholung und kleiner Variation
inline void motif (Rand& R, float* out, int style, int len)
{
    float m[16];
    for (int i = 0; i < 16; ++i)
        switch (style)
        {
            case 0: m[i] = R.r (-1, 1); break;                                               // frei
            case 1: m[i] = (i % 4 == 0 ? 0.8f : R.r (-0.8f, 0.2f)); break;                   // Betonung
            case 2: m[i] = R.c (0.35f) ? R.r (0.3f, 1) : -0.6f; break;                       // Spitzen
            case 3: m[i] = 1 - 2 * (float) (i % len) / (float) std::max (1, len - 1); break;   // Treppe ab
            case 4: m[i] = std::sin (2 * kPi * (float) i / (float) len); break;             // Welle
            default: m[i] = (float) (R.i (5) - 2) * 0.4f; break;                             // Stufen
        }
    for (int i = 0; i < kSteps; ++i) out[i] = m[i % len];
    if (R.c (0.7f)) for (int k = 0; k < 3; ++k) out[kSteps - 1 - R.i (6)] = R.r (-1, 1);
}

inline PresetData generate (int cat, uint32_t seed)
{
    PresetData d; Rand R (seed * 2654435761u + (uint32_t) cat * 977u + 5);
    auto& p = d.p;
    for (size_t i = 0; i < kNumParams; ++i) p[i] = params()[i].def;
    auto both = [&] (int k, float v) { p[(size_t) fp (0, k)] = v; p[(size_t) fp (1, k)] = v; };
    struct Two { int k; float a, b; }; struct Lfo { int wa, wb, sync; float a, b; }; struct FxSet { int t; float a, b, c, fb, mix; bool sync = true; }; struct Twin { int style, len; float detune; }; struct Euc { float* out; int hits, len, rot; };
    // Geschweifte Klammern erzwingen dieselbe Auswertungsreihenfolge auf jedem Compiler, sonst klingen Presets je System anders
    auto pair = [&] (Two x) { const auto [k, a, b] = x; p[(size_t) fp (0, k)] = a; p[(size_t) fp (1, k)] = b; };
    auto lfo = [&] (Lfo x) { const auto [wa, wb, sync, a, b] = x; pair ({ fLfoWave, (float) wa, (float) wb }); both (fLfoSync, (float) sync); pair ({ fLfoAmt, a, b }); };
    auto fxs = [&] (FxSet x) { const auto [t, a, b, c, fb, mix, sync] = x; p[pFxType] = (float) t; p[pFx1] = a; p[pFx2] = b; p[pFx3] = c; p[pFxFb] = fb; p[pFxMix] = mix; p[pFxSync] = sync ? 1.0f : 0.0f; };
    auto dly = [&] (std::initializer_list<int> l) { return (float) R.of (l) / (kDelayDivs - 1); };
    auto seq = [&] (int lane, int style, int len) { motif (R, d.lane[lane], style, len); };
    auto twin = [&] (Twin x) { const int style = x.style, len = x.len; const float detune = x.detune; seq (lCutA, style, len); for (int i = 0; i < kSteps; ++i) d.lane[lCutB][i] = clampf (R.c (0.8f) ? d.lane[lCutA][i] : d.lane[lCutA][i] * detune, -1, 1); };
    auto euclid = [] (Euc x) { gz::euclid (x.out, x.hits, x.len, x.rot); };
    auto noSeq = [&] { both (fSeqCut, 0); both (fSeqQ, 0); both (fSeqRes, 0); };
    p[pSteps] = 15;
    switch (cat)
    {
        case 0: // Filter pur
        {
            noSeq(); const int m = (int) (seed % 4); both (fMode, (float) m);
            const float c = m == 0 ? R.lg (300, 6000) : m == 2 ? R.lg (150, 1500) : R.lg (300, 3500);
            pair ({ fCut, c, c * R.r (0.8f, 1.3f) }); both (fQ, R.r (0.05f, 0.5f)); both (fRes, R.r (0.1f, 0.7f)); p[pDrive] = R.r (0, 8);
            if (R.c (0.6f)) both (fFolAmt, R.r (0.05f, 0.4f));
            p[pRoute] = (float) R.of ({ 0, 0, 1 }); break;
        }
        case 1: // Wobble
        {
            noSeq(); both (fMode, (float) R.of ({ 0, 0, 1 })); const float c = R.lg (300, 1300), a = R.r (0.3f, 0.75f);
            both (fCut, c); both (fQ, R.r (0.2f, 0.55f)); both (fRes, R.r (0.3f, 0.75f)); p[pDrive] = R.r (2, 12);
            const int w = R.of ({ 0, 1, 3, 10, 11, 32, 8 }); lfo ({ w, R.c (0.7f) ? w : R.i (12), R.of ({ 5, 6, 7, 8, 9, 10, 11 }), a, R.c (0.3f) ? -a : a }); p[pVcaDrive] = R.r (0.1f, 0.5f);
            p[pRoute] = (float) R.of ({ 0, 1, 2 }); break;
        }
        case 2: // Acid
        {
            both (fMode, 0); const float c = R.lg (220, 700); pair ({ fCut, c, c * R.r (1, 1.5f) }); both (fQ, R.r (0.3f, 0.6f)); both (fRes, R.r (0.6f, 0.88f));
            twin ({ R.of ({ 0, 1, 2, 5 }), R.of ({ 8, 16 }), 0.5f }); both (fSeqCut, R.r (0.3f, 0.6f)); both (fEnvAmt, R.r (0.15f, 0.5f)); p[pFD] = R.lg (0.08f, 0.4f);
            euclid ({ d.lane[lGate], R.of ({ 5, 7, 9, 11 }), 16, R.i (4) }); seq (lResA, 2, 8); both (fSeqRes, 0.12f);
            p[pDrive] = R.r (4, 14); p[pVcaDrive] = R.r (0.3f, 0.7f); p[pGlide] = R.r (0.1f, 0.6f); p[pSwing] = R.r (0, 0.3f); p[pRoute] = (float) R.of ({ 0, 1 });
            if (R.c (0.5f)) { fxs ({ 0, dly ({ 3, 5 }), 0.5f, 0.5f, 0.4f, R.r (0.12f, 0.3f), true }); }
            break;
        }
        case 3: // Dub
        {
            both (fMode, (float) R.of ({ 0, 1, 1 })); const float c = R.lg (350, 1300); pair ({ fCut, c, c * R.r (0.7f, 1.4f) }); both (fQ, R.r (0.2f, 0.5f)); both (fRes, R.r (0.2f, 0.6f));
            const float a = R.r (0.1f, 0.35f); lfo ({ R.of ({ 0, 1, 15 }), R.of ({ 0, 15 }), R.of ({ 1, 2, 3 }), a, -a }); noSeq(); if (R.c (0.5f)) { twin ({ 2, 16, 0.6f }); both (fSeqCut, R.r (0.1f, 0.3f)); }
            const int t = R.of ({ 0, 1, 2, 2, 10 }); fxs ({ t, dly ({ 3, 5, 6 }), t == 10 ? R.of ({ 0, 1 }) ? 0.75f : 0.25f : R.r (0.4f, 0.9f), R.r (0.3f, 0.6f), R.r (0.5f, 0.82f), R.r (0.25f, 0.5f), true });
            p[pNoise] = R.c (0.5f) ? R.r (0.02f, 0.08f) : 0; p[pDrive] = R.r (0, 8); p[pLoop] = R.c (0.4f) ? R.r (0.1f, 0.3f) : 0; break;
        }
        case 4: // Gezupft
        {
            both (fMode, (float) R.of ({ 0, 0, 1 })); both (fCut, R.lg (180, 600)); both (fQ, R.r (0.15f, 0.5f)); both (fRes, R.r (0.2f, 0.7f)); both (fEnvAmt, R.r (0.35f, 0.7f));
            p[pFD] = R.lg (0.05f, 0.3f); p[pVcaAmt] = R.r (0.7f, 1); p[pVD] = R.lg (0.08f, 0.35f); p[pVS] = R.r (0, 0.15f); p[pVR] = 0.12f; euclid ({ d.lane[lGate], R.of ({ 5, 6, 7, 9, 10 }), 16, R.i (5) });
            twin ({ R.of ({ 1, 5 }), 16, 0.3f }); both (fSeqCut, R.r (0.1f, 0.35f)); p[pSwing] = R.r (0, 0.35f); p[pOut] = 3; fxs ({ R.of ({ 0, 1, 2 }), dly ({ 3, 5 }), 0.6f, 0.6f, R.r (0.25f, 0.6f), R.r (0.15f, 0.35f), true }); break;
        }
        case 5: // Trance-Gate
        {
            both (fMode, (float) R.of ({ 0, 0, 2 })); both (fCut, p[fMode] > 1 ? R.lg (150, 500) : R.lg (900, 5000)); both (fRes, R.r (0.1f, 0.5f)); p[pVcaAmt] = 1; p[pVA] = 0.002f; p[pVD] = R.lg (0.1f, 0.5f); p[pVS] = R.r (0.3f, 0.9f); p[pVR] = R.lg (0.01f, 0.08f);
            euclid ({ d.lane[lGate], R.of ({ 7, 9, 10, 11, 13 }), 16, R.i (6) }); twin ({ 4, R.of ({ 8, 16 }), 0.5f }); both (fSeqCut, R.r (0, 0.35f)); p[pRate] = (float) R.of ({ 3, 3, 3, 2, 4 });
            both (fEnvAmt, R.r (0, 0.3f)); p[pOut] = 2; fxs ({ R.of ({ 2, 5, 1 }), dly ({ 3, 5 }), 0.6f, 0.5f, 0.4f, R.r (0.15f, 0.35f), true }); break;
        }
        case 6: // Drumloops
        {
            pair ({ fMode, (float) R.i (4), (float) R.i (3) }); pair ({ fCut, R.lg (250, 2500), R.lg (250, 2500) }); both (fQ, R.r (0.1f, 0.5f)); both (fRes, R.r (0.2f, 0.7f));
            seq (lCutA, R.i (6), 8); seq (lCutB, R.i (6), 16); both (fSeqCut, R.r (0.2f, 0.6f)); seq (lResA, 2, 16); seq (lResB, 2, 8); both (fSeqRes, R.r (0, 0.25f)); both (fFolAmt, R.bi (0, 0.35f));
            p[pDrive] = R.r (3, 14); p[pVcaDrive] = R.r (0.2f, 0.8f); p[pRoute] = (float) R.of ({ 0, 2, 2, 3 }); p[pLoop] = p[pRoute] > 2 ? R.r (0.2f, 0.5f) : 0; p[pMix] = R.r (0.6f, 1); p[pGlide] = R.r (0, 0.15f); break;
        }
        case 7: // Techno
        {
            both (fMode, (float) R.of ({ 0, 1, 1, 2 })); const float c = R.lg (250, 1500); pair ({ fCut, c, c * R.r (0.6f, 1.8f) }); both (fQ, R.r (0.2f, 0.7f)); both (fRes, R.r (0.4f, 0.85f)); twin ({ R.of ({ 1, 2, 5 }), R.of ({ 3, 5, 7, 8, 16 }), -0.6f });
            both (fSeqCut, R.r (0.15f, 0.5f)); lfo ({ R.i (16), R.i (16), R.of ({ 1, 2, 3, 8 }), R.r (0, 0.3f), R.r (0, 0.3f) }); p[pNoise] = R.r (0, 0.2f); p[pMetal] = R.f(); p[pDrive] = R.r (4, 16); p[pVcaDrive] = R.r (0.3f, 0.8f);
            p[pRoute] = (float) R.of ({ 1, 2, 3, 4 }); p[pLoop] = R.r (0.1f, 0.5f); fxs ({ R.of ({ 1, 3, 6, 11 }), R.r (0.3f, 0.7f), R.r (0.3f, 0.8f), 0.4f, R.r (0.3f, 0.7f), R.r (0.1f, 0.35f), true }); break;
        }
        case 8: // House
        {
            both (fMode, (float) R.of ({ 0, 0, 2, 1 })); both (fCut, p[fMode] > 1 ? R.lg (150, 700) : R.lg (600, 3000)); both (fQ, R.r (0.1f, 0.4f)); both (fRes, R.r (0.2f, 0.6f)); twin ({ R.of ({ 1, 4 }), R.of ({ 4, 8 }), 0.7f }); both (fSeqCut, R.r (0.1f, 0.35f));
            both (fFolAmt, R.r (0, 0.3f)); p[pSwing] = R.r (0.15f, 0.45f); p[pDrive] = R.r (0, 7); p[pVcaDrive] = R.r (0.1f, 0.4f); fxs ({ R.of ({ 4, 7, 6, 0 }), R.r (0.2f, 0.5f), R.r (0.3f, 0.7f), 0.5f, R.r (0.1f, 0.5f), R.r (0.15f, 0.45f), true }); break;
        }
        case 9: // Weite Raeume
        {
            both (fMode, (float) R.of ({ 0, 1, 2 })); pair ({ fCut, R.lg (500, 3000), R.lg (500, 3000) }); both (fRes, R.r (0.1f, 0.55f)); noSeq(); const float a = R.r (0.08f, 0.3f); lfo ({ 15, 0, R.of ({ 1, 2, 3 }), a, -a }); pair ({ fLfoRate, R.lg (0.05f, 0.5f), R.lg (0.05f, 0.5f) });
            const int t = R.of ({ 3, 3, 5, 2 }); fxs ({ t, t == 5 ? 0.25f : t == 2 ? dly ({ 5, 6 }) : R.r (0.5f, 0.95f), R.r (0.4f, 0.8f), R.r (0.3f, 0.7f), R.r (0.1f, 0.5f), R.r (0.4f, 0.7f), true }); break;
        }
        case 10: // Metall
        {
            both (fMode, (float) R.of ({ 1, 1, 3, 0 })); pair ({ fCut, R.lg (500, 3000), R.lg (700, 5000) }); both (fQ, R.r (0.4f, 0.9f)); both (fRes, R.r (0.5f, 0.9f)); seq (lCutA, 5, 16); seq (lCutB, 0, 8); both (fSeqCut, R.r (0.05f, 0.35f));
            p[pNoise] = R.r (0, 0.15f); p[pMetal] = 1; p[pRoute] = (float) R.of ({ 2, 4, 3 }); p[pLoop] = R.r (0.2f, 0.6f); fxs ({ R.of ({ 11, 11, 6, 9 }), R.r (0.3f, 0.75f), R.r (0.4f, 0.9f), R.f(), R.r (0.4f, 0.85f), R.r (0.25f, 0.55f) }); break;
        }
        case 11: // Vokale
        {
            both (fMode, (float) R.of ({ 0, 0, 1 })); both (fCut, R.lg (900, 5000)); both (fRes, R.r (0.1f, 0.5f)); twin ({ R.of ({ 1, 4, 5 }), 8, 0.4f }); both (fSeqCut, R.r (0, 0.3f)); p[pDrive] = R.r (3, 12);
            fxs ({ 14, R.f(), R.c (0.7f) ? R.r (0.1f, 0.7f) : 0, R.r (0.4f, 0.9f), R.r (0, 0.5f), R.r (0.6f, 1) }); p[pFxPos] = (float) R.i (2); p[pVcaDrive] = R.r (0.1f, 0.5f); break;
        }
        case 12: // Resonatoren
        {
            both (fMode, (float) R.of ({ 0, 1, 2 })); both (fCut, R.lg (500, 4000)); both (fRes, R.r (0.1f, 0.5f)); noSeq(); const float a = R.r (0.05f, 0.25f); lfo ({ R.of ({ 0, 1, 15 }), 15, R.of ({ 1, 2, 3 }), a, -a }); pair ({ fLfoRate, R.lg (0.1f, 1), R.lg (0.1f, 1) });
            fxs ({ 11, (float) R.of ({ 0, 3, 5, 7, 10, 12, 15, 17, 19, 22, 24, 27, 29, 31, 36 }) / 60.0f, R.r (0.3f, 0.95f), (float) R.of ({ 0, 0, 7, 12, 5 }) / 12.0f, R.r (0.6f, 0.97f), R.r (0.45f, 0.85f) }); p[pFxPos] = (float) R.i (2); break;
        }
        case 13: // Kaputt
        {
            pair ({ fMode, (float) R.i (4), (float) R.i (4) }); pair ({ fCut, R.lg (300, 5000), R.lg (300, 5000) }); both (fQ, R.f() * 0.6f); both (fRes, R.r (0.3f, 0.95f)); seq (lCutA, 0, 16); seq (lCutB, 2, 7); both (fSeqCut, R.r (0.1f, 0.7f)); lfo ({ R.of ({ 14, 30, 48, 62 }), R.of ({ 14, 45, 52 }), R.of ({ 7, 10, 12 }), R.f() * 0.4f, R.f() * 0.4f });
            p[pNoise] = R.r (0, 0.25f); p[pMetal] = R.f(); p[pDrive] = R.r (6, 22); p[pVcaDrive] = R.r (0.4f, 1); p[pRoute] = (float) R.i (5); p[pLoop] = R.r (0, 0.6f); fxs ({ R.of ({ 12, 12, 13, 13, 9 }), R.r (0.2f, 0.7f), R.r (0.3f, 0.9f), R.r (0.3f, 0.9f), R.r (0.1f, 0.6f), R.r (0.35f, 0.9f) }); break;
        }
        case 14: // Ambient
        {
            both (fMode, (float) R.of ({ 0, 1, 0 })); pair ({ fCut, R.lg (300, 1800), R.lg (300, 1800) }); both (fQ, R.r (0, 0.4f)); both (fRes, R.r (0.2f, 0.7f)); const float a = R.r (0.15f, 0.45f); lfo ({ 15, 15, R.of ({ 1, 1, 2 }), a, a }); pair ({ fLfoRate, R.lg (0.04f, 0.3f), R.lg (0.04f, 0.3f) }); twin ({ 4, 16, -0.7f }); both (fSeqCut, R.r (0, 0.2f)); p[pRate] = (float) R.of ({ 0, 1, 6 }); p[pGlide] = R.r (0.6f, 1);
            const int t = R.of ({ 3, 5, 10, 2, 13 }); fxs ({ t, t == 2 || t == 10 ? dly ({ 6, 7 }) : R.r (0.3f, 0.9f), t == 10 ? 0.75f : R.r (0.3f, 0.7f), R.r (0.3f, 0.6f), R.r (0.3f, 0.7f), R.r (0.35f, 0.65f), true }); p[pNoise] = R.r (0, 0.06f); break;
        }
        default: // Spielbar: die Filter schwingen selbst und folgen den MIDI-Noten
        {
            both (fMode, (float) R.of ({ 0, 1, 0 })); const float o = std::pow (2.0f, (float) R.of ({ 0, 0, 1, -1 })); const int iv = R.of ({ 0, 0, 7, 12, 5 });
            pair ({ fCut, 261.626f * o, 261.626f * o * std::pow (2.0f, (float) iv / 12) * (iv ? 1.0f : 1.004f) }); both (fQ, R.r (0.15f, 0.35f)); both (fRes, R.r (0.96f, 1)); noSeq(); p[pKeyTrack] = 1; p[pVcaAmt] = 1; p[pTrig] = 0; p[pRun] = 0;
            p[pVA] = R.lg (0.002f, 0.05f); p[pVD] = R.lg (0.15f, 1.5f); p[pVS] = R.r (0.2f, 0.9f); p[pVR] = R.lg (0.08f, 0.8f); p[pFD] = R.lg (0.02f, 0.1f); if (R.c (0.4f)) both (fEnvAmt, R.r (0.1f, 0.4f)); lfo ({ 0, 0, 10, 0.004f, 0.004f }); both (fLfoRate, R.r (4, 6));
            p[pRoute] = (float) R.of ({ 0, 2 }); p[pVcaDrive] = R.r (0.1f, 0.6f); p[pOut] = 4; fxs ({ R.of ({ 0, 1, 2, 3, 5 }), dly ({ 3, 5 }), 0.5f, 0.5f, 0.35f, R.r (0.15f, 0.4f), true });
        }
    }
    // Gate-Spur nie leer, damit die Huellkurve bei Bedarf sofort etwas zu tun hat
    float g = 0; for (float x : d.lane[lGate]) g += x;
    if (g < 0.5f) euclid ({ d.lane[lGate], 4, 16, 0 });
    for (size_t i = 0; i < kNumParams; ++i) p[i] = clampf (p[i], params()[i].lo, params()[i].hi);
    return d;
}
inline PresetData makePreset (int i)
{
    if (i < 0) i = 0;
    if (i >= kPresets) i = kPresets - 1;
    auto d = generate (i / kPerCat, (uint32_t) (i % kPerCat));
    d.p[pOut] = clampf (d.p[pOut] + kLevels[i], -30, 12);
    return d;
}
// Pattern A bekommt die Sequenz, B bis H Abwandlungen davon
inline void applyPatterns (Engine& e, const PresetData& d)
{
    for (int k = 0; k < kPatterns; ++k)
        for (int l = 0; l < kLanes; ++l)
            for (int s = 0; s < kSteps; ++s)
            {
                float v = d.lane[l][s];
                if (k == 1) v = d.lane[l][(s + 4) % kSteps];
                if (k == 2) v = d.lane[l][15 - (s & 15) + (s & 16)];
                if (k == 3 && l != lGate) v = -v;
                if (k == 4) v = d.lane[l][s & 7];
                if (k == 5) v = d.lane[l][(s * 3) % kSteps];
                if (k == 6 && (s & 3) == 3) v = l == lGate ? 1.0f : clampf (v + 0.6f, -1, 1);
                if (k == 7) v = l == lGate ? ((s & 3) == 0 ? 1.0f : 0.0f) : v * 0.4f;
                e.pat[(size_t) k].v[(size_t) l][(size_t) s] = v;
            }
}
} // namespace gz
