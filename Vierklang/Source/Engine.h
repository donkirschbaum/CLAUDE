// VIERKLANG – Stimmen, Modulation, Arpeggiator, Sequencer (ohne JUCE)
#pragma once
#include "Multi.h"
#include "Params.h"
#include <array>
#include <atomic>

namespace vk {

template <class T> struct At {                                // kopierbares Atomic (UI <-> Audio)
    std::atomic<T> a { T() };
    At() = default; At(T v) : a(v) {} At(const At& o) : a(o.a.load(std::memory_order_relaxed)) {}
    At& operator=(const At& o) { a.store(o.a.load(std::memory_order_relaxed), std::memory_order_relaxed); return *this; }
    At& operator=(T v) { a.store(v, std::memory_order_relaxed); return *this; }
    operator T() const { return a.load(std::memory_order_relaxed); }
};

constexpr int STEPS = 16, POLY = 8, LANES = 4, TIE = 100;
struct Seq {
    At<uint8_t> on[STEPS];                                    // Step aktiv
    At<uint8_t> note[STEPS][POLY], vel[STEPS][POLY], gate[STEPS][POLY];   // vel 0 = leer, gate 0..100 % (100 = gebunden)
    At<int> lane[LANES]; At<uint8_t> laneSmooth[LANES]; At<float> lval[LANES][STEPS];
    Seq() { clear(); }
    void clear() {
        for (int s = 0; s < STEPS; ++s) { on[s] = 1; clearStep(s); }
        for (int l = 0; l < LANES; ++l) { lane[l] = -1; laneSmooth[l] = 1; for (auto& v : lval[l]) v = 0.5f; }
    }
    void clearStep(int s) { for (int i = 0; i < POLY; ++i) { note[s][i] = 60; vel[s][i] = 0; gate[s][i] = 75; } }
    bool add(int s, int n, int v, int g = 75) {
        for (int i = 0; i < POLY; ++i) if (vel[s][i] && note[s][i] == n) return true;
        for (int i = 0; i < POLY; ++i) if (!vel[s][i]) { note[s][i] = (uint8_t)n; vel[s][i] = (uint8_t)v; gate[s][i] = (uint8_t)g; return true; }
        return false;
    }
    bool empty(int s) const { for (int i = 0; i < POLY; ++i) if (vel[s][i]) return false; return true; }
};

static const float kBars[16] = {4,2,1,0.75f,0.5f,0.375f,1/3.f,0.25f,0.1875f,1/6.f,0.125f,1/12.f,0.0625f,1/24.f,0.03125f,1/48.f};
static const float kDelayBeats[12] = {0.125f,1/6.f,0.25f,1/3.f,0.375f,0.5f,2/3.f,0.75f,1,1.5f,2,3};
static const char* const kChordNames[14] = {"5","sus2","m","maj","sus4","m7","7","7sus4","maj7","aug","dim","m7b5","mMaj7","maj7b5"};
static const int kChords[14][4] = {{0,7,-1,-1},{0,2,7,-1},{0,3,7,-1},{0,4,7,-1},{0,5,7,-1},{0,3,7,10},{0,4,7,10},{0,5,7,10},{0,4,7,11},{0,4,8,-1},{0,3,6,-1},{0,3,6,10},{0,3,7,11},{0,4,6,11}};
static const char* const kArpNames[13] = {"Played 1","Played 2","Up 1","Up 2","Down 1","Down 2","Up/Down 1","Up/Down 2","Chord 1","Chord 2","Random 1","Random 2","Random 3"};

struct Transport { bool playing = false; double ppq = 0; double bpm = 0; };     // bpm 0 = kein Host-Tempo

struct Voice {
    bool gate = false; int note = -1, slot = 0; float vel = 0, target = 60, cur = 60, det = 0, gain = 1; uint32_t age = 0;
    Adsr amp, eg; Vco o1, o2; Multi mu; Filter f; Decim dec; Rng rng;
    float lph = 0; bool ldone = false; float d1 = 0, d2 = 0, dc = 0, walk = 0;
    float dt1 = 0, dt2 = 0, dt3 = 0, g = 0.1f, s1 = 0, s2 = 0, ms = 0;          // interpolierte Steuerwerte
    bool snap = true;
    bool active() const { return amp.st != Adsr::Idle; }
};

class Engine {
public:
    float p[NUM_PARAMS];                                                         // Reglerwerte (vom Prozessor gesetzt)
    float e[NUM_PARAMS];                                                         // wirksame Werte nach Motion/Modrad/Glättung
    Seq seq;
    std::atomic<bool> restart { false }, audition { false };                       // audition: im Host-Takt auch bei stehender DAW spielen
                                              // Sequencer von vorn
    std::atomic<int> uiStep { -1 }, uiVoices { 0 }, recStep { -1 };
    static constexpr int SCOPE = 1024;
    std::atomic<float> scope[4][SCOPE]; std::atomic<int> scopePos { 0 };

