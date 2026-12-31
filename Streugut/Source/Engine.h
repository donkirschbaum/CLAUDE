#pragma once
// STREUGUT Klangkern: polyphone Granularsynthese, ohne JUCE und ohne Speicheranforderung im Audiothread.
#include "Params.h"
#include <vector>
#include <array>
#include <cstdint>
#include <memory>

namespace sg {

static constexpr float kPi = 3.14159265358979f;
static constexpr double kDivBeats[] = { 16, 8, 4, 2, 4. / 3, 1.5, 1, 2. / 3, .75, .5, 1. / 3, .375, .25, 1. / 6, .125, 1. / 12, .0625 };
// Bit n = Halbton n gehoert zur Tonleiter
static constexpr uint16_t scaleBits (std::initializer_list<int> l) { uint16_t b = 0; for (int i : l) b = (uint16_t) (b | 1 << i); return b; }
static constexpr uint16_t kScales[] = {
    scaleBits ({ 0,2,4,5,7,9,11 }), scaleBits ({ 0,2,3,5,7,8,10 }), scaleBits ({ 0,2,3,5,7,9,10 }), scaleBits ({ 0,1,3,5,7,8,10 }),
    scaleBits ({ 0,2,4,6,7,9,11 }), scaleBits ({ 0,2,4,5,7,9,10 }), scaleBits ({ 0,1,3,5,6,8,10 }), scaleBits ({ 0,2,3,5,7,8,11 }),
    scaleBits ({ 0,2,3,5,7,9,11 }), scaleBits ({ 0,2,4,7,9 }), scaleBits ({ 0,3,5,7,10 }), scaleBits ({ 0,3,5,6,7,10 }),
    scaleBits ({ 0,2,4,6,8,10 }), scaleBits ({ 0,2,3,5,6,8,9,11 }), scaleBits ({ 0,2,3,6,7,8,11 }), scaleBits ({ 0,1,4,5,7,8,10 }),
    scaleBits ({ 0,2,3,7,8 }), scaleBits ({ 0,1,5,7,10 }), scaleBits ({ 0,1,4,5,7,8,11 }), scaleBits ({ 0,7 }) };

inline int quantize (int note, int root, int scale)     // naechster Ton der Leiter, bei Gleichstand der tiefere
{
    const uint16_t s = kScales[scale];
    for (int d = 0; d < 12; ++d)
        for (int c : { note - d, note + d })
            if (s >> (((c - root) % 12 + 12) % 12) & 1) return c;
    return note;
}

struct Rng { uint32_t s = 0x9E3779B9; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float uni() { return (float) (next() >> 8) * (1.f / 16777216.f); } float bi() { return uni() * 2 - 1; } };

struct Sample { std::vector<float> data; int len = 0; float rate = 44100;   // data hat Randwerte fuer die Interpolation
    void set (const float* d, int n, float sr)
    {
        len = std::max (n, 64); rate = sr; data.assign ((size_t) len + 4, 0.f);
        for (int i = 0; i < n; ++i) data[(size_t) i + 1] = std::isfinite (d[i]) ? d[i] : 0;
        data[0] = data[(size_t) len]; for (int i = 0; i < 3; ++i) data[(size_t) (len + 1 + i)] = data[(size_t) (1 + i)];
    } };

struct Grain { double pos; float inc, gl, gr, ph, dph, up, dn; int delay; };

struct Env
{
    enum { Idle, Att, Dec, Rel } st = Idle; float v = 0;
    void on() { st = Att; } void off() { if (st != Idle) st = Rel; }
    float step (float a, float d, float s, float r, float ms)   // ms = Zeit seit dem letzten Aufruf
    {
        switch (st)
        {
            case Att: v += ms / a; if (v >= 1) { v = 1; st = Dec; } break;
            case Dec: v = s + (v - s) * std::exp (-ms * 3 / d); if (s < .001f && v < 2e-4f) { v = 0; st = Idle; } break;
            case Rel: v *= std::exp (-ms * 4 / r); if (v < 1e-4f) { v = 0; st = Idle; } break;
            default: break;
        }
        return v;
    }
};

struct Svf { float a = 0, b = 0; };

struct Voice
{
    static constexpr int kGrains = 128;
    bool active = false, fast = false; int key = -1; float vel = 1, pitch = 60; uint32_t age = 0; bool arpNote = false; int gate = 0;
    Env e1, e2; double scan = 0, next = 0; long long lastDiv = -1; float gain = 0, cut = 0, subPh = 0; int n = 0; bool fresh = false;
    std::array<Grain, kGrains> g; Svf f[2][2];
};

class Engine
{
public:
    static constexpr int kVoices = 16, kSlots = 20, kChunk = 32, kDots = 96;
    int maxGrains = 1024;
    struct Dot { float pos, amp, pan, pitch; };
    struct View { int dots = 0, voices = 0, grains = 0; std::array<Dot, kDots> dot; std::array<float, kVoices> heads; float beat = 0, bpm = 120, peak = 0; } view;
    std::array<bool, 128> sounding {};

