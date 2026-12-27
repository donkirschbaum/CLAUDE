// Pulswerk - 160 Werks-Presets in 8 Kategorien.
// Jedes Preset entsteht reproduzierbar aus seinem Rezept (Kategorie + Nummer).
#pragma once
#include "Engine.h"
#include <cstring>

namespace pw
{
constexpr int kCategories = 8, kPerCategory = 20, kPresets = kCategories * kPerCategory;

inline const char* categoryName (int c)
{
    static const char* n[] = { "Gate & Pump", "Filter Grooves", "Glitch", "Echo Raum", "Lo-Fi", "Distortion", "Ambient", "Komplex" };
    return n[c];
}

inline const char* presetName (int i)
{
    static const char* n[kPresets] = {
        "Herzschlag","Seitensog","Viertel Pumpe","Zerhacker","Morsecode","Atempause","Stakkato","Trance Tor","Offbeat Hub","Kolbenhub",
        "Lamellen","Drehtür","Taktgeber","Sog und Druck","Blinklicht","Rolltreppe","Metronomie","Nadelstich","Wellenbrecher","Dreiklang Tor",
        "Säurebad","Kaugummi","Mundwerk","Spiralfeder","Unterwasser","Roboterchor","Phasenreise","Kammrelief","Blasenspiel","Filterkreisel",
        "Gummiband","Vokalkette","Ringelreihen","Treppenfilter","Nebelhorn","Zupfgarten","Sirup","Glockenmodul","Oktavsprung","Düsentrieb",
        "Schluckauf","Plattensprung","Rückspüler","Bandriss","Konfetti","Datenmüll","Wackelkontakt","Puzzlestück","Zeitschleife","Kassettensalat",
        "Kurzschluss","Stotterer","Scherbenhaufen","Bremsweg","Würfelbecher","Laufmasche","Sprungfeder","Funkloch","Domino","Pixelregen",
        "Tropfsteinhöhle","Pingpong Halle","Punktierte Wege","Echolot","Bergtal","Kachelbad","Schattenwurf","Bandecho Tanz","Murmelbahn","Kirchenschiff",
        "Spiegelkabinett","Nachhall Puls","Fernweh","Kieselsteine","Triolenregen","Weite Flur","Dub Kabine","Glashaus","Tunnelblick","Sternenstaub",
        "Acht Bit","Mittelwelle","Alte Spieluhr","Staubnadel","Telefonzelle","Walkman","Brösel","Körnig","Spielhalle","Leiernde Kassette",
        "Modemgruß","Rostfleck","Flohmarkt","Super Acht","Transistor","Taschenrechner","Wachswalze","Sandpapier","Testbild","Kellerradio",
        "Glutnest","Röhrenglanz","Faltwerk","Kreissäge","Reibeisen","Überdruck","Lavastrom","Stahlwolle","Funkenflug","Brummschädel",
        "Hochofen","Zahnrad","Donnerblech","Rotglut","Schmirgel","Trafohaus","Presslufthammer","Magma","Verzerrte Zeit","Eisenfeile",
        "Morgennebel","Polarlicht","Schwebezustand","Tiefsee","Wolkenbank","Gezeiten","Sommerregen","Mondphase","Weichzeichner","Traumfänger",
        "Horizont","Schneefeld","Atemzug","Luftspiegelung","Dämmerung","Waldlichtung","Seidenfaden","Glimmen","Stillstand","Orbit",
        "Maschinenraum","Polyrhythmus","Uhrmacher","Irrgarten","Kaleidoskop","Fließband","Sieben gegen Acht","Großstadt","Zirkus","Flipper",
        "Raumstation","Kettenreaktion","Wetterumschwung","Schaltzentrale","Termitenbau","Achterbahn","Feuerwerk","Labyrinth","Mosaik","Vollgas" };
    return n[i];
}

struct PresetData
{
    std::array<float, kNumParams> p;
    float v[kLanes][kLayers][kSteps];
    int s[kLanes][kLayers][kSteps];
};

inline PresetData makePreset (int index)
{
    PresetData d;
    for (int i = 0; i < kNumParams; ++i) d.p[(size_t) i] = params()[(size_t) i].def;
    std::memset (d.v, 0, sizeof (d.v));
    std::memset (d.s, 0, sizeof (d.s));
    const int cat = index / kPerCategory, n = index % kPerCategory;
    Rng r ((uint32_t) (index + 101 + (index == 159 ? 1000 : 0)));   // "Vollgas": anderer Startwert, der erste war zu leise
    r.next(); r.next();

    auto set = [&] (int lane, int id, float x) { d.p[(size_t) laneParam (lane, id)] = x; };
    auto pick = [&] (std::initializer_list<int> l) { return *(l.begin() + r.i ((int) l.size())); };
    auto between = [&] (float a, float b) { return a + r.f() * (b - a); };

    // Rhythmusmuster: 0 Zufallsdichte, 1 Euklid, 2 jede n-te, 3 Treppe
    auto fill = [&] (int lane, int layer, int len, int kind, int shape, float density)
    {
        const int hits = std::max (1, (int) (density * (float) len + 0.5f)), every = 2 + r.i (3), rot = r.i (len);
        for (int i = 0; i < kSteps; ++i)
        {
            float x = 0;
            if (kind == 0)      x = r.f() < density ? between (0.45f, 1.0f) : 0.0f;
            else if (kind == 1) x = (((i + rot) * hits) % len) < hits ? (i % 4 == 0 ? 1.0f : between (0.6f, 0.9f)) : 0.0f;
            else if (kind == 2) x = i % every == 0 ? 1.0f : (r.f() < density * 0.3f ? 0.5f : 0.0f);
            else                x = (float) (((i + rot) % (every + 2)) + 1) / (float) (every + 2);
            d.v[lane][layer][i] = x;
            d.s[lane][layer][i] = shape < 0 ? r.i (kShapes) : shape;
        }
        if (d.v[lane][layer][0] == 0.0f && kind != 3) d.v[lane][layer][0] = 1.0f;
        set (lane, layer == 0 ? LenA : LenB, (float) len);
    };
    auto on = [&] (int lane, int type, int kind, int shape, float density, int rate = 3, int len = 16)
    {
        set (lane, On, 1); set (lane, Type, (float) type); set (lane, RateA, (float) rate);
        fill (lane, 0, len, kind, shape, density);
    };
    auto second = [&] (int lane, int kind, int shape, float density, int rate, int len, float depth)
    {
        set (lane, RateB, (float) rate); set (lane, DepthB, depth);
        fill (lane, 1, len, kind, shape, density);
    };
    auto gate = [&] (int kind, int shape, float density)
    {
        on (Gate, 0, kind, shape, density);
        set (Gate, DepthA, 1); set (Gate, Base, between (0.0f, 0.15f)); set (Gate, P2, between (0.05f, 0.35f));
    };
    auto echo = [&] (float amount)
    {
        on (Delay, pick ({ 0, 0, 1, 2 }), 2, Hold, 0.4f, pick ({ 1, 3 }), 16);
        set (Delay, P1, (float) pick ({ 2, 3, 4, 6, 7 }) / 10.0f + 0.02f);
        set (Delay, P2, between (0.25f, 0.6f)); set (Delay, Base, between (0.05f, 0.25f)); set (Delay, Mix, amount);
    };
    auto room = [&] (int type, float amount)
    {
        on (Hall, type, 2, Down, 0.3f, 1, 8);
        set (Hall, Base, between (0.2f, 0.5f)); set (Hall, P1, between (0.35f, 0.85f)); set (Hall, Mix, amount);
    };
    auto filter = [&] (int type, int kind, int shape, float depth)
    {
        on (Filter, type, kind, shape, between (0.45f, 0.8f));
        set (Filter, DepthA, depth); set (Filter, Base, between (0.2f, 0.45f));
        set (Filter, P1, between (0.3f, 0.75f)); set (Filter, P2, between (0.4f, 0.85f));
    };

    d.p[Swing] = n % 5 == 4 ? between (0.15f, 0.35f) : 0.0f;
    switch (cat)
    {
        case 0:
            gate (1 + r.i (2), pick ({ Hold, Down, Pluck, Up }), between (0.35f, 0.75f));
            if (n % 3 == 0) { set (Gate, Type, 1); set (Gate, Base, 0); set (Gate, DepthA, between (0.7f, 1.0f)); fill (Gate, 0, 16, 2, Down, 0.2f); }
            if (n % 2 == 1) second (Gate, 1, Hold, 0.6f, 5, 12, -between (0.2f, 0.5f));
            if (n % 4 == 2) filter (0, 1, Down, 0.4f);
            if (n % 5 == 3) echo (0.35f);
            break;
        case 1:
            filter ((n % 9), pick ({ 0, 1, 3 }), pick ({ -1, Down, Tri, Pluck }), between (0.35f, 0.65f));
            set (Filter, Smooth, between (0.1f, 0.4f));
            if (n % 2 == 0) second (Filter, 3, Hold, 0.5f, 1, 6 + r.i (8), between (-0.3f, 0.3f));
            if (n % 3 == 1) gate (1, Down, 0.7f);
            if (n % 4 == 3) echo (0.3f);
            break;
        case 2:
            on (Glitch, n % 4, 0, Hold, between (0.15f, 0.35f));
            for (int i = 0; i < 4; ++i) d.v[Glitch][0][i] = 0.0f;      // Zaehlzeit 1 bleibt trocken
            set (Glitch, Base, 0); set (Glitch, DepthA, 1); set (Glitch, Smooth, 0); set (Glitch, P1, between (0.1f, 0.7f));
            if (n % 3 == 0) { on (LoFi, 0, 0, Hold, 0.3f); set (LoFi, DepthA, 0.6f); }
            if (n % 3 == 1) { on (Pan, 0, 0, Hold, 0.6f); set (Pan, P2, 0.7f); }
            if (n % 4 == 1) filter (pick ({ 2, 5 }), 0, -1, 0.4f);
            if (n % 5 == 2) echo (0.35f);
            break;
        case 3:
            echo (between (0.45f, 0.75f));
            fill (Delay, 0, pick ({ 12, 16, 16 }), pick ({ 1, 2 }), pick ({ Hold, Pluck }), between (0.25f, 0.5f));
            set (Delay, DepthA, 0.8f);
            if (n % 2 == 0) room (n % 6 / 2, 0.4f);
            if (n % 3 == 1) filter (pick ({ 0, 2, 4 }), 3, Hold, 0.3f);
            if (n % 4 == 3) gate (1, Pluck, 0.55f);
            break;
        case 4:
            on (LoFi, n % 4, pick ({ 0, 1, 3 }), pick ({ Hold, Up, Down }), between (0.4f, 0.8f));
            set (LoFi, Base, between (0.2f, 0.45f)); set (LoFi, DepthA, between (0.25f, 0.5f)); set (LoFi, P1, between (0.3f, 0.7f));
            if (n % 2 == 0) filter (pick ({ 0, 2 }), 3, Hold, 0.25f);
            if (n % 3 == 2) gate (1, Down, 0.65f);
            if (n % 4 == 1) echo (0.3f);
            if (n % 5 == 0) { on (Drive, 0, 2, Hold, 0.3f); set (Drive, Base, 0.2f); set (Drive, DepthA, 0.3f); }
            break;
        case 5:
            on (Drive, n % 4, pick ({ 1, 2, 3 }), pick ({ Hold, Down, Up, Tri }), between (0.35f, 0.7f));
            set (Drive, Base, between (0.15f, 0.35f)); set (Drive, DepthA, between (0.3f, 0.6f)); set (Drive, P1, between (0.4f, 0.8f)); set (Drive, P2, 0.45f);
            if (n % 2 == 1) filter (pick ({ 0, 1, 2, 6 }), 1, Pluck, 0.4f);
            if (n % 3 == 0) gate (1, Down, 0.7f);
            if (n % 4 == 2) room (0, 0.25f);
            break;
        case 6:
            room (1 + n % 2, between (0.55f, 0.8f));
            set (Hall, P1, between (0.65f, 0.95f)); set (Hall, Smooth, 0.6f);
            filter (pick ({ 0, 0, 2, 4 }), pick ({ 1, 3 }), Tri, between (0.2f, 0.4f));
            set (Filter, RateA, (float) pick ({ 0, 1 })); set (Filter, Smooth, between (0.6f, 0.9f));
            if (n % 2 == 0) echo (0.45f);
            if (n % 3 == 1) { on (Pan, 1 + n % 2, 3, Tri, 0.5f, 1, 12); set (Pan, P2, 0.6f); set (Pan, Smooth, 0.6f); }
            if (n % 4 == 3) { on (Gate, 2, 3, Hold, 0.5f, 1, 8); set (Gate, DepthA, 0.45f); }
            break;
        default:
        {
            filter (r.i (9), pick ({ 0, 1, 3 }), -1, between (0.3f, 0.55f));
            gate (1, pick ({ Hold, Down, Pluck }), 0.75f);
            set (Gate, Base, 0.2f);
            second (Filter, 1, -1, 0.5f, pick ({ 1, 2, 4 }), 5 + r.i (7), between (-0.35f, 0.35f));
            const int extra = n % 4;
            if (extra == 0) { on (Glitch, r.i (4), 0, Hold, 0.15f, 3, 32); d.v[Glitch][0][0] = 0; set (Glitch, DepthA, 1); }
            if (extra == 1) { on (LoFi, 0, 0, -1, 0.35f, 3, 14); set (LoFi, DepthA, 0.55f); }
            if (extra == 2) { on (Drive, r.i (4), 1, Down, 0.4f, 3, 12); set (Drive, DepthA, 0.5f); }
            if (extra == 3) { on (Pan, 0, 3, Hold, 0.5f, 3, 7); set (Pan, P2, 0.8f); }
            echo (0.35f);
            if (n % 2 == 0) room (n % 3, 0.25f);
            break;
        }
    }
    return d;
}

inline void applyPatterns (Engine& e, const PresetData& d)
{
    for (int l = 0; l < kLanes; ++l)
        for (int y = 0; y < kLayers; ++y)
            for (int i = 0; i < kSteps; ++i)
            {
                e.pat[(size_t) l][(size_t) y].v[(size_t) i] = d.v[l][y][i];
                e.pat[(size_t) l][(size_t) y].s[(size_t) i] = d.s[l][y][i];
            }
}
} // namespace pw
