#pragma once
// FERNWEH - Parameterliste (eine Quelle fuer Engine, Plugin, Presets und Oberflaeche)
#include <vector>
#include <string>
#include <cstring>
#include <cstdint>
namespace fw {
enum P { ENG,M1,M2,M3,M4, ATK,DEC,SUS,REL, CUT,RES,FEN,FDC,FTY, L1S,L1R,L1D,L1T,L1Y, L2S,L2R,L2D,L2T,L2Y,
  F1T,F1A,F1B,F1M, F2T,F2A,F2B,F2M, VOI,GLI,OCT,WID,DRV,LOW,HIG,VOL,
  SEQ,SRT,SGT,SSW,SLN,SHO,SDR,SOC,SDN,
  TLN,TSP,TRV, V1,V2,V3,V4, B1,B2,B3,B4, U1,U2,U3,U4, SDI,SKM, NP };
struct Def { const char* id; const char* name; float lo, hi, def; const char* choices; }; // choices: '|' getrennt, "" = stufenlos, "#" = ganzzahlig, "!" = Schalter
static const Def defs[NP] = {
 {"eng","Engine",0,12,0,"Twin|Ratio|Wire|Table|Choir|Swarm|Drawbar|Tear|Grit|Chime|Breeze|Kit|Sample"},
 {"m1","Macro 1",0,1,.3f,""},{"m2","Macro 2",0,1,.3f,""},{"m3","Macro 3",0,1,.3f,""},{"m4","Macro 4",0,1,.3f,""},
 {"atk","Attack",0,1,.1f,""},{"dec","Decay",0,1,.6f,""},{"sus","Sustain",0,1,.7f,""},{"rel","Release",0,1,.55f,""},
 {"cut","Cutoff",0,1,.8f,""},{"res","Resonance",0,1,.15f,""},{"fen","Filter Env",-1,1,0,""},{"fdc","Filter Decay",0,1,.55f,""},
 {"fty","Filter Type",0,3,0,"LP 12|LP 24|Band|High"},
 {"l1s","LFO 1 Shape",0,5,0,"Sine|Triangle|Saw|Square|Random|Drift"},{"l1r","LFO 1 Rate",0,1,.5f,""},{"l1d","LFO 1 Depth",0,1,0,""},
 {"l1t","LFO 1 Target",0,8,2,"Off|Pitch|Cutoff|Macro 1|Macro 2|Macro 3|Macro 4|Level|Pan"},{"l1y","LFO 1 Sync",0,1,0,"!"},
 {"l2s","LFO 2 Shape",0,5,0,"Sine|Triangle|Saw|Square|Random|Drift"},{"l2r","LFO 2 Rate",0,1,.4f,""},{"l2d","LFO 2 Depth",0,1,0,""},
 {"l2t","LFO 2 Target",0,8,1,"Off|Pitch|Cutoff|Macro 1|Macro 2|Macro 3|Macro 4|Level|Pan"},{"l2y","LFO 2 Sync",0,1,0,"!"},
 {"f1t","FX 1 Type",0,8,0,"Off|Echo|Hall|Chorus|Phaser|Crush|Wobble|Resonator|Gate"},{"f1a","FX 1 A",0,1,.5f,""},{"f1b","FX 1 B",0,1,.5f,""},{"f1m","FX 1 Mix",0,1,.3f,""},
 {"f2t","FX 2 Type",0,8,2,"Off|Echo|Hall|Chorus|Phaser|Crush|Wobble|Resonator|Gate"},{"f2a","FX 2 A",0,1,.5f,""},{"f2b","FX 2 B",0,1,.5f,""},{"f2m","FX 2 Mix",0,1,.2f,""},
 {"voi","Voice Mode",0,3,0,"Poly|Mono|Legato|Unison"},{"gli","Glide",0,1,0,""},{"oct","Octave",-3,3,0,"#"},{"wid","Width",0,1,.5f,""},
 {"drv","Drive",0,1,0,""},{"low","Low",-12,12,0,""},{"hig","High",-12,12,0,""},{"vol","Volume",-36,18,-6,""},
 {"seq","Sequencer",0,4,0,"Off|Arp|Grid|Euclid|Wander"},{"srt","Seq Rate",0,6,3,"1/4|1/8|1/8T|1/16|1/16T|1/32|1/2"},{"sgt","Seq Gate",.05f,1,.55f,""},{"ssw","Swing",0,.7f,0,""},
 {"sln","Seq Length",1,64,16,"#"},{"sho","Hold",0,1,0,"!"},{"sdr","Arp Direction",0,4,0,"Up|Down|Up-Down|Played|Random"},{"soc","Arp Octaves",1,4,1,"#"},{"sdn","Density",0,1,.45f,""},
 {"tln","Tape Bars",0,4,2,"1|2|4|8|16"},{"tsp","Tape Speed",.25f,2,1,""},{"trv","Tape Reverse",0,1,0,"!"},
 {"tv1","Tape 1 Level",0,1,.8f,""},{"tv2","Tape 2 Level",0,1,.8f,""},{"tv3","Tape 3 Level",0,1,.8f,""},{"tv4","Tape 4 Level",0,1,.8f,""},
 {"tp1","Tape 1 Pan",-1,1,0,""},{"tp2","Tape 2 Pan",-1,1,0,""},{"tp3","Tape 3 Pan",-1,1,0,""},{"tp4","Tape 4 Pan",-1,1,0,""},
 {"tm1","Tape 1 Mute",0,1,0,"!"},{"tm2","Tape 2 Mute",0,1,0,"!"},{"tm3","Tape 3 Mute",0,1,0,"!"},{"tm4","Tape 4 Mute",0,1,0,"!"},
 {"sdi","Grid Direction",0,3,0,"Forward|Backward|Ping-Pong|Random"},{"skm","Grid Keys",0,2,0,"Transpose|Chord|Play along"} };
static const char* const macroNames[13][4] = {
 {"Shape","Detune","Sub","Width"},{"Ratio","Amount","Feedback","Bite"},{"Bright","Ring","Pick","Bow"},{"Position","Spread","Sweep","Bend"},
 {"Vowel","Size","Breath","Crowd"},{"Detune","Blend","Square","Drift"},{"Register","Knock","Rotor","Growl"},{"Pitch","Sweep","Body","Edge"},
 {"Bits","Rate","Fold","Ring"},{"Material","Decay","Strike","Shimmer"},{"Focus","Air","Chiff","Overtone"},{"Tune","Decay","Dirt","Noise"},{"Start","Length","Loop","Grain"} };
static const char* const fxNames[9][2] = { {"-","-"},{"Time","Repeat"},{"Size","Tone"},{"Rate","Depth"},{"Rate","Depth"},{"Bits","Rate"},{"Wow","Warmth"},{"Pitch","Ring"},{"Pattern","Smooth"} };
inline int find(const char* id){ for(int i=0;i<NP;++i) if(!std::strcmp(defs[i].id,id)) return i; return -1; }
inline bool isSwitch(int i){ return defs[i].choices[0]=='!'; }
inline bool isInt(int i){ return defs[i].choices[0]=='#'; }
inline bool isChoice(int i){ return defs[i].choices[0] && !isSwitch(i) && !isInt(i); }
// Eine Note im Grid, gepackt in 32 Bit: Step(6) Laenge-1(6) Tonhoehe+64(7) Anschlag(7) Chance 0-10(4) Wiederholung-1(2)
struct Note { int step=0,len=1,pitch=0,vel=100,chance=10,rep=1; };
inline uint32_t packNote(const Note& n){ return (uint32_t)(n.step&63)|(uint32_t)((n.len-1)&63)<<6|(uint32_t)((n.pitch+64)&127)<<12|(uint32_t)(n.vel&127)<<19|(uint32_t)(n.chance&15)<<26|(uint32_t)((n.rep-1)&3)<<30; }
inline Note unpackNote(uint32_t v){ Note n; n.step=v&63; n.len=(int)((v>>6)&63)+1; n.pitch=(int)((v>>12)&127)-64; n.vel=(v>>19)&127; n.chance=(v>>26)&15; n.rep=(int)(v>>30)+1; return n; }
}
