// DUBKAMMER – Klangkern. Läuft unverändert im Plugin und (als WebAssembly) im Browser.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "Params.h"

namespace dub {
static constexpr int CH = 16, MAXV = 24, MAXSTEP = 64, STEPF = 10;
static constexpr float PI = 3.14159265358979f;
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat(float x) { if (x > 3) return 1; if (x < -3) return -1; const float y = x * x; return x * (27 + y) / (27 + 9 * y); }
inline float fz(float x) { return (x < 1e-15f && x > -1e-15f) ? 0.f : x; }
inline float beatsOf(float d) { static const float t[13] = {.125f, 1 / 6.f, .25f, 1 / 3.f, .375f, .5f, 2 / 3.f, .75f, 1, 4 / 3.f, 1.5f, 2, 4}; return t[(int)clampf(d + .5f, 0, 12)]; }

struct Sine {
    float t[2049];
    Sine() { for (int i = 0; i <= 2048; ++i) t[i] = std::sin(2 * PI * (float)i / 2048.f); }
    float operator()(float p) const { p -= std::floor(p); const float x = p * 2048.f; const int i = (int)x & 2047; return t[i] + (t[i + 1] - t[i]) * (x - (float)(int)x); }
};
struct Rng { uint32_t s = 0x1234567; float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.f / 16777216.f); } float bi() { return uni() * 2 - 1; } };

struct Line {                                         // Verzögerungsleitung mit Hermite-Interpolation
    std::vector<float> b; int m = 0, w = 0;
    void alloc(int n) { int s = 16; while (s < n + 8) s <<= 1; b.assign((size_t)s, 0.f); m = s - 1; w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    void put(float x) { w = (w + 1) & m; b[(size_t)w] = fz(x); }
    float at(int d) const { return b[(size_t)((w - d) & m)]; }
    float get(float d) const {
        d = clampf(d, 1.f, (float)(m - 3)); const int i = (int)d; const float f = d - (float)i, a = at(i - 1), c = at(i), e = at(i + 1), g = at(i + 2);
        const float c1 = .5f * (e - a), c2 = a - 2.5f * c + 2 * e - .5f * g, c3 = .5f * (g - a) + 1.5f * (c - e); return ((c3 * f + c2) * f + c1) * f + c;
    }
};
struct OnePole { float z = 0; float lp(float x, float k) { z = fz(z + k * (x - z)); return z; } float hp(float x, float k) { return x - lp(x, k); } };
struct Svf {
    float a = 0, b = 0;
    void run(float x, float g, float k, float& lp, float& bp, float& hp) { const float h = 1.f / (1 + g * (g + k)); hp = (x - (g + k) * a - b) * h; const float v1 = g * hp; bp = v1 + a; a = fz(bp + v1); const float v2 = g * bp; lp = v2 + b; b = fz(lp + v2); }
};
struct Env {
    float v = 0; int st = 0;                           // 0 aus, 1 Attack, 2 Decay/Sustain, 3 Release
    void on() { st = 1; } void off() { if (st) st = 3; }
    float tick(float a, float d, float s, float r) {    // Koeffizienten pro Block
        if (st == 1) { v += a; if (v >= 1) { v = 1; st = 2; } } else if (st == 2) v += (s - v) * d; else if (st == 3) { v += (-.0005f - v) * r; if (v <= 0) { v = 0; st = 0; } }
        return v;
    }
};
struct Voice {
    bool act = false, held = false; int note = 0, key = -1, delay = 0; long off = -1; uint32_t age = 0;
    float vel = 1, pit = 0, pan = 0, dr1 = 0, dr2 = 0, p1 = 0, p2 = 0, ps = 0, s1[5] = {}, s2[5] = {}, lastG = 0; Env ae, fe; Svf f1, f2;
};

class Engine {
public:
    float P[NP], S[NP];                                // Zielwerte und geglättete Werte
    float step[MAXSTEP][STEPF];                        // an, Ton, Akkord(-1 = Klang), Anschlag, Länge, Wurf, Reverse, Wahrscheinlichkeit, Modulation Anschlag (0..1), Modulation Länge (.5 = x1)
    float meter[16] = {}; uint8_t lit[128] = {};
    Engine() { for (int i = 0; i < NP; ++i) P[i] = S[i] = kParams[i].def; std::memset(step, 0, sizeof step); for (auto& s : step) { s[2] = -1; s[3] = .8f; s[4] = .8f; s[7] = 1; s[8] = 1; s[9] = .5f; } }

