// VIERKLANG – musikalischer Zufall pro Modul, Seite oder alles (ohne JUCE)
#pragma once
#include "Presets.h"
#include <memory>

namespace vk {

enum RndModule { rVco1, rVco2, rXmod, rMulti, rMixer, rFilter, rAmp, rModEnv, rLfo, rModFx, rDelay, rReverb, rPerf, rNotes, rLane1, rLane2, rLane3, rLane4,
                 gOsc = 20, gFilter, gLfo, gEffects, gSequencer, gPerf, gSound, gGlobal };
inline const char* rndName(int m)
{
    static const char* const a[18] = {"VCO 1","VCO 2","X-Mod","Multi","Mixer","Filter","Amp Envelope","Mod Envelope","LFO","Modulation","Delay","Reverb","Performance","Notes","Lane 1","Lane 2","Lane 3","Lane 4"};
    static const char* const b[8] = {"Oscillators","Filter & Envelopes","LFO","Effects","Sequencer","Performance","Complete Sound","Everything"};
    return m < 18 ? a[std::max(0, m)] : b[std::min(7, std::max(0, m - 20))];
}

struct Randomizer {
    Patch& o; Rng r;
    Randomizer(Patch& p, uint32_t seed) : o(p) { r.s = seed * 2654435761u + 77777u; if (!r.s) r.s = 1; for (int i = 0; i < 8; ++i) r.u(); }
    float u(float a, float b) { return a + (b - a) * r.uni(); }
    bool ch(float p) { return r.uni() < p; }
    int in(int a, int b) { return a + (int)(r.u() % (uint32_t)(b - a + 1)); }                  // einschließlich b
    float low(float a, float b) { const float x = r.uni(); return a + (b - a) * x * x; }           // bevorzugt kleine Werte
    void set(int i, float v) { const Def& d = defs()[i]; v = clampf(v, d.lo, d.hi); o.p[i] = d.kind == Choice || d.kind == IntK ? std::round(v) : v; }

