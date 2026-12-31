// KNURR parameter table - shared by the plugin, the browser build and the preset tool.
#pragma once
namespace knurr {
enum Kind { LIN = 0, LOG = 1, CHOICE = 2, INT = 3 };
struct ParamDef { const char* id; const char* name; int kind; float lo, hi, def; const char* unit; const char* choices; };

#define KNURR_DIVS "1 bar|1/2|1/4.|1/4|1/8.|1/4T|1/8|1/16.|1/8T|1/16|1/16T|1/32"

enum P { A_WAVE, A_PW, A_LVL, B_WAVE, B_SEMI, B_FINE, B_LVL, SUB, NOISE, FM, SPREAD,
  F_TYPE, CUT, RES, DRIVE, ENVAMT, KEYTRK, F_A, F_D, F_S, F_R, V_A, V_D, V_S, V_R, ACCENT, GLIDE,
  L_DIV, L_SHAPE, L_CUT, L_PITCH, L_AMP, L_FM, L_RETRIG, D_TYPE, D_AMT, D_MIX,
  WIDTH, E_DIV, E_FB, E_MIX, R_SIZE, R_MIX, BOTTOM, LEVEL,
  RATE, LENGTH, SWING, GATE, DIR, ROOT, SCALE, OCT, TEMPO, MODE, PLAY, NP };
constexpr int SOUND_END = RATE, PATTERN_END = TEMPO; // [0,SOUND_END) sound, [SOUND_END,PATTERN_END) pattern
constexpr int STEPS = 32;

static const ParamDef defs[NP] = {
 {"aWave","Osc A Wave",CHOICE,0,3,0,"","Saw|Pulse|Triangle|Sine"},
 {"aPW","Osc A Shape",LIN,0.05f,0.95f,0.5f,"",""},
 {"aLvl","Osc A Level",LIN,0,1,0.8f,"",""},
 {"bWave","Osc B Wave",CHOICE,0,3,1,"","Saw|Pulse|Triangle|Sine"},
 {"bSemi","Osc B Semi",INT,-24,24,0,"st",""},
 {"bFine","Osc B Fine",LIN,-50,50,6,"ct",""},
 {"bLvl","Osc B Level",LIN,0,1,0,"",""},
 {"sub","Sub",LIN,0,1,0.3f,"",""},
 {"noise","Noise",LIN,0,1,0,"",""},
 {"fm","FM B>A",LIN,0,1,0,"",""},
 {"spread","Spread",LIN,0,1,0,"",""},
 {"fType","Filter Type",CHOICE,0,5,0,"","Low 24|Low 12|Band|High|Notch|Vowel"},
 {"cut","Cutoff",LOG,30,18000,900,"Hz",""},
 {"res","Resonance",LIN,0,1,0.25f,"",""},
 {"drive","Drive",LIN,0,1,0.2f,"",""},
 {"envAmt","Env Amount",LIN,-1,1,0.35f,"",""},
 {"keyTrk","Key Track",LIN,0,1,0.3f,"",""},
 {"fA","Filter Attack",LOG,1,2000,1,"ms",""},
 {"fD","Filter Decay",LOG,5,4000,220,"ms",""},
 {"fS","Filter Sustain",LIN,0,1,0.1f,"",""},
 {"fR","Filter Release",LOG,5,4000,120,"ms",""},
 {"vA","Amp Attack",LOG,1,2000,1.5f,"ms",""},
 {"vD","Amp Decay",LOG,5,4000,400,"ms",""},
 {"vS","Amp Sustain",LIN,0,1,0.8f,"",""},
 {"vR","Amp Release",LOG,5,4000,40,"ms",""},
 {"accent","Accent",LIN,0,1,0.5f,"",""},
 {"glide","Glide",LOG,1,1000,60,"ms",""},
 {"lDiv","Wobble Rate",CHOICE,0,11,6,"",KNURR_DIVS},
 {"lShape","Wobble Shape",CHOICE,0,6,0,"","Sine|Triangle|Fall|Rise|Square|Stairs|Growl"},
 {"lCut","Wobble > Cutoff",LIN,0,1,0,"",""},
 {"lPitch","Wobble > Pitch",LIN,0,1,0,"",""},
 {"lAmp","Wobble > Level",LIN,0,1,0,"",""},
 {"lFM","Wobble > Growl",LIN,0,1,0,"",""},
 {"lRetrig","Wobble Retrigger",CHOICE,0,1,1,"","Free|Note"},
 {"dType","Dirt Type",CHOICE,0,3,0,"","Warm|Clip|Fold|Crush"},
 {"dAmt","Dirt",LIN,0,1,0,"",""},
 {"dMix","Dirt Mix",LIN,0,1,1,"",""},
 {"width","Width",LIN,0,1,0,"",""},
 {"eDiv","Echo Time",CHOICE,0,11,4,"",KNURR_DIVS},
 {"eFb","Echo Feedback",LIN,0,0.95f,0.35f,"",""},
 {"eMix","Echo",LIN,0,1,0,"",""},
 {"rSize","Room Size",LIN,0,1,0.4f,"",""},
 {"rMix","Room",LIN,0,1,0,"",""},
 {"bottom","Bottom",LIN,0,9,2,"dB",""},
 {"level","Level",LIN,-24,12,0,"dB",""},
 {"rate","Step Rate",CHOICE,0,4,2,"","1/4|1/8|1/16|1/16T|1/32"},
 {"length","Length",INT,1,32,16,"",""},
 {"swing","Swing",LIN,0,1,0,"",""},
 {"gate","Gate",LIN,0.05f,1,0.6f,"",""},
 {"dir","Direction",CHOICE,0,3,0,"","Forward|Reverse|Ping-pong|Drunk"},
 {"root","Key",CHOICE,0,11,9,"","C|C#|D|D#|E|F|F#|G|G#|A|A#|B"},
 {"scale","Scale",CHOICE,0,9,1,"","Chromatic|Minor|Major|Dorian|Phrygian|Harmonic Min|Minor Penta|Major Penta|Blues|Phryg. Dom."},
 {"oct","Octave",INT,-1,2,0,"",""},
 {"tempo","Tempo",LIN,50,200,124,"bpm",""},
 {"mode","Mode",CHOICE,0,2,0,"","Sequencer|Key trigger|Notes only"},
 {"play","Play",CHOICE,0,1,0,"","Stop|Play"},
};

// Step layout, one 32-bit word: on:1 accent:1 slide:1 ratchet-1:2 wobble:4 skip:4 semi+24:6
struct Step { bool on=false, accent=false, slide=false; int ratchet=1, wob=0, chance=10, semi=0; };
inline unsigned pack(const Step& s){ return (unsigned)s.on | s.accent<<1 | s.slide<<2 | (unsigned)(s.ratchet-1)<<3 | (unsigned)s.wob<<5 | (unsigned)(10-s.chance)<<9 | (unsigned)(s.semi+24)<<13; }
inline Step unpack(unsigned v){ Step s; s.on=v&1; s.accent=v>>1&1; s.slide=v>>2&1; s.ratchet=(int)(v>>3&3)+1; s.wob=(int)(v>>5&15); if(s.wob>12)s.wob=0; s.chance=10-(int)(v>>9&15); if(s.chance<0)s.chance=0; s.semi=(int)(v>>13&63)-24; if(s.semi>24)s.semi=24; return s; }

static const float divBeats[12] = {4,2,1.5f,1,0.75f,2/3.f,0.5f,0.375f,1/3.f,0.25f,1/6.f,0.125f};
static const float rateBeats[5] = {1,0.5f,0.25f,1/6.f,0.125f};
static const unsigned scaleMask[10] = {0xFFF,0x5AD,0xAB5,0x6AD,0x5AB,0x9AD,0x4A9,0x295,0x4E9,0x5B3};
inline int snap(int semi,int scale){ // nearest scale tone at or below
  for(int d=0;d<12;d++){ int m=(((semi-d)%12)+12)%12; if(scaleMask[scale]>>m&1) return semi-d; } return semi; }
inline int rootMidi(int root){ return 28 + ((root-4)+12)%12; } // E1 .. D#2 stays in bass range
}
