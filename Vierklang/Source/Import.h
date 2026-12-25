// VIERKLANG – liest eigene minilogue-xd-Programme (prog_bin, 1024 Byte) und überträgt sie auf unsere Regler.
// Nur Dateiformat-Kompatibilität; es liegen keine fremden Klänge bei.
#pragma once
#include "Engine.h"
#include <string>

namespace vk {

struct Patch {
    std::string name = "Init", cat = "User", pat = "Custom Pattern"; float p[NUM_PARAMS]; Seq seq; bool hasFType = false;   // true, wenn der Klang selbst einen Filtertyp festlegt
    Patch() { for (int i = 0; i < NUM_PARAMS; ++i) p[i] = defs()[i].def; }
};

// Pitch-Regler: Plateau in der Mitte, stückweise linear
inline float xdPitch(int v) {
    auto seg = [&](int a, int b, float x, float y) { return x + (y - x) * (float)(v - a) / (float)(b - a); };
    if (v <= 4) return -1200; if (v < 356) return seg(4, 356, -1200, -256); if (v < 476) return seg(356, 476, -256, -16);
    if (v < 492) return seg(476, 492, -16, 0); if (v <= 532) return 0; if (v < 548) return seg(532, 548, 0, 16);
    if (v < 668) return seg(548, 668, 16, 256); if (v < 1020) return seg(668, 1020, 256, 1200); return 1200;
}
inline int xdMotionTarget(int id, int multiType) {
    (void)multiType;
    switch (id) {
        case 1: return pGlide; case 2: return pVDepth; case 20: return pV1Pitch; case 21: return pV1Shape; case 24: return pV2Pitch; case 25: return pV2Shape;
        case 28: return pXmod; case 39: return pMix1; case 40: return pMix2; case 41: return pMix3; case 42: return pCut; case 43: return pRes;
        case 46: return pAA; case 47: return pAD; case 48: return pAS; case 49: return pAR; case 50: return pEA; case 51: return pED; case 52: return pEInt;
        case 56: return pLRate; case 57: return pLInt; case 70: return pDTime; case 71: return pDDepth; default: return -1;
    }
}

inline bool importXd(const uint8_t* b, size_t n, Patch& o)
{
    if (n < 448 || std::memcmp(b, "PROG", 4) != 0) return false;
    auto h = [&](int i) { return std::min(1023, b[i] | (b[i + 1] << 8)); };
    auto f = [&](int i) { return (float)h(i) / 1023.f; };
    auto c = [&](int i, int mx) { return (float)std::min((int)b[i], mx); };
    auto on = [&](int i) { return b[i] ? 1.f : 0.f; };
    o = Patch(); o.name.clear();
    for (int i = 4; i < 16 && b[i]; ++i) o.name += (b[i] >= 32 && b[i] < 127) ? (char)b[i] : ' ';
    while (!o.name.empty() && o.name.back() == ' ') o.name.pop_back();
    if (o.name.empty()) o.name = "Untitled";
    o.cat = "Import";
    float* p = o.p;
    p[pOct] = c(16, 4) - 2; p[pGlide] = std::min(1.f, (float)b[17] / 127.f);
    static const float vm[5] = {0,3,2,1,0}; p[pVMode] = vm[std::min((int)b[21], 4)]; p[pVDepth] = f(19);
    p[pV1Wave] = c(22, 2); p[pV1Oct] = c(23, 3); p[pV1Pitch] = std::round(xdPitch(h(24))); p[pV1Shape] = f(26);
    p[pV2Wave] = c(28, 2); p[pV2Oct] = c(29, 3); p[pV2Pitch] = std::round(xdPitch(h(30))); p[pV2Shape] = f(32);
    p[pSync] = on(34); p[pRing] = on(35); p[pXmod] = f(36);
    const int mt = std::min((int)b[38], 2); p[pMType] = (float)mt; p[pMNoise] = c(39, 3); p[pMVpm] = c(40, 15); p[pMWave] = (float)(b[41] & 7);
    p[pMShape] = f(42 + 2 * mt); p[pMShift] = f(48 + 2 * mt);
    p[pMix1] = f(54); p[pMix2] = f(56); p[pMix3] = f(58); p[pCut] = f(60); p[pRes] = f(62); p[pDrive] = c(64, 2); p[pKtrk] = c(65, 2);
    p[pAA] = f(66); p[pAD] = f(68); p[pAS] = f(70); p[pAR] = f(72); p[pEA] = f(74); p[pED] = f(76);
    const int ei = h(78); const float eb = ei < 492 ? -(float)(492 - std::max(11, ei)) / 481.f : ei > 532 ? (float)(std::min(1013, ei) - 532) / 481.f : 0.f;
    p[pEInt] = eb; p[pETgt] = c(80, 2);
    p[pLWave] = c(81, 2); p[pLMode] = c(82, 2); p[pLRate] = f(83); p[pLInt] = clampf((float)(h(85) - 512) / 511.f, -1, 1); p[pLTgt] = c(87, 2);
    const int ft = std::min(4, std::max(1, (int)b[89])); p[pMFOn] = b[89] >= 1 && b[89] <= 4 ? on(88) : 0; p[pMFType] = (float)(ft - 1); p[pMFSub] = (float)(b[89 + ft] & 7);
    p[pMFRate] = f(95); p[pMFDepth] = f(97);
    static const float dt[20] = {0,1,2,3,4,5,0,1,2,3,4,6,0,0,0,0,0,0,0,0}; const int ds = std::min((int)b[100], 19);
    p[pDOn] = on(99); p[pDType] = dt[ds]; p[pDSync] = ds >= 6 && ds <= 10 ? 1.f : 0.f; p[pDTime] = f(101); p[pDDepth] = f(103);
    p[pROn] = on(105); p[pRType] = b[106] < 10 ? (float)b[106] : 0.f; p[pRTime] = f(107); p[pRDepth] = f(109);
    p[pBend] = (float)std::min(12, (int)b[111]); p[pTune] = clampf((float)b[124] - 50.f, -50, 50);
    p[pLKey] = on(125); p[pLVoice] = on(126); p[pLOsc] = c(127, 3); p[pCVel] = std::min(1.f, b[128] / 127.f); p[pAVel] = std::min(1.f, b[129] / 127.f);
    p[pMOct] = c(130, 3); p[pMRoute] = c(131, 1); p[pLegato] = on(132); p[pLevel] = clampf(0.5f * std::pow(10.f, ((float)b[135] - 102.f) / 100.f * 0.5f), 0.2f, 1.f);
    p[pTrans] = clampf((float)b[150] - 13.f, -12, 12); p[pDMix] = f(151); p[pRMix] = f(153);
    if (n < 1022 || std::memcmp(b + 160, "SQ", 2) != 0) return true;
    p[pBpm] = clampf((float)(b[164] | (b[165] << 8)) / 10.f, 40, 240); p[pSLen] = clampf((float)b[166], 1, 16); { static const float r[5] = {2,5,7,8,9}; p[pSRes] = r[std::min(4, (int)b[167])]; } o.pat = o.name;
    p[pSSwing] = clampf((float)(int8_t)b[168] / 75.f, -1, 1);
    const int active = b[162] | (b[163] << 8), onBits = b[170] | (b[171] << 8), mot = b[172] | (b[173] << 8);
    for (int l = 0; l < LANES; ++l) {
        const int w = b[174 + l * 2], id = b[175 + l * 2]; const int t = (w & 1) ? xdMotionTarget(id, mt) : -1;
        o.seq.lane[l] = t; o.seq.laneSmooth[l] = (w & 2) ? 1 : 0; float last = 0.5f;
        if (t >= 0) { const Def& d = defs()[t]; last = (p[t] - d.lo) / (d.hi - d.lo); }
        const int lon = b[182 + l * 2] | (b[183 + l * 2] << 8);
        for (int s = 0; s < STEPS; ++s) {
            const uint8_t* m = b + 190 + 52 * s + 24 + 7 * l;
            if (((mot & lon) >> s) & 1) { const int v = (m[0] << 2) | (m[5] & 3); last = t == pV1Pitch || t == pV2Pitch ? (xdPitch(v) + 1200) / 2400.f : (float)v / 1023.f; }
            o.seq.lval[l][s] = clampf(last, 0, 1);
        }
    }
    for (int s = 0; s < STEPS; ++s) {
        const uint8_t* e = b + 190 + 52 * s; o.seq.on[s] = ((active & onBits) >> s) & 1;
        for (int k = 0; k < POLY; ++k) {
            const int g = e[16 + k] & 127; const bool trig = e[16 + k] & 128;
            o.seq.note[s][k] = e[k] & 127; o.seq.vel[s][k] = trig || g > 72 ? (e[8 + k] & 127) : 0; o.seq.gate[s][k] = (uint8_t)(g > 72 ? TIE : std::min(99, g * 100 / 72));
        }
    }
    return true;
}

} // namespace vk
