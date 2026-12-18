// VIERKLANG – Parametertabelle (ohne JUCE)
#pragma once
#include <cstring>

namespace vk {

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
    pSRun, pSGate,                                                               // ab 1.1, hinten angehängt
    NUM_PARAMS
};

enum Kind { Knob, Bip, Choice, IntK };   // 0..1, -1..1, Auswahl, Ganzzahl

struct Def { const char* id; const char* name; Kind kind; float lo, hi, def; const char* choices; };

// Auswahl-Listen sind durch | getrennt
inline const Def* defs()
{
    static const char* oct = "16'|8'|4'|2'";
    static const char* onoff = "Aus|An";
    static const char* arpDiv = "1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32|1/32T";
    static const Def d[NUM_PARAMS] = {
        {"v1wave","VCO1 Welle",Choice,0,2,2,"Puls|Dreieck|Säge"}, {"v1oct","VCO1 Oktave",Choice,0,3,1,oct},
        {"v1pitch","VCO1 Pitch",IntK,-1200,1200,0,nullptr}, {"v1shape","VCO1 Shape",Knob,0,1,0,nullptr},
        {"v2wave","VCO2 Welle",Choice,0,2,2,"Puls|Dreieck|Säge"}, {"v2oct","VCO2 Oktave",Choice,0,3,1,oct},
        {"v2pitch","VCO2 Pitch",IntK,-1200,1200,0,nullptr}, {"v2shape","VCO2 Shape",Knob,0,1,0,nullptr},
        {"sync","Sync",Choice,0,1,0,onoff}, {"ring","Ringmod",Choice,0,1,0,onoff}, {"xmod","Cross Mod",Knob,0,1,0,nullptr},
        {"mtype","Multi Typ",Choice,0,2,1,"Rauschen|FM|Digital"},
        {"mnoise","Rauschart",Choice,0,3,1,"Hochpass|Tiefpass|Bandpass|Dezimiert"},
        {"mvpm","FM-Algorithmus",Choice,0,15,0,"Sinus 1|Sinus 2|Sinus 3|Sinus 4|Säge 1|Säge 2|Puls 1|Puls 2|Fett 1|Fett 2|Luft 1|Luft 2|Abkling 1|Abkling 2|Kriech|Kehle"},
        {"mwave","Digital-Modell",Choice,0,7,0,"Schwarm|Orgel|Vokal|Saite|Falter|Bitwelle|PWM-Stapel|Obertöne"},
        {"mshape","Multi Shape",Knob,0,1,0.3f,nullptr}, {"mshift","Multi Alt",Knob,0,1,0,nullptr},
        {"moct","Multi Oktave",Choice,0,3,1,oct}, {"mroute","Multi Weg",Choice,0,1,0,"Vor Filter|Nach Filter"},
        {"mix1","VCO1 Pegel",Knob,0,1,0.8f,nullptr}, {"mix2","VCO2 Pegel",Knob,0,1,0,nullptr}, {"mix3","Multi Pegel",Knob,0,1,0,nullptr},
        {"cut","Cutoff",Knob,0,1,0.75f,nullptr}, {"res","Resonanz",Knob,0,1,0.1f,nullptr},
        {"drive","Drive",Choice,0,2,0,"0 %|50 %|100 %"}, {"ktrk","Keytrack",Choice,0,2,1,"0 %|50 %|100 %"},
        {"aa","Amp Attack",Knob,0,1,0.02f,nullptr}, {"ad","Amp Decay",Knob,0,1,0.45f,nullptr},
        {"as","Amp Sustain",Knob,0,1,0.8f,nullptr}, {"ar","Amp Release",Knob,0,1,0.3f,nullptr},
        {"ea","EG Attack",Knob,0,1,0,nullptr}, {"ed","EG Decay",Knob,0,1,0.45f,nullptr},
        {"eint","EG Stärke",Bip,-1,1,0,nullptr}, {"etgt","EG Ziel",Choice,0,2,0,"Cutoff|Pitch 2|Pitch"},
        {"lwave","LFO Welle",Choice,0,2,1,"Puls|Dreieck|Säge"}, {"lmode","LFO Modus",Choice,0,2,1,"Einmal|Frei|BPM"},
        {"lrate","LFO Rate",Knob,0,1,0.5f,nullptr}, {"lint","LFO Stärke",Bip,-1,1,0,nullptr},
        {"ltgt","LFO Ziel",Choice,0,2,0,"Cutoff|Shape|Pitch"}, {"losc","LFO Oszillator",Choice,0,3,0,"Alle|VCO 1+2|VCO 2|Multi"},
        {"lkey","LFO Key Sync",Choice,0,1,0,onoff}, {"lvoice","LFO pro Stimme",Choice,0,1,0,onoff},
        {"vmode","Stimmenmodus",Choice,0,3,0,"Poly|Unison|Akkord|Arp"}, {"vdepth","Modus-Tiefe",Knob,0,1,0,nullptr},
        {"voices","Stimmen",Choice,0,1,0,"4|8"}, {"glide","Portamento",Knob,0,1,0,nullptr}, {"legato","Legato",Choice,0,1,0,onoff},
        {"oct","Oktavlage",IntK,-2,2,0,nullptr}, {"trans","Transponieren",IntK,-12,12,0,nullptr}, {"tune","Feinstimmung",IntK,-50,50,0,nullptr},
        {"bend","Bend-Umfang",IntK,0,12,2,nullptr},
        {"level","Programmpegel",Knob,0,1,0.5f,nullptr}, {"avel","Amp Velocity",Knob,0,1,0.4f,nullptr}, {"cvel","Cutoff Velocity",Knob,0,1,0.1f,nullptr},
        {"wtgt","Modrad Ziel",Choice,0,5,1,"Cutoff|LFO-Stärke|Shape|Cross Mod|Multi Shape|FX-Anteil"}, {"wamt","Modrad Stärke",Bip,-1,1,0.4f,nullptr},
        {"drift","Analogdrift",Knob,0,1,0.25f,nullptr},
        {"mfon","Mod-FX",Choice,0,1,0,onoff}, {"mftype","Mod-FX Typ",Choice,0,3,0,"Chorus|Ensemble|Phaser|Flanger"},
        {"mfsub","Mod-FX Variante",Choice,0,7,0,"Stereo|Leicht|Tief|Mono|Schnell|Feedback|Vibrato|Triphase"},
        {"mfrate","Mod-FX Tempo",Knob,0,1,0.35f,nullptr}, {"mfdepth","Mod-FX Tiefe",Knob,0,1,0.5f,nullptr},
        {"don","Delay",Choice,0,1,0,onoff}, {"dtype","Delay Typ",Choice,0,6,0,"Stereo|Mono|Ping Pong|Hochpass|Band|Ein Tap|Doppler"},
        {"dsync","Delay Sync",Choice,0,1,0,onoff}, {"dtime","Delay Zeit",Knob,0,1,0.5f,nullptr}, {"ddepth","Delay Tiefe",Knob,0,1,0.4f,nullptr}, {"dmix","Delay Anteil",Knob,0,1,0.3f,nullptr},
        {"ron","Reverb",Choice,0,1,0,onoff}, {"rtype","Reverb Typ",Choice,0,9,0,"Saal|Weich|Arena|Platte|Raum|Frühe Refl.|Weite|Schimmer|Tiefsee|Unheimlich"},
        {"rtime","Reverb Zeit",Knob,0,1,0.5f,nullptr}, {"rdepth","Reverb Tiefe",Knob,0,1,0.6f,nullptr}, {"rmix","Reverb Anteil",Knob,0,1,0.3f,nullptr},
        {"arprate","Arp Rate",Choice,0,7,4,arpDiv}, {"arpgate","Arp Gate",Knob,0,1,0.6f,nullptr}, {"latch","Latch",Choice,0,1,0,onoff},
        {"smode","Sequencer-Takt",Choice,0,2,1,"Host|Frei|Taste"}, {"sres","Step-Länge",Choice,0,9,2,"1/32|1/16T|1/16|1/8T|1/16.|1/8|1/8.|1/4|1/2|1/1"},
        {"slen","Step-Anzahl",IntK,1,16,16,nullptr}, {"sswing","Swing",Bip,-1,1,0,nullptr}, {"bpm","Tempo",IntK,40,240,120,nullptr},
        {"srun","Sequencer Play",Choice,0,1,0,onoff}, {"sgate","Notenlänge",Knob,0,1,0.5f,nullptr},
    };
    return d;
}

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