    Engine() { for (int i = 0; i < NUM_PARAMS; ++i) p[i] = e[i] = defs()[i].def; for (auto& a : scope) for (auto& b : a) b = 0; prepare(48000); }

    void prepare(double rate) {
        sr = (float)rate; osr = sr * 2;
        uint32_t k = 1;
        for (auto& v : vo) { v = Voice(); v.rng.s = 977u * k + 31u; v.mu.init(osr, k); v.d1 = v.rng.bi(); v.d2 = v.rng.bi(); v.dc = v.rng.bi(); ++k; }
        mf.init(sr); df.init(sr); rf.init(sr); nHeld = nSeq = nLatch = recKeys = 0; ctl = 0; pos = 0; lastStep = -1; arpRun = seqWas = sustain = false; glideFrom = -1; uiStep = -1;
        for (int i = 0; i < NUM_PARAMS; ++i) e[i] = p[i];
        lastVM = ic(pVMode); scEvery = std::max(1, (int)(sr / 24000.f + 0.5f));
    }
    void reset() { allOff(); for (auto& v : vo) { v.amp = v.eg = Adsr(); v.gate = false; } mf.clear(); df.clear(); rf.clear(); }

    // ---- Spielen
    void noteOn(int n, float vel) {
        if (n < 0 || n > 127) return;
        const int rs = recStep.load();
        if (rs >= 0) {
            if (recKeys == 0) seq.clearStep(rs);
            seq.add(rs, n, std::max(1, (int)(vel * 127.f))); ++recKeys; start(n, vel); return;
        }
        if (nHeld == 0 && e[pLatch] > 0.5f) { for (int i = 0; i < nLatch; ++i) latch[i] = -1; nLatch = 0; }
        addHeld(n, vel);
        if (keySeq()) { if (nHeld == 1) { pos = 0; lastStep = -1; } return; }
        if (arpOn()) { if (!arpRun) { arpRun = true; arpPos = 0; arpLast = -1; arpIdx = 0; arpDir = 1; } return; }
        start(n, vel);
    }
    void noteOff(int n) {
        if (recStep.load() >= 0) {
            release(n); if (recKeys > 0 && --recKeys == 0) recStep = (recStep.load() + 1) % std::max(1, (int)(p[pSLen] + 0.5f)); return;
        }
        if (sustain) { susp[n & 127] = true; return; }
        doOff(n);
    }
    void setSustain(bool b) { sustain = b; if (!b) for (int i = 0; i < 128; ++i) if (susp[i]) { susp[i] = false; doOff(i); } }
    void setBend(float b) { bend = b; }
    void setWheel(float w) { wheel = w; }
    void allOff() {
        nHeld = nLatch = nSeq = 0; arpRun = false; recKeys = 0; sustain = false;
        for (auto& s : susp) s = false;
        for (auto& v : vo) { v.gate = false; v.amp.off(); v.eg.off(); }
    }
    int activeVoices() const { int c = 0; for (auto& v : vo) c += v.active(); return c; }

