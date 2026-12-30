// KREUZBLENDE - Audio-Engine: Stimmen, Kanalzuege, Effekte, Sequencer, Szenen, Live-Puffer
#pragma once
#include "Model.h"
#include <atomic>

namespace kb {

struct Rng { uint32_t s = 0x9E3779B9u; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (float) (u() >> 8) / 16777216.0f; } float b() { return f() * 2 - 1; } };
inline float hash01 (int64_t n, int k) { uint32_t x = (uint32_t) n * 2654435761u ^ (uint32_t) (k * 40503 + 77); x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; x *= 3266489917u; x ^= x >> 16; return (float) (x >> 8) / 16777216.0f; }
inline float fastTanh (float x) { if (x > 3) return 1; if (x < -3) return -1; const float q = x * x; return x * (27 + q) / (27 + 9 * q); }

struct Svf {
    float s1[2] {}, s2[2] {};
    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    // type 0 LP, 1 HP, 2 BP
    inline float tick (int ch, float x, float g, float k, int type) {
        const float a1 = 1 / (1 + g * (g + k)), v3 = x - s2[ch], v1 = a1 * (s1[ch] + g * v3), v2 = s2[ch] + g * v1;
        s1[ch] = 2 * v1 - s1[ch]; s2[ch] = 2 * v2 - s2[ch];
        return type == 0 ? v2 : type == 1 ? x - k * v1 - v2 : v1 * k;
    }
};
inline float cutHz (float c) { return 20.0f * std::pow (1000.0f, c); }

constexpr int kChunk = 32;