    void prepare(double rate) {
        sr = (float)rate; isr = 1 / sr; const int s4 = (int)(sr * 4.2f);
        echo.alloc(s4); dl.alloc(s4); dr.alloc(s4); revb[0].alloc(2 * s4); revb[1].alloc(2 * s4);
        for (int c = 0; c < 2; ++c) { chb[c].alloc((int)(sr * .06f)); pre[c].alloc((int)(sr * .25f)); for (int i = 0; i < 4; ++i) dif[c][i].alloc((int)(sr * .03f)); }
        for (auto& l : fdn) l.alloc((int)(sr * .22f));
        shb.alloc((int)(sr * .2f)); for (auto& l : spr) l.alloc((int)(sr * .08f)); for (auto& a : spa) a.alloc(64);
        kS = 1 - std::exp(-(float)CH / (.02f * sr)); kSlow = 1 - std::exp(-(float)CH / (.18f * sr));
        reset();
    }
    void reset() {
        for (auto& v : vo) v = Voice(); for (auto* l : {&echo, &dl, &dr, &revb[0], &revb[1], &chb[0], &chb[1], &pre[0], &pre[1], &shb}) l->clear();
        for (auto& l : fdn) l.clear(); for (auto& c : dif) for (auto& l : c) l.clear(); for (auto& l : spr) l.clear(); for (auto& l : spa) l.clear();
        std::memset(ap, 0, sizeof ap); std::memset(pfbz, 0, sizeof pfbz); for (auto& f : mf) for (auto& x : f) x = Svf(); for (auto& o : op) o = OnePole(); std::memset(&st, 0, sizeof st); st.gr = 1; st.revN = sr; st.dm = -1;
        eT = tL = tR = 0; std::memcpy(S, P, sizeof S);
    }
    void noteOn(int n, float v) {
        if (n < 0 || n > 127) return; if (v <= 0) { noteOff(n); return; } keys[n] = true; lastKey = n;
        if (P[pson] > .5f && P[pske] < .5f) { trans = n - 48; return; }
        if (P[phol] > .5f) for (auto& x : vo) if (x.act && x.key >= 0) { x.held = false; x.key = -1; x.ae.off(); x.fe.off(); }
        chord(n, -1, v, -1, n);
    }
    void noteOff(int n) { if (n < 0 || n > 127) return; keys[n] = false; if (P[phol] > .5f) return; rel(n); }
    void allOff() { std::memset(keys, 0, sizeof keys); for (auto& v : vo) { v.off = -1; v.key = -1; v.delay = 0; v.ae.off(); v.fe.off(); } }
    // Position der DAW in Vierteln; ohne laufende DAW zählt der eigene Takt
    void host(bool playing, double ppq) {
        const bool f = P[phst] > .5f;                  // Host-Sync aus: eigener Takt, die DAW wird ignoriert
        if (!f) { if (wasF) waitHost = false; wasF = hostOn = false; return; }
        if (!wasF) { wasF = true; arm = .3f * sr; if (!playing) waitHost = true; }
        if (playing) { if (!hostOn || std::fabs(ppq - beat) > .02) { beat = ppq; resync(); } else beat = ppq; waitHost = false; }
        else if (hostOn) { waitHost = true; allOff(); }
        hostOn = playing;
    }
    void restart() { if (!hostOn) beat = 0; waitHost = false; resync(); }   // Start erzwingen, auch wenn die DAW steht

    void process(float* L, float* R, int n) { while (n > 0) { const int m = n < CH ? n : CH; block(L, R, m); L += m; R += m; n -= m; } }
    int playingStep() const { return (int)meter[2]; }

private:
    float sr = 44100, isr = 1 / 44100.f, kS = .02f, kSlow = .002f; Sine sn; Rng rng; Voice vo[MAXV]; uint32_t clock = 0;
    bool keys[128] = {}, hostOn = false, waitHost = false, wasSeq = false, wasF = false, wasHold = false; int lastKey = 48, trans = 0; long lastK = -1; double beat = 0; float lastPit = 48, arm = 0;
    float thrT = 0, rvT = 0, thrE = 0, rvE = 0, bL[CH], bR[CH], lfo1 = 0, lfo2 = 0, lh1 = 0, lh2 = 0, eT = 0, tL = 0, tR = 0;
    Line echo, dl, dr, revb[2], chb[2], pre[2], dif[2][4], fdn[8], shb, spr[2], spa[10]; float ap[2][6], pfbz[2]; Svf mf[6][2]; OnePole op[40];
    struct { float ph1, ph2, pph, cph, w1, w2, w3, wn, rp, revN, env, duck, gr, lhL, lhR, lc, crk, nenv, shp, rmod, me, md, mv, mi, pk, er, dfL, dfR, rx[8], sl, srr, g1, dw; int dm; } st{};

    void rel(int k) { for (auto& v : vo) if (v.act && v.key == k) { v.key = -1; if (v.delay > 0) { v.act = false; } v.ae.off(); v.fe.off(); } }
    void resync() { const double sb = beatsOf(P[psra]); lastK = (long)std::floor(beat / sb) + 1; while (start(lastK, sb) >= beat - 1e-4) --lastK; }
    double start(long k, double sb) const { return (double)k * sb + ((k & 1) ? P[pssw] * sb * .5 : 0.); }