    void prepare (double rate)
    {
        sr = (float) rate; for (auto& v : voice) v = Voice(); poolN = 0; down.fill (false); deferred.fill (false); beat = 0; lastArp = -1;
        const int dl = (int) (sr * 2.2f) + 8; for (auto& d : dly) d.assign ((size_t) dl, 0); dw = 0; dlen = sr * .3f;
        for (auto& c : cho) c.assign ((size_t) (sr * .05f) + 8, 0); cw = 0;
        static constexpr float t[] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0617f, .0713f, .0797f };
        for (int i = 0; i < 8; ++i) { rv[i].assign ((size_t) (sr * t[i] * 2.f) + 40, 0); rw[i] = 0; rlen[i] = sr * t[i]; rlp[i] = 0; }
        for (auto& p : pre) p.assign ((size_t) (sr * .03f) + 1, 0); pw = 0;
        dlp[0] = dlp[1] = dhp[0] = dhp[1] = 0; limit = 1; vol = 0; dc[0] = dc[1] = dcx[0] = dcx[1] = 0;
    }
    void setNorm (int i, float n)
    {
        if (i < 0 || i >= kNumParams) return; const float v = toValue (i, n); if (p[i] == v && init) return; p[i] = v;
        if (i == pArp) rebuild(); if (i == pHold && v < .5f) dropLatched();
    }
    void setDefaults() { for (int i = 0; i < kNumParams; ++i) p[i] = kParams[i].def; init = true; }
    Engine() { setDefaults(); smp = std::make_unique<Sample>(); const float z[64] {}; smp->set (z, 64, 44100); }

    // Tauscht die Klangquelle; gibt die alte zurueck, damit sie ausserhalb der Audiosperre freigegeben wird
    std::unique_ptr<Sample> swapSample (std::unique_ptr<Sample> s)
    {
        std::swap (smp, s); for (auto& v : voice) v.n = 0; return s;
    }

    void noteOn (int k, float vel)
    {
        if (k < 0 || k > 127) return; bool any = false; for (bool d : down) any |= d;
        if (p[pHold] > .5f && ! any) clearPool();
        const bool first = poolN == 0; down[(size_t) k] = true; deferred[(size_t) k] = false; removeFromPool (k); pool[poolN] = k; poolVel[poolN++] = vel;
        if (p[pArp] > .5f) { if (first && ! locked) { beat = 0; lastArp = -1; arpIdx = 0; } else if (first) arpIdx = 0; }
        else { release (k); start (k, vel, false, 0); }
    }
    void noteOff (int k)
    {
        if (k < 0 || k > 127) return; down[(size_t) k] = false; if (p[pHold] > .5f) return; if (sustain) { deferred[(size_t) k] = true; return; }
        removeFromPool (k); if (p[pArp] < .5f) release (k);
    }
    void setSustain (bool on) { if (sustain == on) return; sustain = on; if (! on) for (int k = 0; k < 128; ++k) if (deferred[(size_t) k]) { deferred[(size_t) k] = false; noteOff (k); } }
    void allOff() { down.fill (false); deferred.fill (false); sustain = false; clearPool(); for (auto& v : voice) { v.e1.off(); v.fast = v.active; } }
    void bend (float b) { bendSt = b * 2; }
    void wheel (float w) { wheelV = w; }

    // Host: beat = ppq, wenn er laeuft; hostBpm 0 = eigenes Tempo
    void transport (bool isHost, bool playing, double ppq, double bpmIn)
    {
        hostBpm = isHost ? (float) bpmIn : 0; const bool l = isHost && playing;
        if (l) { if (! locked || std::abs (ppq - beat) > .02) lastArp = std::floor (ppq / arpDiv() - 1e-6) ; beat = ppq; }
        locked = l;
    }
    float tempo() const { return hostBpm > 0 ? hostBpm : p[pBpm]; }

