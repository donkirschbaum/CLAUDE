// VIERKLANG – Sequenzbank: 128 eigene Muster, je eines pro Werksklang, frei austauschbar.
// Format: Name|Tonleiter Grundton Art Steplänge Swing|Steps
//   Tonleiter: m Moll, M Dur, d dorisch, p Moll-Pentatonik, P Dur-Pentatonik, h harmonisch Moll, y phrygisch
//   Art: n Einzelton, o Ton+Oktave, q Ton+Quinte, t Dreiklang, s Septakkord (jeweils leitereigen)
//   Steps: 0-9 a-e Stufe über, z y x w v u t Stufe unter dem Grundton, . Pause, - halten, ' Akzent (nach der Stufe)
// Muster ohne Steps stehen mit absoluten Noten beim Klang in Presets.h.
#pragma once
#include "Import.h"
#include <cstdlib>

namespace vk {

struct Pattern { std::string name; Seq seq; float slen = 16, sres = 2, swing = 0; };
static const char* const kPat[128] = {
// Bass
"Schwere Schritte|m 45 n 2 0|0'..0..2.0'.0..4.2","Hüpfburg|d 48 n 2 .2|0'.70..6.4'.40..2.","Labortisch|y 45 n 2 0|0'0701'0.70'3.01'070","Tieflader|m 43 n 5 0|0'---0.2.y---z.0.",
"Schmiedefeuer|p 45 n 2 0|0'.00.3.00'.0.54.3","Rohrpost|d 48 n 2 .3|0'.4.7.4.2'.5.4..z","Breite Straße|m 41 n 5 0|0'--.0--.3'--.2-y.","Traumpfad|m 45 n 7 0|0---y---w---x---",
"Unterholz|p 43 n 2 .15|0'..3..0.4'..3.0z.","Kontrabasswalk|d 48 n 7 0|0'246'5420'2453'21z","Überdruck|y 45 n 2 0|0'...0..0'..1.0...","Teer und Federn|p 45 n 2 0|0'.0.0'.3.5'.4.3.z.",
"Telegrafenamt|m 48 n 2 0|0'.0.0'---0.0'.4---","Lavastrom|y 41 n 5 0|0'---1---0'--.z---","Leise Sohlen|d 48 n 2 .35|0..4..2.0..5..4.","Ebbe und Flut|m 43 n 7 0|0'---2---y---w-x-",
// Lead
"Lichtzeichen|m 69 n 5 0|0'--24-.35'--4.20.","Abendlied|M 67 n 5 0|4'-.32-0-1'-.24---","Gletscherspalte|h 69 n 2 0|7'.4.7.8'.7.4.2'.1.","Funkenflug|p 69 n 2 0|5'5.43.0.5'5.46.7.",
"Waldspaziergang|P 72 n 5 .2|0'.23-.5.4'.32-.0.","Leuchtreklame|d 69 n 2 0|0'..4..7..6'..4.2.","Drahtesel|d 67 n 2 .25|0'2.45.4.7'.54.2.z","Schulhof|M 60 n 2 0|0'.0.4'.4.5'.5.4---",
"Glühwürmchentanz|m 72 n 2 0|0'4747.4.3'5757.5.","Eisblumen|P 72 n 2 0|5'.7.8.7.5'.3.2---","Stachelbeere|y 69 n 2 0|0'01.0.4.0'01.3.1.","Schlangentanz|h 69 n 2 .1|0'.1.2-1.4'.5.6-4.",
"Knisterplatte|M 67 n 5 .3|2'.4-.5.4'.2-.1.0","Arioso|m 69 n 7 0|0'---4-3-2---1-0-","Notruf|y 69 n 2 0|0'.0.7'.7.0'.0.8'---","Gipfelblick|M 69 n 5 0|0'-4-7---8'-7-4---",
// Flächen
"Erster Tau|M 60 t 7 0|0---5---3---4---","Nordwind|m 57 s 7 0|0---5---2---6---","Priel|d 55 q 7 0|0---3---6---4---","Zweiter Akt|m 57 t 7 0|0---3---5---4---",
"Choralvorspiel|M 55 t 7 0|0--13---4--50---","Aquarium|d 57 s 7 0|0-------3-------","Vokalise|M 57 t 7 0|0---2---5---3---","Karawane|h 57 t 7 0|0---1---0---4---",
"Kisten und Koffer|m 57 s 7 0|0---y---5---4---","Weites Blau|m 50 q 7 0|0-------5---6---","Wintergarten|M 60 s 7 0|3---2---1---0---","Dampfleitung|y 45 q 7 0|0-------1---0---",
"Daunendecke|M 57 s 7 0|0---3---5---1---","Balanceakt|d 57 t 5 0|0---..2-3---..6-","Blaue Stunde|m 55 s 7 0|0-------5---3---","Langer Schweif|M 57 t 7 0|5-------3---4---",
// Tasten
"Zweites Frühstück|d 57 s 5 .2|0'.0-..3-.3'--..4.","Kammerton|M 60 n 5 0|0'247542'1356421z0","Orgelpfeifen|m 57 t 5 0|0'-00.3-.5'-5.6-4.","Werkstattblues|d 57 s 5 .3|0'..0.0..3'..3.4..",
"Treppenhaus|M 60 t 5 0|0'.0.4'.4.5'.5.3'.4.","Barocktapete|h 60 n 2 0|0'24742'4z'1462131","Gemeindesaal|M 55 t 7 0|0-3-4-0-5-1-4-0-","Glockenspielplatz|P 72 n 5 0|0'.3.5.2.4'.1.3.0.",
"Parkettboden|m 57 s 5 .15|0'-.0..5'-.5..6'-.","Aufziehpuppe|M 72 n 2 .2|0'.4.2.4.1'.5.3.5.","Hinterhof|d 57 o 2 .2|0'.00.3.40'.06.43.","Fensterbank|m 60 s 7 0|0'...5...2'...4...",
"Freizeichen|P 69 q 5 0|0'0..0'0..2'2..0---","Vierhändig|M 60 t 5 0|0'.40.4'.53.5'.14.","Seemannsgarn|m 57 t 5 0|0'.40.4.35'.30.4..","Aufziehauto|y 60 n 2 0|0'30401'30'50401'.z",
// Gezupft
"Dachrinne|m 69 n 2 0|0'.4.7.2.5'..4.7..","Lagerfeuer|M 55 n 2 0|0'2425242y'0203020","Seidenfaden|M 60 n 2 0|0'2479742'1358a853","Bachbett|p 60 n 2 .1|0'.3.2.5.3'.6.5.2.",
"Sonnenaufgang um fünf|m 57 t 2 0|0'..0..0.5'..5..6.","Steinbruch|y 60 n 2 0|0'..3..1.0'..4.31.","Daumenklavier|P 60 n 2 .2|0'3250325'0314031","Espenlaub|h 60 n 5 0|0'2465421'3564310",
"Fingerhut|d 57 n 2 .3|0'..0.5..4'.0.3...","Buntglas|M 60 n 2 0|0'4284206'3173105","Höhlenmalerei|m 69 n 5 0|0'...4..2....7'...","Marktplatz|h 57 n 2 0|0'0240'4320'0240'14",
"Faltkante|M 69 n 2 .15|0'.2.47..5'.4.2.0.","Zuckerguss|P 72 n 2 0|5'8.7.5.3'6.5.3.0","Nebengleis|m 57 n 2 .1|..0'..0....0'....0","Drahtharfe|d 57 n 2 0|0'4'7'4'3'6'a'6'5'9'7'5'4'6'8'6'",
// Streicher & Bläser
"Hausmusik|M 55 t 5 0|0---3-4-5---4---","Altbau|m 57 t 7 0|0-5-3-4-0-5-6-4-","Festumzug|M 55 t 5 0|0'.003'-.04'.445'-.","Torbogen|M 55 q 5 0|0'-.0.0.4'-.4.4.7",
"Am Fluss|m 60 n 7 0|0---2-4-3---1-0-","Moorweg|h 48 t 7 0|0---3---1---4---","Jagdhütte|M 55 q 5 0|0'.004-..4'.442-..","Teichrohr|M 69 n 5 .1|0'-2-1-4.3'-1-2---",
"Möwenflug|d 72 n 5 0|4'-5-4-2-3'-4-0---","Stecknadeln|m 57 t 2 0|0'.0.3..0'..3.4...","Standbild|M 53 t 7 0|0-------5---3---","Dampfpfeife|d 57 n 5 .2|0'.00.3.00'.05.4..",
"Morgensonne im Schilf|h 69 n 5 0|0'-1-0-z-0'-2-1---","Vorspann|M 57 t 5 0|0'--.0'.4--.3--.4-","Federstrich|m 57 s 7 0|0---3---6---2---","Hafeneinfahrt|y 43 q 7 0|0-------z-------",
// Sequenz & Arp
"Nachtschicht","Linie Zwölf","Kinderlieder im Wind","Drei Akkorde Pause","Zahnradgetriebe","Schwellenklang","Stufe um Stufe|m 57 t 5 0|0'.0.5'.5.2'.2.6'.6.","Himmelsleiter|M 69 n 2 0|0'4792479'1583158",
"Kniebeugen|m 57 t 2 0|0'.0.0.0.5'.5.6.6.","Fehlzündung|y 48 n 2 0|0'0.0.1'0.0'0.3.1'0.","Zählschafe","Transformator","Druckausgleich","Spielhalle","Rummelplatz|M 60 n 3 0|0'24246'357579'742","Lose Schraube",
// Perkussion & FX
"Vier auf dem Boden|m 48 n 2 0|0'...0'...0'...0'..0","Zwei und Vier|m 60 n 2 0|....0'.......0'..0","Offbeat|m 72 n 2 0|0.0'.0.0'.0.0'.0.0'0","Pfandflaschen|m 72 n 2 .2|0'..0..0...0'.0...",
"Specht|p 72 n 2 .1|0'.03..0.5'.0.3.00","Trommelkreis|p 48 n 2 .2|0'..2.0.40'..2.04'2","Abschussrampe|m 60 n 9 0|0---","Fallstudie|m 72 n 8 0|0'---4'---",
"Gischt|m 60 n 8 0|0---..0---..0---","Orbitpost|p 60 n 2 0|0'..4.2..6'..1.5..","Wackelige Leitung|m 60 n 2 0|0'0.0..0'0...0'.00.","Spuk um Mitternacht|h 57 n 8 0|0---1---z---2---",
"Walzstraße|y 43 n 5 0|0'-0-1'-0-0'-0-z'-0-","Kullerspiel|P 72 n 3 0|0'53142'0421'5302","Meerenge|m 64 n 7 0|0---2---1---z---","Leere Halle|y 45 q 8 0|0-------1-------",
};

inline void parseNotes(const std::string& sq, Seq& q)            // "60,-,60+64!,62_"
{
    int st = 0; size_t j = 0;
    while (j <= sq.size() && st < STEPS) {
        size_t e = sq.find(',', j); if (e == std::string::npos) e = sq.size(); const std::string t = sq.substr(j, e - j);
        if (t != "-") { const bool acc = t.find('!') != std::string::npos, tie = t.find('_') != std::string::npos; size_t k = 0;
            while (k < t.size() && t[k] >= '0' && t[k] <= '9') { q.add(st, std::atoi(t.c_str() + k), acc ? 120 : 88, tie ? TIE : 65); k = t.find('+', k); if (k == std::string::npos) break; ++k; } }
        ++st; j = e + 1;
    }
}
inline Pattern writtenPattern(int idx)
{
    Pattern o; const std::string s = kPat[idx]; const size_t a = s.find('|'); o.name = s.substr(0, a); if (a == std::string::npos) return o;
    const size_t b = s.find('|', a + 1); const std::string hd = s.substr(a + 1, b - a - 1), st = s.substr(b + 1); char sc = 'm', mode = 'n'; int root = 60, rate = 2; float sw = 0;
    std::sscanf(hd.c_str(), "%c %d %c %d %f", &sc, &root, &mode, &rate, &sw); o.sres = (float)rate; o.swing = sw;
    struct Sc { char c; int n, v[7]; }; static const Sc scs[7] = {{'m',7,{0,2,3,5,7,8,10}},{'M',7,{0,2,4,5,7,9,11}},{'d',7,{0,2,3,5,7,9,10}},{'p',5,{0,3,5,7,10}},{'P',5,{0,2,4,7,9}},{'h',7,{0,2,3,5,7,8,11}},{'y',7,{0,1,3,5,7,8,10}}};
    const Sc* k = scs; for (auto& x : scs) if (x.c == sc) k = &x;
    auto pitch = [&](int d) { const int oct = d >= 0 ? d / k->n : -((-d + k->n - 1) / k->n); return root + 12 * oct + k->v[d - oct * k->n]; };
    int n = 0;
    for (size_t i = 0; i < st.size() && n < STEPS; ++i) {
        const char c = st[i]; if (c == '\'') continue; const bool acc = i + 1 < st.size() && st[i + 1] == '\'';
        if (c == '-' && n > 0) { for (int q = 0; q < POLY; ++q) if (o.seq.vel[n - 1][q]) { o.seq.gate[n - 1][q] = TIE; o.seq.add(n, o.seq.note[n - 1][q], o.seq.vel[n - 1][q], 92); } }
        else if (c != '.') {
            const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'e' ? c - 'a' + 10 : c - 'z' - 1, v = acc ? 118 : 90, g = mode == 'n' ? 60 : 70;
            o.seq.add(n, pitch(d), v, g); if (mode == 'o') o.seq.add(n, pitch(d) + 12, v, g); if (mode == 'q') o.seq.add(n, pitch(d) + 7, v, g);
            if (mode == 't' || mode == 's') { o.seq.add(n, pitch(d + 2), v, g); o.seq.add(n, pitch(d + 4), v, g); } if (mode == 's') o.seq.add(n, pitch(d + 6), v, g);
        }
        ++n;
    }
    o.slen = (float)std::max(1, n); return o;
}
inline void applyPattern(Patch& o, const Pattern& q)             // tauscht nur Noten und Raster, Motion-Spuren und Tempo bleiben
{
    for (int s = 0; s < STEPS; ++s) { o.seq.on[s] = q.seq.on[s]; for (int k = 0; k < POLY; ++k) { o.seq.note[s][k] = q.seq.note[s][k]; o.seq.vel[s][k] = q.seq.vel[s][k]; o.seq.gate[s][k] = q.seq.gate[s][k]; } }
    o.p[pSLen] = q.slen; o.p[pSRes] = q.sres; o.p[pSSwing] = q.swing; o.pat = q.name;
}

// ---- Akkordwerkzeug
struct ToolChord { const char* name; const char* suffix; int n, iv[5]; };
constexpr int TOOLCHORDS = 20;
static const ToolChord kTool[TOOLCHORDS] = { {"Dur","",3,{0,4,7}}, {"Moll","m",3,{0,3,7}}, {"Dur 7 (Dominant)","7",4,{0,4,7,10}}, {"Moll 7","m7",4,{0,3,7,10}}, {"Maj 7","maj7",4,{0,4,7,11}},
    {"Moll 9","m9",5,{0,3,7,10,14}}, {"Maj 9","maj9",5,{0,4,7,11,14}}, {"Dominant 9","9",5,{0,4,7,10,14}}, {"Dur 6","6",4,{0,4,7,9}}, {"Moll 6","m6",4,{0,3,7,9}}, {"add9","add9",4,{0,4,7,14}},
    {"sus2","sus2",3,{0,2,7}}, {"sus4","sus4",3,{0,5,7}}, {"7sus4","7sus4",4,{0,5,7,10}}, {"Vermindert","dim",3,{0,3,6}}, {"Halbvermindert","m7b5",4,{0,3,6,10}}, {"Übermäßig","aug",3,{0,4,8}}, {"Moll Maj 7","mMaj7",4,{0,3,7,11}}, {"Quinte","(5)",2,{0,7}}, {"Oktave","",2,{0,12}} };
inline int chordNotes(int type, int root, int inv, int* out)     // Umkehrung: unterste Töne eine Oktave hoch
{
    const ToolChord& c = kTool[type]; for (int i = 0; i < c.n; ++i) out[i] = root + c.iv[i] + (i < inv && inv < c.n ? 12 : 0); return c.n;
}
inline std::string chordName(const Seq& q, int s)
{
    static const char* const nn[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}; int mask = 0, low = 999, cnt = 0;
    for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) { const int n = q.note[s][k]; mask |= 1 << (n % 12); low = std::min(low, n); ++cnt; }
    if (!cnt) return ""; if (mask == 1 << (low % 12)) return nn[low % 12];
    for (int r = 0; r < 12; ++r) { const int root = (low + r) % 12; for (int t = 0; t < 19; ++t) { int m = 0; for (int i = 0; i < kTool[t].n; ++i) m |= 1 << ((root + kTool[t].iv[i]) % 12); if (m == mask) return std::string(nn[root]) + kTool[t].suffix + (r ? std::string("/") + nn[low % 12] : ""); } }
    return std::to_string(cnt) + " Töne";
}

} // namespace vk
