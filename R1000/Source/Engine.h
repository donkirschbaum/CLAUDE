#pragma once
// R1000 - engine: 10 tracks (synth + sample layer), sequencer, sends and master chain. C++17, no dependencies.
#include "Factory.h"
#include "Trims.h"
#include <atomic>
#include <memory>
namespace r1 {
struct Smp { std::vector<float> l, r; float sr = 48000; bool stereo() const { return ! r.empty(); } };
inline const float divLen[11] = { .5f, 2 / 3.f, 1, 1.5f, 4 / 3.f, 2, 3, 8 / 3.f, 4, 6, 8 }; // in 16ths
inline const float rateLen[6] = { 4, 2, 4 / 3.f, 1, 2 / 3.f, .5f };
struct Ev { float pos; uint8_t t, v; float semi; };

struct Track {
    Voice v; const Smp* s = nullptr; double sp = 0; bool sOn = false; float sRev = 1, sEnv = 0, sDk = 1, sTail = 0, sTailR = 0, lastL = 0, lastR = 0; double sLo = 0, sHi = 0; int sMode = 0; float sNote = 0;
    Svf fl, fr; float ve = 1, vd = 1, gd = 0, grv = 0; float fe = 0, at = 1, ai = 1, vel = 1, gl = 0, gr = 0; float crH = 0, crHr = 0, crC = 0; std::vector<float> bl, br; int bw = 0; float ip = 0, ig = 0, igr = 0, ef = 0, es = 0; float peak = 0; float hitFlash = 0;
    float e[NTP] {}; uint8_t lkP[Locks] {}; float lkV[Locks] {}; int lkN = 0; long long k = 0; int step = 0; float note = 0; // e = effective values
    int subN = 0; double subT = 0, subI = 0; float subV = 0; int cyc = 0;
};
class Engine {
public:
    float p[NumPar] {}, target[NT * NTP] {}; bool hasTarget = false; uint8_t mem[MemSize] {};
    float sr = 48000; bool playing = false; double pos = 0, patStart = 0; int cur = 0, chainAt = 0, plays[NPat] {}; int only = -1; uint32_t seed = 1, salt = 0;
    Track t[NT]; std::vector<Ev>* log = nullptr; float pkL = 0, pkR = 0; double freePos = 0; float gr = 1;
    struct Live { float pos; int t; float v; }; Live live[32]; std::atomic<int> liveW { 0 };
    std::atomic<const Smp*> smp[NT] {};
    float *outL[NT] {}, *outR[NT] {}; bool sep = false; double limit = 1e18; // no step at or after this position

    Engine() { for (int i = 0; i < NumPar; ++i) p[i] = defVal (i); clearMem(); }
    void clearMem() { std::memset (mem, 0, sizeof mem); for (int i = 0; i < NPat * NT * NS; ++i) { mem[i * StepB + 1] = 100; mem[i * StepB + 2] = 1; mem[i * StepB + 3] = 64; } for (int i = 0; i < NPat * NT; ++i) mem[HdrAt + i * 3 + 1] = 3; for (int i = 0; i < NPat; ++i) mem[LenAt + i] = 16; mem[ChainAt] = 1; }
    void prepare (float s)
    {
        sr = s; for (auto& x : t) { x = Track(); x.v.prepare (sr); x.bl.assign ((size_t) (sr * .27f) + 64, 0); x.br = x.bl; } const int m = (int) (sr * 3.2f); dl.assign ((size_t) m, 0); dr = dl; dw = 0; dcur = 0; static const float L[8] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0617f, .0683f, .0797f }; for (int i = 0; i < 8; ++i) { rv[i].assign ((size_t) (L[i] * sr * 1.6f) + 8, 0); rl[i] = L[i]; rw[i] = 0; rz[i] = 0; }
        static const float A[4] = { .0047f, .0036f, .0127f, .0093f }; for (int i = 0; i < 4; ++i) { ap[i].assign ((size_t) (A[i] * sr) + 1, 0); aw[i] = 0; } pre.assign ((size_t) (sr * .22f) + 4, 0); pw = 0; roll.assign ((size_t) (sr * 1.6f) * 2, 0); rollW = rollN = rollI = 0; ce = 0; lg = 1; gate = 0; for (auto* f : { &ml, &mr, &dfl, &dfr, &wl }) f->clear(); duckE = 0; first = true; volS = -1; freePos = 0; mrng = Rng(); lfH = lfHr = lfC = rlp = 0; rollMode = 0; gr = 1; pkL = pkR = 0;
    }
    void start (bool on) { if (on == playing) return; playing = on; if (on) { pos = 0; std::fill (plays, plays + NPat, 0); chainAt = 0; locate (0); ++salt; } else for (auto& x : t) { x.subN = 0; x.lkN = 0; } }
    void host (double q) { if (std::abs (q - pos) > .12) { pos = q; locate (q); } else pos = q; }
    void trig (int i, float vel, float semi) { if (i < 0 || i >= NT) return; const int w = liveW.load(); live[w & 31] = { (float) (playing ? pos - patStart : -1), i, vel }; liveW = w + 1; prep (i); fire (i, vel, semi, 0); }
    void setTarget (const float* v) { hasTarget = v != nullptr; if (v) std::memcpy (target, v, sizeof target); }
    int patLen (int q) const { const int l = mem[LenAt + q]; return l < 1 ? 16 : std::min (l, NS); }
    int trkLen (int q, int i) const { const int l = mem[HdrAt + (q * NT + i) * 3]; return l < 1 ? patLen (q) : std::min (l, NS); }
    void panic() { for (auto& x : t) { x.v.stop(); x.sOn = false; } std::fill (dl.begin(), dl.end(), 0.f); std::fill (dr.begin(), dr.end(), 0.f); for (auto& b : rv) std::fill (b.begin(), b.end(), 0.f); }