    void process (float* L, float* R, int n)
    {
        int done = 0; while (done < n) { const int m = std::min (kChunk, n - done); chunk (L + done, R + done, m); done += m; }
        snapshot (L, R, n);
    }
    float value (int i) const { return p[i]; }
    double position() const { return beat; }
    int sampleLength() const { return smp->len; }

    // Anzeige als Zahlenfeld: beat, bpm, Stimmen, Koerner, Pegel, Punkte, 8x Tastenbits, 16 Lesekoepfe, dann Punkte zu je 4 Werten
    static constexpr int kPack = 30 + kDots * 4;
    int packView (float* o) const
    {
        o[0] = view.beat; o[1] = view.bpm; o[2] = (float) view.voices; o[3] = (float) view.grains; o[4] = view.peak; o[5] = (float) view.dots;
        for (int i = 0; i < 8; ++i) { int b = 0; for (int k = 0; k < 16; ++k) if (sounding[(size_t) (i * 16 + k)]) b |= 1 << k; o[6 + i] = (float) b; }
        for (int i = 0; i < kVoices; ++i) o[14 + i] = i < view.voices ? view.heads[(size_t) i] : -1;
        const int n = std::min (kDots, view.dots); for (int i = 0; i < n; ++i) { const auto& d = view.dot[(size_t) i]; o[30 + i * 4] = d.pos; o[31 + i * 4] = d.amp; o[32 + i * 4] = d.pan; o[33 + i * 4] = d.pitch; }
        return 30 + n * 4;
    }

private:
    float sr = 44100; std::array<float, kNumParams> p {}; bool init = false; std::unique_ptr<Sample> smp; std::array<Voice, kSlots> voice; Rng rng;
    std::array<bool, 128> down {}, deferred {}; int pool[129] {}; float poolVel[129] {}; int poolN = 0; bool sustain = false; uint32_t clock = 0; float bendSt = 0, wheelV = 0;
    double beat = 0, lastArp = -1; bool locked = false; float hostBpm = 0; int arpIdx = 0; int total = 0;
    float lfoPh[3] {}, lfoV[3] {}, lfoA[3] {}, lfoB[3] {}; long long lfoC[3] {}; float lastPitch = 60;
    std::vector<float> dly[2], cho[2], rv[8], pre[2]; int dw = 0, cw = 0, rw[8] {}, pw = 0; float dlen = 1, rlen[8] {}, rlp[8] {}, dlp[2] {}, dhp[2] {}, limit = 1, vol = 0, choPh = 0, rmod = 0, crushH[2] {}, crushC = 0, dc[2] {}, dcx[2] {}, peak = 0;

    double arpDiv() const { return kDivBeats[(int) p[pArpdiv]]; }
    void removeFromPool (int k) { int j = 0; for (int i = 0; i < poolN; ++i) if (pool[i] != k) { pool[j] = pool[i]; poolVel[j++] = poolVel[i]; } poolN = j; }
    void clearPool() { for (int i = 0; i < poolN; ++i) release (pool[i]); poolN = 0; }
    void dropLatched() { for (int k = 0; k < 128; ++k) if (! down[(size_t) k]) { removeFromPool (k); if (p[pArp] < .5f) release (k); } }
    void rebuild() { for (auto& v : voice) v.e1.off(); for (auto& v : voice) v.e2.off(); lastArp = std::floor (beat / arpDiv()); if (p[pArp] < .5f) for (int i = 0; i < poolN; ++i) start (pool[i], poolVel[i], false, 0); }
    void release (int k) { for (auto& v : voice) if (v.active && v.key == k && ! v.arpNote) { v.e1.off(); v.e2.off(); } }

    void start (int k, float vel, bool arp, int gate)
    {
        int busy = 0; for (auto& v : voice) busy += v.active && ! v.fast;
        if (busy >= kVoices) { Voice* o = nullptr; for (auto& v : voice) if (v.active && ! v.fast) { const auto s = [] (const Voice& x) { return (x.e1.st == Env::Rel ? 0u : 0x80000000u) | (x.age & 0x7FFFFFFFu); }; if (o == nullptr || s (v) < s (*o)) o = &v; } if (o) { o->fast = true; o->e1.off(); } }
        Voice* v = nullptr; for (auto& x : voice) if (! x.active) { v = &x; break; }
        if (v == nullptr) { v = &voice[0]; for (auto& x : voice) if (x.fast && x.e1.v < v->e1.v) v = &x; }
        *v = Voice(); v->active = true; v->fresh = true; v->key = k; v->vel = vel; v->age = ++clock; v->arpNote = arp; v->gate = gate; v->e1.on(); v->e2.on(); v->n = 0;
        const float t = (float) target (k); v->pitch = p[pGlide] > 1 ? lastPitch : t; lastPitch = t;
    }
    int target (int k) const { return p[pScaleon] > .5f ? quantize (k, (int) p[pRoot], (int) p[pScale]) : k; }

