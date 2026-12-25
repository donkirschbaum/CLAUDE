// VIERKLANG – Parametertabelle (ohne JUCE)
#pragma once
#include <cstring>

namespace vk {

// Werksbank: 128 Klänge plus 200 Erweiterungen (Presets2.inc), 14 Gruppen
constexpr int NBANK = 328, NGROUPS = 14;

enum P {
    pV1Wave, pV1Oct, pV1Pitch, pV1Shape,
    pV2Wave, pV2Oct, pV2Pitch, pV2Shape,
    pSync, pRing, pXmod,
    pMType, pMNoise, pMVpm, pMWave, pMShape, pMShift, pMOct, pMRoute,
    pMix1, pMix2, pMix3,
    pCut, pRes, pDrive, pKtrk,
    pAA, pAD, pAS, pAR,
    pEA, pED, pEInt, pETgt,
    pLWave, pLMode, pLRate, pLInt, pLTgt, pLOsc, pLKey, pLVoice,
    pVMode, pVDepth, pVoices, pGlide, pLegato, pOct, pTrans, pTune, pBend,
    pLevel, pAVel, pCVel, pWTgt, pWAmt, pDrift,
    pMFOn, pMFType, pMFSub, pMFRate, pMFDepth,
    pDOn, pDType, pDSync, pDTime, pDDepth, pDMix,
    pROn, pRType, pRTime, pRDepth, pRMix,
    pArpRate, pArpGate, pLatch,
    pSMode, pSRes, pSLen, pSSwing, pBpm,
    pSRun, pSGate, pFType, pMTune, pScOn, pScRoot, pScale, pGain,                                                               // ab 1.1, hinten angehängt
    NUM_PARAMS
};

enum Kind { Knob, Bip, Choice, IntK };   // 0..1, -1..1, Auswahl, Ganzzahl

struct Def { const char* id; const char* name; Kind kind; float lo, hi, def; const char* choices; };

// Auswahl-Listen sind durch | getrennt
inline const Def* defs()
{
    static const char* oct = "16'|8'|4'|2'";
    static const char* onoff = "Off|On";
    static const char* arpDiv = "1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32|1/32T";
    static const Def d[NUM_PARAMS] = {
        {"v1wave","VCO 1 Wave",Choice,0,2,2,"Pulse|Triangle|Saw"}, {"v1oct","VCO 1 Octave",Choice,0,3,1,oct},
        {"v1pitch","VCO 1 Pitch",IntK,-1200,1200,0,nullptr}, {"v1shape","VCO 1 Shape",Knob,0,1,0,nullptr},
        {"v2wave","VCO 2 Wave",Choice,0,2,2,"Pulse|Triangle|Saw"}, {"v2oct","VCO 2 Octave",Choice,0,3,1,oct},
        {"v2pitch","VCO 2 Pitch",IntK,-1200,1200,0,nullptr}, {"v2shape","VCO 2 Shape",Knob,0,1,0,nullptr},
        {"sync","Sync",Choice,0,1,0,onoff}, {"ring","Ringmod",Choice,0,1,0,onoff}, {"xmod","Cross Mod",Knob,0,1,0,nullptr},
        {"mtype","Multi Type",Choice,0,2,1,"Noise|FM|Digital"},
        {"mnoise","Noise Type",Choice,0,3,1,"High-pass|Low-pass|Band-pass|Decimated"},
        {"mvpm","FM Algorithm",Choice,0,15,0,"Sine 1|Sine 2|Sine 3|Sine 4|Saw 1|Saw 2|Pulse 1|Pulse 2|Fat 1|Fat 2|Air 1|Air 2|Decay 1|Decay 2|Creep|Throat"},
        {"mwave","Digital Model",Choice,0,7,0,"Swarm|Organ|Vocal|String|Folder|Bit Wave|PWM Stack|Harmonics"},
        {"mshape","Multi Shape",Knob,0,1,0.3f,nullptr}, {"mshift","Multi Alt",Knob,0,1,0,nullptr},
        {"moct","Multi Octave",Choice,0,3,1,oct}, {"mroute","Multi Routing",Choice,0,1,0,"Pre Filter|Post Filter"},
        {"mix1","VCO 1 Level",Knob,0,1,0.8f,nullptr}, {"mix2","VCO 2 Level",Knob,0,1,0,nullptr}, {"mix3","Multi Level",Knob,0,1,0,nullptr},
        {"cut","Cutoff",Knob,0,1,0.75f,nullptr}, {"res","Resonance",Knob,0,1,0.1f,nullptr},
        {"drive","Drive",Choice,0,2,0,"0 %|50 %|100 %"}, {"ktrk","Keytrack",Choice,0,2,1,"0 %|50 %|100 %"},
        {"aa","Amp Attack",Knob,0,1,0.02f,nullptr}, {"ad","Amp Decay",Knob,0,1,0.45f,nullptr},
        {"as","Amp Sustain",Knob,0,1,0.8f,nullptr}, {"ar","Amp Release",Knob,0,1,0.3f,nullptr},
        {"ea","EG Attack",Knob,0,1,0,nullptr}, {"ed","EG Decay",Knob,0,1,0.45f,nullptr},
        {"eint","EG Amount",Bip,-1,1,0,nullptr}, {"etgt","EG Target",Choice,0,2,0,"Cutoff|Pitch 2|Pitch"},
        {"lwave","LFO Wave",Choice,0,2,1,"Pulse|Triangle|Saw"}, {"lmode","LFO Mode",Choice,0,2,1,"One-shot|Free|BPM"},
        {"lrate","LFO Rate",Knob,0,1,0.5f,nullptr}, {"lint","LFO Amount",Bip,-1,1,0,nullptr},
        {"ltgt","LFO Target",Choice,0,2,0,"Cutoff|Shape|Pitch"}, {"losc","LFO Oscillator",Choice,0,3,0,"All|VCO 1+2|VCO 2|Multi"},
        {"lkey","LFO Key Sync",Choice,0,1,0,onoff}, {"lvoice","LFO Per Voice",Choice,0,1,0,onoff},
        {"vmode","Voice Mode",Choice,0,3,0,"Poly|Unison|Chord|Arp"}, {"vdepth","Mode Depth",Knob,0,1,0,nullptr},
        {"voices","Voices",Choice,0,1,0,"4|8"}, {"glide","Portamento",Knob,0,1,0,nullptr}, {"legato","Legato",Choice,0,1,0,onoff},
        {"oct","Octave",IntK,-2,2,0,nullptr}, {"trans","Transpose",IntK,-12,12,0,nullptr}, {"tune","Fine Tune",IntK,-50,50,0,nullptr},
        {"bend","Bend Range",IntK,0,12,2,nullptr},
        {"level","Program Level",Knob,0,1,0.5f,nullptr}, {"avel","Amp Velocity",Knob,0,1,0.4f,nullptr}, {"cvel","Cutoff Velocity",Knob,0,1,0.1f,nullptr},
        {"wtgt","Mod Wheel Target",Choice,0,5,1,"Cutoff|LFO Amount|Shape|Cross Mod|Multi Shape|FX Mix"}, {"wamt","Mod Wheel Amount",Bip,-1,1,0.4f,nullptr},
        {"drift","Analog Drift",Knob,0,1,0.25f,nullptr},
        {"mfon","Mod FX",Choice,0,1,0,onoff}, {"mftype","Mod FX Type",Choice,0,3,0,"Chorus|Ensemble|Phaser|Flanger"},
        {"mfsub","Mod FX Variant",Choice,0,7,0,"Stereo|Light|Deep|Mono|Fast|Feedback|Vibrato|Triphase"},
        {"mfrate","Mod FX Rate",Knob,0,1,0.35f,nullptr}, {"mfdepth","Mod FX Depth",Knob,0,1,0.5f,nullptr},
        {"don","Delay",Choice,0,1,0,onoff}, {"dtype","Delay Type",Choice,0,6,0,"Stereo|Mono|Ping Pong|High-pass|Tape|One Tap|Doubling"},
        {"dsync","Delay Sync",Choice,0,1,0,onoff}, {"dtime","Delay Time",Knob,0,1,0.5f,nullptr}, {"ddepth","Delay Depth",Knob,0,1,0.4f,nullptr}, {"dmix","Delay Mix",Knob,0,1,0.3f,nullptr},
        {"ron","Reverb",Choice,0,1,0,onoff}, {"rtype","Reverb Type",Choice,0,9,0,"Hall|Smooth|Arena|Plate|Room|Early Refl.|Space|Shimmer|Deep Sea|Eerie"},
        {"rtime","Reverb Time",Knob,0,1,0.5f,nullptr}, {"rdepth","Reverb Depth",Knob,0,1,0.6f,nullptr}, {"rmix","Reverb Mix",Knob,0,1,0.3f,nullptr},
        {"arprate","Arp Rate",Choice,0,7,4,arpDiv}, {"arpgate","Arp Gate",Knob,0,1,0.6f,nullptr}, {"latch","Latch",Choice,0,1,0,onoff},
        {"smode","Sequencer Clock",Choice,0,2,1,"Host|Free|Key"}, {"sres","Step Length",Choice,0,9,2,"1/32|1/16T|1/16|1/8T|1/16.|1/8|1/8.|1/4|1/2|1/1"},
        {"slen","Steps",IntK,1,16,16,nullptr}, {"sswing","Swing",Bip,-1,1,0,nullptr}, {"bpm","Tempo",IntK,40,240,120,nullptr},
        {"srun","Sequencer Play",Choice,0,1,0,onoff}, {"sgate","Note Length",Knob,0,1,0.5f,nullptr},
        {"ftype","Filter Type",Choice,0,3,0,"LP|BP|HP|Notch"}, {"mtune","Master Tune",IntK,-24,24,0,nullptr},
        {"scon","Scale Lock",Choice,0,1,0,onoff}, {"scroot","Root Key",Choice,0,11,0,"C|C#|D|D#|E|F|F#|G|G#|A|A#|B"},
        {"scale","Scale",Choice,0,12,0,"Major|Minor|Dorian|Phrygian|Lydian|Mixolydian|Locrian|Harmonic Minor|Melodic Minor|Major Pentatonic|Minor Pentatonic|Blues|Whole Tone"}, {"mgain","Master Gain",Knob,-24,12,0,nullptr},
    };
    return d;
}

constexpr int SCALES = 13;
struct ScaleDef { int n, v[7]; };
static const ScaleDef kScales[SCALES] = {{7,{0,2,4,5,7,9,11}},{7,{0,2,3,5,7,8,10}},{7,{0,2,3,5,7,9,10}},{7,{0,1,3,5,7,8,10}},{7,{0,2,4,6,7,9,11}},{7,{0,2,4,5,7,9,10}},{7,{0,1,3,5,6,8,10}},{7,{0,2,3,5,7,8,11}},{7,{0,2,3,5,7,9,11}},{5,{0,2,4,7,9}},{5,{0,3,5,7,10}},{6,{0,3,5,6,7,10}},{6,{0,2,4,6,8,10}}};
inline int scaleMask(int root, int sc) { int m = 0; const ScaleDef& d = kScales[sc < 0 ? 0 : sc >= SCALES ? SCALES - 1 : sc]; for (int i = 0; i < d.n; ++i) m |= 1 << ((root + d.v[i]) % 12); return m; }
// nächster Ton der Tonleiter, bei gleichem Abstand der tiefere
inline int snapNote(int n, int root, int sc) { const int m = scaleMask(root, sc); for (int d = 0; d < 7; ++d) { if (m >> ((n - d + 120) % 12) & 1) return n - d; if (m >> ((n + d) % 12) & 1) return n + d; } return n; }
inline int snapNote(int n, const float* p) { return p[pScOn] > 0.5f ? snapNote(n, (int)(p[pScRoot] + 0.5f), (int)(p[pScale] + 0.5f)) : n; }

inline int findParam(const char* id)
{
    for (int i = 0; i < NUM_PARAMS; ++i) if (std::strcmp(defs()[i].id, id) == 0) return i;
    return -1;
}

// Werte aus Version 1.0: smode 0..3 = Aus/Host/Frei/Taste, sres 0..4 = 1/16..1/1
inline void migrate10(float* p)
{
    static const float r[5] = {2,5,7,8,9}; const int m = (int)(p[pSMode] + 0.5f), s = (int)(p[pSRes] + 0.5f);
    p[pSRun] = m > 0 ? 1.f : 0.f; p[pSMode] = m > 0 ? (float)(m - 1) : 1.f; p[pSRes] = r[s < 0 ? 0 : s > 4 ? 4 : s]; p[pSGate] = 0.5f;
}

} // namespace vk