    void process(float* L, float* R, int n, Transport tp) {
        for (int i = 0; i < n; ++i) {
            if (ctl == 0) { control(tp); if (tp.playing) tp.ppq += (double)CT / sr * tp.bpm / 60.0; ctl = CT; }
            --ctl;
            float mix = 0; const float fr = 1.f / (float)(ctl + 1);
            const bool sc = (++scDiv >= scEvery); int sp = 0;
            if (sc) { scDiv = 0; sp = (scopePos.load(std::memory_order_relaxed) + 1) % SCOPE; }
            for (int v = 0; v < 8; ++v) {
                const float y = vo[v].active() ? voice(vo[v], fr, tgt[v]) : 0.f;
                mix += y;
                if (sc) { if (v < 4) scope[v][sp].store(y, std::memory_order_relaxed); else if (y != 0) scope[v - 4][sp].store(scope[v - 4][sp].load(std::memory_order_relaxed) + y, std::memory_order_relaxed); }
            }
            if (sc) scopePos.store(sp, std::memory_order_release);
            mix = dcb.hp(mix, 0.0012f);
            const float lv = e[pLevel]; float l = softclip(mix * lv * lv * 4.f), r = l;
           #ifdef __EMSCRIPTEN__
            { const float dn = (ctl & 1) ? 1e-18f : -1e-18f; l += dn; r += dn; }      // WebAssembly kennt kein Flush-to-Zero
           #endif
            if (e[pMFOn] > 0.5f) mf.tick(l, r, ic(pMFType), ic(pMFSub), e[pMFRate], e[pMFDepth]);
            if (e[pDOn] > 0.5f) df.tick(l, r, ic(pDType), dSec, e[pDDepth], clampf(e[pDMix] + fxAdd, 0, 1));
            if (e[pROn] > 0.5f) rf.tick(l, r, ic(pRType), e[pRTime], e[pRDepth], clampf(e[pRMix] + fxAdd, 0, 1));
            if (ctl % 16 == 0) gain = std::pow(10.f, e[pGain] / 20.f); L[i] = limit(l * gain); R[i] = limit(r * gain);
        }
    }

private:
    static constexpr int CT = 16;                                                // Steuerraster in Samples
    struct Tgt { float dt1, dt2, dt3, g, s1, s2, ms, cA, cD, cR, sus, amp, xm; } tgt[8] {};
    float sr = 48000, osr = 96000; Voice vo[8]; ModFx mf; DelayFx df; Reverb rf; OnePole dcb;
    int ctl = 0, scDiv = 0, scEvery = 2; uint32_t ageCnt = 0; float bend = 0, wheel = 0, glph = 0, dSec = 0.3f, fxAdd = 0; bool gdone = false;
    int held[32] {}; float hvel[32] {}; int nHeld = 0; int latch[32] {}; float lvel[32] {}; int nLatch = 0;
    bool susp[128] {}, sustain = false; int recKeys = 0, lastVM = 0; Rng rng;
    struct SN { int note; double left; bool tie; } sn[32] {}; int nSeq = 0;
    double pos = 0; int lastStep = -1; bool seqWas = false; int seqTr = 0;
    double arpPos = 0; long long arpLast = -1; int arpIdx = 0, arpDir = 1; bool arpRun = false, wasPlaying = false;

    int ic(P i) const { return (int)(e[i] + 0.5f); }
    int nv() const { return e[pVoices] > 0.5f ? 8 : 4; }
    bool arpOn() const { return ic(pVMode) == 3; }
    bool keySeq() const { return (int)(p[pSMode] + 0.5f) == 2 && p[pSRun] > 0.5f; }

    float gain = 1;
    static float limit(float x) { const float a = std::fabs(x); if (a < 0.85f) return x; return std::copysign(0.85f + 0.14f * std::tanh((a - 0.85f) / 0.14f), x); }      // weiche Grenze unter 0 dBFS
    void addHeld(int n, float v) {
        for (int i = 0; i < nHeld; ++i) if (held[i] == n) { hvel[i] = v; return; }
        if (nHeld < 32) { held[nHeld] = n; hvel[nHeld++] = v; }
        if (e[pLatch] > 0.5f && nLatch < 32) { latch[nLatch] = n; lvel[nLatch++] = v; }
    }
    void doOff(int n) {
        bool last = nHeld > 0 && held[nHeld - 1] == n;
        for (int i = 0; i < nHeld; ++i) if (held[i] == n) { for (int j = i; j + 1 < nHeld; ++j) { held[j] = held[j + 1]; hvel[j] = hvel[j + 1]; } --nHeld; break; }
        if (keySeq() || arpOn()) { if (nHeld == 0 && e[pLatch] < 0.5f) arpRun = false; return; }
        const int m = ic(pVMode);
        if ((m == 1 || m == 2) && nHeld > 0) { if (last) start(held[nHeld - 1], hvel[nHeld - 1], true); return; }  // mono: zurück zur vorigen Taste
        release(n);
    }