    void runArp (int n, double beatInc)
    {
        for (auto& v : voice) if (v.active && v.arpNote && v.gate > 0) { v.gate -= n; if (v.gate <= 0) { v.e1.off(); v.e2.off(); } }
        if (p[pArp] < .5f) return;
        const double d = arpDiv(), k = std::floor ((beat + beatInc) / d); const bool odd = std::fmod (std::abs (k), 2.) > .5;
        if (k == lastArp || beat + beatInc < (k + (odd ? p[pArpswing] * .5 : 0)) * d) return;
        lastArp = k; if (poolN == 0) return;
        const int oct = (int) p[pArpoct], mode = (int) p[pArpmode], gate = std::max (1, (int) (p[pArpgate] * d * 60 / tempo() * sr));
        const bool play = rng.uni() <= p[pArpprob];
        if (mode == 5) { const int o = arpIdx++ % oct; if (play) for (int i = 0; i < poolN; ++i) start (std::min (127, pool[i] + 12 * o), poolVel[i], true, gate); return; }
        int ord[129]; for (int i = 0; i < poolN; ++i) ord[i] = i; if (mode != 4) std::sort (ord, ord + poolN, [this] (int a, int b) { return pool[a] < pool[b]; });
        const int N = poolN * oct; int i = arpIdx % N;
        if (mode == 1) i = N - 1 - i; else if (mode == 2 && N > 1) { const int c = arpIdx % (2 * N - 2); i = c < N ? c : 2 * N - 2 - c; } else if (mode == 3) i = (int) (rng.uni() * (float) N) % N;
        ++arpIdx; if (arpIdx > 1000000) arpIdx = 0; const int q = ord[i % poolN]; if (play) start (std::min (127, pool[q] + 12 * (i / poolN)), poolVel[q], true, gate);
    }

    float lfoShape (int i, double ph, long long cyc)
    {
        if (cyc != lfoC[i]) { lfoC[i] = cyc; lfoA[i] = lfoB[i]; lfoB[i] = rng.bi(); } const float x = (float) ph;
        switch ((int) p[pL1 + 6 * i + 1])
        {
            case 0: return std::sin (2 * kPi * x);
            case 1: return x < .25f ? 4 * x : x < .75f ? 2 - 4 * x : 4 * x - 4;
            case 2: return 1 - 2 * x;
            case 3: return x < .5f ? 1.f : -1.f;
            case 4: return lfoB[i];
            default: { const float s = x * x * (3 - 2 * x); return lfoA[i] + (lfoB[i] - lfoA[i]) * s; }
        }
    }
    void runLfos (int n)
    {
        for (int i = 0; i < 3; ++i)
        {
            const int b = pL1 + 6 * i; double ph; long long c;
            if (p[b + 3] > .5f) { const double x = beat / kDivBeats[(int) p[b + 4]]; c = (long long) std::floor (x); ph = x - (double) c; }
            else { lfoPh[i] += p[b + 2] * (float) n / sr; c = lfoC[i]; if (lfoPh[i] >= 1) { lfoPh[i] -= std::floor (lfoPh[i]); ++c; } ph = lfoPh[i]; }
            const float t = lfoShape (i, ph, c), k = 1 - std::exp (-(float) n / (sr * .0015f)); lfoV[i] += (t - lfoV[i]) * k;   // glaettet Spruenge
        }
    }