struct Fx {
    std::vector<float> bL, bR; int N = 0, w = 0, type = -1; double sr = 44100;
    float z[24] {}, dt = 0, env = 0, mixS = 0; double ph = 0, ph2 = 0; Svf f, f2;
    int repLen = 0; double repPos = 0; float repGain = 1; bool frozen = false; Rng rng;
    void prepare (double s) { sr = s; N = (int) (s * 4.2); bL.assign ((size_t) N, 0.f); bR.assign ((size_t) N, 0.f); type = -1; }
    void clear() { std::fill (bL.begin(), bL.end(), 0.f); std::fill (bR.begin(), bR.end(), 0.f); for (auto& x : z) x = 0; w = 0; dt = 0; env = 0; ph = ph2 = 0; f.reset(); f2.reset(); frozen = false; mixS = 0; }
    inline float rd (const std::vector<float>& b, double d) const {
        double p = w - d; while (p < 0) p += N; const int i = (int) p; const float fr = (float) (p - i);
        const float a = b[(size_t) (i % N)], c = b[(size_t) ((i + 1) % N)]; return a + (c - a) * fr;
    }
    void process (int t, float a, float b, float c, float mix, double spStep, double pos, bool playing, float* L, float* R, int n) {
        if (t != type) { clear(); type = t; mixS = mix; }
        if (t == FX_OFF) return;
        const float m0 = mixS, dm = (mix - m0) / (float) n; mixS = mix;
        const float srf = (float) sr;
        switch (t) {
        case FX_DELAY: {
            const float target = (float) std::min ((double) N - 8, divSteps()[divIndex (a)] * spStep);
            if (dt <= 0) dt = target;
            const float fb = b * 1.02f, lpc = c < .5f ? .06f + 1.88f * c * c * 2 : 1.f, hpc = c > .5f ? (c - .5f) * .35f : .004f;
            for (int i = 0; i < n; ++i) {
                dt += (target - dt) * .0004f; const float m = m0 + dm * i;
                float dl = rd (bL, dt), dr = rd (bR, dt);
                z[0] += std::min (1.f, lpc) * (dl - z[0]); z[1] += std::min (1.f, lpc) * (dr - z[1]);
                z[2] += hpc * (z[0] - z[2]); z[3] += hpc * (z[1] - z[3]); dl = z[0] - z[2]; dr = z[1] - z[3];
                bL[(size_t) w] = fastTanh ((L[i] * m * .5f + R[i] * m * .5f + dr * fb)); bR[(size_t) w] = fastTanh (dl * fb + (L[i] - R[i]) * .25f * m);
                if (++w >= N) w = 0; L[i] += dl; R[i] += dr;
            } break; }
        case FX_REVERB: {
            static const int base[8] = {1559,1823,2137,2473,2879,3319,3761,4253};
            const float scale = srf / 44100.f; const int seg = N / 8;
            const float rt = .3f * std::pow (60.f, a), damp = .92f - .8f * b, hp = .002f + .08f * c * c;
            float g[8]; int len[8]; for (int k = 0; k < 8; ++k) { len[k] = std::min (seg - 2, (int) (base[k] * scale)); g[k] = std::pow (10.f, -3.f * len[k] / (rt * srf)); }
            for (int i = 0; i < n; ++i) {
                const float m = m0 + dm * i;
                z[16] += hp * (L[i] - z[16]); z[17] += hp * (R[i] - z[17]);
                const float iL = (L[i] - z[16]) * m, iR = (R[i] - z[17]) * m; float o[8], s = 0;
                for (int k = 0; k < 8; ++k) { int p = w - len[k]; if (p < 0) p += seg; const float x = bL[(size_t) (k * seg + p)]; z[k] += damp * (x - z[k]); o[k] = z[k] * g[k]; s += o[k]; }
                s *= .25f;
                for (int k = 0; k < 8; ++k) bL[(size_t) (k * seg + w)] = o[k] - s + ((k & 1) ? iR : iL) * ((k & 2) ? -.5f : .5f) + 1e-18f;
                if (++w >= seg) w = 0;
                L[i] = L[i] * (1 - m * .35f) + (o[0] - o[2] + o[4] - o[6]) * .62f; R[i] = R[i] * (1 - m * .35f) + (o[1] - o[3] + o[5] - o[7]) * .62f;
            } break; }
        case FX_CHORUS: case FX_FLANGER: {
            const bool fl = t == FX_FLANGER; const double inc = (fl ? .03 : .1) * std::pow (100.0, (double) a) / sr;
            const float ce = (fl ? .0035f : .014f) * srf, de = ce * .85f * b, fb = fl ? c * .92f : .12f, sp = fl ? .25f : c * .5f;
            for (int i = 0; i < n; ++i) {
                const float m = m0 + dm * i; ph += inc; if (ph >= 1) ph -= 1;
                const float wl = rd (bL, ce + de * (float) std::sin (2 * kPi * ph) + 2), wr = rd (bR, ce + de * (float) std::sin (2 * kPi * (ph + sp)) + 2);
                bL[(size_t) w] = L[i] + wl * fb; bR[(size_t) w] = R[i] + wr * fb; if (++w >= N) w = 0;
                L[i] = L[i] * (1 - .4f * m) + wl * m * .7f; R[i] = R[i] * (1 - .4f * m) + wr * m * .7f;
            } break; }
        case FX_PHASER: {
            const double inc = .03 * std::pow (200.0, (double) a) / sr;
            for (int i = 0; i < n; ++i) {
                const float m = m0 + dm * i; ph += inc; if (ph >= 1) ph -= 1;
                for (int ch = 0; ch < 2; ++ch) {
                    float* X = ch ? R : L; const float hz = 700.f * std::pow (2.f, 2.6f * b * (float) std::sin (2 * kPi * (ph + ch * .2)));
                    const float q = (float) std::tan (kPi * std::min (.45, hz / sr)), k = (q - 1) / (q + 1); float x = X[i] + z[12 + ch] * c * .85f;
                    for (int s = 0; s < 6; ++s) { const float y = k * x + z[ch * 6 + s]; z[ch * 6 + s] = x - k * y; x = y; }
                    z[12 + ch] = fastTanh (x); X[i] = X[i] * (1 - .5f * m) + x * .5f * m;
                }
            } break; }
        case FX_COMB: {
            const float d = srf / (32.7f * std::pow (2.f, std::floor (a * 48 + .5f) / 12.f)), fb = .5f + .49f * b, k = .95f - .85f * c; if (dt <= 0) dt = d;
            for (int i = 0; i < n; ++i) {
                const float m = m0 + dm * i; dt += (d - dt) * .003f;
                z[0] += k * (rd (bL, dt) - z[0]); z[1] += k * (rd (bR, dt * 1.003) - z[1]);
                bL[(size_t) w] = fastTanh (L[i] * .5f + z[0] * fb); bR[(size_t) w] = fastTanh (R[i] * .5f + z[1] * fb); if (++w >= N) w = 0;
                L[i] += (z[0] * .9f - L[i] * .6f) * m; R[i] += (z[1] * .9f - R[i] * .6f) * m;
            } break; }
        case FX_DIST: {
            const float g = 1 + a * a * 40, cmp = 1 / (1 + a * 1.6f), tc = std::min (1.f, .04f + b * b * .96f);
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i;
                for (int ch = 0; ch < 2; ++ch) { float* X = ch ? R : L; const float x = X[i] * g; const float y = fastTanh (x) * (1 - c) + std::sin (x * 1.7f) * c; z[ch] += tc * (y - z[ch]); X[i] += (z[ch] * cmp - X[i]) * m; }
            } break; }
        case FX_LOFI: {
            const float q = std::pow (2.f, 2 + a * 12), step = (.02f + .98f * b * b) * std::min (1.f, 44100.f / srf);
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i; z[4] += step;
                if (z[4] >= 1) { z[4] -= std::floor (z[4]); z[0] = std::floor (L[i] * q + .5f) / q; z[1] = std::floor (R[i] * q + .5f) / q; }
                const float nz = rng.b() * c * c * .06f; L[i] += (z[0] + nz - L[i]) * m; R[i] += (z[1] + nz - R[i]) * m;
            } break; }
        case FX_RING: {
            const double hz = 10 * std::pow (400.0, (double) a);
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i; ph2 += 3 / sr; if (ph2 >= 1) ph2 -= 1;
                const double h = hz * (1 + .3 * c * std::sin (2 * kPi * ph2)); ph += h / sr; if (ph >= 1) ph -= 1; z[0] += (float) (h * (1 + b * .2) / sr); if (z[0] >= 1) z[0] -= 1;
                L[i] *= 1 - m + m * 1.3f * (float) std::sin (2 * kPi * ph); R[i] *= 1 - m + m * 1.3f * (float) std::sin (2 * kPi * z[0]);
            } break; }
        case FX_EQ: {
            const float gl = std::pow (10.f, (a - .5f) * 1.6f), gm = std::pow (10.f, (b - .5f) * 1.6f), gh = std::pow (10.f, (c - .5f) * 1.6f), k1 = 1 - std::exp (-2 * (float) kPi * 220 / srf), k2 = 1 - std::exp (-2 * (float) kPi * 3200 / srf);
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i;
                for (int ch = 0; ch < 2; ++ch) { float* X = ch ? R : L; const float x = X[i]; z[ch] += k1 * (x - z[ch]); z[2 + ch] += k2 * (x - z[2 + ch]); const float y = z[ch] * gl + (z[2 + ch] - z[ch]) * gm + (x - z[2 + ch]) * gh; X[i] = x + (y - x) * m; }
            } break; }
        case FX_COMP: {
            const float th = std::pow (10.f, -2.0f * (1 - a) ), at = 1 - std::exp (-1 / (srf * .003f)), re = 1 - std::exp (-1 / (srf * (.4f - .36f * b))), mk = 1 + c * 3;
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i; const float p = std::max (std::fabs (L[i]), std::fabs (R[i])); env += (p > env ? at : re) * (p - env);
                const float g = (env > th ? std::pow (th / env, .75f) : 1.f) * mk, q = 1 - m + m * g; L[i] *= q; R[i] *= q; } break; }
        case FX_DJF: {
            const float x = (a - .5f) * 2; const bool hp = x > 0; const float amt = std::fabs (x); if (dt <= 0) dt = hp ? 20.f : 20000.f;
            const float hz = hp ? cutHz (amt * .85f) : cutHz (1 - amt * .85f), k = 1.6f - 1.45f * b, dr = 1 + c * 4;
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i; dt += (hz - dt) * .01f; const float g = (float) std::tan (kPi * std::min (.45, dt / sr)), wt = std::min (1.f, amt * 25) * m;
                for (int ch = 0; ch < 2; ++ch) { float* X = ch ? R : L; const float y = f.tick (ch, fastTanh (X[i] * dr) / (1 + c * 1.5f), g, k, hp ? 1 : 0); X[i] += (y - X[i]) * wt; }
            } break; }
        case FX_GATE: {
            const double d = divSteps()[divIndex (a)]; const float sm = .0008f + .05f * (1 - c) * (1 - c);
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i; double p; if (playing) p = (pos + i / spStep) / d; else { ph += 1 / (spStep * d); p = ph; }
                const float tg = (p - std::floor (p)) < .05 + .9 * b ? 1.f : 0.f; env += sm * (tg - env); const float q = 1 - m + m * env; L[i] *= q; R[i] *= q; } break; }
        case FX_WIDTH: {
            const float wd = a * 2, k = 1 - std::exp (-2 * (float) kPi * (30 + 300 * c) / srf); const double hd = b * .025 * sr;
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i; bR[(size_t) w] = R[i]; const float r = hd > 1 ? rd (bR, hd) : R[i]; if (++w >= N) w = 0;
                const float mid = (L[i] + r) * .5f; float side = (L[i] - r) * .5f; z[0] += k * (side - z[0]); side = (side - z[0]) * wd; L[i] += (mid + side - L[i]) * m; R[i] += (mid - side - R[i]) * m; } break; }
        case FX_REPEAT: {
            const bool want = mix > .03f; const int rl = std::max (64, (int) std::min ((double) N - 8, divSteps()[divIndex (a)] * spStep));
            if (want && ! frozen) { frozen = true; repPos = 0; repGain = 1; } if (! want) frozen = false; repLen = rl;
            const double inc = std::pow (2.0, (b - .5) * 2);
            for (int i = 0; i < n; ++i) { const float m = m0 + dm * i;
                if (! frozen) { bL[(size_t) w] = L[i]; bR[(size_t) w] = R[i]; if (++w >= N) w = 0; }
                else { const float e = (float) std::min (1.0, std::min (repPos, repLen - repPos) / 48.0); const float x = rd (bL, repLen - repPos) * std::max (0.f, e) * repGain, y = rd (bR, repLen - repPos) * std::max (0.f, e) * repGain;
                    repPos += inc; if (repPos >= repLen) { repPos -= repLen; if (repPos >= repLen) repPos = 0; repGain *= 1 - c * .35f; } const float q = std::min (1.f, m * 1.6f); L[i] += (x - L[i]) * q; R[i] += (y - R[i]) * q; } } break; }
        default: break;
        }
    }
};