    Voice& alloc(int n) {
        const int N = nv(); Voice* best = nullptr;
        for (int i = 0; i < N; ++i) if (!vo[i].active() && (!best || vo[i].age < best->age)) best = &vo[i];
        if (best) return *best;
        for (int i = 0; i < N; ++i) if (!vo[i].gate && (!best || vo[i].age < best->age)) best = &vo[i];
        if (best) return *best;
        for (int i = 0; i < N; ++i) if (!best || vo[i].age < best->age) best = &vo[i];
        (void)n; return *best;
    }
    void fire(Voice& v, int n, float pitch, float vel, float det, float gain, bool legato) {
        const bool fresh = !v.active();
        v.note = n; v.vel = vel; v.target = pitch; v.det = det; v.gain = gain; v.age = ++ageCnt;
        if (fresh || (e[pGlide] < 0.001f)) v.cur = pitch;
        if (glideFrom >= 0 && e[pGlide] >= 0.001f && fresh) v.cur = glideFrom + (pitch - (float)snapNote(n, p));
        if (fresh) { v.snap = true; v.f = Filter(); }
        if (!(legato && v.gate)) {
            if (fresh) v.amp.v = 0; v.eg.v = 0; v.eg.st = Adsr::Idle;
            v.amp.st = Adsr::A; v.eg.st = Adsr::A; v.mu.trigger(osr, 440.f * semis(pitch - 69), fresh);
            if (e[pLKey] > 0.5f || ic(pLMode) == 0) { v.lph = 0; v.ldone = false; if (e[pLVoice] < 0.5f) { glph = 0; gdone = false; } }
        }
        v.gate = true;
    }
    float glideFrom = -1;
    void start(int n, float vel, bool back = false) {
        const float qn = (float)snapNote(n, p); const int m = ic(pVMode), N = nv(); const float d = e[pVDepth]; const bool leg = back || (e[pLegato] > 0.5f && nHeld > 1);
        if (m == 1) { for (int i = 0; i < N; ++i) { const float x = N > 1 ? 2.f * (float)i / (float)(N - 1) - 1.f : 0; fire(vo[i], n, qn, vel, x * d * 0.5f, 1.3f / std::sqrt((float)N), leg); } }
        else if (m == 2) {
            const int* c = kChords[std::min(13, (int)(d * 13.999f))];
            for (int i = 0; i < 4; ++i) { if (c[i] < 0) { vo[i].gate = false; vo[i].amp.off(); vo[i].eg.off(); } else fire(vo[i], n, (float)snapNote(n + c[i], p), vel, 0, 0.75f, leg); }
        } else {
            for (int i = 0; i < N; ++i) if (vo[i].gate && vo[i].note == n) { vo[i].gate = false; vo[i].amp.off(); }
            const bool duo = m == 0 && d >= 0.25f; const float x = (d - 0.25f) / 0.75f;
            fire(alloc(n), n, qn, vel, duo ? -x * 0.25f : 0, duo ? 0.75f : 1.f, false);
            if (duo) fire(alloc(n), n, qn, vel, x * 0.25f, 0.75f, false);
        }
        glideFrom = qn;
    }
    void release(int n) { for (auto& v : vo) if (v.gate && v.note == n) { v.gate = false; v.amp.off(); v.eg.off(); } }