    void spawn (Voice& v, int delay, float pos, float spray, float sizeMs, float semis, float pspray, float pan)
    {
        if (v.n >= Voice::kGrains || total >= maxGrains) return; auto& g = v.g[(size_t) v.n]; const int len = smp->len;
        double x = pos + (spray > 0 ? spray * rng.bi() * .5f : 0); x -= std::floor (x);
        float st = semis; 
        if (pspray > .01f) { float d = rng.bi() * pspray; if (p[pScaleon] > .5f && pspray >= .9f) { const int base = (int) std::round (v.pitch); d = (float) (quantize (base + (int) std::round (d), (int) p[pRoot], (int) p[pScale]) - base); } st += d; }
        if (rng.uni() < p[pOspray]) st += rng.uni() < .5f ? 12.f : -12.f;
        g.inc = std::min (16.f, std::exp2 (st / 12)) * smp->rate / sr;
        const float life = std::max (sizeMs * .001f * sr, 16.f); if (rng.uni() < p[pReverse]) { g.inc = -g.inc; }
        g.pos = x * len; g.ph = 0; g.dph = 1 / life; g.delay = delay;
        const float taper = .02f + .98f * p[pShape], mid = .5f + .48f * p[pSkew]; g.up = 1 / std::max (.004f, taper * mid); g.dn = 1 / std::max (.004f, taper * (1 - mid));
        const float a = 1 - p[pLspray] * rng.uni(), q = std::min (1.f, std::max (-1.f, pan + p[pPanspray] * rng.bi())); const float th = (q + 1) * kPi * .25f;
        g.gl = a * std::cos (th) * 1.2f; g.gr = a * std::sin (th) * 1.2f; ++v.n; ++total;
    }

    template <bool Cubic4> void renderGrains (Voice& v, float* L, float* R, int n)
    {
        const float* d = smp->data.data() + 1; const double len = smp->len; int j = 0;
        for (int i = 0; i < v.n; ++i)
        {
            Grain g = v.g[(size_t) i]; int s = 0; if (g.delay > 0) { s = std::min (n, g.delay); g.delay -= s; }
            bool alive = true;
            for (; s < n; ++s)
            {
                const int k = (int) g.pos; const float f = (float) (g.pos - k); float y;
                if (Cubic4) { const float a = d[k - 1], b = d[k], c = d[k + 1], e = d[k + 2]; const float c1 = .5f * (c - a), c2 = a - 2.5f * b + 2 * c - .5f * e, c3 = .5f * (e - a) + 1.5f * (b - c); y = ((c3 * f + c2) * f + c1) * f + b; }
                else y = d[k] + (d[k + 1] - d[k]) * f;
                float w = std::min (1.f, std::min (g.ph * g.up, (1 - g.ph) * g.dn)); w = w * w * (3 - 2 * w); y *= w; L[s] += y * g.gl; R[s] += y * g.gr;
                g.pos += g.inc; if (g.pos >= len) g.pos -= len; else if (g.pos < 0) { g.pos += len; if (g.pos >= len) g.pos = 0; }
                if ((g.ph += g.dph) >= 1) { alive = false; break; }
            }
            if (alive) v.g[(size_t) j++] = g; else --total;
        }
        v.n = j;
    }