    void chord(int root, int type, float vel, long gate, int key) {
        if (type < 0) type = (int)(P[pcty] + .5f); const Chord& c = kChords[type < NCHORD ? type : 0]; int n[8], m = c.n; for (int i = 0; i < m; ++i) n[i] = c.iv[i];
        for (int i = 0; i < (int)(P[pcin] + .5f) && m > 1; ++i) { int lo = 0; for (int j = 1; j < m; ++j) if (n[j] < n[lo]) lo = j; n[lo] += 12; }
        for (int i = 1; i < m; ++i) for (int j = i; j > 0 && n[j] < n[j - 1]; --j) { const int t = n[j]; n[j] = n[j - 1]; n[j - 1] = t; }
        const int sp = (int)(P[pcsp] + .5f); if (sp == 1) for (int i = 1; i < m; i += 2) n[i] += 12; if (sp == 2) for (int i = 1; i < m; ++i) n[i] += i % 2 ? 12 : (i > 2 ? 12 : 0); if (sp == 3 && m > 2) n[m - 2] -= 12;
        if (P[pcba] > .5f && m < 8) n[m++] = -12;
        const float nrm = 1.f / std::sqrt((float)(m < 2 ? 1 : m)); const int oct = 12 * (int)std::lround(P[pcoc]);
        for (int i = 0; i < m; ++i) {
            const int nn = root + oct + n[i]; if (nn < 12 || nn > 120) continue; Voice* b = nullptr; float best = 1e9f;
            for (auto& v : vo) { const float q = !v.act ? -1.f : (v.ae.st == 3 ? v.ae.v : 2.f + v.ae.v) - (float)(clock - v.age) * 1e-5f; if (q < best) { best = q; b = &v; } }
            const bool fresh = !b->act; b->act = true; b->note = nn; b->key = key; b->age = clock++; b->vel = vel * nrm; b->delay = (int)(P[pcst] * .001f * sr * (float)i); b->off = gate;
            b->pit = P[pgli] > .001f ? lastPit + oct + (float)n[i] : (float)nn; b->pan = m > 1 ? ((i & 1) ? 1.f : -1.f) * (.35f + .65f * (float)i / (float)m) : 0; b->dr1 = rng.bi(); b->dr2 = rng.bi();
            if (fresh) { b->ae = Env(); b->fe = Env(); b->f1 = b->f2 = Svf(); b->lastG = 0; b->p1 = rng.uni(); b->p2 = rng.uni(); b->ps = 0; for (int j = 0; j < 5; ++j) { b->s1[j] = rng.uni(); b->s2[j] = rng.uni(); } }
            b->ae.on(); b->fe.on();
        }
        lastPit = (float)root;
    }
    static float blep(float t, float dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }
    static float adv(float& p, float d) { p += d; if (p >= 1) p -= 1; return p; }
    float osc(int w, float& p, float* s, float d, float pw, float fat) {
        if (d > .45f) d = .45f;
        switch (w) {
            case 0: adv(p, d); return 2 * p - 1 - blep(p, d);
            case 1: { adv(p, d); float q = p + 1 - pw; if (q >= 1) q -= 1; return .8f * ((p < pw ? 1.f : -1.f) + blep(p, d) - blep(q, d)) - .8f * (2 * pw - 1); }
            case 2: { adv(p, d); return 1.3f * (4 * std::fabs(p - .5f) - 1); }
            case 3: adv(p, d); return 1.2f * sn(p);
            case 4: { float o = 0; static const float dt[5] = {0, -.011f, .0125f, -.0195f, .0205f}; for (int i = 0; i < 5; ++i) { const float e = d * (1 + dt[i] * fat * 1.4f); adv(s[i], e); o += (2 * s[i] - 1 - blep(s[i], e)) * (i ? .5f : .7f); } return o * .62f; }
            case 5: adv(p, d); return .62f * sn(p) + .45f * sn(2 * p) + .28f * sn(3 * p) + .2f * sn(4 * p) + .1f * sn(8 * p);
            default: adv(p, d); adv(s[0], d * 3.5f > .45f ? d : d * 3.5f); return 1.1f * sn(p + (.06f + .34f * pw) * sn(s[0]));
        }
    }
    float lfo(float& ph, float& hold, int w, float hz, float n) {
        ph += hz * n * isr; if (ph >= 1) { ph -= std::floor(ph); hold = rng.bi(); }
        switch (w) { case 0: return sn(ph); case 1: return 4 * std::fabs(ph - .5f) - 1; case 2: return 1 - 2 * ph; case 3: return ph < .5f ? 1.f : -1.f; default: return hold; }
    }
    void sequencer(int n, float bps) {
        const bool on = P[pson] > .5f; if (on && !wasSeq) { if (!hostOn) beat = 0; if (arm <= 0) waitHost = false; trans = 0; resync(); }
        if (arm > 0) arm -= (float)n;
        if (!on && wasSeq) { for (auto& v : vo) if (v.key == -2) { v.key = -1; v.delay = 0; v.ae.off(); v.fe.off(); } meter[2] = -1; thrT = rvT = 0; }
        wasSeq = on; const double end = beat + bps * (float)n * isr;
        if (on && !waitHost) {
            const double sb = beatsOf(P[psra]); const int len = (int)clampf(P[psle] + .5f, 1, MAXSTEP); if (std::fabs(start(lastK, sb) - beat) > sb * 2.1) resync();
            while (start(lastK + 1, sb) < end) {
                ++lastK; const int i = (int)(((lastK % len) + len) % len); const float* s = step[i]; meter[2] = (float)i; thrT = rvT = 0;
                if (s[0] > .5f && rng.uni() < s[7] + .0001f) {
                    // Modulations-Spuren laufen mit eigener Länge über den Schrittzähler, also auch gegen die Sequenz
                    auto lane = [&](int len_, int f) { const long m = (long)clampf(P[len_] + .5f, 1, MAXSTEP); return step[((lastK % m) + m) % m][f]; };
                    const float vel = P[pmvo] > .5f ? s[3] * (1 - P[pmvd] * (1 - lane(pmvl, 8))) : s[3], sl = P[pmlo] > .5f ? clampf(s[4] * std::exp2(6 * (lane(pmll, 9) - .5f) * P[pmld]), .05f, 64) : s[4];
                    if (vel < .01f) continue;
                    const long g = (long)(clampf(sl * P[pgsl], .05f, 64) * P[psga] * (float)sb / bps * sr); chord((int)P[psro] + trans + (int)std::lround(s[1]), (int)std::lround(s[2]), vel, g < 200 ? 200 : g, -2);
                    thrT = s[5] > .5f ? 1.f : 0.f; rvT = s[6] > .5f ? 1.f : 0.f;
                }
            }
        }
        beat = end;
    }
    float smoothTime(float& t, float beats, float bps) { const float target = clampf(beats / bps, .004f, 4.f) * sr; if (t <= 0) t = target; t += (target - t) * kSlow; return t; }