    // ---- Sequencer / Arp
    void seqNotes(int s, double stepSamples) {
        const double gf = p[pSGate] <= 0.5f ? 0.1 + 1.8 * p[pSGate] : 2.0 * p[pSGate];            // Notenlänge 10..200 %
        if (!seq.on[s]) { for (int i = 0; i < nSeq; ++i) if (sn[i].tie) sn[i].left = 0; return; }
        bool cont[POLY] {};
        for (int i = 0; i < nSeq; ++i) if (sn[i].tie) {
            bool c = false;
            for (int k = 0; k < POLY; ++k) if (seq.vel[s][k] && seq.note[s][k] + seqTr == sn[i].note) { cont[k] = c = true; const int g = seq.gate[s][k]; sn[i].tie = g >= TIE; sn[i].left = g >= TIE ? 1e12 : stepSamples * g * 0.01 * gf; }
            if (!c) sn[i].left = 0;
        }
        for (int i = 0; i < nSeq;) if (sn[i].left <= 0) { release(sn[i].note); sn[i] = sn[--nSeq]; } else ++i;
        for (int k = 0; k < POLY; ++k) {
            const int v = seq.vel[s][k]; if (!v || cont[k]) continue;
            const int n = std::min(127, std::max(0, (int)seq.note[s][k] + seqTr)), g = seq.gate[s][k];
            for (int i = 0; i < nSeq;) if (sn[i].note == n) sn[i] = sn[--nSeq]; else ++i;
            start(n, (float)v / 127.f);
            if (nSeq < 32) sn[nSeq++] = { n, g >= TIE ? 1e12 : std::max(32.0, stepSamples * g * 0.01 * gf), g >= TIE };
        }
    }
    void stopSeqNotes() { for (int i = 0; i < nSeq; ++i) release(sn[i].note); nSeq = 0; }

    void clocks(const Transport& tp, double bpm) {
        for (int i = 0; i < nSeq;) { sn[i].left -= CT; if (sn[i].left <= 0) { release(sn[i].note); sn[i] = sn[--nSeq]; } else ++i; }
        const int sm = p[pSRun] > 0.5f ? (int)(p[pSMode] + 0.5f) + 1 : 0; const double beats = CT / (double)sr * bpm / 60.0;
        if (recStep.load() < 0 && recKeys) recKeys = 0;
        const bool latched = p[pLatch] > 0.5f && nLatch > 0;
        if (tp.playing || sm != 1) audition = false;
        const bool run = recStep.load() < 0 && (sm == 1 ? tp.playing || audition.load() : sm == 2 ? true : sm == 3 ? (nHeld > 0 || latched) : false);
        float lanePos = -1;
        if (restart.exchange(false)) { pos = 0; lastStep = -1; if (!run) uiStep.store(-1); }
        if (run) {
            static const double sl[10] = {0.125,1/6.0,0.25,1/3.0,0.375,0.5,0.75,1,2,4}; const double len = sl[std::min(9, std::max(0, (int)(p[pSRes] + 0.5f)))]; const int N = std::max(1, (int)(p[pSLen] + 0.5f));
            if (!seqWas) { pos = sm == 3 ? 0 : std::floor(pos / len + 1e-6) * len; lastStep = -1; }          // Pause hält die Position
            double x = (sm == 1 && tp.playing ? tp.ppq : pos) / len; if (x < 0) x = x - N * std::floor(x / N);
            const double pair = std::floor(x / 2) * 2, in = x - pair, sw = 1.0 + 0.5 * p[pSSwing];       // Swing verschiebt jeden zweiten Step
            const long long abs = (long long)pair + (in + 1e-6 >= sw ? 1 : 0);
            const double frac = in + 1e-6 >= sw ? (in - sw) / (2 - sw) : in / sw; const int s = (int)(abs % N);
            if (sm == 3) seqTr = (nHeld > 0 ? held[nHeld - 1] : latch[nLatch - 1]) - 60; else seqTr = 0;
            if (s != lastStep || (N == 1 && frac < lastFrac)) { lastStep = s; seqNotes(s, len * 60.0 / bpm * sr); }
            lastFrac = frac; lanePos = (float)s + (float)frac; uiStep.store(s, std::memory_order_relaxed);
            pos += beats;
            for (int l = 0; l < LANES; ++l) {
                const int t = seq.lane[l]; if (t < 0 || t >= NUM_PARAMS) continue;
                const int a = (int)lanePos % N, b = (a + 1) % N; float v = seq.lval[l][a];
                if (seq.laneSmooth[l]) v = lerp(v, seq.lval[l][b], (float)frac);
                const Def& df_ = defs()[t]; motion[t] = df_.lo + v * (df_.hi - df_.lo); hasMotion[t] = true;
            }
        } else if (seqWas) { stopSeqNotes(); lastStep = -1; if (sm != 0) uiStep.store(-1); }
        seqWas = run;

        if (arpOn() && sm != 3) {
            const bool lt = p[pLatch] > 0.5f; int* src = lt ? latch : held; float* sv = lt ? lvel : hvel; const int cnt = lt ? nLatch : nHeld;
            if (cnt > 0 && arpRun) {
                static const double ad[8] = {1,2/3.0,0.5,1/3.0,0.25,1/6.0,0.125,1/12.0}; const double len = ad[ic(pArpRate)];
                const double x = tp.playing ? tp.ppq : arpPos; const long long k = (long long)std::floor(x / len + 1e-6);
                if (k != arpLast) { arpLast = k; arpStep(src, sv, cnt, len * 60.0 / bpm * sr * clampf(0.05f + 0.95f * e[pArpGate], 0.05f, 0.98f)); }
                arpPos += beats;
            } else if (cnt == 0) arpRun = false;
        }
    }
    double lastFrac = 0; float motion[NUM_PARAMS] {}; bool hasMotion[NUM_PARAMS] {};