struct Voice {
    const Sample* s = nullptr; bool active = false, loop = false, stretch = false, live = false, gated = false;
    double pos = 0, a = 0, b = 0, semi = 0, holdLeft = 0; float env = 0, gain = 1, kill = 1, killStep = 0; int stage = 0, delay = 0;
    double g[2] {}, gp[2] {}; bool grainInit = false;   // Granular-Stretch: Startposition und Phase
};

struct Track {
    Voice v[2]; int cv = 0; float cur[NP] {}; float lock[NP]; Svf f1, f2, dj; Fx x1, x2;
    float fenv = 0; int fstage = 0; double sinceTrig = 1e9; int rtLeft = 0, rtTotal = 0; double rtNext = 0; float trigGain = 1; double trigSemi = 0; bool trigGated = false;
    float cutS = 1, volS = 0, panS = 0, djS = 0; float ch = 0, cl = 0, cr = 0; bool lastCond = false; int quiet = 1 << 30;
    Track() { for (auto& x : lock) x = kNoLock; }
};

class Engine {
public:
    // ---- Fernbedienung (Host-Parameter) ----
    std::atomic<float> xfade { 0 }, master { .8f };
    std::atomic<float> level[kTracks], filter[kTracks];
    std::atomic<bool> mute[kTracks], solo[kTracks];
    std::atomic<bool> fill { false }, liveRec { false }, songMode { false };
    std::atomic<int> selTrack { 0 }, curPattern { 0 }, nextPattern { -1 }, preview { -1 };
    std::atomic<int> recMode { 0 };          // 0 aus, 1 einmal (scharf), 2 Schleife
    // ---- Anzeige ----
    std::atomic<float> meter[kTracks], meterMain { 0 }, playPos[kTracks], recProg { 0 };
    std::atomic<int> stepNow[kTracks], trigCount[kTracks], songRowNow { -1 }; std::atomic<bool> recDone { false }, recBusy { false };
    std::atomic<double> uiPos { 0 };