    void block(float* L, float* R, int n) {
        const float bps = clampf(P[pbpm], 20, 400) / 60.f, fn = (float)n; sequencer(n, bps); for (int i = 0; i < NP; ++i) S[i] += (P[i] - S[i]) * kS;
        if (wasHold && P[phol] < .5f) for (int k = 0; k < 128; ++k) if (!keys[k]) rel(k); wasHold = P[phol] > .5f;
        thrE += ((thrT > P[pthr] ? thrT : P[pthr]) - thrE) * kS * 2; rvE += (rvT - rvE) * kS * 2;
        voices(n); fx(L, R, n, bps, fn);
    }
    void voices(int n) {
        std::memset(bL, 0, sizeof bL); std::memset(bR, 0, sizeof bR); std::memset(lit, 0, sizeof lit); const float fn = (float)n, dt = fn * isr;
        const float L1 = lfo(lfo1, lh1, (int)(P[pl1w] + .5f), S[pl1r], fn), L2 = lfo(lfo2, lh2, (int)(P[pl2w] + .5f), S[pl2r], fn);
        auto k = [&](float t) { return 1 - std::exp(-dt * 4.6f / t); };
        const float aA = dt / P[paa], aD = k(P[pad]), aR = k(P[par]), fA = dt / P[pfa], fD = k(P[pfd]), fR = k(P[pfr]);
        const int w1 = (int)(P[po1w] + .5f), w2 = (int)(P[po2w] + .5f), ft = (int)(P[pfty] + .5f); const float pw = clampf(S[ppw] + S[pl1p] * .4f * L1, .05f, .95f), kr = 2 - 1.93f * std::sqrt(S[pres]), drv = 1 + 5 * S[pfdr];
        const float trem = 1 - S[pl2a] * (.5f - .5f * L2), oct1 = std::round(P[po1o]) * 12 + std::round(P[po1s]) + P[po1d] * .01f, oct2 = std::round(P[po2o]) * 12 + std::round(P[po2s]) + P[po2d] * .01f, gk = P[pgli] > .001f ? 1 - std::exp(-dt * 4 / P[pgli]) : 1;
        for (auto& v : vo) {
            if (!v.act) continue; if (v.delay > 0) { v.delay -= n; continue; } if (v.off >= 0) { v.off -= n; if (v.off < 0) { v.key = -1; v.ae.off(); v.fe.off(); } }
            if (v.ae.st != 3 && v.note < 128) lit[v.note] = 1; v.pit += ((float)v.note - v.pit) * gk;
            const float a = v.ae.tick(aA, aD, P[pas], aR), e = v.fe.tick(fA, fD, P[pfs], fR); if (v.ae.st == 0) { v.act = false; continue; }
            const float tp = v.pit + S[ptun], base = tp + L2 * S[pl2p] * S[pl2p] * 2 + v.dr1 * S[pdri] * .12f; auto inc = [&](float nn) { return 440.f * std::exp2((nn - 69) / 12) * isr; };
            const float d1 = inc(base + oct1), d2 = inc(base + oct2 + v.dr2 * S[pdri] * .1f), ds = inc(base - 12);
            const float oc = S[pfen] * e * 6 + S[pl1c] * L1 * 2.5f + S[pfky] * (tp - 60) / 12 + S[pfve] * (v.vel > 0 ? (clampf(v.vel * 2.2f, 0, 1) - 1) * 2.f : 0) + v.dr2 * S[pdri] * .15f;
            const float fc = clampf(S[pcut] * std::exp2(oc), 20, sr * .45f), g = std::tan(PI * fc * isr); const float amp = a * a * v.vel * trem * .5f, da = (amp - v.lastG) / fn; float gg = v.lastG; v.lastG = amp;
            const float pn = v.pan * S[pspr], gl = std::sqrt(.5f * (1 - pn)) * 1.4142f, gr = std::sqrt(.5f * (1 + pn)) * 1.4142f, l1 = S[po1l], l2 = S[po2l], ls = S[psub], ln = S[pnoi], nm = 1 / (1 + .35f * S[pfdr]);
            for (int i = 0; i < n; ++i) {
                float x = 0; if (l1 > .002f) x += l1 * osc(w1, v.p1, v.s1, d1, pw, S[pfat]); if (l2 > .002f) x += l2 * osc(w2, v.p2, v.s2, d2, pw, S[pfat]); if (ls > .002f) x += ls * 1.2f * sn(adv(v.ps, ds)); if (ln > .002f) x += ln * rng.bi();
                x = sat(x * .6f * drv) * nm; float lp, bp, hp; v.f1.run(x, g, ft == 1 ? (kr < .6f ? kr : .6f + (kr - .6f) * .8f) : kr, lp, bp, hp); float y;
                if (ft == 0) y = lp; else if (ft == 1) { float l2_, b2, h2; v.f2.run(lp, g, 1.3f, l2_, b2, h2); y = l2_; } else if (ft == 2) y = bp * 1.3f; else if (ft == 3) y = hp; else y = lp + hp;
                gg += da; y = sat(y * .7f) * 1.43f * gg; bL[i] += y * gl; bR[i] += y * gr;
            }
        }
    }
    float coef(float hz) const { return 1 - std::exp(-2 * PI * clampf(hz, 5, sr * .45f) * isr); }

