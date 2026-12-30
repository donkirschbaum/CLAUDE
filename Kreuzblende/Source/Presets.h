// KREUZBLENDE - Werkspresets: 16 Stile x 32 Sets (je 4 Patterns, 16 Szenen) und 384 Spur-Klaenge
#pragma once
#include "Factory.h"

namespace kb {
constexpr int kGenres = 16, kPerGenre = 32, kSets = kGenres * kPerGenre, kSounds = 384;

struct Genre {
    const char* name; float lo, hi, swing; const char* a[8]; const char* b[4];
    const char* kick[4]; const char* sn[4]; const char* hh[4]; const char* oh[2]; const char* pc[4]; const char* bs[4]; const char* ch[4];
    const char* prog[4];          // Grundton-Versatz je Takt, Halbtoene als Buchstaben: a=0, b=1 ...
    int scale; const char* clap; int bassSet[4]; int chordKind; float dirt, space; int loops[4]; int k0;
};
// Skalen: Moll, Phrygisch, Dorisch, Dur, Moll-Pentatonik
inline int degree (int scale, int d) { static const int S[5][7] = {{0,2,3,5,7,8,10},{0,1,3,5,7,8,10},{0,2,3,5,7,9,10},{0,2,4,5,7,9,11},{0,3,5,7,10,12,15}}; return S[scale][d % 7] + 12 * (d / 7); }

inline const Genre* genres() { static const Genre g[kGenres] = {
 {"Techno",128,138,0,{"Stahl","Beton","Kessel","Schacht","Turm","Ofen","Walz","Press"},{"werk","halle","takt","druck"},
  {"X...X...X...X...","X...X...X...X.x.","X...X..xX...X...","X...X...X..xX..."},{"....x.......x...","............X...","....x.......x..o","..............x."},{"..x...x...x...x.","xoxoxoxoxoxoxoxo","x.xxx.xxx.xxx.xx","xxxxxxxxxxxxxxxx"},{"..X...X...X...X.","......X.......X."},
  {"...x..x....x..x.","x..x..x..x..x...","......x..x......","..x..x...x....x."},{"..0...0...0...0.","0.00..00.0..0.00","..00..00..00..01","0..0..0..0..0.3."},{"...x..x...x.....","......x.........","x..x..x.........","..x......x..x..."},{"aaaa","aaab","aada","aaaa"},1,"Clap",{2,0,5,11},0,.5f,.35f,{6,8,9,11},0},
 {"Dub Techno",116,126,.08f,{"Nebel","Tiefen","Hafen","Watt","Mond","Unter","Regen","Schlick"},{"strom","raum","licht","echo"},
  {"X...X...X...X...","X...X...X...X...","X...X...X...X..o","X.......X......."},{"............o...","....o.......o...","..............o.","....x.......x..."},{"..x...x...x...x.","..o...x...o...x.","..x..ox...x..ox.","o.x.o.x.o.x.o.x."},{"..............x.","......o.......o."},
  {"...o......o.....","......x.......o.",".....o.....x....","..o.......o....."},{"0.....0...0.....","0...........0...","..0...0.....0...","0..0......0....."},{"...X..x.........","..X.............","......X..x......","...X.....x...x.."},{"aaaa","aaff","aada","aadc"},0,"Snare",{0,1,13,8},0,.15f,.95f,{7,9,26,30},2},
 {"Minimal",122,130,.18f,{"Punkt","Faden","Kiesel","Nadel","Mücken","Tropf","Knopf","Papier"},{"tanz","spiel","linie","gitter"},
  {"X...X...X...X...","X...X...X...X...","X...X...X..xX...","X...X...X...X..o"},{"....x.......x...","....x.........x.","............x..o","....x..o....x..."},{"..x...x...x...x.","..x..xx...x..xx.","x.x..x.xx.x..x.x","..o.x.o...o.x.o."},{"......x.......x.","..x............."},
  {"x..x..x...x..x..",".x....x..x....x.","...x.x.....x..x.","..x..x..x..x..x."},{"0..0....0..0....","..0..0....0..3..","0.....0.0.....2.","...0..0....0..0."},{"......x.........",".........x......","...x............","..............x."},{"aaaa","aaaa","aaac","aada"},2,"Clap",{1,7,19,13},3,.15f,.4f,{10,27,28,31},6},
 {"House",120,126,.2f,{"Sonnen","Dach","Garten","Kiez","Sommer","Kanal","Hof","Markt"},{"tanz","nacht","party","fest"},
  {"X...X...X...X...","X...X...X...X..x","X...X...X...X...","X...X..oX...X..."},{"....X.......X...","....X.......X..o","....X.......X...","....X..o....X.o."},{"..x...x...x...x.","x.x.x.x.x.x.x.x.","xoxxxoxxxoxxxoxx","x.xox.xox.xox.xo"},{"..X...X...X...X.","..X...X...X..xX."},
  {"x..x..x...x.x...","..x..x.x..x..x.x","......x....x....","x.x..x.x.x..x..."},{"0..0..0...0.0...","..0...0...0..34.","0..0.0..3..3.4..","..0..0.0..0..0.4"},{"X..X..X...X.....","..X..X....X..X..","X.....X..X......","...X...X..X....."},{"aadf","afdc","aaff","adfa"},2,"Clap",{5,19,1,7},1,.1f,.35f,{6,7,10,13},14},
 {"Deep House",118,124,.28f,{"Samt","Abend","Blau","Ufer","Rauch","Seiden","Dämmer","Kerzen"},{"zimmer","fahrt","glut","welle"},
  {"X...X...X...X...","X...X...X...X...","X...X...X..oX...","X...X...X...X.o."},{"....x.......x...","....x.......x..o","....x..o....x...","....x.......x.o."},{"..x...x...x...x.","o.x.o.x.o.x.o.x.","xox.xox.xox.xox.","..x..ox...x..ox."},{"..x...x...x...x.","......x.......x."},
  {"...x..x....x....","x.....x..x......","..x..x....x..x..",".....x.....x.x.."},{"0.....0..0..3...","0..0......4..3..","0....0.0....2...","..0..0....0..4.."},{"X.....X.........","...X......X.....","X..X............","..X.......X..X.."},{"afca","adfc","aacf","afda"},2,"Clap",{19,0,13,5},1,.05f,.6f,{7,13,27,28},2},
 {"Acid",124,134,.05f,{"Laugen","Zitronen","Batterie","Essig","Ätz","Kalk","Schwefel","Salz"},{"bad","tropfen","kur","regen"},
  {"X...X...X...X...","X...X...X...X...","X...X...X...X.x.","X...X..xX...X..x"},{"....X.......X...","............X...","....X.......X.o.","....x..o....X..o"},{"..x...x...x...x.","xxxxxxxxxxxxxxxx","x.xxx.xxx.xxx.xx","xoxoxoxoxoxoxoxo"},{"..X...X...X...X.","......X.......X."},
  {"......x.........","x..x..x..x..x..x","..x.......x.....",".......x......xx"},{"0.070.0302.07.30","00.7.030.0730.50","0.00307.0.007.23","0037.00.5.0720.0"},{"............x...","......x.........","................","..x............."},{"aaaa","aaac","aada","aaaa"},1,"Clap",{2,4,3,2},3,.45f,.3f,{8,6,11,10},0},
 {"Electro",122,134,0,{"Roboter","Neon","Strom","Kabel","Funk","Platinen","Laser","Relais"},{"gang","fahrt","stadt","puls"},
  {"X.....X...X.....","X..X......X..X..","X.....X..X......","X..X..X...X....."},{"....X.......X...","....X.......X..x","....X.......X...","....X..o....X..."},{"xxxxxxxxxxxxxxxx","x.xxx.xxx.xxx.xx","x.x.x.x.x.x.x.x.","xxoxxxoxxxoxxxox"},{"..............X.","......X........."},
  {"x...x..x.x..x...","..x..x..x..x....","..........x.x.x.","x..x..x..x..x..x"},{"0..0..7.0..03.0.","00.0..0.3.3.0.7.","0.0.7.0..0.05.3.","0...0.70..0.3.20"},{"X.......X.......","......X.........","X..X..X.........","............X..."},{"aaaa","aaff","aadc","aaac"},0,"Snare",{5,11,6,3},3,.3f,.3f,{18,19,31,18},11},
 {"Breakbeat",118,134,.18f,{"Kachel","Bordstein","Rampen","Hinterhof","Kreide","Skate","Asphalt","Gummi"},{"bruch","sprung","rutsch","lauf"},
  {"X..x..X...X.....","X.....X.X.....x.","X.X.......X..X..","X..X......X....."},{"....X.......X...","....X..o.o..X...","....X..o....X..o","....X.......X.o."},{"x.x.x.x.x.x.x.x.","x.xxx.x.x.xxx.x.","xoxoxoxoxoxoxoxo","..x...x...x...x."},{"......x.......x.","..............X."},
  {"..o....x..o.....",".x....x....x....","......x..x......","x.........x....."},{"0..0..0...3.....","0.....0.0..2..0.","0.0.......4..3..","0..0......0.7..."},{"X.....X.........","X...............","...X......X.....","X.........X....."},{"aadc","aafd","aaca","adca"},4,"Snare",{16,5,8,15},0,.35f,.3f,{0,5,3,14},13},
 {"Jungle",164,174,.06f,{"Lianen","Panther","Dickicht","Farn","Nachtfalter","Papageien","Wurzel","Fluss"},{"jagd","ruf","sturm","pfad"},
  {"X.X.......X.....","X.........X.....","X..X......X..X..","X.........XX...."},{"....X.......X...","....X..o.o..X..o","....X..o....X...","....X.......X.oo"},{"x.x.x.x.x.x.x.x.","x.xxx.xxx.xxx.xx","xoxoxoxoxoxoxoxo","..x...x...x...x."},{"..............x.","......x........."},
  {"......x..x......","..x.......x.....",".......x......x.","x..x..x........."},{"0.........0.....","0.....0.....3...","0..........3..4.","0...0.......7..."},{"X...............","......X.........","X.........X.....","X.....X........."},{"aadc","aaff","afdc","aaaa"},0,"Snare",{8,0,14,9},0,.3f,.45f,{0,1,2,2},6},
 {"Dubstep",138,144,.1f,{"Keller","Erd","Brücken","Tunnel","Dampf","Magma","Schatten","Anker"},{"beben","schlag","last","grund"},
  {"X.....x.........","X..X............","X.........X.....","X......X...x...."},{"........X.......","........X......o","........X.......","........X....o.."},{"x.x.x.x.x.x.x.x.","x..x..x..x..x.x.","xxx.xxx.xxx.xxxx","..x...x...x..x.."},{"......x.........","..............x."},
  {"...x......x.....","....x.....x..x..","......o....o....","x.....x.......x."},{"0.....0.0.....1.","0..0..0.....3...","0.........0..01.","00....0..3..0..."},{"X...............","............X...","..X.............","X.....X........."},{"aaaa","aaab","aafd","aaba"},1,"Snare",{17,9,18,14},0,.5f,.55f,{16,17,16,17},21},
 {"Garage",130,136,.42f,{"Pflaster","Kiosk","Kaugummi","Spät","Hinter","Chrom","Limo","Ampel"},{"schritt","hof","kurve","glanz"},
  {"X.........X.....","X......x..X.....","X.....X...X..x..","X.........X..X.."},{"....X.......X...","....X.......X..o","....X..o....X...","....X.......X.o."},{"..x...x...x..xx.","x.xox.x.x.xox.xo","..x..xx...x..xx.","x.x.x.xxx.x.x.x."},{"......x.......x.","..x.......x....."},
  {"...x...x.x.....x",".......x..x.....","..x..x.....x..x.","x......x......x."},{"0..0......0..3..","0.....0..0.....4","..0..0.3......0.","0..0..0....7..5."},{"X..X..X.........","..X..X....X.....","X......X..X.....","...X..X.....X..."},{"afdc","aadf","acfd","aaff"},2,"Clap",{1,13,8,7},2,.15f,.4f,{14,15,14,15},14},
 {"Lo-Fi Hip-Hop",74,92,.5f,{"Kaffee","Keks","Fenster","Decken","Sonntags","Regen","Katzen","Tee"},{"pause","platz","schein","stunde"},
  {"X......x..X.....","X.X.......X.....","X.....X..X......","X..x......X..x.."},{"....X.......X...","....X.......X..o","....X..o....X...","....X.......X.o."},{"x.x.x.x.x.x.x.x.","x.x.x.xox.x.x.xo","..x...x...x...x.","xox.x.x.xox.x.x."},{"......x.........","..............x."},
  {"......o.........","..........o..o..","...o............","o.........o....."},{"0.....0...0.....","0..0......3..2..","0.........4.3...","0.....0..5...4.."},{"X...............","X.....X.........","X.........X.....","...X......X....."},{"afdc","adfa","acfd","afca"},2,"Snare",{0,19,13,1},1,.35f,.45f,{4,3,26,30},15},
 {"Trap",134,150,0,{"Gold","Frost","Nacht","Diamant","Wolfs","Glas","Panzer","Schnee"},{"kette","block","blick","zahn"},
  {"X.....X...X.....","X..X......X..X..","X.........XX....","X.....X.X......."},{"........X.......","........X......o","........X.......","........X....o.."},{"x.x.x.x.x.x.x.x.","xxx.x.x.xxx.x.xx","x.xxx.x.xxxxx.x.","x..x..x.x..x..x."},{"..............x.","......x........."},
  {"..........o.....","....x.......x...","............o.o.","...x............"},{"0.....0...0.....","0..0......0..3..","0.........01....","0.....0.5......."},{"X...............","X.......X.......","X.....X.........","......X.....X..."},{"aafd","aaab","afaa","adab"},1,"Clap",{14,15,14,16},1,.3f,.4f,{24,25,24,25},12},
 {"Ambient",70,100,0,{"Wolken","Gletscher","Moos","Dünen","Stern","Nordlicht","See","Morgen"},{"meer","schlaf","atem","weite"},
  {"................","X...............","o...............","X.........o....."},{"................","............o...","................","......o........."},{"................","..o.......o.....","......o.........","o.....o.....o..."},{"................","..............o."},
  {"......o.........","...o.......o....","o.........o.....",".......o........"},{"0...............","0.......4.......","0.........2.....","0..............."},{"X...............","X.......X.......","X...............","X...............",},{"afcd","aafa","acaf","adfa"},3,"Snare",{0,12,8,0},0,.0f,1,{30,26,30,29},23},
 {"Glitch",100,160,.1f,{"Bit","Fehler","Splitter","Daten","Pixel","Sprung","Kratz","Zufalls"},{"salat","garten","regen","menge"},
  {"X..x.X....X..x..","X....X..X....x.X","X.xX.....X..X...","X......XX..x...."},{"...X....X..X....","....X..X.....X..",".....X......X..x","....X.....X...o."},{"xoxxo.xxox.oxxox","x..xx.x.xx..x.xx","xx.xxx.x.xxx.xx.","x.oxx.o.xxo.x.ox"},{"....x......x....","..........x....."},
  {"o.o..oo.o.oo...o","x..x.x..x.x..x.x",".x.xx..x.x.xx..x","..xx...xx..x..x."},{"0..0.7..3..0..2.","0....05...0.7..3","0.3..0..70...2..","..0.0...5.0..7.."},{"X..X....X.......","......X....X....",".X....X.........","X.........X.X..."},{"aadb","afbd","acaf","abda"},2,"Snare",{11,12,3,6},3,.5f,.45f,{20,21,20,21},19},
 {"Industrial",100,140,0,{"Schrott","Hammer","Kran","Ruß","Turbinen","Niet","Ketten","Asche"},{"feld","schicht","walze","brand"},
  {"X...X...X...X...","X...X...X.X.X...","X.....X.X.......","X..XX..XX..XX..."},{"........X.......","....X.......X...","....X.......X..X","........X..x...."},{"x.x.x.x.x.x.x.x.","..x...x...x...x.","xxxxxxxxxxxxxxxx","x..x..x..x..x..x"},{"..X...X...X...X.","......X........."},
  {"..x..x..x..x..x.","x...x.x...x.x...","....x..x....x..x",".x..x..x.x..x..x"},{"0.0.0.0.0.0.0.0.","0..0..0..0..0.1.","000.000.000.0001","0...0.0.1...0..."},{"X...............","........X.......","......X.....X...","X..X............"},{"aaab","aaaa","abaa","aaca"},1,"Snare",{10,18,15,17},0,1,.35f,{22,23,8,29},9}};
 return g; }

inline std::string setName (int i) { const auto& g = genres()[i / kPerGenre]; const int v = i % kPerGenre; const std::string a = g.a[v % 8]; return a + g.b[(v / 8 + v) % 4]; }

// ---------- Szenen, bewusst wie Spielzuege benannt ----------
inline const char* const* sceneNames() { static const char* const n[kScenes] = {"Neutral","Aufbau","Abtauchen","Echo-Wurf","Halle","Stottern","Nur Trommeln","Ohne Kick","Bitgrab","Bandstopp","Scherben","Rückwärts","Röhre","Zerhackt","Schleifstein","Alles"}; return n; }
inline void buildScenes (Pattern& P, const Genre& g, Rng& r) {
    auto S = [&P] (int s, int t, int p, float v) { P.scenes[s].v[t][p] = clampP (p, v); };
    for (int t = 0; t < 7; ++t) {
        const bool drum = t < 5; const float jit = r.f() * .1f;
        S (1, t, FTYP, 2); S (1, t, CUT, t == 0 ? .55f : .6f + jit); S (1, t, RES, .35f); if (t > 0) S (1, t, X2MIX, .45f);
        if (P.kit[t][FTYP] < 2) { S (2, t, CUT, .28f + jit); S (2, t, RES, .45f); } else S (2, t, VOL, .25f);
        if (t > 0) { S (3, t, X1MIX, .75f); S (3, t, X1B, .72f); if (t < 5) S (3, t, HOLD, 1); }
        S (4, t, X2MIX, t == 0 ? .25f : .85f); S (4, t, X2A, .8f); if (t == 0) S (4, t, VOL, .5f);
        if (drum) { S (5, t, RTRG, t == 0 ? 3 : 5); S (5, t, RTIM, t == 1 ? 2 : 4); S (5, t, RVOL, -.6f); }
        if (t >= 5) S (6, t, VOL, 0); 
        S (8, t, CRUSH, .55f + jit * 2); S (8, t, DRIVE, std::min (1.f, P.kit[t][DRIVE] + .2f));
        S (9, t, PITCH, -24); S (9, t, CUT, std::min (P.kit[t][CUT], .5f)); 
        if (drum) { S (10, t, START, .25f + jit * 3); S (10, t, HOLD, .5f); S (10, t, PAN, (t & 1) ? -.6f : .6f); S (10, t, PITCH, clampP (PITCH, P.kit[t][PITCH] + 5)); }
        S (11, t, RATE, -1); S (13, t, HOLD, .6f); S (13, t, REL, .05f); if (t >= 5) { S (13, t, L1SPD, 11); S (13, t, L1SHP, 3); S (13, t, L1DST, 6); S (13, t, L1DEP, .8f); }
        S (14, t, DRIVE, .85f); S (14, t, VOL, P.kit[t][VOL] * .72f); S (14, t, RES, .5f);
        S (15, t, CRUSH, .35f); if (t > 0) S (15, t, X1MIX, .6f); S (15, t, X2MIX, t ? .7f : .2f); if (drum) { S (15, t, RTRG, 2); S (15, t, RTIM, 5); }
    }
    S (7, 0, VOL, 0); S (7, 5, CUT, .3f); S (12, 4, X1TYP, FX_COMB); S (12, 4, X1A, .35f); S (12, 4, X1B, .85f); S (12, 4, X1C, .3f); S (12, 4, X1MIX, .9f); S (12, 6, X1TYP, FX_FLANGER); S (12, 6, X1MIX, .9f); S (12, 6, X1C, .8f); S (12, 3, X1TYP, FX_COMB); S (12, 3, X1MIX, .8f); S (12, 3, X1B, .8f);
    if (P.master8) { S (1, 7, X1TYP, FX_DJF); S (1, 7, X1A, .78f); S (1, 7, X1MIX, 1); S (5, 7, X2TYP, FX_REPEAT); S (5, 7, X2A, .4f); S (5, 7, X2MIX, 1); S (9, 7, X1TYP, FX_DJF); S (9, 7, X1A, .15f); S (9, 7, X1MIX, 1); S (13, 7, X1TYP, FX_GATE); S (13, 7, X1A, .2f); S (13, 7, X1MIX, 1); S (15, 7, X2TYP, FX_FLANGER); S (15, 7, X2MIX, .6f); }
    else { S (6, 7, VOL, 0); S (3, 7, X1MIX, .8f); S (4, 7, X2MIX, .9f); S (2, 7, CUT, .3f); }
    (void) g;
}

inline void buildSet (int idx, Project& J) {
    auto& L = Library::get(); const int gi = idx / kPerGenre, v = idx % kPerGenre; const Genre& g = genres()[gi]; Rng r; r.s = (uint32_t) (idx + 1) * 2654435761u | 1u; for (int i = 0; i < 8; ++i) r.u();
    const int A = v % 4, B = (v / 4 + A) % 4, C = (v / 8 + B * 3) % 4, D = (v * 7 / 5 + 1) % 4, E = (int) (r.u() % 4), F = (v / 2 + gi) % 4;
    J.name = setName (idx); J.bpm = std::floor (g.lo + (g.hi - g.lo) * ((v * 13) % 32) / 31.f + .5f); J.sceneA = 0; J.sceneB = 1 + v % 15; J.recSrc = 1; J.recLen = 16; J.recLoop = gi == 14 || (gi == 7 && v % 4 == 3) || (gi == 2 && v % 8 == 5);
    int slots = 0; auto slot = [&] (int lib) { for (int i = 0; i < slots; ++i) if (J.slot[i]->factory == lib) return (float) i; J.slot[slots] = L.sample (lib); return (float) slots++; };
    const int root = (int) (r.u() % 8) - 3; const bool m8 = v & 1, amb = gi == 13; Pattern& P = J.pat[0]; P.init(); P.master8 = m8; P.swing = std::min (.6f, g.swing * (.8f + .4f * r.f()));
    auto K = [&P] (int t, int p, float x) { P.kit[t][p] = clampP (p, x); };
    const float dirt = g.dirt, space = g.space;
    // Klangbelegung
    K (0, SMP, slot (L.find ("Kick", g.k0 + v * 5 % 24))); K (0, VOL, amb ? .46f : .7f); K (0, DRIVE, dirt * .45f * r.f()); K (0, PITCH, std::floor (r.b() * 2)); K (0, X1TYP, FX_EQ); K (0, X1A, .56f); K (0, X1MIX, .6f); K (0, X2TYP, FX_REVERB); K (0, X2A, .3f); K (0, X2C, .9f);
    K (1, SMP, slot (L.find (g.clap, v * 3 + gi))); K (1, VOL, .76f); K (1, PITCH, std::floor (r.b() * 3)); K (1, X1TYP, FX_DELAY); K (1, X1A, .5f); K (1, X1B, .45f); K (1, X1MIX, r.f() * .12f * space); K (1, X2TYP, FX_REVERB); K (1, X2A, .35f + .3f * space); K (1, X2MIX, .12f + .3f * space); K (1, DRIVE, dirt * .4f);
    K (2, SMP, slot (L.find ("Hat zu", v * 5 + gi))); K (2, VOL, .72f); K (2, PAN, (v & 2 ? .3f : -.3f)); K (2, FTYP, 2); K (2, CUT, .5f + .2f * r.f()); K (2, L1DST, 8); K (2, L1SPD, 3); K (2, L1DEP, .15f * r.b()); K (2, X1TYP, FX_DELAY); K (2, X1A, .4f); K (2, X1B, .35f); K (2, X2TYP, FX_REVERB); K (2, X2A, .3f); K (2, X2MIX, .1f * space); K (2, CRUSH, dirt > .4f ? .15f * r.f() : 0);
    const bool openHat = (v / 4) % 2 == 0 && ! amb; K (3, SMP, slot (openHat ? L.find ("Hat offen", v + gi * 3) : L.find ("Perkussion", v * 7 + gi * 5))); K (3, VOL, .7f); K (3, PAN, (v & 2 ? -.4f : .4f)); K (3, HOLD, openHat ? 1.6f : 8); K (3, REL, .22f); K (3, X1TYP, FX_DELAY); K (3, X1A, .5f); K (3, X1B, .4f + .25f * space); K (3, X1MIX, openHat ? 0 : .15f + .35f * space); K (3, X2TYP, FX_REVERB); K (3, X2A, .4f + .3f * space); K (3, X2MIX, .1f + .4f * space);
    const int lp = L.find ("Schleife", g.loops[C]); K (4, SMP, slot (lp)); K (4, MODE, SLICED); K (4, VOL, gi == 7 || gi == 8 || gi == 14 ? .82f : .68f); K (4, FTYP, gi == 7 || gi == 8 ? 0 : 2); K (4, CUT, gi == 7 || gi == 8 ? 1 : .42f + .12f * r.f()); K (4, X1TYP, v % 3 == 0 ? FX_FLANGER : v % 3 == 1 ? FX_DELAY : FX_COMB); K (4, X1MIX, v % 3 == 0 ? .25f * dirt : 0); K (4, X2TYP, FX_REVERB); K (4, X2MIX, .08f + .15f * space); K (4, DRIVE, dirt * .4f); K (4, CRUSH, gi == 11 ? .25f : gi == 14 || gi == 15 ? .2f : 0); K (4, REL, .12f);
    const float loopRate = J.bpm / (float) J.slot[(int) P.kit[4][SMP]]->bpm; K (4, PITCH, std::max (-7.f, std::min (7.f, 12 * std::log2 (loopRate))));
    K (5, SMP, slot (L.find ("Bass", g.bassSet[D]))); K (5, VOL, amb ? .42f : .56f); K (5, PITCH, (float) root); K (5, HOLD, gi == 5 ? 1.2f : gi == 9 || gi == 12 || amb ? 12 : 3); K (5, REL, .2f); K (5, CUT, gi == 5 ? .42f : .62f + .2f * r.f()); K (5, RES, gi == 5 ? .72f : .2f); K (5, FENV, gi == 5 ? .4f : .1f); K (5, FDEC, .3f + .15f * r.f()); K (5, DRIVE, dirt * .5f); K (5, L1DST, 8); K (5, L1SPD, gi == 9 ? 7 + D % 3 : 1); K (5, L1DEP, gi == 9 ? .35f : .12f); K (5, L1SHP, gi == 9 && D == 1 ? 1 : 0); K (5, X1TYP, FX_DELAY); K (5, X1A, .5f); K (5, X1C, .8f); K (5, X1MIX, gi == 5 ? .2f : 0); K (5, X2TYP, gi == 5 ? FX_DIST : FX_CHORUS); K (5, X2A, .3f); K (5, X2MIX, gi == 5 ? .35f : .1f);
    // Harmonie: Akkord, Flaeche oder Lead
    static const int cqDur[4] = {1,4,1,6}, cqMoll[4] = {0,2,3,7}; static const float dlTime[4] = {.5f,.7f,.3f,.7f}; const int cq = g.scale == 3 ? cqDur[E] : cqMoll[E]; const bool pd = amb || (space > .4f && v % 4 == 2); const bool ld = ! pd && v % 5 == 4;
    K (6, SMP, slot (pd ? L.find ("Fläche", cq * 3 + v % 3) : ld ? L.find ("Lead", v * 3 + gi) : L.find ("Akkord", cq * 4 + (v % 3 == 2 ? v / 3 % 4 : g.chordKind)))); K (6, MODE, pd ? LOOP : ONESHOT); K (6, VOL, pd ? .7f : .76f); K (6, PITCH, (float) root - (pd ? 12 : 0)); K (6, ATK, pd ? .4f : 0); K (6, HOLD, pd ? 14 : 3); K (6, REL, pd ? .7f : .35f); K (6, CUT, .6f + .28f * r.f()); K (6, RES, .25f); K (6, FENV, .15f + .2f * r.f()); K (6, FDEC, .4f); K (6, L1DST, 8); K (6, L1SPD, v % 4); K (6, L1DEP, .2f + .15f * r.f()); K (6, L2DST, 7); K (6, L2SPD, 4); K (6, L2DEP, .25f);
    K (6, X1TYP, FX_DELAY); K (6, X1A, dlTime[F]); K (6, X1B, .4f + .35f * space); K (6, X1C, .35f); K (6, X1MIX, .15f + .4f * space); K (6, X2TYP, FX_REVERB); K (6, X2A, .45f + .4f * space); K (6, X2B, .4f); K (6, X2MIX, .15f + .45f * space);
    if (m8) { K (7, VOL, .8165f); K (7, X1TYP, FX_DJF); K (7, X1A, .5f); K (7, X1MIX, 1); K (7, X2TYP, FX_COMP); K (7, X2A, .8f); K (7, X2C, .08f); K (7, X2MIX, amb ? 0 : .5f); }
    else { const char* c8[4] = {"Stimme","Textur","Effekt","Perkussion"}; const int q = amb ? 1 : (v / 2) % 4; K (7, SMP, slot (L.find (c8[q], v * 3 + gi))); K (7, MODE, q == 1 ? LOOP : ONESHOT); K (7, VOL, q == 1 ? .45f : .54f); K (7, PITCH, q == 0 ? (float) root : 0); K (7, HOLD, q == 1 ? 16 : 8); K (7, REL, .5f); K (7, X1TYP, FX_DELAY); K (7, X1A, .7f); K (7, X1B, .6f); K (7, X1MIX, q == 1 ? 0 : .35f); K (7, X2TYP, FX_REVERB); K (7, X2A, .7f); K (7, X2MIX, .35f); K (7, L1DST, 7); K (7, L1SPD, 1); K (7, L1DEP, .4f); }

    auto lane = [&P, &r] (int t, const char* s, int len) { P.len[t] = len; const int n = (int) std::strlen (s); for (int i = 0; i < len; ++i) { Step& q = P.steps[t][i]; const char c = s[i % n]; if (c == '.') continue; q.on = 1; q.vel = (uint8_t) ((c == 'X' ? 120 : c == 'x' ? 96 : 58) + (int) (r.u() % 8)); } };
    lane (0, g.kick[A], 32); lane (1, g.sn[B], 32); lane (2, g.hh[C], 16); lane (3, openHat ? g.oh[v & 1] : g.pc[D], openHat ? 16 : (v % 8 == 6 ? 12 : 16)); 
    if (! amb) { P.steps[0][30].on = v % 3 == 0; P.steps[0][30].cond = 8; P.steps[1][31].on = v % 4 != 1; P.steps[1][31].vel = 60; P.steps[1][31].cond = 4; }
    for (int i = 0; i < 16; ++i) if (P.steps[2][i].on) { if ((v + i) % 7 == 3) { P.steps[2][i].lock[RTRG] = gi == 12 ? 3 : 1; P.steps[2][i].lock[RTIM] = gi == 12 ? 5 : 4; P.steps[2][i].cond = gi == 12 ? 0 : 13; } if (i % 4 == 2) P.steps[2][i].lock[CUT] = P.kit[2][CUT] - .08f; }
    // Scheiben: Grundmuster folgt der Schleife, dazu Vertauschungen
    P.len[4] = 32; const int dens = gi == 7 || gi == 8 || gi == 14 ? 1 : (v & 2) ? 1 : 2; for (int i = 0; i < 32; i += dens) { Step& q = P.steps[4][i]; if (amb && i % 8) continue; q.on = 1; q.vel = 100; int sl = i; const float h = r.f(), wild = gi == 14 ? .45f : gi == 8 ? .22f : .1f; if (h < wild) sl = (int) (r.u() % 32); q.lock[SLICE] = (float) sl; if (h > .955f) { q.lock[RTRG] = 2; q.lock[RTIM] = 4; } if (h > .92f && h < .94f) q.lock[RATE] = -1; if (gi == 14 && h > .6f && h < .7f) q.lock[PITCH] = clampP (PITCH, P.kit[4][PITCH] + (float) ((int) (r.u() % 13) - 6)); }
    if (J.recLoop) { for (int i = 16; i < 32; ++i) if (P.steps[4][i].on && r.f() < .4f) { P.steps[4][i].lock[MODE] = BUFFER; P.steps[4][i].lock[LEN] = .5f; P.steps[4][i].lock[SLICE] = (float) (r.u() % 16); P.steps[4][i].lock[PITCH] = 0; } }
    // Bass und Akkorde: 4 Takte mit Fortschreitung
    const char* pg = g.prog[E]; P.len[5] = P.len[6] = 64;
    for (int bar = 0; bar < 4; ++bar) { int off = pg[bar] - 'a'; if (off > 6) off -= 12; const char* bl = g.bs[(bar == 3 && v % 2) ? (D + 1) % 4 : D]; const char* cl = g.ch[bar == 3 ? (F + 1) % 4 : F];
        for (int i = 0; i < 16; ++i) { if (bl[i] != '.') { Step& q = P.steps[5][bar * 16 + i]; q.on = 1; q.vel = (uint8_t) (i % 4 == 0 ? 115 : 98); float n = (float) (root + off + degree (g.scale, bl[i] - '0')); if (n > 14) n -= 12; q.lock[PITCH] = n; if (gi == 5) { q.lock[CUT] = .34f + .22f * r.f(); if (r.f() < .22f) { q.lock[FENV] = .6f; q.vel = 124; } } }
            if (cl[i] != '.') { Step& q = P.steps[6][bar * 16 + i]; q.on = 1; q.vel = (uint8_t) (cl[i] == 'X' ? 112 : 88); q.lock[PITCH] = clampP (PITCH, (float) (root + off - (pd ? 12 : 0)) + (ld ? (float) degree (g.scale, (int) (r.u() % 5)) : 0)); if (space > .5f && i > 8 && ! pd) q.cond = 9; } } }
    if (! m8) { P.len[7] = 64; if (P.kit[7][MODE] == LOOP) P.steps[7][0].on = P.steps[7][32].on = 1; else { const int at[4] = {14,28,6,44}; P.steps[7][at[E]].on = 1; P.steps[7][at[(E + 2) % 4]].on = 1; P.steps[7][at[(E + 2) % 4]].cond = 9; } }
    buildScenes (P, g, r);
    // B: Variation, C: Break, D: Hoehepunkt
    J.pat[1] = P; { Pattern& Q = J.pat[1]; Q.len[1] = Q.len[2] = 32; for (int i = 16; i < 32; ++i) Q.steps[2][i] = Q.steps[2][i - 16]; for (int i = 0; i < 32; ++i) { const char c = g.kick[(A + 1) % 4][i % 16]; Q.steps[0][i] = Step(); if (c != '.') { Q.steps[0][i].on = 1; Q.steps[0][i].vel = c == 'X' ? 120 : 85; } const char h = g.pc[(D + 1) % 4][i % 16]; if (i < 16) { Q.steps[3][i] = Step(); if (h != '.') { Q.steps[3][i].on = 1; Q.steps[3][i].vel = h == 'x' ? 95 : 60; } } } Q.len[3] = 16; for (int bar = 0; bar < 4; ++bar) for (int i = 0; i < 16; ++i) { Step& q = Q.steps[5][bar * 16 + i]; q = Step(); const char c = g.bs[(D + 2) % 4][i]; int off = pg[bar] - 'a'; if (off > 6) off -= 12; if (c != '.') { q.on = 1; q.vel = 104; float n = (float) (root + off + degree (g.scale, c - '0')); if (n > 14) n -= 12; q.lock[PITCH] = n; } } }
    J.pat[2] = P; { Pattern& Q = J.pat[2]; for (int i = 0; i < 32; ++i) { Q.steps[0][i].on = 0; if (i % 8 != 4 && i < 24) Q.steps[1][i].on = 0; } for (int i = 24; i < 32; ++i) { Q.steps[1][i].on = 1; Q.steps[1][i].cond = 0; Q.steps[1][i].vel = (uint8_t) (40 + (i - 24) * 10); } Q.kit[5][VOL] *= .8f; Q.kit[6][X2MIX] = std::min (1.f, P.kit[6][X2MIX] + .25f); Q.kit[6][CUT] = std::min (1.f, P.kit[6][CUT] + .12f); Q.kit[4][CUT] = .55f; Q.kit[4][FTYP] = 2; }
    J.pat[3] = J.pat[1]; { Pattern& Q = J.pat[3]; Q.kit[4][VOL] = std::min (.9f, P.kit[4][VOL] + .06f); for (int i = 0; i < 32; ++i) { Q.steps[1][i] = P.steps[1][i % 32]; Step& h = Q.steps[2][i]; if (! h.on && i % 2 == 0) { h.on = 1; h.vel = 60; } } for (int i = 28; i < 32 && ! amb; ++i) { Q.steps[1][i].on = 1; Q.steps[1][i].cond = 11 + 2; Q.steps[1][i].cond = 9; Q.steps[1][i].vel = (uint8_t) (60 + (i - 28) * 18); } Q.kit[6][FENV] = std::min (1.f, P.kit[6][FENV] + .1f); }
    J.song[0] = { 0, 4 }; J.song[1] = { 1, 4 }; J.song[2] = { 2, 4 }; J.song[3] = { 3, 8 };
}

// ---------- Spur-Klaenge: Sample plus kompletter Kanalzug ----------
inline const char* const* treatNames() { static const char* const n[24] = {"Trocken","Kammer","Dub","Presse","Schleier","Rost","Tiefer","Höher","Säge-LFO","Röhre","Atem","Flatter","Tunnel","Zerkratzt","Umkehr","Funkenflug","Pumpe","Breit","Orbit","Glut","Tropfstein","Magnet","Frost","Abgrund"}; return n; }
inline std::string soundCat (int i) { static const char* const c[16] = {"Kick","Snare","Clap","Hat zu","Hat offen","Perkussion","Bass","Bass","Akkord","Akkord","Fläche","Lead","Stimme","Effekt","Textur","Schleife"}; return c[i / 24]; }
inline int soundSample (int i) { const int q = i / 24, k = i % 24; const auto& L = Library::get(); return L.find (soundCat (i).c_str(), k * (q == 7 || q == 9 ? 7 : q == 15 ? 3 : 5) + (q == 7 ? 3 : q == 9 ? 2 : 0)); }
inline std::string soundName (int i) { return Library::get().defs[(size_t) soundSample (i)].name + " · " + treatNames()[i % 24]; }
inline void buildSound (int i, float* k) {
    for (int p = 0; p < NP; ++p) if (p != SMP) k[p] = def (p).def; const std::string c = soundCat (i); auto K = [k] (int p, float v) { k[p] = clampP (p, v); };
    if (c == "Fläche" || c == "Textur") { K (MODE, LOOP); K (ATK, .35f); K (HOLD, 14); K (REL, .65f); K (VOL, .6f); } else if (c == "Schleife") { K (MODE, i % 2 ? SLICED : LOOP); K (STRETCH, 1); } else if (c == "Hat zu" || c == "Hat offen") K (VOL, .55f);
    auto fx = [&K] (int n, int t, float a, float b, float cc, float m) { const int o = n ? X2TYP : X1TYP; K (o, (float) t); K (o + 1, a); K (o + 2, b); K (o + 3, cc); K (o + 4, m); };
    auto lfo = [&K] (int n, int sp, float d, int ds, int sh) { const int o = L1SPD + n * 4; K (o, (float) sp); K (o + 1, d); K (o + 2, (float) ds); K (o + 3, (float) sh); };
    switch (i % 24) {
        case 0: fx (0, FX_EQ, .5f, .5f, .58f, 1); break;
        case 1: fx (1, FX_REVERB, .35f, .5f, .3f, .4f); break;
        case 2: fx (0, FX_DELAY, .5f, .72f, .3f, .5f); fx (1, FX_REVERB, .7f, .4f, .4f, .35f); K (CUT, .62f); break;
        case 3: K (DRIVE, .5f); fx (0, FX_COMP, .55f, .7f, .35f, .9f); break;
        case 4: fx (0, FX_CHORUS, .3f, .7f, 1, .7f); fx (1, FX_REVERB, .75f, .3f, .3f, .5f); K (CUT, .7f); lfo (0, 2, .2f, 8, 0); break;
        case 5: K (CRUSH, .4f); fx (0, FX_DIST, .45f, .5f, .2f, .6f); break;
        case 6: K (PITCH, -7); K (CUT, .66f); K (REL, .5f); fx (1, FX_REVERB, .5f, .3f, .1f, .25f); break;
        case 7: K (PITCH, 7); K (FTYP, 2); K (CUT, .35f); fx (0, FX_DELAY, .3f, .5f, .7f, .35f); break;
        case 8: K (CUT, .55f); K (RES, .5f); lfo (0, 9, .45f, 8, 2); fx (1, FX_REVERB, .4f, .5f, .4f, .25f); break;
        case 9: fx (0, FX_COMB, .4f, .8f, .35f, .7f); fx (1, FX_WIDTH, .8f, .3f, .3f, .8f); break;
        case 10: K (ATK, .3f); K (REL, .6f); K (CUT, .6f); lfo (0, 5, .4f, 6, 0); fx (1, FX_REVERB, .7f, .4f, .3f, .5f); break;
        case 11: K (RTRG, 4); K (RTIM, 5); K (RVOL, -.7f); fx (0, FX_DELAY, .2f, .5f, .5f, .3f); break;
        case 12: fx (0, FX_FLANGER, .25f, .8f, .8f, .8f); fx (1, FX_REVERB, .85f, .25f, .4f, .55f); break;
        case 13: fx (0, FX_LOFI, .35f, .5f, .5f, .8f); lfo (0, 11, .15f, 1, 4); break;
        case 14: K (RATE, -1); fx (1, FX_REVERB, .6f, .5f, .3f, .45f); break;
        case 15: K (RTRG, 7); K (RTIM, 7); K (RVOL, -.9f); K (FTYP, 3); K (CUT, .65f); lfo (0, 11, .6f, 8, 4); fx (0, FX_DELAY, .4f, .6f, .7f, .4f); break;
        case 16: lfo (0, 7, -.7f, 6, 5); fx (0, FX_COMP, .6f, .8f, .3f, 1); break;
        case 17: fx (0, FX_WIDTH, 1, .5f, .4f, 1); fx (1, FX_CHORUS, .2f, .6f, 1, .5f); break;
        case 18: lfo (0, 4, .9f, 7, 0); lfo (1, 2, .3f, 8, 1); K (CUT, .65f); fx (0, FX_PHASER, .3f, .7f, .6f, .8f); fx (1, FX_REVERB, .6f, .4f, .3f, .3f); break;
        case 19: K (DRIVE, .75f); K (CUT, .5f); K (RES, .5f); K (FENV, .35f); K (FDEC, .4f); K (VOL, .65f); break;
        case 20: fx (0, FX_DELAY, .3f, .8f, .75f, .55f); K (HOLD, 1); K (REL, .15f); lfo (0, 9, .25f, 1, 4); break;
        case 21: fx (0, FX_RING, .55f, .3f, .3f, .5f); fx (1, FX_REVERB, .5f, .5f, .5f, .3f); break;
        case 22: K (FTYP, 2); K (CUT, .5f); fx (0, FX_CHORUS, .5f, .4f, 1, .6f); fx (1, FX_REVERB, .9f, .8f, .7f, .6f); break;
        default: K (PITCH, -12); K (CUT, .45f); K (DRIVE, .3f); fx (1, FX_REVERB, .95f, .2f, 0, .6f); break;
    }
    // kurze und helle Quellen brauchen offenere Filter und schnellere Huellkurven
    const bool hat = c == "Hat zu" || c == "Hat offen", hit = hat || c == "Clap" || c == "Snare" || c == "Kick" || c == "Perkussion";
    if (hat) { if (k[FTYP] < 2 && k[CUT] < 1) { K (CUT, .8f + .15f * k[CUT]); K (VOL, .75f); } if (k[PITCH] < -5) K (PITCH, -5); }
    if (hit) K (ATK, k[ATK] * .3f);
    if (k[RATE] < 0 && c != "Schleife" && k[MODE] != LOOP) K (LEN, hit ? .4f : .3f);
    if (c == "Fläche" || c == "Textur" || c == "Effekt") { if (i % 24 == 15 || i % 24 == 11) { K (ATK, 0); K (FTYP, 0); K (RVOL, -.4f); } if (i % 24 == 18) K (CUT, .85f); }
    if (hit && i % 24 == 18) K (L2DEP, .06f);
}
} // namespace kb