    Project* prj = nullptr;
    Sample rec;                              // Live-Puffer

    Engine() { for (int t = 0; t < kTracks; ++t) { level[t] = 1; filter[t] = 0; mute[t] = false; solo[t] = false; meter[t] = 0; playPos[t] = -1; stepNow[t] = -1; trigCount[t] = 0; } }

    void prepare (double s) {
        sr = s; for (auto& t : tr) { t.x1.prepare (s); t.x2.prepare (s); }
        rec.sr = s; const auto cap = (size_t) (s * 26); rec.l.assign (cap, 0.f); rec.r.assign (cap, 0.f); rec.frames = 0; rec.name = "Live-Puffer"; reset();
    }
    void reset() { for (auto& t : tr) { killVoices (t); t.rtLeft = 0; for (auto& x : t.lock) x = kNoLock; t.f1.reset(); t.f2.reset(); t.dj.reset(); t.x1.type = t.x2.type = -1; t.quiet = 1 << 30; } recW = -1; ramp = 0; limEnv = 0; }
    void projectChanged() { reset(); curPattern = 0; nextPattern = -1; recMode = prj && prj->recLoop ? 2 : 0; recBusy = false; std::fill (rec.l.begin(), rec.l.end(), 0.f); std::fill (rec.r.begin(), rec.r.end(), 0.f); rec.frames = 0; }
    void sampleGone (const Sample* s) { for (auto& t : tr) for (auto& v : t.v) if (v.s == s) v.active = false; if (pv.s == s) pv.active = false; }
    void setPlaying (bool p) { if (p && ! playing) { pos = 0; start(); } if (! p && playing) stop(); playing = p; }
    bool isPlaying() const { return playing; }
    void hostSync (bool p, double ppq16, double bpm) { if (bpm > 20) hostBpm = bpm; if (p) { if (! playing) { start(); } if (std::fabs (ppq16 - pos) > .02) pos = ppq16; } else if (playing) stop(); playing = p; }
    double hostBpm = 0;                      // 0 = eigenes Tempo
    double tempo() const { return hostBpm > 0 ? hostBpm : prj ? prj->bpm : 120; }

    void noteOn (int note, float vel, int off) {
        if (prj == nullptr) return; Pattern& P = prj->pat[curPattern];
        int t = -1; double semi = 0; bool pad = false; int slice = -1;
        if (note >= 36 && note < 44) { t = note - 36; pad = true; }
        else if (note >= 48) { t = selTrack; const int m = (int) P.kit[t][MODE]; if (m == SLICED || m == BUFFER) slice = std::min (63, note - 48); else semi = note - 60; }
        if (t < 0) return;
        Track& T = tr[t]; for (auto& x : T.lock) x = kNoLock; if (slice >= 0) T.lock[SLICE] = (float) slice;
        evalTrack (t); fire (t, off, vel, semi, ! pad && slice < 0); held = note;
        if (liveRec && playing) {
            const double lp = pos * speedMul()[P.speed[t]]; const int64_t k = (int64_t) std::floor (lp + .5); const int st = (int) (((k % P.len[t]) + P.len[t]) % P.len[t]);
            Step& S = P.steps[t][st]; S.on = 1; S.vel = (uint8_t) std::max (1.f, vel * 127); S.micro = (int8_t) std::max (-23.0, std::min (23.0, (lp - (double) k) * 48));
            if (slice >= 0) S.lock[SLICE] = (float) slice; else if (! pad) S.lock[PITCH] = clampP (PITCH, P.kit[t][PITCH] + (float) semi);
            if (lp < (double) k) skip[t] = k;    // gerade gespielte Note nicht sofort doppelt ausloesen
        }
    }
    void noteOff (int note) { if (note == held) for (auto& v : tr[selTrack].v) if (v.active && v.gated && v.stage < 2) v.stage = 2; }
    void startPreview (const Sample* s) { pv = Voice(); pv.s = s; pv.active = s && s->frames > 0; pv.b = s ? s->frames : 0; pv.env = 1; }
    void stopPreview() { pv.active = false; }

    // in darf nullptr sein; stems[t][c] darf nullptr sein
    void process (const float* const* in, float* outL, float* outR, float* const (*stems)[2], int n) {
        for (int i = 0; i < n;) {
            const int c = std::min (kChunk, n - i); const float* il = in ? in[0] + i : nullptr; const float* ir = in ? in[1] + i : nullptr;
            chunk (il, ir, outL + i, outR + i, stems, i, c); i += c;
        }
        uiPos = pos;
    }
    double pos = 0;                          // in 16teln
private:
    double sr = 44100; bool playing = false; Track tr[kTracks]; float xs = 0, ramp = 0, limEnv = 0; Rng rng; int held = -1; int64_t skip[kTracks] {}; double freeLfo = 0; Voice pv; int recW = -1; bool recOnce = false;

