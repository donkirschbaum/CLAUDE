// Gratwerk – Parametertabelle. Browser-Oberfläche und Plugin werden beide hieraus erzeugt.
#pragma once
namespace gw {
enum Curve { LIN = 0, LOG = 1, INT = 2 };
struct ParamDef { const char* id; const char* name; const char* group; float mn, mx, def; int curve; const char* unit; const char* opts; };

#define GW_TERRAINS "Sinusfeld|Dünen|Krater|Gipfelkette|Hügelland|Canyon|Tropfenwelle|Sattel|Terrassen|Schollen|Basalt|Strudel|Zwei Quellen|Buckelpiste|Faltenwurf|Grate|Flussdelta|Kaskade|Rosette|Klippe|Findlinge|Brandung|Sägezahn|Gletscher|Eigenes 1|Eigenes 2|Eigenes 3|Eigenes 4"
#define GW_PATHS "Kreis|Ellipse|Acht|Gerade|Quadrat|Dreieck|Stern|Klee|Blüte|Kardioide|Knoten 3:2|Knoten 5:4|Zahnrad|Astroide|Tropfen|Spirale|Zickzack|Wanderung"
#define GW_DIV "1/1|1/2|1/2T|1/4.|1/4|1/4T|1/8.|1/8|1/8T|1/16|1/16T|1/32"
#define GW_SRC "–|Hüllkurve 2|Hüllkurve 3|LFO 1|LFO 2|LFO 3|Anschlag|Tonhöhe|Modrad|Aftertouch|Zufall|Sequenz|Makro 1|Makro 2|Hüllkurve 1"
#define GW_DST "–|Tonhöhe|O1 Gelände|O1 Weg|O1 Größe|O1 Ost|O1 Nord|O1 Winkel|O1 Sync|O1 Biegung|O1 Pegel|O2 Gelände|O2 Weg|O2 Größe|O2 Ost|O2 Nord|O2 Winkel|O2 Sync|O2 Biegung|O2 Pegel|Kreuzmod|Ringmod|Rauschen|Cutoff|Resonanz|Lautstärke|Panorama|Verstimmung"
#define GW_LFO "Sinus|Dreieck|Säge auf|Säge ab|Rechteck|Treppe|Welle zufällig"
#define GW_LSYNC "Frei|8 Takte|4 Takte|2 Takte|" GW_DIV

#define GW_OSC(n, G, lvl, oct, ter, pat) \
 {"o" n "_ta","Gelände A",G,0,27,ter,INT,"",GW_TERRAINS}, {"o" n "_tb","Gelände B",G,0,27,4,INT,"",GW_TERRAINS}, {"o" n "_tm","Gelände A–B",G,0,1,0,LIN,"%",""}, \
 {"o" n "_pa","Weg A",G,0,17,pat,INT,"",GW_PATHS}, {"o" n "_pb","Weg B",G,0,17,2,INT,"",GW_PATHS}, {"o" n "_pm","Weg A–B",G,0,1,0,LIN,"%",""}, \
 {"o" n "_size","Größe",G,0.02f,1.5f,0.45f,LIN,"",""}, {"o" n "_x","Ost",G,-1,1,0.1f,LIN,"",""}, {"o" n "_y","Nord",G,-1,1,0.05f,LIN,"",""}, \
 {"o" n "_rot","Winkel",G,0,1,0,LIN,"°",""}, {"o" n "_spin","Drehung",G,-4,4,0,LIN,"Hz",""}, {"o" n "_sync","Sync",G,1,8,1,LIN,"×",""}, \
 {"o" n "_pd","Biegung",G,-1,1,0,LIN,"",""}, {"o" n "_win","Fenster",G,0,1,0,LIN,"%",""}, {"o" n "_oct","Oktave",G,-3,3,oct,INT,"",""}, \
 {"o" n "_semi","Halbton",G,-12,12,0,INT,"",""}, {"o" n "_fine","Fein",G,-50,50,0,LIN,"ct",""}, {"o" n "_lvl","Pegel",G,0,1,lvl,LIN,"%",""}
#define GW_ENV(n, G, a, d, s, r) \
 {"e" n "_a","Attack",G,0.001f,12,a,LOG,"s",""}, {"e" n "_d","Decay",G,0.005f,15,d,LOG,"s",""}, {"e" n "_s","Sustain",G,0,1,s,LIN,"%",""}, {"e" n "_r","Release",G,0.005f,15,r,LOG,"s",""}
#define GW_LF(n, G, rate) \
 {"l" n "_shape","Form",G,0,6,0,INT,"",GW_LFO}, {"l" n "_rate","Rate",G,0.01f,40,rate,LOG,"Hz",""}, {"l" n "_sync","Takt",G,0,15,0,INT,"",GW_LSYNC}, {"l" n "_key","Start",G,0,1,0,INT,"","Frei|Taste"}
#define GW_SLOT(n) \
 {"m" n "_src","Quelle " n,"Matrix",0,14,0,INT,"",GW_SRC}, {"m" n "_dst","Ziel " n,"Matrix",0,27,0,INT,"",GW_DST}, {"m" n "_amt","Stärke " n,"Matrix",-1,1,0,LIN,"%",""}
#define GW_STEP(n) {"s" n "_p","Ton " n,"Schritte",-25,24,0,INT,"st",""}, {"s" n "_m","Mod " n,"Schritte",-1,1,0,LIN,"%",""}

static const ParamDef PARAMS[] = {
 GW_OSC ("1", "Oszillator 1", 0.8f, 0, 0, 0),
 GW_OSC ("2", "Oszillator 2", 0.0f, 0, 6, 0),
 {"xmod","Kreuzmod 2›1","Mischer",0,1,0,LIN,"%",""}, {"ring","Ringmod","Mischer",0,1,0,LIN,"%",""},
 {"sub1","Sub –1","Mischer",0,1,0,LIN,"%",""}, {"sub2","Sub –2","Mischer",0,1,0,LIN,"%",""},
 {"nlvl","Rauschen","Mischer",0,1,0,LIN,"%",""}, {"ntyp","Farbe","Mischer",0,3,0,INT,"","Weiß|Rosa|Blau|Braun"},
 {"uni","Stimmen","Unisono",1,7,1,INT,"",""}, {"udet","Verstimmung","Unisono",0,1,0.2f,LIN,"%",""}, {"uspr","Breite","Unisono",0,1,0.6f,LIN,"%",""},
 {"f_typ","Typ","Filter",0,5,0,INT,"","Tiefpass 24|Tiefpass 12|Bandpass 12|Bandpass 24|Hochpass 24|Kerbe"},
 {"f_cut","Cutoff","Filter",20,20000,9000,LOG,"Hz",""}, {"f_res","Resonanz","Filter",0,1,0.1f,LIN,"%",""},
 {"f_env","Hüllkurve 2","Filter",-1,1,0,LIN,"%",""}, {"f_key","Tastenfolge","Filter",0,1,0.3f,LIN,"%",""}, {"f_drv","Sättigung","Filter",0,1,0.1f,LIN,"%",""},
 GW_ENV ("1", "Hüllkurve 1 · Lautstärke", 0.005f, 0.3f, 0.8f, 0.25f),
 GW_ENV ("2", "Hüllkurve 2 · Filter", 0.005f, 0.4f, 0.3f, 0.3f),
 GW_ENV ("3", "Hüllkurve 3 · frei", 0.5f, 1.0f, 0.5f, 0.5f),
 GW_LF ("1", "LFO 1", 0.3f), GW_LF ("2", "LFO 2", 2.0f), GW_LF ("3", "LFO 3", 5.0f),
 GW_SLOT ("1"), GW_SLOT ("2"), GW_SLOT ("3"), GW_SLOT ("4"), GW_SLOT ("5"), GW_SLOT ("6"), GW_SLOT ("7"), GW_SLOT ("8"),
 {"mac1","Makro 1","Spiel",0,1,0,LIN,"%",""}, {"mac2","Makro 2","Spiel",0,1,0,LIN,"%",""},
 {"vmode","Modus","Spiel",0,2,0,INT,"","Poly|Mono|Legato"}, {"glide","Gleiten","Spiel",0,2,0,LIN,"s",""},
 {"velo","Anschlag","Spiel",0,1,0.6f,LIN,"%",""}, {"bend","Pitchbend","Spiel",0,24,2,INT,"st",""},
 {"fx_drv","Verzerrung","Verzerrer",0,1,0,LIN,"%",""}, {"fx_bit","Bitreduktion","Verzerrer",0,1,0,LIN,"%",""},
 {"mo_typ","Typ","Modulation",0,3,0,INT,"","Chorus|Flanger|Phaser|Phaser stereo"}, {"mo_rate","Rate","Modulation",0.02f,8,0.5f,LOG,"Hz",""},
 {"mo_dep","Tiefe","Modulation",0,1,0.5f,LIN,"%",""}, {"mo_mix","Anteil","Modulation",0,1,0,LIN,"%",""},
 {"d_time","Zeit","Delay",0.02f,1.9f,0.35f,LOG,"s",""}, {"d_sync","Takt","Delay",0,12,8,INT,"","Frei|" GW_DIV},
 {"d_fb","Rückführung","Delay",0,0.95f,0.4f,LIN,"%",""}, {"d_pp","Ping-Pong","Delay",0,1,1,INT,"","Aus|An"},
 {"d_tone","Klang","Delay",0,1,0.6f,LIN,"%",""}, {"d_mix","Anteil","Delay",0,1,0,LIN,"%",""},
 {"r_size","Raum","Hall",0,1,0.6f,LIN,"%",""}, {"r_dec","Länge","Hall",0.2f,30,3,LOG,"s",""}, {"r_damp","Dämpfung","Hall",0,1,0.4f,LIN,"%",""},
 {"r_shim","Schimmer","Hall",0,1,0,LIN,"%",""}, {"r_mix","Anteil","Hall",0,1,0.15f,LIN,"%",""},
 {"a_mode","Arpeggio","Taktgeber",0,6,0,INT,"","Aus|Auf|Ab|Auf/Ab|Zufall|Spielfolge|Akkord"}, {"a_oct","Oktaven","Taktgeber",1,4,1,INT,"",""},
 {"c_rate","Rate","Taktgeber",0,11,9,INT,"",GW_DIV}, {"c_gate","Tonlänge","Taktgeber",0.05f,1,0.6f,LIN,"%",""},
 {"c_swing","Swing","Taktgeber",0,0.7f,0,LIN,"%",""}, {"c_hold","Halten","Taktgeber",0,1,0,INT,"","Aus|An"},
 {"q_on","Sequenzer","Taktgeber",0,1,0,INT,"","Aus|An"}, {"q_len","Schritte","Taktgeber",1,16,16,INT,"",""},
 GW_STEP ("1"), GW_STEP ("2"), GW_STEP ("3"), GW_STEP ("4"), GW_STEP ("5"), GW_STEP ("6"), GW_STEP ("7"), GW_STEP ("8"),
 GW_STEP ("9"), GW_STEP ("10"), GW_STEP ("11"), GW_STEP ("12"), GW_STEP ("13"), GW_STEP ("14"), GW_STEP ("15"), GW_STEP ("16"),
 // --- ab hier: Einstellungen der Ebene. Ein Klang-Preset ändert sie nicht (außer Lautstärke/Pan/Transponieren) ---
 {"vol","Lautstärke","Ebene",0,1.5f,0.7f,LIN,"%",""}, {"pan","Panorama","Ebene",-1,1,0,LIN,"",""}, {"trans","Transponieren","Ebene",-24,24,0,INT,"st",""},
 {"on","Aktiv","Ebene",0,1,0,INT,"","Aus|An"}, {"klo","Von Taste","Ebene",0,127,0,INT,"note",""}, {"khi","Bis Taste","Ebene",0,127,127,INT,"note",""},
 {"chan","MIDI-Kanal","Ebene",0,16,0,INT,"","Alle|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16"},
};
constexpr int NP = (int) (sizeof (PARAMS) / sizeof (PARAMS[0]));

static const ParamDef GLOBALS[] = {
 {"g_vol","Gesamtpegel","Gesamt",0,1.5f,0.8f,LIN,"%",""}, {"g_bpm","Tempo","Gesamt",30,300,110,LIN,"BPM",""}, {"g_tune","Stimmung","Gesamt",415,466,440,LIN,"Hz",""},
};
constexpr int NG = 3;

enum P { O1_TA=0,O1_TB,O1_TM,O1_PA,O1_PB,O1_PM,O1_SIZE,O1_X,O1_Y,O1_ROT,O1_SPIN,O1_SYNC,O1_PD,O1_WIN,O1_OCT,O1_SEMI,O1_FINE,O1_LVL, O2_TA,
 XMOD = 36, RING, SUB1, SUB2, NLVL, NTYP, UNI, UDET, USPR, F_TYP, F_CUT, F_RES, F_ENV, F_KEY, F_DRV,
 E1_A, E2_A = E1_A + 4, E3_A = E2_A + 4, L1 = E3_A + 4, M1 = L1 + 12, MAC1 = M1 + 24, MAC2, VMODE, GLIDE, VELO, BEND,
 FX_DRV, FX_BIT, MO_TYP, MO_RATE, MO_DEP, MO_MIX, D_TIME, D_SYNC, D_FB, D_PP, D_TONE, D_MIX, R_SIZE, R_DEC, R_DAMP, R_SHIM, R_MIX,
 A_MODE, A_OCT, C_RATE, C_GATE, C_SWING, C_HOLD, Q_ON, Q_LEN, S1, VOL = S1 + 32, PAN, TRANS, ON, KLO, KHI, CHAN, P_END };
static_assert (P_END == NP, "Parametertabelle und Enum passen nicht zusammen");
}
