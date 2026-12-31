// EIGENSINN - alle Parameter an einer Stelle. Browser und Plugin lesen dieselbe Tabelle.
#pragma once
#include <cmath>
#include <algorithm>
namespace es {
enum Kind { Lin, Int, Log, Pick };
struct Par { const char *id, *sec, *name; float lo, hi, def; Kind kind; const char* opt; };
#define ES_SYNC "Free|4 bars|2 bars|1 bar|1/2|1/4|1/8|1/8T|1/16|1/16T|1/32"
#define ES_FX "Off|Reverb|Delay|Chorus|Flanger|Pitch shift|Distortion"
enum P { mWave, mRange, mPitch, mFine, mTrack, fm, am, mMix, oPitch, oFine, form, shape, timbre, sym, noise, glide,
  gMode, gLevel, gAmt, gRes, gDamp, gKey, eShape, eTime, eTrig, eLoop, eVel, cShape, cRate, cSync, cSkew, cDens, unc, xRate, xSync, xFade,
  sOn, sLen, sDir, sScale, sRoot, sOct, tuning, s1, s8 = s1 + 7, a1, a8 = a1 + 7,
  fxA, fxASize, fxATone, fxAMix, fxB, fxBSize, fxBTone, fxBMix, voices, bend, bpm, level, volume, follow, tune, matrix };
constexpr int Src = 6, Dst = 10, NumPar = matrix + Src * Dst;
inline const Par table[matrix] = {
 {"mWave","mod","Wave",0,2,2,Pick,"Saw|Square|Triangle"}, {"mRange","mod","Range",0,1,1,Pick,"Low|Audio"}, {"mPitch","mod","Pitch",-36,36,0,Int,"st"}, {"mFine","mod","Fine",-50,50,0,Lin,"ct"}, {"mTrack","mod","Tracking",0,1,1,Pick,"Fixed|Keys"},
 {"fm","mod","FM",0,1,0,Lin,"%"}, {"am","mod","AM",0,1,0,Lin,"%"}, {"mMix","mod","Mix",0,1,0,Lin,"%"},
 {"oPitch","osc","Pitch",-24,24,0,Int,"st"}, {"oFine","osc","Fine",-50,50,0,Lin,"ct"}, {"form","osc","Form",0,2,0,Pick,"Spike|Square|Saw"}, {"shape","osc","Shape",0,1,0,Lin,"%"}, {"timbre","osc","Timbre",0,1,.2f,Lin,"%"}, {"sym","osc","Symmetry",0,1,0,Lin,"%"}, {"noise","osc","Noise",0,1,0,Lin,"%"}, {"glide","osc","Glide",0,1,0,Lin,"%"},
 {"gMode","gate","Mode",0,2,1,Pick,"Amp|Both|Filter"}, {"gLevel","gate","Open",0,1,0,Lin,"%"}, {"gAmt","gate","Envelope",0,1,.8f,Lin,"%"}, {"gRes","gate","Resonance",0,1,.1f,Lin,"%"}, {"gDamp","gate","Ring",0,1,.3f,Lin,"%"}, {"gKey","gate","Key track",0,1,.3f,Lin,"%"},
 {"eShape","env","Shape",0,1,.2f,Lin,"env"}, {"eTime","env","Time",.01f,12,.5f,Log,"s"}, {"eTrig","env","Trigger",0,1,0,Pick,"Keys|Cycler"}, {"eLoop","env","Loop",0,1,0,Pick,"Off|On"}, {"eVel","env","Velocity",0,1,.5f,Lin,"%"},
 {"cShape","cyc","Shape",0,1,0,Lin,"cyc"}, {"cRate","cyc","Rate",.03f,30,2,Log,"Hz"}, {"cSync","cyc","Sync",0,10,6,Pick,ES_SYNC}, {"cSkew","cyc","Skew",0,1,.5f,Lin,"%"}, {"cDens","cyc","Density",0,1,1,Lin,"%"}, {"unc","cyc","Uncertainty",0,1,0,Lin,"%"},
 {"xRate","xlfo","Rate",.02f,20,.5f,Log,"Hz"}, {"xSync","xlfo","Sync",0,10,0,Pick,ES_SYNC}, {"xFade","xlfo","Fade in",0,1,0,Lin,"%"},
 {"sOn","seq","Sequence",0,1,1,Pick,"Off|On"}, {"sLen","seq","Length",1,8,8,Int,""}, {"sDir","seq","Direction",0,3,0,Pick,"Forward|Backward|Pendulum|Random"}, {"sScale","seq","Scale",0,13,9,Pick,"Chromatic|Major|Minor|Dorian|Phrygian|Lydian|Mixolydian|Harmonic minor|Major penta|Minor penta|Whole tone|Hirajoshi|Blues|Octaves"}, {"sRoot","seq","Root",0,11,0,Pick,"C|C#|D|D#|E|F|F#|G|G#|A|A#|B"}, {"sOct","seq","Octave",-3,3,0,Int,""}, {"tuning","seq","Tuning",0,5,0,Pick,"Equal|Just|Pythagorean|Meantone|Harmonic|Stretched"},
#define ST(n) {"s" #n,"seq","Step " #n,-7,14,0,Int,"deg"}
 ST(1),ST(2),ST(3),ST(4),ST(5),ST(6),ST(7),ST(8),
#define AC(n) {"a" #n,"seq","Accent " #n,0,2,1,Pick,"Rest|Play|Accent"}
 AC(1),AC(2),AC(3),AC(4),AC(5),AC(6),AC(7),AC(8),
 {"fxA","fx","Effect A",0,6,0,Pick,ES_FX}, {"fxASize","fx","A Size",0,1,.5f,Lin,"%"}, {"fxATone","fx","A Color",0,1,.5f,Lin,"%"}, {"fxAMix","fx","A Mix",0,1,.3f,Lin,"%"},
 {"fxB","fx","Effect B",0,6,1,Pick,ES_FX}, {"fxBSize","fx","B Size",0,1,.5f,Lin,"%"}, {"fxBTone","fx","B Color",0,1,.5f,Lin,"%"}, {"fxBMix","fx","B Mix",0,1,.25f,Lin,"%"},
 {"voices","main","Voices",0,2,0,Pick,"Mono|Legato|Poly 4"}, {"bend","main","Bend range",0,24,2,Int,"st"}, {"bpm","main","Tempo",40,220,110,Int,"BPM"}, {"level","main","Preset level",0,2,1,Lin,"%"}, {"volume","main","Volume",0,1,.8f,Lin,"%"}, {"follow","main","Host sync",0,1,0,Pick,"Off|On"}, {"tune","main","Master tune",-24,24,0,Int,"st"} };
inline const char* const srcName[Src] = { "Cycler", "XLFO", "Uncertainty", "Envelope", "Velocity", "Pressure" };
inline const int dstPar[Dst] = { oPitch, mPitch, shape, timbre, sym, fm, am, gLevel, eTime, fxAMix };
inline float toVal(const Par& p, float n) { n = std::min(1.f, std::max(0.f, n)); if (p.kind == Log) return p.lo * std::pow(p.hi / p.lo, n); const float v = p.lo + (p.hi - p.lo) * n; return p.kind == Lin ? v : std::round(v); }
inline float toNorm(const Par& p, float v) { v = std::min(p.hi, std::max(p.lo, v)); return p.kind == Log ? std::log(v / p.lo) / std::log(p.hi / p.lo) : (v - p.lo) / (p.hi - p.lo); }
inline float clampPar(int i, float v) { if (!(v == v)) v = i < matrix ? table[i].def : 0; if (i >= matrix) return std::min(1.f, std::max(-1.f, v)); const auto& p = table[i]; v = std::min(p.hi, std::max(p.lo, v)); return p.kind == Int || p.kind == Pick ? std::round(v) : v; }
}