    void process (float* L, float* R, int n) { int at = 0; while (at < n) { const int m = std::min (16, n - at); chunk (L + at, R + at, m, at); at += m; } }
private:
    std::vector<float> dl, dr, rv[8], ap[4], pre, roll; int dw = 0, rw[8] {}, aw[4] {}, pw = 0, rollW = 0, rollN = 0, rollI = 0; float dcur = 0, rl[8] {}, rz[8] {}, ce = 0, lg = 1, gate = 0, duckE = 0; Svf ml, mr, dfl, dfr, wl; bool first = true; float lfH = 0, lfHr = 0, lfC = 0, wob = 0, volS = 0; Rng mrng; int rollMode = 0; float rlp = 0;
    static float warp (float x, float s) { const float b = 2 * std::floor (x * .5f), y = x - b; return b + (y < 1 ? y * (1 + s) : 1 + s + (y - 1) * (1 - s)); }
    static double warpD (double x, double s) { const double b = 2 * std::floor (x * .5), y = x - b; return b + (y < 1 ? y * (1 + s) : 1 + s + (y - 1) * (1 - s)); }
    int chainLen() const { return std::clamp ((int) mem[ChainAt], 1, 32); }
    int chainPat (int i) const { return std::min ((int) mem[ChainAt + 1 + i], NPat - 1); }
    void rewind (double q) { for (int i = 0; i < NT; ++i) t[i].k = (long long) std::ceil ((q - patStart) / rateLen[std::min<int> (mem[HdrAt + (cur * NT + i) * 3 + 1], 5)] - 1e-6); }
    void locate (double q)
    {
        if (p[chainOn] > .5f) { double tot = 0; const int n = chainLen(); for (int i = 0; i < n; ++i) tot += patLen (chainPat (i)); const double r = std::floor (q / tot); double x = q - r * tot; int c = 0; std::fill (plays, plays + NPat, 0); for (int i = 0; i < n; ++i) plays[chainPat (i)] += (int) r; while (c < n - 1 && x >= patLen (chainPat (c)) - 1e-9) { x -= patLen (chainPat (c)); ++plays[chainPat (c)]; ++c; } chainAt = c; cur = chainPat (c); patStart = q - x; }
        else { cur = (int) p[pattern]; patStart = 0; std::fill (plays, plays + NPat, 0); }
        rewind (q); for (auto& x : t) { x.subN = 0; x.lkN = 0; }
    }
    void advance (double end) // pattern changes on bar lines, chains at the end of each pattern
    {
        const int len = patLen (cur);
        if (p[chainOn] > .5f) { if (end > patStart + len) { ++plays[cur]; chainAt = (chainAt + 1) % chainLen(); cur = chainPat (chainAt); patStart += len; for (auto& x : t) x.k = 0; } }
        else if (const int want = (int) p[pattern]; want != cur) { const double q = std::min (16, len), b = patStart + std::ceil ((pos - patStart) / q - 1e-9) * q; if (end > b) { cur = want; patStart = b; plays[cur] = 0; for (auto& x : t) x.k = 0; } }
    }
    void prep (int i) // effective values: panel > morph > locks
    {
        auto& x = t[i]; const float* b = p + i * NTP; const float m = hasTarget ? p[morph] : 0;
        if (m > 0) { const float* q = target + i * NTP; for (int k = 0; k < NTP; ++k) { const auto kd = tpar[k].kind; if (k == mute || k == solo) x.e[k] = b[k]; else x.e[k] = kd == Pick || kd == Int ? (m < .5f ? b[k] : q[k]) : kd == Log ? b[k] * std::pow (q[k] / b[k], m) : b[k] + (q[k] - b[k]) * m; } } else std::memcpy (x.e, b, sizeof x.e);
        for (int k = 0; k < x.lkN; ++k) if (x.lkP[k] < NTP) x.e[x.lkP[k]] = x.lkV[k];
    }
    void fire (int i, float vel, float semi, int slice)
    {
        auto& x = t[i]; const float* e = x.e; const float acc = std::pow (lim (vel, 0, 1), .35f + 1.5f * p[accent]); x.vel = acc; x.hitFlash = 1; const float ph = lfo (i); const int ld = (int) e[lfoDest]; const float la = e[lfoAmt] * ph;
        if (const int g = (int) e[choke]) for (int j = 0; j < NT; ++j) if (j != i && (int) p[j * NTP + choke] == g) { t[j].v.stop(); cut (t[j]); }
        const float dc = lim (e[decay] + (ld == 5 ? la * .5f : 0), 0, 1), a = lim (e[macA] + (ld == 4 ? la * .5f : 0), 0, 1); x.note = semi;
        if (e[engLev] > .001f) x.v.hit ((int) e[model], a, e[macB], e[macC], e[macD], dc, e[tune] + p[mtune] + semi, vel, hash (seed, (uint32_t) i, (uint32_t) x.k + salt * 977u)); else x.v.stop();
        cut (x); x.s = smp[i].load();
        if (x.s != nullptr && ! x.s->l.empty() && e[smpLev] > .001f)
        {
            const double N = (double) x.s->l.size(); x.sMode = (int) e[smpMode]; double lo = e[smpStart] * .98 * N, hi = N; if (x.sMode >= 3) { const int q = x.sMode == 3 ? 8 : 16; const int c = (((x.sMode == 3 ? slice / 2 : slice) + (int) (e[smpStart] * (float) q)) % q + q) % q; lo = N * c / q; hi = N * (c + 1) / q; }
            hi = lo + (hi - lo) * std::max (.004f, e[smpDec] * e[smpDec]); x.sLo = lo; x.sHi = hi; x.sRev = x.sMode == 1 ? -1.f : 1.f; x.sp = x.sMode == 1 ? hi - 2 : lo; x.sOn = true; x.sEnv = 1; x.sNote = semi;
        }
        { // decay also closes both layers: open from 35 % up, silent at 0
            const float q = dc / .35f; x.ve = std::min (1.f, dc / .03f); x.vd = q >= 1 ? 1.f : std::exp (-6.9f / (std::max (.0005f, .6f * q * q / (1 - q)) * sr)); }
        x.fe = 1; const float at = e[attack] * e[attack] * .6f; x.at = at > 0 ? 0.f : 1.f; x.ai = at > 0 ? 1 / (at * sr) : 1; if (i == 0) duckE = 1; if (e[sendR] * p[swR + i] > 0) gate = 1;
    }
    static void cut (Track& x) { if (x.sOn) { x.sTail += x.lastL; x.sTailR += x.lastR; x.sOn = false; } x.lastL = x.lastR = 0; }
    float lfo (int i) const { return fsin ((float) std::fmod ((playing ? pos : freePos) / divLen[(int) t[i].e[lfoRate]] , 1.)); }
    bool cond (int c, int cyc) const
    {
        const bool f = p[fill] > .5f; switch (c) { case 1: return f; case 2: return ! f; case 3: return cyc == 0; case 4: return cyc > 0; case 5: return cyc % 2 == 0; case 6: return cyc % 2 == 1; case 7: case 8: case 9: return cyc % 3 == c - 7; case 10: case 11: case 12: case 13: return cyc % 4 == c - 10; case 14: return cyc % 8 == 0; case 15: return cyc % 8 == 7; default: return true; }
    }
    int seq (int i, double inc, int n, float* vels, int* offs, int* sl) // hits inside this chunk
    {
        auto& x = t[i]; int c = 0; const uint8_t* h = mem + HdrAt + (cur * NT + i) * 3; const int len = trkLen (cur, i); const double sl16 = rateLen[std::min<int> (h[1], 5)], sw = p[swing] * .5, end = pos + inc;
        for (int guard = 0; guard < 8; ++guard)
        {
            if (patStart + (double) x.k * sl16 >= limit - 1e-6) break;
            const int cyc = (int) (x.k / len), r = (int) (x.k % len); int s = r; const uint32_t hh = hash (seed + salt * 31, (uint32_t) i * 131 + 7, (uint32_t) x.k + (uint32_t) (patStart * 7)); if (h[2] == 1) s = len - 1 - r; else if (h[2] == 2) { const int m = std::max (1, 2 * len - 2), q = (int) (x.k % m); s = q < len ? q : m - q; } else if (h[2] == 3) s = (int) ((hh >> 9) % (uint32_t) len);
            const uint8_t* b = mem + at (cur, i, s); const double off = ((double) b[3] - 64) / 100. + p[i * NTP + nudge] * .5 + p[human] * .16 * ((double) ((hh >> 4) & 255) / 127.5 - 1);
            const double te = patStart + warpD (std::max (0., (double) x.k * sl16 + off * sl16), sw); if (te >= end) break;
            ++x.k; x.step = s; const int cy = cyc + plays[cur]; const bool any = b[6] | b[9] | b[12] | b[15] | b[18] | b[21];
            const bool on = b[0] > 0 && (b[1] >= 100 || (int) ((hh >> 16) % 100) < b[1]) && cond (b[4], cy);
            if (on || (any && b[0] == 0)) { x.lkN = 0; if (any) for (int q = 0; q < Locks; ++q) if (const int a = b[6 + q * 3]; a > 0 && a <= NTP) { x.lkP[x.lkN] = (uint8_t) (a - 1); x.lkV[x.lkN++] = toVal (tpar[a - 1], (float) (b[7 + q * 3] | b[8 + q * 3] << 8) / 65535.f); } }
            if (! on) continue;
            float v = (float) b[0] / 127.f; v = lim (v * (1 + p[human] * .35f * ((float) ((hh >> 22) & 255) / 127.5f - 1)), .02f, 1); const int sub = std::clamp ((int) b[2], 1, 8); x.subN = sub - 1; x.subI = sl16 / sub; x.subT = te + x.subI; x.subV = v; x.cyc = s;
            if (c < 8) { vels[c] = v; offs[c] = std::clamp ((int) ((te - pos) / inc * n), 0, n - 1); sl[c++] = (int) (x.k - 1); }
        }
        while (x.subN > 0 && x.subT < end && c < 8) { vels[c] = x.subV * .92f; offs[c] = std::clamp ((int) ((x.subT - pos) / inc * n), 0, n - 1); sl[c++] = (int) (x.k - 1); x.subT += x.subI; --x.subN; }
        return c;
    }
    void chunk (float* L, float* R, int n, int at0)
    {
        float sl[16] {}, sr_[16] {}, xd[16] {}, xdr[16] {}, xr[16] {}, a[16], b[16], v0[16]; const double inc = (double) n * p[bpm] / 15. / sr; if (playing) advance (pos + inc);
        bool anySolo = false; for (int i = 0; i < NT; ++i) anySolo |= p[i * NTP + solo] > .5f; const float dkc = std::exp (-(float) n / (.09f * sr));
        for (int i = 0; i < NT; ++i)
        {
            auto& x = t[i]; prep (i); float vels[8]; int offs[8], slc[8]; const int hits = playing ? seq (i, inc, n, vels, offs, slc) : 0; if (hits) prep (i); const float* e = x.e;
            const float ph = lfo (i) * e[lfoAmt]; const int ld = (int) e[lfoDest]; const float bend = ld == 0 ? ph * 12 : 0; int done = 0; const float eg = e[engLev] * trim[(int) e[model]];
            for (int h = 0; h <= hits; ++h)
            {
                const int to = h < hits ? std::max (done, offs[h]) : n; if (to > done) { x.v.run (v0 + done, to - done, bend); for (int j = done; j < to; ++j) { a[j] = b[j] = v0[j] * eg; } if (x.sOn || x.sTail != 0 || x.sTailR != 0) sample (x, a, b, done, to, bend); for (int j = done; j < to; ++j) { float g = x.vel * x.ve; x.ve *= x.vd; if (x.at < 1) { g *= x.at; x.at += x.ai; } a[j] *= g; b[j] *= g; } done = to; }
                if (h < hits) { fire (i, vels[h], 0, slc[h]); if (log) log->push_back ({ (float) (pos + inc * offs[h] / n), (uint8_t) i, (uint8_t) (vels[h] * 127), x.e[tune] - p[i * NTP + tune] }); }
            }
            insert (x, a, b, n); color (x, a, b, n);
            float cut_ = e[cutoff]; const float fm = (e[fEnv] * x.fe * 60 + (ld == 1 ? ph * 48 : 0)) / 12; const int ft = (int) e[fType]; x.fe *= std::exp (-(float) n / ((.02f + .5f * e[decay]) * sr));
            if (ft != 0 || cut_ < 19500 || fm < 0) { cut_ = lim (cut_ * std::exp2 (fm), 20, 20000); const float q = .6f + e[reso] * e[reso] * 14; x.fl.set (cut_, q, sr); x.fr.g = x.fl.g; x.fr.k = x.fl.k; x.fr.n = x.fl.n; const float mk = 1 / (1 + e[reso] * .8f); for (int j = 0; j < n; ++j) { x.fl.run (a[j]); x.fr.run (b[j]); a[j] = mk * (ft == 0 ? x.fl.lp : ft == 1 ? x.fl.bp : ft == 2 ? x.fl.hp : x.fl.hp + x.fl.lp); b[j] = mk * (ft == 0 ? x.fr.lp : ft == 1 ? x.fr.bp : ft == 2 ? x.fr.hp : x.fr.hp + x.fr.lp); } }
            const bool aud = p[i * NTP + mute] < .5f && (! anySolo || p[i * NTP + solo] > .5f) && (only < 0 || only == i); float g = aud ? e[level] * e[level] * 1.1f : 0; g *= 1 - e[duck] * duckE * .95f; if (ld == 2) g *= lim (1 + ph, 0, 2);
            const float pn = lim (e[pan] + (ld == 3 ? ph : 0), -1, 1), tl = g * std::min (1.f, 1 - pn), tr = g * std::min (1.f, 1 + pn); if (first) { x.gl = tl; x.gr = tr; } const float dg = (tl - x.gl) / (float) n, dgr = (tr - x.gr) / (float) n; float pk = 0; const float wd = e[sendD] * p[swD + i], wr = e[sendR] * p[swR + i], cs = 1 - std::exp (-1 / (.004f * sr));
            for (int j = 0; j < n; ++j) { x.gd += cs * (wd - x.gd); x.grv += cs * (wr - x.grv); x.gl += dg; x.gr += dgr; a[j] *= x.gl; b[j] *= x.gr; pk = std::max (pk, std::max (std::abs (a[j]), std::abs (b[j]))); xd[j] += a[j] * x.gd; xdr[j] += b[j] * x.gd; xr[j] += (a[j] + b[j]) * x.grv; }
            const bool own = outL[i] != nullptr; if (own) for (int j = 0; j < n; ++j) { outL[i][at0 + j] = a[j]; outR[i][at0 + j] = b[j]; } if (! (own && sep)) for (int j = 0; j < n; ++j) { sl[j] += a[j]; sr_[j] += b[j]; }
            x.peak = std::max (pk, x.peak * .93f); x.hitFlash *= .97f;
        }
        first = false; duckE *= dkc; delay (sl, sr_, xd, xdr, n); reverb (sl, sr_, xr, n); master (sl, sr_, n); for (int j = 0; j < n; ++j) { L[j] = sl[j]; R[j] = sr_[j]; }
        if (playing) pos += inc; freePos += inc;
    }
    void sample (Track& x, float* a, float* b, int from, int to, float bend)
    {
        const float* e = x.e; const float g = e[smpLev]; const double inc = x.sOn && x.s ? (double) x.s->sr / sr * st (e[smpTune] + p[mtune] + x.sNote + bend) * x.sRev : 0;
        for (int j = from; j < to; ++j)
        {
            float l = 0, r = 0;
            if (x.sOn) { const auto& S = *x.s; const int N = (int) S.l.size(), i = (int) x.sp; if (i < 0 || i >= N - 1) x.sOn = false; else { const float f = (float) (x.sp - i); auto get = [&] (const std::vector<float>& d) { const float y0 = d[(size_t) std::max (0, i - 1)], y1 = d[(size_t) i], y2 = d[(size_t) (i + 1)], y3 = d[(size_t) std::min (N - 1, i + 2)]; const float c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * f + c2) * f + c1) * f + y1; };
                l = get (S.l); r = S.stereo() ? get (S.r) : l; const double left = x.sRev > 0 ? x.sHi - x.sp : x.sp - x.sLo; const float fd = (float) std::min (1., left / (S.sr * .004)); if (x.sMode != 2) { l *= std::max (0.f, fd); r *= std::max (0.f, fd); } l *= g; r *= g; x.lastL = l; x.lastR = r; x.sp += inc; if (x.sRev > 0 ? x.sp >= x.sHi : x.sp <= x.sLo) { if (x.sMode == 2 && x.sHi - x.sLo > 32) { x.sp -= x.sHi - x.sLo; } else { x.sOn = false; } } } }
            if (x.sTail != 0 || x.sTailR != 0) { l += x.sTail; r += x.sTailR; x.sTail *= .985f; x.sTailR *= .985f; if (std::abs (x.sTail) + std::abs (x.sTailR) < 1e-6f) x.sTail = x.sTailR = 0; }
            a[j] += l; b[j] += r;
        }
        if (x.sMode == 2 && x.sOn) { x.sEnv *= std::exp (-(float) (to - from) / ((.05f + 3 * e[decay] * e[decay]) * sr)); for (int j = from; j < to; ++j) { const float d = x.sEnv; a[j] = v0mix (a[j], d); b[j] = v0mix (b[j], d); } if (x.sEnv < .002f) x.sOn = false; }
    }
    static float v0mix (float v, float d) { return v * d; }
    void insert (Track& x, float* a, float* b, int n)
    {
        const int ty = (int) x.e[insType]; if (ty == 0) return; const float am = x.e[insAmt], co = x.e[insCol]; const int N = (int) x.bl.size();
        auto rd = [&] (const std::vector<float>& d, float del) { float q = (float) x.bw - del; if (q < 0) q += (float) N; const int i = (int) q; const float f = q - (float) i; const float y = d[(size_t) i], z = d[(size_t) (i + 1 >= N ? 0 : i + 1)]; return y + (z - y) * f; };
        for (int j = 0; j < n; ++j)
        {
            float l = a[j], r = b[j];
            if (ty == 1 || ty == 6) { x.ip += (ty == 1 ? .05f + 1.8f * co * co : .3f + co * 2) / sr; x.ip -= std::floor (x.ip); const float base = ty == 1 ? .0008f : .011f, dep = ty == 1 ? .0045f : .005f, fb = ty == 1 ? .75f * am : .1f; const float d1 = (base + dep * (.5f + .5f * fsin (x.ip))) * sr, d2 = (base + dep * (.5f + .5f * fsin (x.ip + .25f))) * sr; const float y = rd (x.bl, d1), z = rd (x.br, d2); x.bl[(size_t) x.bw] = l + y * fb; x.br[(size_t) x.bw] = r + z * fb; l += y * am; r += z * am; l *= 1 - .3f * am; r *= 1 - .3f * am; }
            else if (ty == 2) { x.ip += 30 * std::pow (90.f, co) / sr; x.ip -= std::floor (x.ip); const float m = fsin (x.ip) * 1.3f; l += (l * m - l) * am; r += (r * m - r) * am; }
            else if (ty == 3) { const float d = sr / (55 * std::pow (24.f, co)); const float y = rd (x.bl, d), z = rd (x.br, d); x.ig += .45f * (y - x.ig); x.igr += .45f * (z - x.igr); x.bl[(size_t) x.bw] = l + x.ig * (.8f + .19f * am); x.br[(size_t) x.bw] = r + x.igr * (.8f + .19f * am); l += (y * .8f - l * .4f) * am; r += (z * .8f - r * .4f) * am; }
            else if (ty == 4) { const float g = 1 + 7 * am, o = co * .25f; l += (fsin (l * g * .25f + o) - fsin (o) - l) * std::min (1.f, am * 2); r += (fsin (r * g * .25f + o) - fsin (o) - r) * std::min (1.f, am * 2); }
            else { const float d = (.03f + .22f * co) * sr; const float y = rd (x.bl, d), z = rd (x.br, d); x.ig += .5f * (y - x.ig); x.igr += .5f * (z - x.igr); x.bl[(size_t) x.bw] = l + x.ig * .45f * am; x.br[(size_t) x.bw] = r + x.igr * .45f * am; l += y * am * .8f; r += z * am * .8f; }
            if (++x.bw >= N) x.bw = 0; a[j] = l; b[j] = r;
        }
    }
    void color (Track& x, float* a, float* b, int n)
    {
        const float dv = x.e[drive], cr = x.e[crush], pc = x.e[comp];
        if (pc > 0) { const float cf = 1 - std::exp (-1 / (.0008f * sr)), cs = 1 - std::exp (-1 / (.03f * sr)), rf = 1 - std::exp (-1 / (.02f * sr)); for (int j = 0; j < n; ++j) { const float m = std::max (std::abs (a[j]), std::abs (b[j])); x.ef += (m > x.ef ? cf : rf) * (m - x.ef); x.es += cs * (m - x.es); const float g = (1 + pc * 2.2f * lim ((x.ef - x.es) / (x.ef + .01f), -.4f, 1)) * (1 + .5f * pc / (1 + 4 * x.es)); a[j] *= g; b[j] *= g; } }
        if (dv > 0) { const float g = 1 + dv * dv * 24, mk = 1 / std::pow (g, .62f), bi = dv * .12f, o = ftanh (bi); for (int j = 0; j < n; ++j) { a[j] = (ftanh (a[j] * g + bi) - o) * mk * 1.15f; b[j] = (ftanh (b[j] * g + bi) - o) * mk * 1.15f; } }
        if (cr > 0) { const float st_ = 1 / (1 + cr * cr * 30 * sr / 48000), q = std::exp2 (14 - 11 * cr); for (int j = 0; j < n; ++j) { x.crC += st_; if (x.crC >= 1) { x.crC -= 1; x.crH = std::floor (a[j] * q + .5f) / q; x.crHr = std::floor (b[j] * q + .5f) / q; } a[j] = x.crH; b[j] = x.crHr; } }
    }
    void delay (float* L, float* R, const float* il, const float* ir, int n)
    {
        const int N = (int) dl.size(); const float want = std::min ((float) N - 4, p[dSync] > .5f ? divLen[(int) p[dTime]] * 15 / p[bpm] * sr : p[dMs] * .001f * sr); if (dcur == 0) dcur = want; const float f = p[dFb] * .96f, pp = p[dWide], lv = p[dLev] * 1.1f; const float fc = 500 * std::pow (28.f, p[dTone]); dfl.set (fc, .6f, sr); dfr.set (fc, .6f, sr);
        for (int j = 0; j < n; ++j) { dcur += (want - dcur) * .0006f; float q = (float) dw - dcur; if (q < 0) q += (float) N; const int i = (int) q, i2 = i + 1 >= N ? 0 : i + 1; const float x = q - (float) i; const float y = dl[(size_t) i] + (dl[(size_t) i2] - dl[(size_t) i]) * x, z = dr[(size_t) i] + (dr[(size_t) i2] - dr[(size_t) i]) * x; dfl.run (y); dfr.run (z); const float a = dfl.lp, b = dfr.lp, m = .5f * (il[j] + ir[j]);
            dl[(size_t) dw] = ftanh (il[j] + (m * 1.6f - il[j]) * pp + f * (a + (b - a) * pp)); dr[(size_t) dw] = ftanh (ir[j] * (1 - pp) + f * (b + (a - b) * pp)); if (++dw >= N) dw = 0; L[j] += y * lv; R[j] += z * lv; }
    }
    void reverb (float* L, float* R, const float* in, int n)
    {
        const int ty = (int) p[rType]; static const float sz[4] = { .62f, 1.45f, 1.f, .8f }; const float s = sz[ty], rt = ty == 3 ? 1.2f : (.15f + 7 * p[rSize] * p[rSize]) * (ty == 1 ? 1.5f : 1); const float dmp = lim ((.08f + .85f * p[rTone]) * (48000 / sr), .02f, .98f); int len[8]; float g[8]; for (int i = 0; i < 8; ++i) { len[i] = std::min ((int) rv[i].size() - 1, (int) (rl[i] * s * sr)); g[i] = std::pow (.001f, rl[i] * s / rt); }
        const int pd = 1 + (int) (p[rPre] * .2f * sr); const float lv = p[rLev] * .62f, gd = std::exp (-1 / ((.04f + .3f * p[rSize]) * sr)); const int PN = (int) pre.size();
        for (int j = 0; j < n; ++j)
        {
            pre[(size_t) pw] = in[j]; int q = pw - pd; if (q < 0) q += PN; float x = pre[(size_t) q] + 1e-18f; if (++pw >= PN) pw = 0; rlp += .02f * (x - rlp); x -= rlp;
            for (int k = 0; k < 4; ++k) { auto& b = ap[k]; float& y = b[(size_t) aw[k]]; const float o = y - .62f * x; y = x + .62f * o; x = o; if (++aw[k] >= (int) b.size()) aw[k] = 0; }
            float o[8], sum = 0; for (int k = 0; k < 8; ++k) { int r = rw[k] - len[k]; if (r < 0) r += (int) rv[k].size(); rz[k] += dmp * (rv[k][(size_t) r] - rz[k]); o[k] = rz[k] * g[k]; sum += o[k]; } sum *= .25f;
            for (int k = 0; k < 8; ++k) { rv[k][(size_t) rw[k]] = x * .35f + o[k] - sum; if (++rw[k] >= (int) rv[k].size()) rw[k] = 0; }
            float l = o[0] + o[2] - o[4] + o[6], r = o[1] + o[3] - o[5] + o[7]; if (ty == 3) { gate *= gd; const float e = gate > .25f ? 1.6f : gate * 6.4f; l *= e; r *= e; } L[j] += l * lv; R[j] += r * lv;
        }
    }
    void master (float* L, float* R, int n)
    {
        const int N = (int) roll.size() / 2, md = (int) p[stutter]; static const float rl_[6] = { 0, 4, 2, 1, .5f, .25f };
        if (md != rollMode) { if (md > 0) { rollN = std::min (N - 1, (int) (rl_[md] * 15 / p[bpm] * sr)); if (rollMode == 0) rollI = 0; } rollMode = md; }
        for (int j = 0; j < n; ++j) { if (md == 0) { roll[(size_t) rollW * 2] = L[j]; roll[(size_t) rollW * 2 + 1] = R[j]; if (++rollW >= N) rollW = 0; } else { int q = rollW - rollN + rollI; while (q < 0) q += N; q %= N; const float f = std::min (1.f, (float) std::min (rollI, rollN - 1 - rollI) / 48.f); L[j] = roll[(size_t) q * 2] * f; R[j] = roll[(size_t) q * 2 + 1] * f; if (++rollI >= rollN) rollI = 0; } }
        const float c = p[mCut]; if (std::abs (c) > .01f) { const float q = .7f + p[mRes] * p[mRes] * 9, f = c < 0 ? 20000 * std::pow (.003f, -c) : 20 * std::pow (450.f, c); ml.set (f, q, sr); mr.set (f, q, sr); for (int j = 0; j < n; ++j) { ml.run (L[j]); mr.run (R[j]); L[j] = c < 0 ? ml.lp : ml.hp; R[j] = c < 0 ? mr.lp : mr.hp; } }
        if (const float d = p[mDrive]; d > 0) { const float g = 1 + d * d * 14, mk = 1 / std::pow (g, .6f); for (int j = 0; j < n; ++j) { L[j] = ftanh (L[j] * g) * mk * 1.08f; R[j] = ftanh (R[j] * g) * mk * 1.08f; } }
        if (const float d = p[mLofi]; d > 0) { const float stp = 1 / (1 + d * 5 * sr / 48000), q = std::exp2 (13 - 7 * d); wl.set (18000 * std::pow (.2f, d), .7f, sr); for (int j = 0; j < n; ++j) { lfC += stp; if (lfC >= 1) { lfC -= 1; lfH = std::floor (L[j] * q + .5f) / q; lfHr = std::floor (R[j] * q + .5f) / q; } const float cr = playing && mrng.f() < .00012f ? mrng.b() * .12f * d : 0; L[j] += (lfH - L[j]) * std::min (1.f, d * 2) + cr; R[j] += (lfHr - R[j]) * std::min (1.f, d * 2) + cr * .7f; } }
        const float th = std::pow (10.f, -p[mComp] * 24 / 20), ra = .75f * std::min (1.f, p[mComp] * 3), ca = 1 - std::exp (-1 / (.006f * sr)), cr = 1 - std::exp (-1 / (.11f * sr)), mk = std::pow (1 / th, ra * .55f), w = p[mWidth] * 2; const float vt = p[volume] * p[volume] * 1.5f; if (volS < 0) volS = vt; const float dv = (vt - volS) / (float) n; const float rel = 1 - std::exp (-1 / (.08f * sr)); float pl = 0, pr = 0;
        for (int j = 0; j < n; ++j)
        {
            float l = L[j], r = R[j]; const float m = std::max (std::abs (l), std::abs (r)); ce += (m > ce ? ca : cr) * (m - ce); if (ce > th && ra > 0) { const float g = std::pow (th / ce, ra); l *= g; r *= g; gr = g; } else gr = 1; l *= mk; r *= mk;
            const float mid = .5f * (l + r), sd = .5f * (l - r) * w; volS += dv; l = (mid + sd) * volS; r = (mid - sd) * volS; const float q = std::max (std::abs (l), std::abs (r)) * lg; if (q > .92f) lg *= .92f / q; else lg += rel * (1 - lg); l *= lg; r *= lg; l = lim (l, -.98f, .98f); r = lim (r, -.98f, .98f); L[j] = l; R[j] = r; pl = std::max (pl, std::abs (l)); pr = std::max (pr, std::abs (r));
        }
        pkL = std::max (pl, pkL * .96f); pkR = std::max (pr, pkR * .96f);
    }
};
// Offline render: `only` = track index for a stem, -1 for the full mix. loop = tails are folded back to the start for seamless loops.
struct Render {
    Engine e; int bars = 4; double total = 0; long long len = 0, done = 0, tail = 0; std::vector<float> l, r; std::vector<Ev> ev; bool loop = true;
    void begin (const float* p, const float* target, const uint8_t* mem, float sr, int bars_, int only, bool loop_, bool masterFx)
    {
        std::memcpy (e.p, p, sizeof e.p); std::memcpy (e.mem, mem, sizeof e.mem); e.setTarget (target); e.p[follow] = 0; e.p[stutter] = 0; e.only = only; if (only >= 0) { for (int i = 0; i < NT; ++i) { e.p[i * NTP + solo] = 0; e.p[i * NTP + mute] = 0; } } if (! masterFx) { e.p[mCut] = e.p[mDrive] = e.p[mComp] = e.p[mLofi] = 0; e.p[mWidth] = .5f; }
        e.prepare (sr); e.salt = 0; e.log = &ev; bars = bars_; loop = loop_; len = (long long) std::llround (240. / e.p[bpm] * bars * sr); tail = (long long) (sr * 4); done = 0; l.assign ((size_t) (len + tail), 0); r = l; ev.clear(); e.limit = bars * 16.; e.start (true); e.salt = 1;
    }
    bool step (int blocks) // true while there is work left
    {
        for (int b = 0; b < blocks && done < len + tail; ++b) { long long n = std::min<long long> (256, len + tail - done); if (done < len) n = std::min (n, len - done); if (done >= len) { e.log = nullptr; if (e.playing) e.start (false); } e.process (l.data() + done, r.data() + done, (int) n); done += n; }
        if (done < len + tail) return true;
        if (loop) { for (long long i = 0; i < tail; ++i) { l[(size_t) (i % len)] += l[(size_t) (len + i)]; r[(size_t) (i % len)] += r[(size_t) (len + i)]; } l.resize ((size_t) len); r.resize ((size_t) len); }
        else { long long end = len + tail; while (end > len && std::abs (l[(size_t) end - 1]) + std::abs (r[(size_t) end - 1]) < 1e-4f) --end; l.resize ((size_t) end); r.resize ((size_t) end); for (int i = 0; i < 480 && i < end; ++i) { if (end > len) { l[(size_t) (end - 1 - i)] *= (float) i / 480; r[(size_t) (end - 1 - i)] *= (float) i / 480; } } }
        float m = 0; for (size_t i = 0; i < l.size(); ++i) m = std::max (m, std::max (std::abs (l[i]), std::abs (r[i]))); if (m > .99f) { const float g = .99f / m; for (auto& x : l) x *= g; for (auto& x : r) x *= g; } return false;
    }
};
inline const uint8_t midiNote[NT] = { 36, 38, 45, 48, 37, 39, 42, 46, 49, 51 };
inline std::vector<uint8_t> midiFile (const std::vector<Ev>& ev, float tempo, int only) // type 0, 96 ticks per quarter
{
    struct M { int t; uint8_t a, b, c; }; std::vector<M> m; for (auto& e : ev) if (only < 0 || e.t == only) { const int k = (int) std::lround (e.pos * 24); const uint8_t n = midiNote[e.t]; m.push_back ({ k, 0x99, n, (uint8_t) std::max<int> (1, e.v) }); m.push_back ({ k + 10, 0x89, n, 0 }); } std::stable_sort (m.begin(), m.end(), [] (const M& a, const M& b) { return a.t < b.t; });
    std::vector<uint8_t> d; auto var = [&] (int v) { uint8_t b[4]; int n = 0; do b[n++] = (uint8_t) (v & 127); while (v >>= 7); while (n--) d.push_back ((uint8_t) (b[n] | (n ? 128 : 0))); };
    const int us = (int) std::lround (60e6 / tempo); for (int x : { 0, 0xFF, 0x51, 3, us >> 16 & 255, us >> 8 & 255, us & 255 }) d.push_back ((uint8_t) x); int at = 0; for (auto& x : m) { var (x.t - at); at = x.t; d.push_back (x.a); d.push_back (x.b); d.push_back (x.c); } for (int x : { 0, 0xFF, 0x2F, 0 }) d.push_back ((uint8_t) x);
    std::vector<uint8_t> o = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96, 'M', 'T', 'r', 'k' }; for (int s : { 24, 16, 8, 0 }) o.push_back ((uint8_t) (d.size() >> s)); o.insert (o.end(), d.begin(), d.end()); return o;
}
constexpr int NumMeters = 64;
inline void meters (Engine& E, float* M) // master peaks, transport, per track: peak, step, flash; the last four live hits
{
    M[0] = E.pkL; M[1] = E.pkR; M[2] = E.playing; M[3] = (float) E.cur; M[4] = (float) E.chainAt; M[5] = (float) (E.pos - E.patStart); const int w = E.liveW.load(); M[6] = (float) w; M[7] = E.gr;
    for (int i = 0; i < NT; ++i) { M[8 + i] = E.t[i].peak; M[18 + i] = E.playing ? (float) E.t[i].step : -1; M[28 + i] = E.t[i].hitFlash; }
    for (int i = 0; i < 4; ++i) { const auto& l = E.live[(w - 1 - i) & 31]; M[40 + i * 3] = l.pos; M[41 + i * 3] = (float) l.t; M[42 + i * 3] = l.v; }
}
}
