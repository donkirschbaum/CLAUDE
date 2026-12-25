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

struct Pattern { std::string name; Seq seq; float slen = 16, sres = 2, swing = 0; int root = 0, scale = 0; };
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

// Tonart einer Sequenz: größte Abdeckung, bevorzugt der erste Basston als Grundton
inline void detectKey(const Seq& q, int& root, int& scale)
{
    float w[12] {}; int bass = -1; for (int s = 0; s < STEPS; ++s) { int lo = 999; for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) { w[q.note[s][k] % 12] += 1; lo = std::min(lo, (int)q.note[s][k]); } if (bass < 0 && lo < 999) bass = lo % 12; }
    if (bass < 0) return; static const int ord[8] = {1,0,2,5,3,4,7,8}; float best = -1e9f, sum = 0; for (float x : w) sum += x;
    for (int r = 0; r < 12; ++r) for (int o = 0; o < 8; ++o) { const int m = scaleMask(r, ord[o]); float in = 0; for (int i = 0; i < 12; ++i) if (m >> i & 1) in += w[i]; const float sc = in / sum + (r == bass ? .12f : 0) + .05f * w[r] / sum - .012f * (float)o; if (sc > best) { best = sc; root = r; scale = ord[o]; } }
}

// ---- Akkordwerkzeug
struct ToolChord { const char* name; const char* suffix; int n, iv[5]; };
constexpr int TOOLCHORDS = 20;
static const ToolChord kTool[TOOLCHORDS] = { {"Major","",3,{0,4,7}}, {"Minor","m",3,{0,3,7}}, {"Dominant 7","7",4,{0,4,7,10}}, {"Minor 7","m7",4,{0,3,7,10}}, {"Major 7","maj7",4,{0,4,7,11}},
    {"Minor 9","m9",5,{0,3,7,10,14}}, {"Major 9","maj9",5,{0,4,7,11,14}}, {"Dominant 9","9",5,{0,4,7,10,14}}, {"Major 6","6",4,{0,4,7,9}}, {"Minor 6","m6",4,{0,3,7,9}}, {"add9","add9",4,{0,4,7,14}},
    {"sus2","sus2",3,{0,2,7}}, {"sus4","sus4",3,{0,5,7}}, {"7sus4","7sus4",4,{0,5,7,10}}, {"Diminished","dim",3,{0,3,6}}, {"Half-diminished","m7b5",4,{0,3,6,10}}, {"Augmented","aug",3,{0,4,8}}, {"Minor Major 7","mMaj7",4,{0,3,7,11}}, {"Fifth","(5)",2,{0,7}}, {"Octave","",2,{0,12}} };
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
    for (int t = 0; t < 18; ++t) { int m = 0; for (int i = 0; i < kTool[t].n; ++i) m |= 1 << ((low + kTool[t].iv[i]) % 12); if (kTool[t].n > 3 && (mask | 1 << ((low + 7) % 12)) == m) return std::string(nn[low % 12]) + kTool[t].suffix; }   // ohne Quinte
    return std::to_string(cnt) + " notes";
}