    static void killVoices (Track& t) { for (auto& v : t.v) v.active = false; }
    void start() { for (int t = 0; t < kTracks; ++t) { skip[t] = -1; tr[t].lastCond = false; for (auto& x : tr[t].lock) x = kNoLock; } if (recMode == 2) recW = -1; }
    void stop() { for (auto& t : tr) { t.rtLeft = 0; for (auto& v : t.v) if (v.active && v.stage < 2) v.stage = 2; } for (auto& s : stepNow) s = -1; }

    void evalTrack (int t) {
        Track& T = tr[t]; const Pattern& P = prj->pat[curPattern]; const float* A = P.scenes[prj->sceneA].v[t]; const float* B = P.scenes[prj->sceneB].v[t]; const float* K = P.kit[t];
        for (int p = 0; p < NP; ++p) {
            const float base = T.lock[p] != kNoLock ? T.lock[p] : K[p]; const float a = A[p] != kNoLock ? A[p] : base, b = B[p] != kNoLock ? B[p] : base;
            T.cur[p] = def (p).isInt ? (xs < .5f ? a : b) : a + (b - a) * xs;
        }
        const double lp = playing ? pos : freeLfo;
        for (int l = 0; l < 3; ++l) {
            const int o = L1SPD + l * 4; const int d = lfoDst()[std::min (kDstN - 1, (int) T.cur[o + 2])]; const float dep = T.cur[o + 1]; if (d < 0 || dep == 0) continue;
            const double per = lfoSteps()[std::min (kLfoN - 1, (int) T.cur[o])]; const double ph = lp / per; const double fr = ph - std::floor (ph); float w = 0;
            switch ((int) T.cur[o + 3]) { case 0: w = (float) std::sin (2 * kPi * fr); break; case 1: w = (float) (fr < .5 ? 4 * fr - 1 : 3 - 4 * fr); break; case 2: w = (float) (1 - 2 * fr); break;
                case 3: w = fr < .5 ? 1.f : -1.f; break; case 4: w = hash01 ((int64_t) std::floor (ph), t * 3 + l) * 2 - 1; break; default: w = (float) std::exp (-4 * T.sinceTrig / (per * samplesPerStep())); }
            T.cur[d] = clampP (d, T.cur[d] + w * dep * (def (d).hi - def (d).lo) * .5f);
        }
    }
    double samplesPerStep() const { return sr * 15.0 / tempo(); }