    void chunk (float* L, float* R, int n)
    {
        const float bpm = tempo(), ms = 1000.f * (float) n / sr; const double beatInc = bpm / 60. * n / sr;
        runArp (n, beatInc); runLfos (n); total = 0; for (auto& v : voice) if (v.active) total += v.n;
        const bool hq = total < 320; for (int i = 0; i < n; ++i) L[i] = R[i] = 0;
        float gm[11] {}; for (int i = 0; i < 3; ++i) { const int b = pL1 + 6 * i; gm[(int) p[b]] += lfoV[i] * p[b + 5]; } gm[(int) p[pWhtgt]] += wheelV * p[pWhamt];
        // Tonhoehe reagiert fein: kleine Wege = Vibrato
        float lfoPitch = 0; for (int i = 0; i < 3; ++i) { const int b = pL1 + 6 * i; if ((int) p[b] == 5) lfoPitch += lfoV[i] * p[b + 5] * std::abs (p[b + 5]) * 12; } if ((int) p[pWhtgt] == 5) lfoPitch += wheelV * p[pWhamt] * 12;
        const float lenSec = (float) smp->len / smp->rate; float bl[kChunk], br[kChunk];
        for (auto& v : voice)
        {
            if (! v.active) continue;
            const float e2 = v.e2.step (p[pA2], p[pD2], p[pS2], p[pR2], ms), e1 = v.e1.step (p[pA1], p[pD1], p[pS1], v.fast ? 12.f : p[pR1], ms);
            float m[11]; for (int i = 0; i < 11; ++i) m[i] = gm[i]; m[(int) p[pE2tgt]] += e2 * p[pE2amt];
            const float e2p = (int) p[pE2tgt] == 5 ? e2 * p[pE2amt] * 24 : 0;
            const float tp = v.arpNote || v.key >= 0 ? (float) target (v.key) : v.pitch; if (p[pGlide] > 1) v.pitch += (tp - v.pitch) * (1 - std::exp (-ms * 4 / p[pGlide])); else v.pitch = tp;
            v.scan += p[pScan] * ms * .001 / lenSec; v.scan -= std::floor (v.scan);
            const float pos = p[pPos] + m[1] * .5f + (float) v.scan, spray = std::min (1.f, std::max (0.f, p[pSpray] + m[2] * .5f)), size = std::min (5000.f, std::max (4.f, p[pSize] * std::exp2 (m[3] * 3)));
            const float dens = std::min (1000.f, std::max (.05f, p[pDensity] * std::exp2 (m[4] * 4))), semis = v.pitch - 60 + p[pTune] + p[pFine] * .01f + bendSt + lfoPitch + e2p, psp = std::max (0.f, p[pPspray] + m[6] * 12), pan = std::min (1.f, std::max (-1.f, m[7]));
            // Koerner setzen
            double rate = dens; const bool sync = p[pGsync] > .5f;
            if (v.e1.st != Env::Idle && ! v.fast)
            {
                if (sync)
                {
                    const double d = kDivBeats[(int) p[pGdiv]]; rate = bpm / 60 / d; const auto k = (long long) std::floor ((beat + beatInc) / d);
                    const double into = (beat / d) - std::floor (beat / d);
                    if (v.fresh) { v.lastDiv = k; if (into < .3 || v.arpNote) spawn (v, 0, pos, spray, size, semis, psp, pan); }
                    else if (k != v.lastDiv) { v.lastDiv = k; const int off = (int) std::max (0., std::min ((double) n - 1, (k * d - beat) / beatInc * n)); spawn (v, off, pos, spray, size, semis, psp, pan); }
                }
                else
                {
                    if (v.fresh) v.next = 0; const double iv = sr / dens; if (v.next > iv * 2) v.next = iv; int guard = 0;
                    while (v.next < n && guard++ < 64) { spawn (v, (int) v.next, pos, spray, size, semis, psp, pan); v.next += iv * std::max (.05, 1 + (double) (p[pJitter] * rng.bi()) * .95); }
                    v.next -= n; if (v.next < 0) v.next = 0;
                }
            }
            v.fresh = false;
            for (int i = 0; i < n; ++i) bl[i] = br[i] = 0;
            if (hq) renderGrains<true> (v, bl, br, n); else renderGrains<false> (v, bl, br, n);
            // Sub
            if (p[pSub] > .0005f) { const float f = 440 * std::exp2 ((v.pitch + p[pTune] + p[pFine] * .01f + bendSt + lfoPitch - 69) / 12 - p[pSuboct]) / sr, a = p[pSub] * .7f * std::sqrt (std::max (1.f, std::min (128.f, (float) rate * size * .001f))); for (int i = 0; i < n; ++i) { v.subPh += f; if (v.subPh >= 1) v.subPh -= std::floor (v.subPh); const float s = std::sin (2 * kPi * v.subPh) * a; bl[i] += s; br[i] += s; } }
            // Filter
            const float overlap = std::max (1.f, std::min (128.f, (float) rate * size * .001f)), comp = 1 / std::sqrt (overlap);
            float oct = std::log2 (p[pCutoff]) + m[8] * 5 + e2 * p[pFenv] * 6 + p[pFkey] * (v.pitch - 60) / 12; if (v.cut == 0) v.cut = oct; v.cut += (oct - v.cut) * (1 - std::exp (-ms / 3));
            const float fc = std::min (sr * .45f, std::min (19000.f, std::max (25.f, std::exp2 (v.cut)))), g = std::tan (kPi * fc / sr), res = std::min (1.f, std::max (0.f, p[pReso] + m[9])), kq = 2 - 1.93f * res, a1 = 1 / (1 + g * (g + kq)); const int ty = (int) p[pFtype];
            const float dr = 1 + p[pFdrive] * 11, dg = 1 / std::sqrt (dr), rg = 1 - .35f * res;
            const float lev = std::min (2.f, std::max (0.f, 1 + m[10])), goal = e1 * lev * (1 - p[pVel] + p[pVel] * v.vel), g0 = v.gain, dgn = (goal - g0) / (float) n;
            for (int c = 0; c < 2; ++c)
            {
                float* x = c ? br : bl; float* out = c ? R : L; auto run = [&] (Svf& s, float in, int type) { const float v3 = in - s.b, v1 = a1 * s.a + g * a1 * v3, v2 = s.b + g * v1; s.a = 2 * v1 - s.a; s.b = 2 * v2 - s.b; return type == 0 ? v2 : type == 1 ? kq * v1 : type == 2 ? in - kq * v1 - v2 : in - kq * v1; };
                for (int i = 0; i < n; ++i)
                {
                    float y = x[i] * comp; if (p[pFdrive] > .001f) y = std::tanh (y * dr) * dg * 1.3f;
                    y = run (v.f[c][0], y, ty < 2 ? 0 : ty == 2 ? 1 : ty == 3 ? 2 : 3); if (ty == 1) y = run (v.f[c][1], y, 0);
                    out[i] += y * rg * (g0 + dgn * (float) (i + 1));
                }
            }
            v.gain = goal; if (v.e1.st == Env::Idle) { v.active = false; v.n = 0; }
        }
        effects (L, R, n, bpm); beat += beatInc;
    }