    void arpStep(int* src, float* sv, int cnt, double gate) {
        const int ty = std::min(12, (int)(e[pVDepth] * 12.999f)); int n[32]; float v[32];
        for (int i = 0; i < cnt; ++i) { n[i] = src[i]; v[i] = sv[i]; }
        if (ty >= 2) for (int i = 1; i < cnt; ++i) for (int j = i; j > 0 && n[j] < n[j - 1]; --j) { std::swap(n[j], n[j - 1]); std::swap(v[j], v[j - 1]); }
        auto play = [&](int note, float vel) {
            note = std::min(127, std::max(0, note));
            for (int i = 0; i < nSeq;) if (sn[i].note == note) { release(note); sn[i] = sn[--nSeq]; } else ++i;
            start(note, vel); if (nSeq < 32) sn[nSeq++] = { note, gate, false };
        };
        const bool two = ty == 1 || ty == 3 || ty == 5 || ty == 7 || ty == 9; const int tot = cnt * (two ? 2 : 1);
        if (ty == 8 || ty == 9) { const int o = ty == 9 ? 12 * (arpIdx & 1) : 0; ++arpIdx; for (int i = 0; i < std::min(cnt, 4); ++i) play(n[i] + o, v[i]); return; }
        if (ty >= 10) {
            const int c = ty == 12 ? 1 + (int)(rng.u() % 2u) : 1;
            for (int q = 0; q < c; ++q) { const int i = (int)(rng.u() % (unsigned)cnt); play(n[i] + (ty >= 11 ? 12 * (int)(rng.u() % 3u) : 0), v[i]); }
            return;
        }
        int i = arpIdx % tot;
        if (ty == 4 || ty == 5) i = tot - 1 - i;
        if (ty == 6 || ty == 7) { const int per = std::max(1, 2 * tot - 2); const int j = arpIdx % per; i = j < tot ? j : per - j; }
        ++arpIdx; play(n[i % cnt] + 12 * (i / cnt), v[i % cnt]);
    }