// ---- Stimmführung: Bass + drei Oberstimmen, die sich möglichst wenig bewegen
struct Voicing { int n[4]; };
inline Voicing leadChord(int bass, const int* pcs, const Voicing* prev)
{
    static const int home[3] = {60,64,69}; int best[3] = {60,64,67}; float bc = 1e9f;
    for (int a = 54; a <= 78; ++a) if ((a - pcs[0]) % 12 == 0) for (int b = 54; b <= 78; ++b) if ((b - pcs[1]) % 12 == 0) for (int c = 54; c <= 78; ++c) if ((c - pcs[2]) % 12 == 0) {
        int v[3] = {a,b,c}; std::sort(v, v + 3); if (v[0] == v[1] || v[1] == v[2] || v[2] - v[0] > 14) continue;
        float k = 0; for (int i = 0; i < 3; ++i) { k += (float)std::abs(v[i] - (prev ? prev->n[i + 1] : home[i])); k += 0.25f * (float)std::abs(v[i] - home[i]); }
        if (v[2] - v[1] < 2) k += 6; if (v[1] - v[0] < 2) k += 2;
        if (k < bc) { bc = k; std::copy(v, v + 3, best); }
    }
    while (bass > 52) bass -= 12; while (bass < 41) bass += 12;
    return { { bass, best[0], best[1], best[2] } };
}
// Akkordsymbol wie "Fmaj9", "Bbadd9", "C/E" -> Basston und drei Oberstimmen (bei Sept-/Nonenakkorden ohne Grundton bzw. Quinte)
inline bool parseChord(const std::string& t, int& bass, int* pcs)
{
    static const int base[7] = {9,11,0,2,4,5,7}; size_t i = 1; if (t.empty() || t[0] < 'A' || t[0] > 'G') return false; int r = base[t[0] - 'A'];
    auto acc = [&](size_t& k, int& v) { while (k < t.size() && (t[k] == '#' || t[k] == 'b')) { v += t[k] == '#' ? 1 : 11; ++k; } }; acc(i, r); r %= 12; bass = r;
    const size_t sl = t.find('/', i); if (sl != std::string::npos) { size_t k = sl + 2; bass = base[t[sl + 1] - 'A']; acc(k, bass); bass %= 12; }
    const std::string suf = t.substr(i, sl == std::string::npos ? sl : sl - i);
    for (int c = 0; c < 18; ++c) if (suf == kTool[c].suffix) {
        const ToolChord& q = kTool[c]; const int* v = q.iv;
        if (q.n == 3) { pcs[0] = r; pcs[1] = r + v[1]; pcs[2] = r + v[2]; } else if (q.n == 4) { pcs[0] = r + v[1]; pcs[1] = r + v[3]; pcs[2] = r + v[2]; } else { pcs[0] = r + v[1]; pcs[1] = r + v[3]; pcs[2] = r + v[4]; }
        return true;
    }
    return false;
}