    static float softclip (float x) { return x / std::sqrt (1 + x * x); }
    void effects (float* L, float* R, int n, float bpm)
    {
        const float lev = p[pLevel] * .8f, drv = 1 + p[pDrive] * p[pDrive] * 30, dgain = 1 / std::pow (drv, .6f), crush = p[pCrush], hold = 1 + crush * crush * 30, bits = std::exp2 (14 - crush * 10), cm = p[pChorus];
        const float want = std::min ((float) dly[0].size() - 8, std::max (32.f, p[pDsync] > .5f ? (float) (kDivBeats[(int) p[pDdiv]] * 60 / bpm) * sr : p[pDtime] * .001f * sr)); float dw2 = want; while (dw2 > (float) dly[0].size() - 8) dw2 *= .5f;
        const float dtc = std::min (.9f, 2 * kPi * (400 * std::exp2 (p[pDtone] * 5)) / sr), hpc = 2 * kPi * 120 / sr, fb = p[pDfb], dm = p[pDmix], rm = p[pRmix] * p[pRmix];
        const float scale = .35f + p[pRsize] * 1.6f, t60 = .4f * std::exp2 (p[pRsize] * 5.2f), rtc = std::min (.95f, 2 * kPi * (900 * std::exp2 (p[pRtone] * 4)) / sr); float rg[8], rl[8]; for (int i = 0; i < 8; ++i) { rl[i] = std::min ((float) rv[i].size() - 24, rlen[i] * scale); rg[i] = std::pow (10.f, -3 * rl[i] / (t60 * sr)); }
        const float vt = p[pVolume] * 1.6f, slew = 1 - std::exp (-1 / (sr * .01f)), rel = 1 - std::exp (-1 / (sr * .12f));
        auto read = [] (const std::vector<float>& b, int w, float d) { const float N = (float) b.size(); float x = (float) w - d; if (x < 0) x += N; int k = (int) x; const float f = x - (float) k; if (k >= (int) b.size()) k = 0; const int k1 = k + 1 >= (int) b.size() ? 0 : k + 1; return b[(size_t) k] + (b[(size_t) k1] - b[(size_t) k]) * f; };
        for (int i = 0; i < n; ++i)
        {
            float x[2] = { L[i] * lev, R[i] * lev };
            if (p[pDrive] > .001f) for (auto& s : x) s = softclip (s * drv) * dgain * 1.5f;
            if (crush > .001f) { crushC += 1; if (crushC >= hold) { crushC -= hold; for (int c = 0; c < 2; ++c) crushH[c] = std::round (x[c] * bits) / bits; } for (int c = 0; c < 2; ++c) x[c] = crushH[c]; }
            // Chorus
            cho[0][(size_t) cw] = x[0]; cho[1][(size_t) cw] = x[1];
            if (cm > .001f) { choPh += .45f / sr; if (choPh >= 1) choPh -= 1; const float a = std::sin (2 * kPi * choPh), b = std::cos (2 * kPi * choPh); const float q0 = read (cho[0], cw, sr * (.012f + .006f * a)) + read (cho[1], cw, sr * (.019f + .005f * b)), q1 = read (cho[1], cw, sr * (.012f - .006f * a)) + read (cho[0], cw, sr * (.019f - .005f * b)); x[0] = x[0] * (1 - cm * .35f) + q0 * cm * .5f; x[1] = x[1] * (1 - cm * .35f) + q1 * cm * .5f; }
            if (++cw >= (int) cho[0].size()) cw = 0;
            // Delay, links und rechts im Wechsel
            dlen += (dw2 - dlen) * .0004f; float d[2] = { read (dly[0], dw, dlen), read (dly[1], dw, dlen) };
            for (int c = 0; c < 2; ++c) { dlp[c] += (d[c] - dlp[c]) * dtc; dhp[c] += (dlp[c] - dhp[c]) * hpc; d[c] = dlp[c] - dhp[c]; }
            const float in = (x[0] + x[1]) * .5f; dly[0][(size_t) dw] = softclip ((in + x[0] * .3f + d[1] * fb)); dly[1][(size_t) dw] = softclip (d[0] * std::max (.6f, fb) + x[1] * .25f); if (++dw >= (int) dly[0].size()) dw = 0;
            float y[2] = { x[0] + d[0] * dm, x[1] + d[1] * dm };
            // Hall: acht verkoppelte Leitungen
            if (rm > 1e-6f)
            {
                const float e0 = pre[0][(size_t) pw], e1 = pre[1][(size_t) pw]; pre[0][(size_t) pw] = y[0]; pre[1][(size_t) pw] = y[1]; if (++pw >= (int) pre[0].size()) pw = 0;
                rmod += .31f / sr; if (rmod >= 1) rmod -= 1; const float mo = std::sin (2 * kPi * rmod) * 6; float o[8], sum = 0;
                for (int k = 0; k < 8; ++k) { const float r = read (rv[k], rw[k], rl[k] + (k & 1 ? mo : -mo) + 8); rlp[k] += (r - rlp[k]) * rtc; o[k] = rlp[k] * rg[k]; sum += o[k]; }
                sum *= -.25f; for (int k = 0; k < 8; ++k) { rv[k][(size_t) rw[k]] = o[k] + sum + (k & 1 ? e1 : e0) * .5f + 1e-20f; if (++rw[k] >= (int) rv[k].size()) rw[k] = 0; }
                y[0] = y[0] * (1 - rm * .5f) + (o[0] - o[2] + o[4] - o[6]) * rm * 1.1f; y[1] = y[1] * (1 - rm * .5f) + (o[1] - o[3] + o[5] - o[7]) * rm * 1.1f;
            }
            vol += (vt - vol) * slew; float pk = 0; for (int c = 0; c < 2; ++c) { const float z = y[c] * vol; dc[c] = z - dcx[c] + .9995f * dc[c]; dcx[c] = z; y[c] = dc[c]; if (! std::isfinite (y[c])) { y[c] = 0; dc[c] = dcx[c] = 0; } pk = std::max (pk, std::abs (y[c])); }
            const float gl = pk > .85f ? .85f / pk : 1; limit = gl < limit ? limit + (gl - limit) * .3f : limit + (1 - limit) * rel;
            for (int c = 0; c < 2; ++c) { const float z = y[c] * limit; (c ? R : L)[i] = std::max (-.98f, std::min (.98f, z)); }
        }
    }