    // ---- Steuerraster
    float lfo(float& ph, bool& done, float inc) {
        const int w = ic(pLWave); const bool one = ic(pLMode) == 0; float y;
        if (one) {
            if (done) return 0;
            ph += inc * 2.f; if (ph >= 1) { done = true; return 0; }
            return w == 0 ? 1.f : w == 1 ? 1.f - std::fabs(2 * ph - 1) : 1.f - ph;
        }
        y = w == 0 ? (ph < 0.5f ? 1.f : -1.f) : w == 1 ? (ph < 0.25f ? 4 * ph : ph < 0.75f ? 2 - 4 * ph : 4 * ph - 4) : 1 - 2 * ph;
        ph += inc; if (ph >= 1) ph -= std::floor(ph);
        return y;
    }
    void control(const Transport& tp) {
        for (auto& h : hasMotion) h = false;
        const double bpm = ((p[pSMode] > 0.5f && p[pSRun] > 0.5f) || tp.bpm <= 0) ? p[pBpm] : tp.bpm;
        clocks(tp, bpm);
        const float sm = 1.f - std::exp(-(float)CT / (0.006f * sr));
        for (int i = 0; i < NUM_PARAMS; ++i) {
            const float t = hasMotion[i] ? motion[i] : p[i];
            if (defs()[i].kind == Choice || defs()[i].kind == IntK) e[i] = t; else e[i] += sm * (t - e[i]);
        }
        if (ic(pVMode) != lastVM) { lastVM = ic(pVMode); for (auto& v : vo) { v.gate = false; v.amp.off(); v.eg.off(); } nSeq = 0; arpRun = arpOn() && nHeld > 0; arpLast = -1; }
        if (nv() == 4) for (int i = 4; i < 8; ++i) if (vo[i].gate) { vo[i].gate = false; vo[i].amp.off(); }

        const float w = wheel * e[pWAmt]; const int wt = ic(pWTgt); fxAdd = wt == 5 ? w : 0;
        dSec = e[pDSync] > 0.5f ? (float)(60.0 / bpm) * kDelayBeats[std::min(11, (int)(e[pDTime] * 11.999f))] : 0.002f * std::pow(700.f, e[pDTime]);
        const float hz = ic(pLMode) == 2 ? (float)(bpm / 240.0) / kBars[std::min(15, (int)(e[pLRate] * 15.999f))] : 0.05f * std::pow(600.f, e[pLRate]);
        const float inc = hz * (float)CT / sr; const bool perV = e[pLVoice] > 0.5f; const float gl = lfo(glph, gdone, inc);
        const float egA = Adsr::coef(envTime(e[pEA], 6.f), sr / CT), egD = Adsr::coef(envTime(e[pED], 14.f) * 0.35f, sr / CT);
        const float cA = Adsr::coef(envTime(e[pAA], 8.f) * 0.7f, sr), cD = Adsr::coef(envTime(e[pAD], 16.f) * 0.35f, sr), cR = Adsr::coef(envTime(e[pAR], 16.f) * 0.3f, sr);
        const float glc = e[pGlide] < 0.001f ? 1.f : 1.f - std::exp(-(float)CT / (sr * 0.4f * e[pGlide] * e[pGlide] + 1.f));
        const float base = (float)ic(pOct) * 12.f + e[pMTune] + e[pTrans] + e[pTune] * 0.01f + bend * e[pBend];
        const float li = clampf(e[pLInt] + (wt == 1 ? w : 0), -1.f, 1.f), ei = e[pEInt]; const int lt = ic(pLTgt), lo = ic(pLOsc), et = ic(pETgt);
        static const float of[4] = {-12,0,12,24}; int act = 0;
        for (int i = 0; i < 8; ++i) {
            Voice& v = vo[i]; if (!v.active()) continue; ++act;
            const float L = perV ? lfo(v.lph, v.ldone, inc) : gl;
            const float E = v.eg.tick(egA, egD, 0.f, egD);
            v.cur += glc * (v.target - v.cur);
            const float dr = e[pDrift]; v.walk += 0.002f * (v.rng.bi() - v.walk * 0.02f);
            const float pt = v.cur + base + v.det;
            const float lp = lt == 2 ? L * li * std::fabs(li) * 24.f : 0, ls = lt == 1 ? L * li * 0.5f : 0;
            const float ep = ei * std::fabs(ei) * 48.f * E;
            const float p1 = pt + of[ic(pV1Oct)] + e[pV1Pitch] * 0.01f + (lo <= 1 ? lp : 0) + (et == 2 ? ep : 0) + dr * (0.06f * v.d1 + 0.3f * v.walk);
            const float p2 = pt + of[ic(pV2Oct)] + e[pV2Pitch] * 0.01f + (lo <= 2 ? lp : 0) + (et >= 1 ? ep : 0) + dr * (0.06f * v.d2 - 0.3f * v.walk);
            const float p3 = pt + of[ic(pMOct)] + (lo == 0 || lo == 3 ? lp : 0) + (et == 2 ? ep : 0);
            Tgt& t = tgt[i]; const float k = 440.f / osr;
            t.dt1 = k * semis(p1 - 69); t.dt2 = k * semis(p2 - 69); t.dt3 = k * semis(p3 - 69);
            const float ws = wt == 2 ? w : 0;
            t.s1 = clampf(e[pV1Shape] + (lo <= 1 ? ls : 0) + ws, 0, 1); t.s2 = clampf(e[pV2Shape] + (lo <= 2 ? ls : 0) + ws, 0, 1);
            t.ms = clampf(e[pMShape] + (lo == 0 || lo == 3 ? ls : 0) + (wt == 4 ? w : 0), 0, 1);
            const float oct = 10.2f * e[pCut] + (pt - 60) / 12.f * 0.5f * (float)ic(pKtrk) + (lt == 0 ? L * li * 5.f : 0) + (et == 0 ? ei * 9.f * E : 0)
                            + e[pCVel] * (v.vel - 0.35f) * 5.f + (wt == 0 ? w * 6.f : 0) + dr * (0.08f * v.dc + 0.4f * v.walk);
            const float fc = 16.f * std::exp2(clampf(oct, -1.f, 10.3f));
            t.g = std::tan(PI * std::min(fc / osr, 0.24f));
            t.cA = cA; t.cD = cD; t.cR = cR; t.sus = e[pAS]; t.amp = v.gain * (1.f - e[pAVel] * (1.f - v.vel)) * 0.5f;
            const float x = clampf(e[pXmod] + (wt == 3 ? w : 0), 0, 1); t.xm = x * x * 5.f;
            if (v.snap) { v.snap = false; v.dt1 = t.dt1; v.dt2 = t.dt2; v.dt3 = t.dt3; v.g = t.g; v.s1 = t.s1; v.s2 = t.s2; v.ms = t.ms; }
        }
        uiVoices.store(act, std::memory_order_relaxed);
    }