// 32 ausnotierte Akkordfolgen. Format: Name|Steplänge Swing|Rhythmus je Akkord|Akkorde
//   Rhythmus: x alle, b Bass, u Oberstimmen, 1 2 3 einzelne Oberstimme, - halten, . Pause
constexpr int PROGS = 32, NPAT = NBANK + PROGS;
static const char* const kPatCats[10] = {"Bass","Lead","Pads","Keys","Plucks","Strings & Brass","Sequence & Arp","Percussion & FX","Chord Progressions, Long","Chord Progressions, Rhythmic"};
static const char* const kProg[PROGS] = {
"Kaminabend|7 0|x---|Fmaj9 Em7 Am9 Gadd9","Silberstreif|7 0|x---|Cmaj9 Am9 Fmaj9 G7sus4","Fernweh|7 0|x---|Am9 Fmaj9 Cmaj9 Em7","Winterlicht|7 0|x---|Dm9 Bbmaj9 Fmaj9 Cadd9",
"Nachhauseweg|7 0|x-|Cmaj7 G/B Am7 Em7 Fmaj7 C/E Dm7 G7sus4","Blaue Fensterläden|7 0|x---|Ebmaj9 Cm9 Abmaj9 Bb7sus4","Sommerregen|7 0|x-|Fmaj9 Fm6 Em7 Am9 Dm9 G9 Cmaj9 C7","Stilles Wasser|7 0|x---|Gmaj9 Bm7 Em9 Cmaj9",
"Kerzenschein|7 0|x---|Fm9 Dbmaj9 Abmaj9 Ebadd9","Zimmer mit Aussicht|7 0|x---|Dmaj9 F#m7 Bm9 Gmaj9","Mitternachtsblau|7 0|x-|Am Am/G Fmaj7 Em7 Dm9 Am/C Bm7b5 E7","Morgenröte|7 0|x---|Abmaj9 Bbadd9 Cm9 Ebmaj9",
"Weite Felder|8 0|x---|Cadd9 Em7 Fmaj9 Fm6","Spiegelsee|7 0|x---|Emaj9 C#m9 Amaj9 B7sus4","Abschiedsbrief|7 0|x---|Cm9 Abmaj7 Fm9 G7","Erster Schnee|8 0|x-|Bbmaj9 Gm9 Ebmaj9 F7sus4 Dm7 Gm9 Cm9 F9",
"Kellerclub|5 0|.x.x|Am9 Am9 Fmaj9 Em7","Sonnendeck|5 .15|x.xx|Dm9 G9 Cmaj9 Am9","Nachtbus|5 0|b.u-|Cm9 Abmaj9 Fm9 G7","Dachterrasse|5 0|x-.u|Fmaj9 G6 Em7 Am9",
"Regenfenster|5 0|b123|Am9 Fmaj9 Cmaj9 G6","Klavierstunde|5 0|b1323|C G/B Am7 Fmaj7","Laternenlicht|5 0|b321|Em9 Cmaj9 Gmaj9 Dadd9","Kopfsteinpflaster|5 .25|b.u.|Dm7 G7 Em7 A7",
"Wolkenkratzer|5 0|x--u|Ebmaj9 Dm7 Gm9 Cm9","Bahnsteigkante|2 0|x..x|Fm9 Fm9 Dbmaj9 Eb6","Echo im Hof|5 0|x...|Gm9 Ebmaj9 Bbmaj9 F6","Schaukelstuhl|5 .3|b-u-|Cmaj7 A7 Dm9 G9",
"Lichterkette|2 0|b123|Dmaj9 Bm9 Gmaj9 A6","Hafenkneipe|5 .2|b.u-|Am Dm6 E7 Am","Polarnacht|5 0|b12-|Bm9 Gmaj9 Dmaj9 F#m7","Letzte Runde|7 .2|x-|Dm9 Db7 Cmaj9 B7 Bbmaj9 A7 Abmaj9 G7sus4",
};
inline void addHit(Seq& q, int s, const Voicing& v, char c)
{
    const int vel = c == 'x' ? 96 : c == 'b' ? 104 : 88;
    for (int i = 0; i < 4; ++i) if (c == 'x' || (c == 'b' && i == 0) || (c == 'u' && i > 0) || (c == '0' + i && i > 0)) q.add(s, v.n[i], vel, 80);
}
inline void holdStep(Seq& q, int s) { for (int k = 0; k < POLY; ++k) if (q.vel[s - 1][k]) { q.gate[s - 1][k] = (uint8_t)TIE; q.add(s, q.note[s - 1][k], q.vel[s - 1][k], 92); } }
inline Pattern progression(int idx)
{
    Pattern o; const std::string s = kProg[idx]; const size_t a = s.find('|'), b = s.find('|', a + 1), c = s.find('|', b + 1); o.name = s.substr(0, a); std::sscanf(s.c_str() + a + 1, "%f %f", &o.sres, &o.swing);
    const std::string rh = s.substr(b + 1, c - b - 1), ch = s.substr(c + 1) + " "; int st = 0; size_t i = 0; Voicing v {}; bool first = true; int cnt = 0; for (char x : ch) cnt += x == ' '; const int block = STEPS / cnt;
    while (i < ch.size() && st < STEPS) { const size_t e = ch.find(' ', i); int bass = 0, pcs[3] = {0,4,7}; if (!parseChord(ch.substr(i, e - i), bass, pcs)) { o.name = "FEHLER " + ch.substr(i, e - i); return o; }
        v = leadChord(bass, pcs, first ? nullptr : &v); first = false;
        for (int k = 0; k < block; ++k, ++st) { const char x = k < (int)rh.size() ? rh[(size_t)k] : '-'; if (x == '-' && st > 0) holdStep(o.seq, st); else addHit(o.seq, st, v, x); }
        i = e + 1; }
    detectKey(o.seq, o.root, o.scale);
    return o;
}