    void vco(int wave, int oct, int pitch, int shape, bool second) {
        set(wave, (float)in(0, 2)); set(shape, ch(.35f) ? 0 : u(0, .85f)); set(oct, ch(.2f) ? 0.f : ch(.65f) ? 1.f : ch(.8f) ? 2.f : 3.f);
        static const float iv[8] = {700,-500,500,1200,-1200,300,400,-700}; set(pitch, !second ? (ch(.85f) ? 0 : u(-12, 12)) : ch(.7f) ? (ch(.5f) ? 1.f : -1.f) * u(3, 16) : iv[in(0, ch(.6f) ? 4 : 7)] + u(-5, 5));
    }
    void mixer() { const int lead = in(0, 2); const int id[3] = {pMix1, pMix2, pMix3}; for (int i = 0; i < 3; ++i) set(id[i], i == lead ? u(.7f, 1) : ch(.35f) ? 0 : u(.2f, .9f)); }
    void lane(int l, bool mayBeOff) {
        static const int t[14] = {pCut,pCut,pRes,pV1Shape,pV2Shape,pMShape,pMShift,pXmod,pMix3,pLInt,pLRate,pDMix,pRMix,pEInt};
        if (mayBeOff && ch(.6f)) { o.seq.lane[l] = -1; return; }
        int k = t[in(0, 13)]; for (int tr = 0; tr < 8; ++tr) { bool used = false; for (int i = 0; i < LANES; ++i) used |= i != l && o.seq.lane[i] == k; if (!used) break; k = t[in(0, 13)]; }
        const Def& d = defs()[k]; float lo = .05f, hi = .95f; if (k == pCut) { lo = .28f; hi = .85f; } if (k == pRes || k == pXmod || k == pDMix || k == pRMix) hi = .6f; if (k == pLInt || k == pEInt) { lo = .25f; hi = .85f; } (void)d;
        o.seq.lane[l] = k; o.seq.laneSmooth[l] = ch(.6f) ? 1 : 0; const int sh = in(0, 3), per = ch(.5f) ? 16 : 8; float w = r.uni(), m[16]; for (auto& x : m) x = r.uni(); const bool rev = ch(.5f);
        for (int s = 0; s < STEPS; ++s) { const float f = (float)(s % per) / (float)(per - 1); w = clampf(w + r.bi() * .3f, 0, 1); const float v = sh == 0 ? w : sh == 1 ? (rev ? 1 - f : f) : sh == 2 ? .5f - .5f * std::cos(TAU * f) : m[s % (per / 2)]; o.seq.lval[l][s] = lerp(lo, hi, v); }
    }
    // Noten: Linie mit wiederkehrendem Motiv, Akkordfolge oder Arpeggio. Bei aktiver Scale in genau dieser Tonart, sonst wird die gewürfelte zugeordnet
    void notes() {
        if (o.p[pScOn] < .5f) { static const int pick[10] = {1,1,0,0,2,10,9,5,3,7}; set(pScRoot, (float)in(0, 11)); set(pScale, (float)pick[in(0, 9)]); }
        for (int tr = 0; tr < 6; ++tr) { attempt(); int c = 0; for (int s = 0; s < STEPS; ++s) c += !o.seq.empty(s); if (c >= 5) break; }
        o.pat = "Random " + std::to_string(in(1000, 9999));
    }
    void attempt() {
        const int key = (int)o.p[pScRoot], sid = (int)o.p[pScale]; const ScaleDef& c = kScales[sid]; Seq& q = o.seq; for (int s = 0; s < STEPS; ++s) { q.clearStep(s); q.on[s] = 1; }
        const bool mono = o.p[pVMode] > .5f && o.p[pVMode] < 2.5f; const float style = r.uni();
        if (mono || style < .45f || sid == 12) {
            const bool bass = ch(.4f); const int root = key + (bass ? 36 : 48) + (key < 5 ? 12 : 0), mot = ch(.65f) ? 8 : 16; const float dens = u(.45f, .85f); int deg[16]; bool hit[16]; int d = 0;
            for (int i = 0; i < mot; ++i) { hit[i] = i == 0 || ch(i % 4 == 0 ? std::min(1.f, dens + .25f) : i % 2 == 0 ? dens : dens * .7f); if (i) d += ch(.25f) ? 0 : in(1, ch(.8f) ? 2 : 4) * (ch(d > 4 ? .2f : d < -1 ? .85f : .5f) ? 1 : -1); d = std::max(-3, std::min(c.n + 2, d)); deg[i] = d; }
            for (int s = 0; s < STEPS; ++s) {
                int g = deg[s % mot]; bool h = hit[s % mot]; if (s >= mot && ch(.2f)) { g += ch(.5f) ? 1 : -1; if (s % 4) h = !h; } if (!h) continue;
                const int oc = g >= 0 ? g / c.n : -((c.n - 1 - g) / c.n); const int n = root + c.v[g - oc * c.n] + 12 * oc; const float len = ch(.14f) ? (float)in(2, 4) : ch(.3f) ? u(.3f, .5f) : u(.6f, .95f);
                setNote(q, s, n, s % 4 == 0 ? in(104, 122) : in(74, 100), len); if (len > 1) s += (int)std::ceil(len) - 1;
            }
            return;
        }
        static const int prog[10][4] = {{0,5,3,4},{0,3,4,3},{0,5,2,6},{5,3,0,4},{1,4,0,5},{0,2,3,4},{0,4,5,3},{0,6,5,4},{3,4,2,5},{0,3,5,4}}; static const char* const rh[9] = {"x---","x---","x-.x","x.xx","b.u-",".x.x","b123","b321","b1323"};
        const int* g = prog[in(0, 9)]; const bool sept = ch(.65f); const char* pat = rh[style < .8f ? in(0, 5) : in(6, 8)]; Voicing v {}; auto pc = [&](int d) { return (key + c.v[d % c.n]) % 12; };
        for (int b = 0; b < 4; ++b) {
            const int d = c.n == 7 ? g[b] : g[b] % c.n; int p[3] = { pc(sept ? d + 2 : d), pc(d + 4), pc(sept ? d + 6 : d + 2) }; if (c.n < 7) { p[0] = pc(d + 1); p[1] = pc(d + 2); p[2] = pc(d + 3); }      // Pentatonik: vier benachbarte Stufen
            v = leadChord(pc(d), p, b ? &v : nullptr); for (int k = 0; k < 4; ++k) { const int s = b * 4 + k; if (pat[k] == '-') holdStep(q, s); else addHit(q, s, v, pat[k]); } }
    }
    void one(int m) {
        switch (m) {
            case rVco1: vco(pV1Wave, pV1Oct, pV1Pitch, pV1Shape, false); break;
            case rVco2: vco(pV2Wave, pV2Oct, pV2Pitch, pV2Shape, true); break;
            case rXmod: set(pSync, ch(.25f)); set(pRing, ch(.15f)); set(pXmod, ch(.65f) ? 0 : low(.05f, .6f)); break;
            case rMulti: set(pMType, ch(.12f) ? 0.f : ch(.45f) ? 1.f : 2.f); set(pMNoise, (float)in(0, 3)); set(pMVpm, (float)in(0, 15)); set(pMWave, (float)in(0, 7)); set(pMShape, u(.05f, .9f)); set(pMShift, ch(.5f) ? 0 : u(0, .8f)); set(pMOct, ch(.6f) ? 1.f : (float)in(0, 2)); set(pMRoute, ch(.15f)); break;
            case rMixer: mixer(); break;
            case rFilter: {
                const int t = ch(.6f) ? 0 : in(1, 3); set(pFType, (float)t); set(pCut, t == 0 ? u(.3f, .85f) : t == 1 ? u(.4f, .7f) : t == 2 ? u(.1f, .5f) : u(.35f, .75f)); set(pRes, low(0, t == 1 ? .55f : .8f)); set(pDrive, ch(.55f) ? 0.f : (float)in(1, 2)); set(pKtrk, (float)in(0, 2)); set(pCVel, low(0, .6f)); break; }
            case rAmp: { const int k = in(0, 2); set(pAA, k == 1 ? u(.35f, .65f) : low(0, .2f)); set(pAD, u(.35f, .7f)); set(pAS, k == 2 ? low(0, .3f) : u(.5f, 1)); set(pAR, k == 1 ? u(.45f, .75f) : u(.15f, .5f)); set(pAVel, u(.1f, .7f)); break; }
            case rModEnv: set(pEA, ch(.7f) ? low(0, .15f) : u(.2f, .7f)); set(pED, u(.2f, .7f)); set(pETgt, ch(.85f) ? 0.f : (float)in(1, 2)); set(pEInt, o.p[pETgt] < .5f ? (ch(.82f) ? u(.1f, .6f) : u(-.4f, -.1f)) : ch(.6f) ? u(.05f, .3f) : u(-.3f, -.05f)); break;
            case rLfo: set(pLWave, (float)in(0, 2)); set(pLMode, ch(.55f) ? 1.f : ch(.85f) ? 2.f : 0.f); set(pLRate, u(.1f, .75f)); set(pLTgt, ch(.5f) ? 0.f : ch(.7f) ? 1.f : 2.f); set(pLInt, (ch(.8f) ? 1.f : -1.f) * (o.p[pLTgt] > 1.5f ? u(.04f, .18f) : u(.08f, .55f))); set(pLOsc, (float)in(0, 3)); set(pLKey, ch(.3f)); set(pLVoice, ch(.35f)); break;
            case rModFx: set(pMFOn, 1); set(pMFType, (float)in(0, 3)); set(pMFSub, ch(.5f) ? 0.f : (float)in(0, 7)); set(pMFRate, u(.1f, .65f)); set(pMFDepth, u(.25f, .9f)); break;
            case rDelay: set(pDOn, 1); set(pDType, (float)in(0, 6)); set(pDSync, ch(.7f)); set(pDTime, u(.25f, .85f)); set(pDDepth, u(.2f, .75f)); set(pDMix, u(.12f, .42f)); break;
            case rReverb: set(pROn, 1); set(pRType, (float)in(0, 9)); set(pRTime, u(.2f, .75f)); set(pRDepth, u(.35f, .85f)); set(pRMix, u(.12f, .48f)); break;
            case rPerf: set(pVMode, ch(.7f) ? 0.f : (float)in(1, 3)); set(pVDepth, o.p[pVMode] < .5f ? (ch(.75f) ? 0 : u(.28f, .6f)) : r.uni()); set(pGlide, ch(.6f) ? 0 : low(.05f, .45f)); set(pLegato, ch(.3f)); set(pDrift, u(.05f, .7f)); set(pWTgt, (float)in(0, 5)); set(pWAmt, u(.2f, .7f)); set(pArpRate, (float)in(2, 5)); set(pArpGate, u(.25f, .85f)); break;
            case rNotes: notes(); break;
            default: if (m >= rLane1 && m <= rLane4) lane(m - rLane1, false); break;
        }
    }
    void group(int g) {
        if (g == gOsc || g == gSound || g == gGlobal) { for (int m = rVco1; m <= rMixer; ++m) one(m); if (o.p[pMix2] < .05f) set(pRing, 0); }
        if (g == gFilter || g == gSound || g == gGlobal) { one(rFilter); one(rAmp); one(rModEnv); }
        if (g == gLfo || g == gSound || g == gGlobal) one(rLfo);
        if (g == gEffects || g == gSound || g == gGlobal) { one(rModFx); one(rDelay); one(rReverb); set(pMFOn, ch(.6f)); set(pDOn, ch(.55f)); set(pROn, ch(.75f)); if (g == gEffects && o.p[pMFOn] + o.p[pDOn] + o.p[pROn] < .5f) set(pROn, 1); }
        if (g == gPerf || g == gSound || g == gGlobal) one(rPerf);
        if (g == gSequencer || g == gGlobal) { static const int rt[6] = {2,2,2,5,5,3}; set(pSRes, (float)rt[in(0, 5)]); set(pSLen, ch(.75f) ? 16.f : ch(.5f) ? 12.f : 14.f); set(pSSwing, ch(.6f) ? 0 : u(.08f, .4f)); set(pSGate, u(.35f, .7f)); notes(); for (int l = 0; l < LANES; ++l) o.seq.lane[l] = -1; for (int l = 0; l < LANES; ++l) lane(l, true); }
    }
};

// Lautstärke eines Klangs in dB (lautestes 100-ms-Fenster bzw. Spitze -12 dB), einmal kurz angespielt
inline float loudness(const Patch& q, Engine& e, int runs = 1)
{
    if (runs > 1) { const float a = loudness(q, e); return std::max(a, loudness(q, e, runs - 1)); }           // LFO läuft weiter, andere Phase
    for (int i = 0; i < NUM_PARAMS; ++i) e.p[i] = q.p[i]; e.p[pSRun] = 0; e.p[pMTune] = 0; e.p[pGain] = 0; e.p[pLatch] = 0; e.seq = Seq(); e.reset(); e.prepare(48000);
    const bool poly = q.p[pVMode] < .5f; e.noteOn(48, .8f); if (poly) { e.noteOn(55, .8f); e.noteOn(64, .8f); } float L[240], R[240], m = 0; double s[20] {}; int w = 0;
    for (int b = 0; b < 300; ++b) { e.process(L, R, 240, Transport()); double x = 0; for (int i = 0; i < 240; ++i) { x += .5 * (L[i] * L[i] + R[i] * R[i]); m = std::max(m, .25f * std::max(std::fabs(L[i]), std::fabs(R[i]))); } s[w++ % 20] = x; double t = 0; for (double v : s) t += v; m = std::max(m, (float)std::sqrt(t / 4800.0)); if (b == 200) e.allOff(); }
    e.reset(); return 20 * std::log10(m + 1e-9f);
}
inline void randomize(Patch& o, int m, uint32_t seed)
{
    Randomizer z(o, seed); if (m < 18) z.one(m); else z.group(m);
    if (m == gGlobal) { o.name = "Random " + std::to_string(z.in(1000, 9999)); o.cat = "User"; }
    if (m <= rModEnv || m == rLfo || m == rPerf || m == gOsc || m == gFilter || m == gLfo || m == gPerf || m == gSound || m == gGlobal) {
        std::unique_ptr<Engine> e(new Engine());                                                    // nie stumm, nie zu laut
        for (int tr = 0; tr < 4; ++tr) {
            const float db = loudness(o, *e, 3); if (db > -42) { z.set(pLevel, clampf(o.p[pLevel] * std::pow(10.f, (-15.f - db) / 40.f), .12f, .9f)); break; }
            if (o.p[pMix1] + o.p[pMix2] + o.p[pMix3] < .5f) z.set(pMix1, .8f); z.set(pCut, o.p[pFType] > 1.5f && o.p[pFType] < 2.5f ? o.p[pCut] * .6f : .4f + .15f * (float)(tr + 1)); z.set(pLevel, .8f); if (o.p[pRing] > .5f) z.set(pRing, 0); z.set(pAA, std::min(o.p[pAA], .5f));
        }
    }
}

} // namespace vk