    void fire (int t, int off, float vel, double semi, bool gated) {
        Track& T = tr[t]; T.trigGain = vel; T.trigSemi = semi; T.trigGated = gated; T.fenv = 0; T.fstage = 0; T.sinceTrig = 0; ++trigCount[t];
        const int r = (int) T.cur[RTRG]; T.rtLeft = T.rtTotal = r; T.rtNext = off + rtSteps()[(int) T.cur[RTIM]] * samplesPerStep();
        voice (t, off, vel);
    }
    void voice (int t, int off, float gain) {
        Track& T = tr[t]; Voice& o = T.v[T.cv]; if (o.active) { o.killStep = (float) (1 / (sr * .003)); }
        T.cv ^= 1; Voice& v = T.v[T.cv]; v = Voice(); const int m = (int) T.cur[MODE];
        if (m == LIVEIN) v.live = true; else { v.s = m == BUFFER ? &rec : prj->slot[(int) T.cur[SMP]].get(); if (v.s == nullptr || v.s->frames < 8) return; }
        v.gain = gain * gain * .9f + .1f * gain; v.delay = off; v.semi = T.trigSemi; v.gated = T.trigGated; v.active = true; v.holdLeft = T.cur[HOLD] >= 63.9f ? 1e18 : T.cur[HOLD] * samplesPerStep();
        if (v.live) return;
        double A = 0, B = v.s->frames;
        if (m == SLICED && v.s->numSlices > 0) { const int k = (int) T.cur[SLICE] % v.s->numSlices; A = v.s->slices[k]; B = std::max (v.s->slices[k] + 8, v.s->slices[k + 1]); }
        if (m == BUFFER) { const int k = (int) T.cur[SLICE] % 16; A = B * k / 16; if (T.cur[LEN] < 1) B = A + B / 16; }
        const double L = B - A; v.a = A + L * std::min (.999, (double) T.cur[START]); v.b = std::min (B, v.a + std::max (16.0, L * (m == BUFFER && T.cur[LEN] >= 1 ? 1. : (double) T.cur[LEN])));
        v.loop = m == LOOP; v.stretch = T.cur[STRETCH] > .5f && v.s->bpm > 0; v.pos = T.cur[RATE] < 0 ? v.b - 1 : v.a;
    }
    static inline float at (const std::vector<float>& d, int i, int n) { return i < 0 || i >= n ? 0.f : d[(size_t) i]; }
    static inline float herm (const std::vector<float>& d, double p, int n) {
        const int i = (int) std::floor (p); const float f = (float) (p - i), a = at (d, i - 1, n), b = at (d, i, n), c = at (d, i + 1, n), e = at (d, i + 2, n);
        const float c1 = .5f * (c - a), c2 = a - 2.5f * b + 2 * c - .5f * e, c3 = .5f * (e - a) + 1.5f * (b - c); return ((c3 * f + c2) * f + c1) * f + b;
    }
    void render (Track& T, Voice& v, const float* il, const float* ir, float* L, float* R, int n) {
        const float at_ = 1 / (float) (sr * (.0004 + 4 * std::pow (T.cur[ATK], 3.f))), rl = (float) std::exp (-1 / (sr * (.004 + 3 * std::pow (T.cur[REL], 3.f))));
        double pr = 1, inc = 1, g = 0; const Sample* s = v.s;
        if (! v.live) { pr = std::pow (2.0, (T.cur[PITCH] + v.semi) / 12) * s->sr / sr; inc = v.stretch ? tempo() / s->bpm * T.cur[RATE] * s->sr / sr : pr * T.cur[RATE]; g = s->sr * .07; }
        const bool st = ! v.live && ! s->r.empty(); const double xf = v.loop && inc > 0 && v.a >= 256 ? 256 : 0;
        for (int i = 0; i < n; ++i) {
            if (v.delay > 0) { --v.delay; continue; }
            if (v.stage == 0) { v.env += at_; if (v.env >= 1) { v.env = 1; v.stage = 1; } } else if (v.stage == 1) { if ((v.holdLeft -= 1) <= 0) v.stage = 2; } else { v.env *= rl; if (v.env < 1e-4f) { v.active = false; return; } }
            float e = v.env * v.gain; if (v.killStep > 0) { v.kill -= v.killStep; if (v.kill <= 0) { v.active = false; return; } e *= v.kill; }
            float x, y;
            if (v.live) { x = il ? il[i] : 0; y = ir ? ir[i] : 0; }
            else {
                if (! v.stretch) {
                    x = herm (s->l, v.pos, s->frames); y = st ? herm (s->r, v.pos, s->frames) : x;
                    if (xf > 0 && v.b - v.pos < xf) { const float q = (float) ((v.b - v.pos) / xf); const double p2 = v.pos - (v.b - v.a); x = x * q + herm (s->l, p2, s->frames) * (1 - q); y = st ? y * q + herm (s->r, p2, s->frames) * (1 - q) : x; }
                } else {
                    if (! v.grainInit) { v.grainInit = true; v.g[0] = v.g[1] = v.pos; v.gp[0] = .5; v.gp[1] = 0; }
                    x = y = 0; const double gi = 1 / (g * sr / s->sr);
                    for (int k = 0; k < 2; ++k) { const double ph = v.gp[k]; const float w = .5f - .5f * (float) std::cos (2 * kPi * ph); const double p = v.g[k] + (ph - .5 * (ph >= .5 && v.g[k] == v.a ? 1 : 0)) / gi * pr; x += w * herm (s->l, p, s->frames); if (st) y += w * herm (s->r, p, s->frames);
                        v.gp[k] += gi; if (v.gp[k] >= 1) { v.gp[k] -= 1; v.g[k] = v.pos; } }
                    if (! st) y = x;
                }
                if (! v.loop) { const double d = (inc >= 0 ? v.b - v.pos : v.pos - v.a) / std::max (.05, std::fabs (inc)); if (d < 96) e *= (float) std::max (0.0, d / 96); }
                v.pos += inc;
                if (v.pos >= v.b || v.pos < v.a) { if (v.loop) { const double q = v.b - v.a; while (v.pos >= v.b) v.pos -= q; while (v.pos < v.a) v.pos += q; } else { L[i] += x * e; R[i] += y * e; v.active = false; return; } }
            }
            L[i] += x * e; R[i] += y * e;
        }
    }
    void strip (int t, float* L, float* R, int n) {
        Track& T = tr[t]; const float* c = T.cur; const float srf = (float) sr;
        // Filterhuellkurve im Kontrollraster
        const float dtc = n / srf; if (T.fstage == 0) { T.fenv += dtc / (.0007f + 4 * c[FATK] * c[FATK] * c[FATK]); if (T.fenv >= 1) { T.fenv = 1; T.fstage = 1; } } else T.fenv *= std::exp (-dtc / (.006f + 3 * c[FDEC] * c[FDEC] * c[FDEC]));
        const float cs0 = T.cutS, ct = std::min (1.f, std::max (0.f, c[CUT] + c[FENV] * T.fenv)); T.cutS += (ct - T.cutS) * .6f;
        const int ty = (int) c[FTYP]; const bool byp = ty < 2 && T.cutS > .995f && cs0 > .995f;
        if (c[DRIVE] > .001f) { const float g = 1 + c[DRIVE] * c[DRIVE] * 24, q = 1 / (1 + c[DRIVE] * 1.5f), m = std::min (1.f, c[DRIVE] * 8); for (int i = 0; i < n; ++i) { L[i] += (fastTanh (L[i] * g) * q - L[i]) * m; R[i] += (fastTanh (R[i] * g) * q - R[i]) * m; } }
        if (c[CRUSH] > .001f) { const float st = std::pow (1 - c[CRUSH] * .93f, 2.f), q = std::pow (2.f, 13 - c[CRUSH] * 10); for (int i = 0; i < n; ++i) { T.ch += st; if (T.ch >= 1) { T.ch -= std::floor (T.ch); T.cl = std::floor (L[i] * q + .5f) / q; T.cr = std::floor (R[i] * q + .5f) / q; } L[i] = T.cl; R[i] = T.cr; } }
        if (! byp) {
            const float k = 1.9f - 1.82f * c[RES]; const float g0 = std::tan ((float) kPi * std::min (.45f, cutHz (cs0) / srf)), g1 = std::tan ((float) kPi * std::min (.45f, cutHz (T.cutS) / srf)); const int kind = ty < 2 ? 0 : ty - 1;
            for (int i = 0; i < n; ++i) { const float g = g0 + (g1 - g0) * i / n; for (int ch = 0; ch < 2; ++ch) { float* X = ch ? R : L; float y = T.f1.tick (ch, X[i], g, k, kind); if (ty == 0) y = T.f2.tick (ch, fastTanh (y * .7f) * 1.4286f, g, 1.3f, 0); X[i] = y; } }
        }
        const double sp = samplesPerStep(); const double fp = playing ? pos : freeLfo;
        T.x1.process ((int) c[X1TYP], c[X1A], c[X1B], c[X1C], c[X1MIX], sp, fp, playing, L, R, n); T.x2.process ((int) c[X2TYP], c[X2A], c[X2B], c[X2C], c[X2MIX], sp, fp, playing, L, R, n);
        // Host-Makros: DJ-Filter, Pegel
        const float dj = filter[t]; T.djS += (dj - T.djS) * .2f;
        if (std::fabs (T.djS) > .01f) { const bool hp = T.djS > 0; const float a = std::fabs (T.djS), g = std::tan ((float) kPi * std::min (.45f, cutHz (hp ? a * .8f : 1 - a * .8f) / srf)); for (int i = 0; i < n; ++i) { L[i] = T.dj.tick (0, L[i], g, .9f, hp ? 1 : 0); R[i] = T.dj.tick (1, R[i], g, .9f, hp ? 1 : 0); } }
        bool any = false; for (auto& s : solo) any |= s; const bool aud = ! mute[t] && (! any || solo[t] || (t == 7 && prj->pat[curPattern].master8));
        const float vt = aud ? c[VOL] * c[VOL] * 1.5f * level[t] : 0.f, v0 = T.volS, p0 = T.panS; T.volS += (vt - v0) * .5f; if (T.volS < 1e-6f) T.volS = 0; T.panS += (c[PAN] - p0) * .5f; float pk = 0;
        for (int i = 0; i < n; ++i) { const float q = (float) i / n, v = v0 + (T.volS - v0) * q, p = p0 + (T.panS - p0) * q; L[i] *= v * std::min (1.f, 1 - p); R[i] *= v * std::min (1.f, 1 + p); if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) { L[i] = R[i] = 0; T.f1.reset(); T.f2.reset(); T.x1.type = T.x2.type = -1; } pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i]))); }
        T.quiet = pk > 1e-5f ? 0 : T.quiet + n; const float m = meter[t]; meter[t] = pk > m ? pk : m * (1 - .0015f * n / 32 * 4);
    }
    bool condition (int t, const Step& s, int64_t cyc) {
        const int c = s.cond; bool r = true; static const float pr[8] = {1,.1f,.25f,.33f,.5f,.67f,.75f,.9f};
        if (c == 0) r = true; else if (c < 8) r = rng.f() < pr[c];
        else if (c < 20) { static const int ab[12][2] = {{1,2},{2,2},{1,3},{2,3},{3,3},{1,4},{2,4},{3,4},{4,4},{1,8},{5,8},{8,8}}; r = cyc % ab[c-8][1] == ab[c-8][0] - 1; }
        else if (c == 20) r = fill; else if (c == 21) r = ! fill; else if (c == 22) return tr[t].lastCond; else if (c == 23) return ! tr[t].lastCond; else if (c == 24) r = cyc == 0; else r = cyc != 0;
        if (c != 0) tr[t].lastCond = r; return r;
    }
    void patternAt (double p) {
        if (songMode) { int tot = 0; for (auto& r : prj->song) { if (r.bars <= 0) break; tot += r.bars; }
            if (tot > 0) { int bar = (int) std::fmod (std::floor (p / 16 + 1e-6), (double) tot); if (bar < 0) bar = 0; for (int i = 0; i < kSongRows; ++i) { if (bar < prj->song[i].bars) { songRowNow = i; if (curPattern != prj->song[i].pattern) switchTo (prj->song[i].pattern); return; } bar -= prj->song[i].bars; } } }
        songRowNow = -1; if (nextPattern >= 0) { const int q = nextPattern; nextPattern = -1; switchTo (q); }
    }
    void switchTo (int p) { curPattern = std::min (kPatterns - 1, std::max (0, p)); for (auto& t : tr) { for (auto& x : t.lock) x = kNoLock; t.rtLeft = 0; } }

    void sequence (int n) {
        const double d = n / samplesPerStep(); const double barA = std::ceil (pos / 16 - 1e-9) * 16;
        if (barA < pos + d || pos == 0) patternAt (std::max (pos, barA));
        const Pattern& P = prj->pat[curPattern];
        for (int t = 0; t < kTracks; ++t) {
            const double sm = speedMul()[P.speed[t]], a = pos * sm, b = (pos + d) * sm; const int len = std::max (1, P.len[t]); if (a >= 0) stepNow[t] = (int) ((int64_t) std::floor (a) % len);
            for (int64_t k = (int64_t) std::floor (a) - 1; k <= (int64_t) std::floor (b) + 1; ++k) {
                if (k < 0) continue; const Step& s = P.steps[t][k % len]; if (! s.on) continue;
                const double tt = (double) k + s.micro / 48.0 + ((k & 1) ? P.swing * .5 : 0); const double te = k == 0 && tt < 0 ? 0 : tt; if (te < a || te >= b || k == skip[t]) continue;
                if (! condition (t, s, k / len)) continue;
                std::memcpy (tr[t].lock, s.lock, sizeof (s.lock)); evalTrack (t);
                if (s.on == 1) fire (t, std::min (n - 1, (int) ((te - a) / (b - a) * n)), s.vel / 127.f, 0, false);
            }
        }
        // Live-Puffer im Taktraster starten
        if (recMode > 0 && recW < 0) { const double rl = prj->recLen; const double e = std::ceil (pos / rl - 1e-9) * rl; if (e < pos + d) beginRec(); }
    }
    void beginRec() { recOnce = recMode == 1; recW = 0; recBusy = true; rec.frames = (int) std::min ((double) rec.l.size(), prj->recLen * samplesPerStep()); rec.bpm = tempo(); if (recOnce) recMode = 0; }

    void chunk (const float* il, const float* ir, float* oL, float* oR, float* const (*stems)[2], int off, int n) {
        for (int i = 0; i < n; ++i) oL[i] = oR[i] = 0; if (prj == nullptr) return;
        xs += (xfade - xs) * std::min (1.f, n / (float) (sr * .008)); if (std::fabs (xfade - xs) < 1e-4f) xs = xfade;
        if (playing) sequence (n); else { if (nextPattern >= 0) { const int q = nextPattern; nextPattern = -1; switchTo (q); } if (recMode == 1 && recW < 0) beginRec(); }
        const int pvr = preview.exchange (-1); if (pvr == -2) pv.active = false;
        const Pattern& P = prj->pat[curPattern]; float recL[kChunk] {}, recR[kChunk] {}; const int src = prj->recSrc;
        for (int t = 0; t < kTracks; ++t) {
            Track& T = tr[t]; evalTrack (t); float L[kChunk] {}, R[kChunk] {}; const bool mst = t == 7 && P.master8;
            if (mst) { for (int i = 0; i < n; ++i) { L[i] = oL[i]; R[i] = oR[i]; } killVoices (T); }
            else {
                while (T.rtLeft > 0 && T.rtNext < n) { const int k = T.rtTotal - T.rtLeft + 1; const float rv = T.cur[RVOL], q = (float) k / (T.rtTotal + 1); const float g = rv < 0 ? 1 + rv * q : 1 - rv * (1 - q); voice (t, std::max (0, (int) T.rtNext), T.trigGain * std::max (.05f, g)); T.rtNext += std::max (32.0, rtSteps()[(int) T.cur[RTIM]] * samplesPerStep()); --T.rtLeft; }
                T.rtNext -= n;
                bool act = false; for (auto& v : T.v) if (v.active) { act = true; render (T, v, il, ir, L, R, n); } if (act) T.quiet = 0;
                const Voice& v = T.v[T.cv]; playPos[t] = v.active && v.s ? (float) (v.pos / v.s->frames) : -1.f;
            }
            T.sinceTrig += n;
            if (T.quiet < sr * 5 || mst) strip (t, L, R, n); else meter[t] = 0;
            if (mst) for (int i = 0; i < n; ++i) { oL[i] = L[i]; oR[i] = R[i]; } else for (int i = 0; i < n; ++i) { oL[i] += L[i]; oR[i] += R[i]; }
            if (src == t + 2) for (int i = 0; i < n; ++i) { recL[i] = L[i]; recR[i] = R[i]; }
            else if (src == 1 && (int) T.cur[MODE] != BUFFER && ! mst) for (int i = 0; i < n; ++i) { recL[i] += L[i]; recR[i] += R[i]; }
            if (stems) { if (stems[t][0]) std::memcpy (stems[t][0] + off, L, sizeof (float) * (size_t) n); if (stems[t][1]) std::memcpy (stems[t][1] + off, R, sizeof (float) * (size_t) n); }
        }
        if (src == 0) for (int i = 0; i < n; ++i) { recL[i] = il ? il[i] : 0; recR[i] = ir ? ir[i] : 0; }
        if (recW >= 0) {
            for (int i = 0; i < n && recW < rec.frames; ++i, ++recW) { rec.l[(size_t) recW] = recL[i]; rec.r[(size_t) recW] = recR[i]; } recProg = rec.frames ? (float) recW / rec.frames : 0.f;
            if (recW >= rec.frames) { recW = -1; recBusy = false; if (recOnce) { recOnce = false; recDone = true; } }
        }
        if (pv.active) for (int i = 0; i < n; ++i) { const float x = herm (pv.s->l, pv.pos, pv.s->frames), y = pv.s->r.empty() ? x : herm (pv.s->r, pv.pos, pv.s->frames); oL[i] += x * .6f; oR[i] += y * .6f; pv.pos += pv.s->sr / sr; if (pv.pos >= pv.b) { pv.active = false; break; } }
        const float g = master * master * 1.25f * prj->gain; const float rel = (float) std::exp (-1 / (sr * .12)); float pk = 0;
        for (int i = 0; i < n; ++i) { ramp = std::min (1.f, ramp + (float) (1 / (sr * .01))); float x = oL[i] * g * ramp, y = oR[i] * g * ramp; const float p = std::max (std::fabs (x), std::fabs (y)); limEnv = std::max (p, limEnv * rel); if (limEnv > .9f) { const float q = .9f / limEnv; x *= q; y *= q; } oL[i] = x; oR[i] = y; pk = std::max (pk, std::max (std::fabs (x), std::fabs (y))); }
        const float m = meterMain; meterMain = pk > m ? pk : m * (1 - .006f * n / 32);
        const double d = n / samplesPerStep(); if (playing) pos += d; freeLfo += d;
    }
};
} // namespace kb