// ---- Lange Noten: über Steps gebundene Ketten gleicher Tonhöhe
inline int findNote(const Seq& q, int s, int n) { for (int k = 0; k < POLY; ++k) if (q.vel[s][k] && q.note[s][k] == n) return k; return -1; }
inline int chainStart(const Seq& q, int s, int n) { while (s > 0) { const int k = findNote(q, s - 1, n); if (k < 0 || q.gate[s - 1][k] < TIE) break; --s; } return s; }
inline int removeNote(Seq& q, int s, int n)                     // ganze Kette ab Step s, liefert Anschlag
{
    int vel = 100; for (; s < STEPS; ++s) { const int k = findNote(q, s, n); if (k < 0) break; vel = q.vel[s][k]; const bool tied = q.gate[s][k] >= TIE; q.vel[s][k] = (uint8_t)0; if (!tied) break; } return vel;
}
inline void setNote(Seq& q, int s, int n, int vel, float len)    // len in Steps, z. B. 0.5 oder 6
{
    removeNote(q, s, n); len = std::min(std::max(0.1f, len), (float)(STEPS - s));
    for (; len > 1e-4f && s < STEPS; ++s, len -= 1) { removeNote(q, s, n); q.add(s, n, vel, len > 1.0001f ? TIE : std::max(5, std::min(95, (int)(len * 95.f + .5f)))); }
}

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
    { static const char order[8] = "Mmdyhp"; static const int to[7] = {0,1,2,3,7,10,0}; o.root = root % 12; o.scale = sc == 'P' ? 9 : to[std::min<size_t>(6, std::string(order).find(sc))]; }
    struct Sc { char c; int n, v[7]; }; static const Sc scs[7] = {{'m',7,{0,2,3,5,7,8,10}},{'M',7,{0,2,4,5,7,9,11}},{'d',7,{0,2,3,5,7,9,10}},{'p',5,{0,3,5,7,10}},{'P',5,{0,2,4,7,9}},{'h',7,{0,2,3,5,7,8,11}},{'y',7,{0,1,3,5,7,8,10}}};
    const Sc* k = scs; for (auto& x : scs) if (x.c == sc) k = &x;
    auto pitch = [&](int d) { const int oct = d >= 0 ? d / k->n : -((-d + k->n - 1) / k->n); return root + 12 * oct + k->v[d - oct * k->n]; };
    int n = 0; Voicing v4 {}; bool have = false;
    for (size_t i = 0; i < st.size() && n < STEPS; ++i) {
        const char c = st[i]; if (c == '\'') continue; const bool acc = i + 1 < st.size() && st[i + 1] == '\'';
        if (c == '-' && n > 0) { for (int q = 0; q < POLY; ++q) if (o.seq.vel[n - 1][q]) { o.seq.gate[n - 1][q] = TIE; o.seq.add(n, o.seq.note[n - 1][q], o.seq.vel[n - 1][q], 92); } }
        else if (c != '.') {
            const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'e' ? c - 'a' + 10 : c - 'z' - 1, v = acc ? 118 : 90, g = mode == 'n' ? 60 : 70;
            o.seq.add(n, pitch(d), v, g); if (mode == 'o') o.seq.add(n, pitch(d) + 12, v, g); if (mode == 'q') o.seq.add(n, snapNote(pitch(d) + 7, o.root, o.scale), v, g);
            if (mode == 't' || mode == 's') {                       // leitereigener Akkord, stimmgeführt
                const int pcs[3] = { pitch(mode == 's' ? d + 2 : d) % 12, pitch(d + 4) % 12, pitch(mode == 's' ? d + 6 : d + 2) % 12 }; o.seq.clearStep(n);
                v4 = leadChord(pitch(d) % 12, pcs, have ? &v4 : nullptr); have = true; for (int x : v4.n) o.seq.add(n, x, v, g);
            }
        }
        ++n;
    }
    o.slen = (float)std::max(1, n); return o;
}
inline void applyPattern(Patch& o, const Pattern& q)             // tauscht nur Noten und Raster, Motion-Spuren und Tempo bleiben
{
    for (int s = 0; s < STEPS; ++s) { o.seq.on[s] = q.seq.on[s]; for (int k = 0; k < POLY; ++k) { o.seq.note[s][k] = q.seq.note[s][k]; o.seq.vel[s][k] = q.seq.vel[s][k]; o.seq.gate[s][k] = q.seq.gate[s][k]; } }
    o.p[pSLen] = q.slen; o.p[pSRes] = q.sres; o.p[pSSwing] = q.swing; o.p[pScRoot] = (float)q.root; o.p[pScale] = (float)q.scale; o.pat = q.name;
}

} // namespace vk
