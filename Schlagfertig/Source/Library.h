// SCHLAGFERTIG - Werksbibliothek: 720 Klaenge in 16 Kategorien
#pragma once
#include "Synth.h"

namespace sf {
struct SampleDef { std::string name; int cat; std::function<void (Sample&)> gen; };
class Library {
public:
    enum Cat { KICK, SNARE, CLAP, HATC, HATO, CYM, PERC, BASS, CHORD, PAD, KEYS, LEAD, VOX, FXS, TEX, LOOPS, NCAT };
    static const char* catName (int c) { static const char* const n[NCAT] = {"Kick","Snare","Clap","Hat zu","Hat offen","Becken","Perkussion","Bass","Akkord","Fläche","Tasten","Lead","Stimme","Effekt","Textur","Schleife"}; return n[c]; }
    std::vector<SampleDef> defs; std::vector<SamplePtr> cache; int first[NCAT] {}, count[NCAT] {};
    static Library& get() { static Library L; return L; }
    SamplePtr sample (int i) { if (i < 0 || i >= (int) defs.size()) return nullptr; auto& c = cache[(size_t) i]; if (! c) { auto s = std::make_shared<Sample>(); s->name = defs[(size_t) i].name; s->cat = catName (defs[(size_t) i].cat); s->factory = i; defs[(size_t) i].gen (*s); if (s->slices[s->numSlices] == 0) s->gridSlices (16); c = s; } return c; }
    int at (int cat, int k) const { const int n = count[cat]; return first[cat] + ((k % n) + n) % n; }
    int catOf (int i) const { return defs[(size_t) i].cat; }
private:
    int cur = 0;
    void cat (int c) { cur = c; first[c] = (int) defs.size(); }
    void add (const std::string& n, std::function<void (Sample&)> g) { defs.push_back ({ n, cur, std::move (g) }); ++count[cur]; }
    void loop (Sample& s, float bpm, int bars, float swing, const char* const* lanes, const int* smp, const float* vol, int n, float drive, uint32_t seed) {
        const double st = 44100 * 15. / bpm; syn::alloc (s, st * 16 * bars / 44100, true); Rng r; r.s = seed * 2203 + 17;
        for (int k = 0; k < n; ++k) { const auto d = sample (smp[k]); const int ln = (int) std::strlen (lanes[k]); const float pan = k < 2 ? .5f : (k & 1 ? .34f : .66f);
            for (int i = 0; i < 16 * bars; ++i) { const char c = lanes[k][i % ln]; if (c == '.') continue; const float v = (c == 'X' ? 1.f : c == 'x' ? .72f : .32f) * vol[k] * (.92f + .16f * r.f()); const int o = (int) (st * (i + (i & 1 ? swing * .5f : 0)) + r.f() * 90);
                for (int j = 0; j < d->frames; ++j) { const auto q = (size_t) ((o + j) % s.frames); const float x = d->l[(size_t) j] * v, y = d->r.empty() ? x : d->r[(size_t) j] * v; s.l[q] += x * pan * 2; s.r[q] += y * (1 - pan) * 2; } } }
        if (drive > 0) for (auto* v : { &s.l, &s.r }) for (auto& x : *v) x = std::tanh (x * (1 + drive * 4));
        syn::finish (s, .9f, false); s.bpm = bpm; s.gridSlices (16 * bars);
    }
    static float qz (float v, float s) { return std::round (v / s) * s; }
    Library() {
        using namespace syn; Rng r; r.s = 133; auto rng = [&r] (float a, float b) { return a + (b - a) * r.f(); };
        auto names = [this] (const char* pre, std::initializer_list<const char*> a, std::initializer_list<const char*> b, int max, const std::function<std::function<void (Sample&)> (int, int, uint32_t)>& mk) { int i = 0, n = 0; for (auto y : b) { int k = 0; for (auto x : a) { if (n >= max) return; add (std::string (pre) + (*pre ? " " : "") + x + (*y ? " " : "") + y, mk (k++, i, (uint32_t) (cur * 1000 + n))); ++n; } ++i; } };
        cat (KICK); names ("Kick", {"Fundament","Presse","Samt","Lang","Holz","Beton","Knapp","Tresor","Pappe","Abriss","Puls","Klack","Gummi","Staub","Ofen","Wumme"}, {"","Hart","Weich","Tief"}, 64, [&] (int k, int m, uint32_t) { static const float K[16][7] = {{48,3,.03f,.22f,.3f,.1f,0},{52,4,.025f,.14f,.6f,.6f,.1f},{50,1.6f,.04f,.16f,.1f,0,0},{41,3,.035f,.55f,.25f,.15f,0},{62,2.2f,.018f,.09f,.7f,.1f,.15f},{46,5,.03f,.2f,.8f,1,.2f},{58,3.5f,.015f,.07f,.6f,.2f,0},{44,4,.045f,.26f,.4f,.5f,.05f},{74,1.4f,.02f,.08f,.4f,.05f,.5f},{43,6,.04f,.32f,1,1.6f,.3f},{47,2,.05f,.2f,.05f,0,0},{55,8,.008f,.12f,1,.3f,0},{45,2.8f,.09f,.22f,.1f,.3f,0},{60,1.8f,.025f,.12f,.3f,.4f,.8f},{49,3.2f,.06f,.24f,.2f,.7f,.1f},{38,4.5f,.06f,.5f,.3f,.8f,0}}; const float* q = K[k]; const float f = q[0] * (m == 3 ? .84f : 1), a = q[1] * (m == 1 ? 1.3f : m == 2 ? .7f : 1), d = q[3] * (m == 3 ? 1.4f : m == 2 ? .8f : 1), c = q[4] * (m == 2 ? .3f : m == 1 ? 1.4f : 1), dr = q[5] + (m == 1 ? .7f : 0), p = q[2], no = q[6]; return [=] (Sample& s) { kick (s, f, a, p, d, c, dr, no); }; });
        cat (SNARE); names ("Snare", {"Blech","Trocken","Fett","Papier","Hell","Tief","Maschine","Kellerwand","Peitsche","Besen","Dose","Splitter","Leder","Zisch","Bruch","Gips"}, {"","Kurz","Raum"}, 48, [&] (int, int m, uint32_t q) { const float f = rng (150, 260), d = rng (.05f, .16f) * (m == 1 ? .55f : m == 2 ? 1.7f : 1), t = rng (.3f, 1), h = rng (1600, 5200), k = rng (.2f, .9f); return [=] (Sample& s) { snare (s, f, d, t, h, k, q); }; });
        cat (CLAP); names ("Clap", {"Saal","Eng","Vier","Hoch","Dunkel","Schwarm","Knall","Lang","Dünn","Plaza"}, {"","Trocken","Weit"}, 30, [&] (int, int m, uint32_t q) { const float h = rng (900, 2400), d = rng (.05f, .16f) * (m == 1 ? .5f : m == 2 ? 1.6f : 1), g = rng (.007f, .014f); const int c = 2 + (int) (r.u() % 4); return [=] (Sample& s) { clap (s, h, d, g, c, q); }; });
        cat (HATC); names ("Hat", {"Nadel","Sand","Uhrwerk","Folie","Chrom","Tick","Kies","Draht","Glas","Zink","Atem","Funke","Spray","Kante"}, {"","Fein","Dick"}, 42, [&] (int, int m, uint32_t q) { const float b = rng (260, 620), d = rng (.012f, .045f), t = rng (.1f, 1), h = rng (6000, 10000) * (m == 2 ? .7f : m == 1 ? 1.15f : 1); return [=] (Sample& s) { hat (s, b, d, t, h, q); }; });
        cat (HATO); names ("Offen", {"Zisch","Bronze","Weit","Kühl","Rost","Gischt","Stahl","Schleier","Dampf","Sieb"}, {"","Kurz","Dunkel"}, 30, [&] (int, int m, uint32_t q) { const float b = rng (260, 560), d = rng (.09f, .3f) * (m == 1 ? .5f : 1), t = rng (.2f, 1), h = rng (5200, 8600) * (m == 2 ? .65f : 1); return [=] (Sample& s) { hat (s, b, d, t, h, q); }; });
        cat (CYM); names ("Becken", {"Ride Klar","Ride Dunkel","Crash Weit","Crash Kurz","Ride Glocke","Schrott","Splash","Nebel"}, {"","Alt"}, 16, [&] (int, int, uint32_t q) { const float b = rng (320, 720), d = rng (.35f, .9f), t = rng (.4f, .95f), h = rng (3200, 6000); return [=] (Sample& s) { hat (s, b, d, t, h, q); }; });
        cat (PERC); { static const struct { const char* n; int k; float f, d; } T[] = {{"Tom",0,120,.18f},{"Conga",0,260,.13f},{"Bongo",0,470,.05f},{"Tabla",0,205,.25f},{"Rim",1,1650,.012f},{"Clave",1,2450,.022f},{"Holzblock",1,1120,.03f},{"Glocke",2,540,.09f},{"Agogo",2,1050,.12f},{"Shaker",3,7200,.045f},{"Tamburin",3,7600,.08f},{"Rohr",4,420,.2f},{"Triangel",4,1980,.35f},{"Schüssel",4,240,.5f},{"Zap",5,180,.05f},{"Tropfen",6,900,.04f},{"Frosch",6,310,.06f}}; for (const auto& t : T) for (int m = 0; m < 4; ++m) { static const char* const M[] = {"Tief","Mitte","Hoch","Kurz"}; static const float mu[] = {.7f,1,1.42f,1.1f}; const uint32_t q = (uint32_t) defs.size(); const float f = t.f * mu[m], d = t.d * (m == 3 ? .5f : 1); const int k = t.k; add (std::string (t.n) + " " + M[m], [=] (Sample& s) { perc (s, k, f, d, q); }); } }
        cat (BASS); { static const struct { const char* n; int k; float d, b, r; } T[] = {{"Sub",0,.6f,0,0},{"Säure",1,.25f,.8f,.88f},{"Säure Zart",1,.2f,.4f,.7f},{"Block",2,.22f,.5f,.4f},{"Block Hell",2,.3f,1,.55f},{"Gummi",2,.14f,.35f,.75f},{"Schwebung",3,.9f,.5f,.3f},{"Schwebung Scharf",3,.7f,1,.5f},{"FM",4,.3f,.5f,0},{"FM Hart",4,.4f,1,0},{"Achter",5,.8f,.15f,0},{"Achter Zerre",5,.9f,.7f,0},{"Knurr",6,1.1f,.6f,0},{"Finger",2,.35f,.22f,.2f}}; static const char* const M[] = {"","Kurz","Lang","Offen"}; for (int m = 0; m < 4; ++m) for (const auto& t : T) { const float d = t.d * (m == 1 ? .5f : m == 2 ? 1.6f : 1), b = std::min (1.2f, t.b * (m == 3 ? 1.5f : 1) + (m == 3 ? .1f : 0)), q = t.r; const int k = t.k; add (std::string ("Bass ") + t.n + (m ? " " : "") + M[m], [=] (Sample& s) { bass (s, k, 36, d, b, q); }); } }
        cat (CHORD); { static const char* const S[] = {"Säge","E-Piano","Orgel","Puls"}; for (int m = 0; m < 3; ++m) for (int k = 0; k < 4; ++k) for (int c = 0; c < 8; ++c) { static const char* const M[] = {"","Kurz","Hell"}; const float d = (k == 1 ? .8f : k == 2 ? .5f : .38f) * (m == 1 ? .35f : 1), b = m == 2 ? .85f : .32f; add (std::string (S[k]) + " " + chords()[c].name + (m ? " " : "") + M[m], [=] (Sample& s) { chord (s, c, k, d, b); }); } }
        cat (PAD); { static const char* const S[] = {"Warm","Hohl","Glas"}; for (int m = 0; m < 2; ++m) for (int k = 0; k < 3; ++k) for (int c = 0; c < 8; ++c) { const float b = m ? .75f : .3f; const uint32_t q = (uint32_t) defs.size(); add (std::string ("Fläche ") + S[k] + (m ? " Hell " : " ") + chords()[c].name, [=] (Sample& s) { pad (s, c, k, b, q); }); } }
        cat (KEYS); names ("", {"Glöckchen","Saite"}, {"Kurz","Mittel","Lang","Hell","Dunkel","Silber","Kupfer","Perl","Matt","Tau","Frost","Bernstein"}, 24, [&] (int k, int m, uint32_t) { const float d = .1f + .07f * (float) ((m * 5) % 12), b = .2f + .07f * (float) ((m * 7) % 12); return [=] (Sample& s) { lead (s, k + 1, d, b); }; });
        cat (LEAD); names ("Lead", {"Zupf","Chip","Quint"}, {"Kurz","Mittel","Lang","Hell","Dunkel","Neon","Stahl","Knick","Strahl","Kante"}, 30, [&] (int k, int m, uint32_t) { static const int K[] = {0,3,4}; const int kk = K[k]; const float d = .08f + .06f * (float) ((m * 3) % 10), b = .25f + .08f * (float) ((m * 7) % 10); return [=] (Sample& s) { lead (s, kk, d, b); }; });
        cat (VOX); { static const struct { const char* n; int a, b; float d; bool no; } T[] = {{"Ah",0,0,.4f,false},{"Oh-Ah",3,0,.35f,false},{"Ih",2,2,.3f,false},{"Uh",4,4,.5f,false},{"Eh-Ih",1,2,.25f,false},{"Jau",2,0,.22f,false},{"Wau",4,0,.2f,false},{"Hauch Ah",0,3,.25f,true},{"Hauch Ih",2,1,.2f,true}}; static const char* const M[] = {"","Tief","Hoch"}; static const float N[] = {60,48,72}; for (int m = 0; m < 3; ++m) for (const auto& t : T) { const uint32_t q = (uint32_t) defs.size(); const int a = t.a, b = t.b; const float d = t.d, n = N[m]; const bool no = t.no; add (std::string ("Stimme ") + t.n + (m ? " " : "") + M[m], [=] (Sample& s) { vox (s, a, b, n, d, no, q); }); } }
        cat (FXS); { static const char* const N[] = {"Anstieg","Absturz","Einschlag","Datenfunk","Sirene","Turbine"}; static const float L[] = {2,1.5f,2.5f,1,1.6f,2}; static const char* const M[] = {"","Kurz","Lang","Hektisch","Weit"}; static const float mu[] = {1,.5f,1.9f,.25f,1.4f}; for (int m = 0; m < 5; ++m) for (int k = 0; k < 6; ++k) { const float l = L[k] * mu[m]; const uint32_t q = (uint32_t) defs.size(); add (std::string (N[k]) + (m ? " " : "") + M[m], [=] (Sample& s) { fxs (s, k, l, q); }); } }
        cat (TEX); { static const char* const N[] = {"Knistern","Regen","Wind","Maschinenraum","Resonanz"}; static const char* const M[] = {"Eins","Zwei","Drei"}; for (int m = 0; m < 3; ++m) for (int k = 0; k < 5; ++k) { const uint32_t q = (uint32_t) defs.size(); add (std::string (N[k]) + " " + M[m], [=] (Sample& s) { texture (s, k, q); }); } }
        cat (LOOPS); {
static const struct { const char* n; float bpm, sw, dr; const char* l[5]; int c[5]; } T[] = {
                {"Bruch Klassisch",172,.12f,.5f,{"X.X.......xX....X.X.......x..X..","....X..o.o..X..o....X..o.o....X.","x.x.x.x.x.x.x.x.","..............x.",".......o.......o"},{17,13,1,3,9}},
                {"Bruch Schnell",168,.05f,.6f,{"X..x..X...x.....X..x......x..x..","....X..o....X.oo","xoxoxoxoxoxoxoxo","......x.........","..o..o....o....."},{15,0,4,1,7}},
                {"Bruch Rollend",174,0,.4f,{"X.........X.....","....X.......X..o","x.xxx.xxx.xxx.xx","..........x.....","..x...x...x..x.."},{6,8,6,2,15}},
                {"Bruch Langsam",92,.3f,.5f,{"X..x...X..X.....X..x....X.X...x.","....X.......X...","x.x.x.xxx.x.x.x.","......x.......x.","...o......o..o.."},{8,3,9,7,26}},
                {"Bruch Staubig",86,.4f,.8f,{"X......x..X.....X.x....x..X.....","....X.......X..o","x.x.x.x.x.x.x.xo","..............x.",".o..........o..."},{15,9,6,9,10}},
                {"Bruch Schwer",98,.2f,.9f,{"X.x.....X.X.....","....X.......X...","x.x.x.x.x.x.x.x.","..x.......x.....","......o.......oo"},{9,2,3,4,20}},
                {"Vier Klar",124,.1f,.2f,{"X...X...X...X...","....x.......x...","..x...x...x...x.","..X...X...X...X.","x.oxx.oxx.oxx.ox"},{0,4,0,0,15}},
                {"Vier Rund",122,.25f,.2f,{"X...X...X...X..o","....X.......X...","o.x.o.x.o.x.o.xo","..x...x...x...x.","...x..x....x..x."},{2,1,7,3,3}},
                {"Vier Hart",138,0,.8f,{"X...X...X...X...","............X...","xxxxxxxxxxxxxxxx","..X...X...X...X.","..o..o..o..o..o."},{5,8,5,4,20}},
                {"Vier Dunkel",130,.05f,.6f,{"X...X...X...X...","................","..o...o...o...o.","..x...x...x..xx.","x..x..x...x..x.."},{7,3,1,6,0}},
                {"Oberlauf Eins",126,.1f,0,{"x.x.x.x.x.x.x.x.","..X...X...X...X.","xoxoxoxoxoxoxoxo","....o..o....o..o","..............o."},{-1,-2,15,16,10}},
                {"Oberlauf Zwei",128,.3f,0,{"xxoxxxoxxxoxxxox","..X...X...X..X..","x..x..x.x..x..x.","....X.......X...","o..o....o..o...."},{-1,-2,3,13,4}},
                {"Oberlauf Drei",174,0,.2f,{"x.x.x.x.x.x.x.x.","....x.......x...","xoxxxoxxxoxxxoxx","........x.......","..x..x....x..x.."},{-1,-2,17,19,9}},
                {"Oberlauf Latin",120,.15f,0,{"x.xxx.xxx.xxx.xx","..x...x...x...x.","x..x..x...x.x...","..X..X.X..X..X.X","x...x...x..x..x."},{-1,-2,9,4,3}},
                {"Zweischritt",132,.35f,.3f,{"X.........X.....","....X.......X...","..x...x...x..xx.","......x.......x.","...o...o.o.....o"},{14,5,8,3,8}},
                {"Zweischritt Schief",134,.45f,.3f,{"X......x..X.....X.....X...X.....","....X.......X...","x.xox.x.x.xox.xo","..x.......x.....","......o..o....o."},{14,1,2,5,7}},
                {"Halbzeit",140,0,.7f,{"X.....x.........X..x......x.....","........X.......","x.x.x.x.x.x.xxxx","..............x.","....o.....o....."},{12,2,9,1,21}},
                {"Halbzeit Triolisch",140,0,.5f,{"X.........X.....","........X.......","x..x..x..x..x.x.","......x.........","...o....o..o...."},{21,7,0,7,7}},
                {"Elektro Eins",128,0,.3f,{"X.....X...X.....X..X..X...X.....","....X.......X...","xxxxxxxxxxxxxxxx","..x.......x.....","x...x..x.x..x..."},{11,6,2,8,12}},
                {"Elektro Zwei",132,0,.5f,{"X..X..X....X....","....X.......X..x","x.xxx.xxx.xxx.xx","......x.......x.","...x..x..x..x..x"},{6,12,7,6,22}},
                {"Splitter Eins",150,0,.6f,{"X..x.X...X..x..X","...X....X..X....","xoxxo.xxox.oxxox","....x......x....","o.o..oo.o.oo...o"},{22,15,11,8,24}},
                {"Splitter Zwei",116,.2f,.5f,{"X....X....X..x..X...x....X......","....X..X.....X..","x.oxx.o.xxo.x.ox","......x....x....","..o....oo....o.."},{19,12,4,2,25}},
                {"Industrie Eins",135,0,1,{"X...X...X...X.X.","........X.......","x.x.x.x.x.x.x.x.","....x.......x...","..X..X..X..X..X."},{9,2,13,5,20}},
                {"Industrie Zwei",110,0,1,{"X.....X.X.......","....X.......X..X","o.o.o.o.o.o.o.o.","..x...x...x...x.","x..x....x..x...."},{20,7,10,4,18}},
                {"Trap Rollen",70,0,.3f,{"X.....X...X.....","....X.......X...","x.xxx.x.xxxxx.x.","..............x.","..........o....."},{12,1,5,2,13}},
                {"Trap Dunkel",75,0,.4f,{"X..X......X..X..","....X.......X...","xxx.xxx.x.xxx.xx","......x.........","...............o"},{21,4,12,0,7}},
                {"Perlen",118,.2f,0,{"................","..............x.","x.x.x.x.x.x.x.x.","x..x..x..x..x...","..x..x.x..x.x..x"},{-1,-2,16,14,9}},
                {"Handtrommeln",112,.25f,0,{"................","................","x.xox.xox.xox.xo","X..x..X.x..x..X.",".xx.x..xx.xx.x.."},{-1,-2,15,3,4}},
                {"Holz und Metall",124,.1f,.2f,{"................","......x.........","..x..x...x..x...","x.....x...x.....","...x....x.....x."},{-1,-2,7,18,10}},
                {"Ritual",100,.1f,.4f,{"X.......x..X....","................","x...x...x...x...","..x..x..x..x..x.","......X.......X."},{3,0,17,0,2}},
                {"Gemurmel",90,.35f,.2f,{"x.....x.........","....o.......o...","x.xox.xox.xox.xo","..........o.....","...x..x......x.."},{17,9,10,7,25}},
                {"Flirren",128,0,.1f,{"xxoxxoxxoxxoxxox","..............x.","x...x...x...x...","..x..x..x..x..x.","....x.....x....."},{-1,-2,27,16,24}}};
            
            static const char* const M[] = {"","Rau","Klar"}; const int nT = (int) (sizeof T / sizeof *T);
            for (int m = 0; m < 3; ++m) for (int i = 0; i < nT; ++i) { const int q = i + 1; add (std::string (T[i].n) + (m ? " " : "") + M[m], [this, i, m, q] (Sample& s) { const auto& t = T[i]; const bool cl = t.c[0] < 0; const int o = m * 11; const int sm[5] = { at (cl ? HATC : KICK, cl ? q + o : t.c[0] + o), cl ? at (HATO, q + o) : at (q % 3 == 0 ? CLAP : SNARE, t.c[1] + o), t.c[2] >= 14 || cl ? at (PERC, t.c[2] * 3 + o) : at (HATC, t.c[2] + o), at (cl ? PERC : HATO, t.c[3] + o), at (PERC, t.c[4] * 2 + o) }; const float v[5] = { cl ? .45f : 1.f, cl ? .4f : .85f, cl ? .5f : .42f, cl ? .55f : .36f, .45f }; loop (s, t.bpm, 2, t.sw, t.l, sm, v, 5, m == 1 ? std::min (1.6f, t.dr + .7f) : m == 2 ? t.dr * .2f : t.dr, (uint32_t) (q + o)); }); }
        }
        cache.resize (defs.size());
    }
};
} // namespace sf