    float voice(Voice& v, float fr, const Tgt& t) {
        v.dt1 += (t.dt1 - v.dt1) * fr; v.dt2 += (t.dt2 - v.dt2) * fr; v.dt3 += (t.dt3 - v.dt3) * fr; v.g += (t.g - v.g) * fr;
        v.s1 += (t.s1 - v.s1) * fr; v.s2 += (t.s2 - v.s2) * fr; v.ms += (t.ms - v.ms) * fr;
        const int ft = ic(pFType), w1 = ic(pV1Wave), w2 = ic(pV2Wave), mt = ic(pMType); const bool sync = e[pSync] > 0.5f, ring = e[pRing] > 0.5f, post = e[pMRoute] > 0.5f;
        const float m1 = e[pMix1], m2 = e[pMix2], m3 = e[pMix3], dv = 0.5f * (float)ic(pDrive), res = e[pRes]; const bool mOn = m3 > 0.0005f;
        for (int k = 0; k < 2; ++k) {
            const float a = v.o1.tick(w1, v.dt1, v.s1);
            float d2 = v.dt2; if (t.xm > 0.0005f) d2 *= std::exp2(a * t.xm);
            float b = v.o2.tick(w2, d2, v.s2, sync && v.o1.wrapFrac >= 0 ? clampf(v.o1.wrapFrac, 0.f, 0.999f) : -1.f);
            if (ring) b *= a;
            float m = 0;
            if (mOn) m = m3 * (mt == 0 ? v.mu.noise(ic(pMNoise), v.ms, v.dt3 * osr, osr) : mt == 1 ? v.mu.fm(ic(pMVpm), v.ms, e[pMShift], v.dt3, osr) : v.mu.wave(ic(pMWave), v.ms, e[pMShift], v.dt3, osr));
            const float x = a * m1 + b * m2 + (post ? 0.f : m);
            v.dec.push(v.f.tick(x * 0.7f, v.g, res, dv, ft) + (post ? m * 0.7f : 0.f));
        }
        return v.dec.out() * v.amp.tick(t.cA, t.cD, t.sus, t.cR) * t.amp;
    }
};

} // namespace vk