    void fx(float* oL, float* oR, int n, float bps, float fn) {
        auto& s = st; const bool dOn = S[pdon] > .002f, pOn = S[ppon] > .002f, cOn = S[pcon] > .002f, rOn = S[pron] > .002f || rvE > .002f, eOn = S[peon] > .002f || thrE > .002f, tOn = S[pton] > .002f, vOn = S[pvon] > .002f, lOn = S[plon] > .002f;
        // --- Drive, Phaser, Chorus
        const float dg = 1 + 14 * S[pdam] * S[pdam], dn = 1 / (1 + S[pdam] * 1.7f), dk = coef(600 + 14000 * S[pdto] * S[pdto]), dm = S[pdmi] * S[pdon];
        s.pph += S[ppra] * fn * isr; s.pph -= std::floor(s.pph); s.cph += S[pcra] * fn * isr; s.cph -= std::floor(s.cph); float pa[2];
        for (int c = 0; c < 2; ++c) { const float f = 180 * std::exp2(S[ppde] * 5 * (.5f + .5f * sn(s.pph + .18f * (float)c))), t = std::tan(PI * clampf(f, 20, sr * .4f) * isr); pa[c] = (t - 1) / (t + 1); }
        const float cd0 = sr * .009f, cdm = sr * .0055f * S[pcde], cstep = S[pcra] * isr, cm = S[pcmi] * S[pcon], pm = S[ppmi] * S[ppon] * .75f;
        // --- Reverse
        const float rN = clampf(beatsOf(P[prti]) / bps, .03f, 4.f) * sr, rsnd = clampf(S[prse] * S[pron] + rvE, 0, 1), rlev = (S[prle] * S[pron] > rvE * .8f ? S[prle] * S[pron] : rvE * .8f) * 1.4f;
        // --- Bandgleichlauf (gemeinsam für beide Bandmaschinen)
        s.w1 += .55f * fn * isr; s.w2 += 5.7f * fn * isr; s.w3 += .13f * fn * isr; s.w1 -= std::floor(s.w1); s.w2 -= std::floor(s.w2); s.w3 -= std::floor(s.w3); s.wn += (rng.bi() - s.wn) * .004f;
        const float wow = .0035f * sn(s.w1) + .0007f * sn(s.w2) + .002f * sn(s.w3) + s.wn * .01f;
        const float e0 = eT; smoothTime(eT, beatsOf(P[peti]), bps); const float eb = eT * (1 + wow * S[pewo]), e1 = e0 > 0 ? e0 * (1 + wow * S[pewo]) : eb; static const int mask[7] = {1, 2, 4, 3, 6, 5, 7}; const int hm = mask[(int)clampf(P[pemo] + .5f, 0, 6)];
        const float hmax = sr * 4.1f, hn = hm == 7 ? .62f : (hm == 1 || hm == 2 || hm == 4) ? 1.f : .76f; const float ehp = coef(260 - 235 * S[peba]), elp = coef(1100 + 7000 * S[petr] * S[petr]), esn = clampf(S[pese] * S[peon] + (1 - S[pese] * S[peon]) * thrE, 0, 1.2f), efb = S[pefb] * (hm == 7 ? .57f : (hm == 1 || hm == 2 || hm == 4) ? .95f : .68f), elv = (S[pele] * S[peon] > thrE * .6f ? S[pele] * S[peon] : thrE * .6f) * 1.3f;
        const float a0 = tL, b0 = tR; smoothTime(tL, beatsOf(P[pttl]), bps); smoothTime(tR, beatsOf(P[pttr]), bps); const float wt = 1 + wow * 1.1f * S[ptwo], thp = coef(S[pthp]), tlp = coef(S[ptlp]), tsn = clampf(S[ptse] + (1 - S[ptse]) * thrE, 0, 1) * S[pton], tlv = S[ptle] * S[pton] * 1.3f, tsg = 1 + 2.5f * S[ptsa]; const bool pp = P[ptpp] > .5f;
        // --- Hall
        static const float fl[8] = {.0311f, .0371f, .0437f, .0527f, .0613f, .0719f, .0829f, .0977f}; const float sz = .35f + 1.3f * S[pvsi]; float fg[8], fd[8]; s.rmod += .31f * fn * isr; s.rmod -= std::floor(s.rmod); const bool frz = P[pfrz] > .5f; const float T = frz ? 1e6f : S[pvde];
        for (int i = 0; i < 8; ++i) { const float d = fl[i] * sz; fd[i] = sr * (d + .0009f * S[pvmo] * sn(s.rmod * (float)(1 + (i & 3)) + (float)i * .13f)); if (s.rx[i] <= 0) s.rx[i] = fd[i]; fg[i] = std::pow(10.f, -3 * d / T); }
        const float vdk = frz ? 1.f : coef(900 + 13000 * (1 - S[pvda]) * (1 - S[pvda])), vlk = coef(S[pvlo]), vpd = 1 + S[pvpr] * .001f * sr, vin = S[pvon] * (frz ? 0.f : 1.f), vlv = S[pvmi] * 1.5f, shm = frz ? 0.f : S[pvsh] * .55f, shw = .09f * sr;
        // --- Ausgang
        const float hF = std::tan(PI * clampf(S[phpf], 16, sr * .4f) * isr), lF = std::tan(PI * clampf(S[plpf], 100, sr * .42f) * isr), hk = 1.41f - 1.25f * S[phre]; const bool hOn = S[phpf] > 21.5f, lpOn = S[plpf] < 19000;
        // Dub-Filter: Typwechsel wird kurz ausgeblendet, an den Anschlägen (HP unten, LP oben) ist es ganz aus
        int dty = (int)clampf(P[pdft] + .5f, 0, 3); if ((dty == 2 && S[pdfc] < 21.5f) || (dty == 1 && S[pdfc] > 19000)) dty = 0; const float dF = std::tan(PI * clampf(S[pdfc], 16, sr * .42f) * isr), dk3 = 1.41f - 1.3f * S[pdfr], dst = 1.f / (.008f * sr);
        if (s.dm < 0) { s.dm = dty; s.dw = dty ? 1.f : 0.f; } if (s.dm == 0 && dty) { s.dm = dty; for (int c = 0; c < 2; ++c) mf[4][c] = mf[5][c] = Svf(); } const bool dKeep = dty == s.dm; const int dNow = s.dm;
        const double bt = beat; const float bstep = bps * isr; auto ph = [&](float d, int i) { const double q = (bt - bps * (fn - (float)i) * isr) / (double)beatsOf(d); return (float)(q - std::floor(q)); }; (void)bstep;
        const float dry = S[pdry] * (1 - S[pkil]), kf = coef(8), kA = 1 - std::exp(-isr / .006f), kRl = 1 - std::exp(-isr / .16f), gA = 1 - std::exp(-isr / .012f), gR = 1 - std::exp(-isr / .22f), lb = std::exp2(S[plbi] - 1), lstep = S[plra] * isr, lm = S[plmi] * S[plon], vol = S[pvol] * std::pow(10.f, S[plev] * .05f) * 1.25f;
        float pkL = 0, pkR = 0;
        for (int i = 0; i < n; ++i) {
            const float t = (float)(i + 1) / fn; float x[2] = {bL[i], bR[i]};
            if (dOn) for (int c = 0; c < 2; ++c) { const float y = op[c].lp(sat(x[c] * dg) * dn, dk) * 1.15f; x[c] += (y - x[c]) * dm; }
            if (pOn) for (int c = 0; c < 2; ++c) { float y = x[c] + pfbz[c] * S[ppfb]; for (int j = 0; j < 6; ++j) { const float z = pa[c] * y + ap[c][j]; ap[c][j] = fz(y - pa[c] * z); y = z; } pfbz[c] = sat(y); x[c] += (y - x[c]) * pm; }
            if (cOn) { const float q = s.cph + cstep * (float)i; for (int c = 0; c < 2; ++c) { chb[c].put(x[c]); const float y = .6f * (chb[c].get(cd0 + cdm * sn(q + .25f * (float)c)) + chb[c].get(cd0 * 1.37f + cdm * sn(q + .5f + .31f * (float)c))); x[c] += (y - .45f * x[c]) * cm; } }
            float r[2] = {0, 0};
            if (rOn) {                                                  // zwei gegenläufige Köpfe, weich überblendet
                s.rp += 1; if (s.rp >= s.revN) { s.rp = 0; s.revN = rN; } float q = s.rp + s.revN * .5f; if (q >= s.revN) q -= s.revN; const float u = s.rp / s.revN, w = .5f - .5f * sn(u + .25f), w2 = 1 - w;
                for (int c = 0; c < 2; ++c) { r[c] = w * revb[c].get(2 * s.rp + 2) + w2 * revb[c].get(2 * q + 2); revb[c].put(x[c] * rsnd + sat(r[c]) * S[prfb]); r[c] *= rlev; }
            }
            float e[2] = {0, 0}; const float in = .5f * (x[0] + x[1]) + .35f * (r[0] + r[1]);
            if (eOn) {                                                  // Band mit drei Wiedergabeköpfen
                const float d = e1 + (eb - e1) * t; const float h1 = (hm & 1) ? echo.get(clampf(d, 8, hmax)) : 0, h2 = (hm & 2) ? echo.get(clampf(d * 2, 8, hmax)) : 0, h3 = (hm & 4) ? echo.get(clampf(d * 3, 8, hmax)) : 0; float m = (h1 + h2 + h3) * hn;
                m = op[4].hp(m, ehp); m = op[5].lp(m, elp); const float lo = op[6].lp(m, .02f); m += lo * (S[peba] - .4f) * .3f; echo.put(sat((in * esn * 1.1f + m * efb) * 1.15f) * .95f);
                float sp = 0; if (S[pesp] > .002f) { float z = (m * .8f + in * esn * .6f); for (auto& a : spa) { const float y = a.at(5), q = z - .62f * y; a.put(q); z = y + .62f * q; } const float a = spr[0].get(sr * .0371f), b = spr[1].get(sr * .0433f); spr[0].put(op[7].lp(z + b * .62f, .42f)); spr[1].put(op[8].lp(z - a * .66f, .36f)); sp = S[pesp] * .75f; e[0] = a * sp; e[1] = b * sp; }
                e[0] += hn * (h1 * 1.1f + h2 * .8f + h3 * .55f); e[1] += hn * (h1 * .55f + h2 * .8f + h3 * 1.1f); e[0] = op[9].lp(op[11].hp(e[0], ehp), elp) * elv; e[1] = op[10].lp(op[12].hp(e[1], ehp), elp) * elv; s.me = std::fabs(m) > s.me ? std::fabs(m) : s.me * .9998f;
            } else s.me *= .9998f;
            const float lvl = std::fabs(in); s.env += (lvl - s.env) * (lvl > s.env ? kA : kRl); float d[2] = {0, 0};
            if (tOn) {
                const float yl = dl.get((a0 + (tL - a0) * t) * wt), yr = dr.get((b0 + (tR - b0) * t) * wt); const float iL = (x[0] + r[0] * .5f) * tsn, iR = (x[1] + r[1] * .5f) * tsn; const float fL = pp ? yr : yl, fR = pp ? yl : yr;
                auto loop = [&](float z, int o) { z = op[o].hp(z, thp); z = op[o + 1].lp(z, tlp); return sat(z * tsg) / (1 + (tsg - 1) * .55f); };
                dl.put(loop((pp ? (iL + iR) * .7f : iL) + fL * S[ptfb], 14)); dr.put(loop((pp ? 0.f : iR) + fR * S[ptfb], 16)); const float dk2 = 1 / (1 + S[ptdu] * 14 * s.env); d[0] = yl * tlv * dk2; d[1] = yr * tlv * dk2; s.md = std::fabs(yl) > s.md ? std::fabs(yl) : s.md * .9998f;
            } else s.md *= .9998f;
            float m[2] = {x[0] * dry + r[0] + e[0] + d[0], x[1] * dry + r[1] + e[1] + d[1]};
            if (vOn) {
                float q[2]; for (int c = 0; c < 2; ++c) { pre[c].put(op[18 + c].hp(m[c] + x[c] * (S[pdry] - dry), vlk) * vin); q[c] = pre[c].get(vpd); static const float dd[4] = {.0043f, .0069f, .0113f, .0167f}; for (int j = 0; j < 4; ++j) { auto& l = dif[c][j]; const float y = l.at((int)(dd[j] * sr * (c ? 1.07f : 1.f))), z = q[c] + .65f * y; l.put(z); q[c] = y - .65f * z; } }
                float o[8], sum = 0; for (int j = 0; j < 8; ++j) { s.rx[j] += (fd[j] - s.rx[j]) * .0008f; o[j] = op[20 + j].lp(fdn[j].get(s.rx[j]), vdk) * fg[j]; sum += o[j]; } sum *= .25f;
                if (shm > .001f) { shb.put(sum); s.shp += 1; if (s.shp >= shw) s.shp -= shw; float p2 = s.shp + shw * .5f; if (p2 >= shw) p2 -= shw; const float u = s.shp / shw, w = .5f - .5f * sn(u + .25f); const float y = op[28].lp(w * shb.get(shw - s.shp + 2) + (1 - w) * shb.get(shw - p2 + 2), .35f) * shm * 1.6f; q[0] += y; q[1] += y; }
                for (int j = 0; j < 8; ++j) fdn[j].put(sat((o[j] - sum + q[j & 1] * .5f) * .5f) * 2.f);
                const float a = (o[0] + o[2] - o[4] + o[6]) * vlv, b = (o[1] - o[3] + o[5] + o[7]) * vlv; m[0] += a; m[1] += b; s.mv = std::fabs(a) > s.mv ? std::fabs(a) : s.mv * .9998f;
            } else s.mv *= .9998f;
            if (S[paon] > .002f) { const float q = sn(ph(P[para], i)), a = S[pade] * S[paon], pa_ = S[papa]; m[0] *= 1 - a * (.5f - .5f * q); m[1] *= 1 - a * (.5f - .5f * (q * (1 - 2 * pa_))); }
            if (S[puon] > .002f) { const float q = ph(P[pura], i), c = std::exp(-q * (2.5f + 9 * (1 - S[push]))), a = q < .01f ? q * 100 : 1; const float g = 1 - S[pude] * S[puon] * c * a; m[0] *= g; m[1] *= g; }
            if (lOn) {
                s.lc += lstep; if (s.lc >= 1) { s.lc -= std::floor(s.lc); s.lhL = std::round(m[0] * lb) / lb; s.lhR = std::round(m[1] * lb) / lb; } m[0] += (s.lhL - m[0]) * lm; m[1] += (s.lhR - m[1]) * lm;
                const float lv = std::fabs(m[0]) * 4; s.nenv += ((lv > 1 ? 1 : lv) - s.nenv) * (lv > s.nenv ? .002f : .000012f); if (rng.uni() < 9 * isr * S[plcr]) s.crk = rng.bi() * (.3f + rng.uni()); const float cr = s.crk * .12f * S[plcr]; s.crk *= -.72f; const float h = op[30].hp(rng.bi(), .25f) * .03f * S[plhi]; const float nz = (h + cr) * s.nenv * S[plon]; m[0] += nz; m[1] += nz * .9f + op[31].lp(h, .5f) * .3f * s.nenv;
            }
            for (int c = 0; c < 2; ++c) { float l, b, h; if (hOn) { mf[0][c].run(m[c], hF, hk, l, b, h); mf[1][c].run(h, hF, 1.3f, l, b, m[c]); } if (lpOn) { mf[2][c].run(m[c], lF, hk, l, b, h); mf[3][c].run(l, lF, 1.3f, m[c], b, h); } }
            if (dNow) {
                s.dw = clampf(s.dw + (dKeep ? dst : -dst), 0, 1);
                for (int c = 0; c < 2; ++c) { float l, b, h, y; mf[4][c].run(m[c], dF, dk3, l, b, h); if (dNow == 1) { mf[5][c].run(l, dF, 1.3f, y, b, h); } else if (dNow == 2) { float u; mf[5][c].run(h, dF, 1.3f, l, u, y); } else { float u; mf[5][c].run(b * dk3, dF, 1.6f, l, u, h); y = u * 1.6f * 1.6f; } m[c] += (y - m[c]) * s.dw; }
            }
            const float mid = .5f * (m[0] + m[1]), sd = .5f * (m[0] - m[1]) * S[pwid]; float yl = mid + sd, yr = mid - sd; yl -= op[32].lp(yl, kf * .25f); yr -= op[33].lp(yr, kf * .25f);
            const float a = std::fabs(yl) > std::fabs(yr) ? std::fabs(yl) : std::fabs(yr); s.pk += (a - s.pk) * (a > s.pk ? gA : gR); const float th = .5f - .36f * S[pglu], red = s.pk > th ? std::pow(s.pk / th, -.65f * S[pglu]) : 1.f, mk = (1 + .7f * S[pglu]) * red * vol; yl *= mk; yr *= mk;
            auto lim = [](float z) { const float b = std::fabs(z); if (b < .7f) return z; const float y = .7f + .28f * (float)std::tanh((b - .7f) / .28f); return z < 0 ? -y : y; }; yl = lim(yl); yr = lim(yr); if (!(yl == yl) || !(yr == yr)) { yl = yr = 0; bad = true; }
            oL[i] = yl; oR[i] = yr; if (std::fabs(yl) > pkL) pkL = std::fabs(yl); if (std::fabs(yr) > pkR) pkR = std::fabs(yr); if (lvl > s.mi) s.mi = lvl; else s.mi *= .9994f;
        }
        if (!dKeep && s.dw <= 0) { s.dm = dty; for (int c = 0; c < 2; ++c) mf[4][c] = mf[5][c] = Svf(); }
        if (bad) { bad = false; reset(); }
        meter[0] = pkL > meter[0] ? pkL : meter[0] * .985f; meter[1] = pkR > meter[1] ? pkR : meter[1] * .985f; meter[3] = s.mi; meter[4] = s.me; meter[5] = s.md; meter[6] = s.mv; meter[7] = eT * isr; meter[8] = (float)hm; meter[9] = thrE; meter[10] = (float)beat; meter[11] = P[pson] > .5f && !waitHost ? (float)(lastK % 4194304) : -1.f;
        meter[12] = P[pbpm]; meter[13] = waitHost && P[pson] > .5f ? 1.f : 0.f; meter[15] = (float)trans; if (P[pson] < .5f || waitHost) meter[2] = -1;
    }
    bool bad = false;
};
} // namespace dub