    int snapAge = 0;
    void snapshot (const float* L, const float* R, int n)
    {
        for (int i = 0; i < n; ++i) peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i]))); if ((snapAge += n) < (int) (sr / 40)) return; snapAge = 0;
        int d = 0, nv = 0, gr = 0; std::array<bool, 128> s {}; const int step = std::max (1, total / kDots + (total % kDots ? 1 : 0)); int c = 0;
        for (auto& v : voice) if (v.active)
        {
            if (nv < kVoices) { double h = p[pPos] + v.scan; h -= std::floor (h); view.heads[(size_t) nv++] = (float) h; } if (v.key >= 0 && v.e1.st != Env::Rel) s[(size_t) target (v.key) & 127] = true; gr += v.n;
            for (int i = 0; i < v.n; ++i) if (c++ % step == 0 && d < kDots) { const auto& g = v.g[(size_t) i]; if (g.delay > 0) continue; const float w = std::min (1.f, std::min (g.ph * g.up, (1 - g.ph) * g.dn)); view.dot[(size_t) d++] = { (float) (g.pos / smp->len), w * v.gain, (g.gr - g.gl) / (g.gl + g.gr + 1e-6f), std::log2 (std::abs (g.inc) * sr / smp->rate) }; }
        }
        view.dots = d; view.voices = nv; view.grains = gr; view.beat = (float) std::fmod (beat, 4096); view.bpm = tempo(); view.peak = peak; peak = 0; sounding = s;
    }
};
} // namespace sg
