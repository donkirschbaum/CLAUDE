// KNETWERK - audio engine: 4 tracks, each Source > Grain > Filter > Color > Space > Mixer, with 4 modulators and a step sequencer
#pragma once
#include "Library.h"
namespace kw {
constexpr int CT = 16;                                            // control interval in samples
inline float clampf (float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float semi (float s) { return std::exp2 (s / 12); }
inline float softclip (float x) { x = clampf (x, -3, 3); return x * (27 + x * x) / (27 + 9 * x * x); }

struct UserSound { std::vector<int16_t> d; int n = 0; float sr = 44100; std::string name; int ver = 0; };

struct Voice
{
    bool on = false, gate = false, kill = false, loop = false, rev = false; double u = 0; float env = 0, atk = 0, note = 0, vel = 1; int src = 0 /*0 tape, 1 key, 2 seq*/, key = -1, age = 0;
};
struct Grain { bool on = false, rev = false; double p = 0; float inc = 1, ph = 0, dph = 0, gl = 0, gr = 0; };

struct Svf2 { float a[2] {}, b[2] {}; void run (int c, float x, float g, float k, float& lp, float& bp, float& hp) { const float a1 = 1 / (1 + g * (g + k)), v3 = x - b[c], v1 = a1 * a[c] + g * a1 * v3, v2 = b[c] + g * v1; a[c] = 2 * v1 - a[c]; b[c] = 2 * v2 - b[c]; bp = v1; lp = v2; hp = x - k * v1 - v2; } };

struct Track
{
    float V[kTrack] {};                                           // current values after modulation
    Voice v[10]; int age = 0; long lastLoop = -1; bool tapeRun = false;
    std::vector<float> gb; int gm = 0, gw = 0; Grain g[32]; double gt = 0; int active = 0;
    Svf2 f[8]; float cut = .7f, fol = 0; std::vector<float> cb; int cw = 0, cbm = 0; float cz[2] {}; float combD[2] { 100, 100 };
    float hold[2] {}, hc = 0, tl[2] {}, comp = 1, dcx[2] {}, dcy[2] {};
    std::vector<float> db; int dm = 0, dw = 0; float dt = 0, dz[2] {};
    std::vector<float> rb[8]; int rn[8] {}, rp[8] {}; float rz[8] {}; std::vector<float> sb; int sw = 0; float sph = 0, shz = 0;
    float gl = 0, gr = 0, peak = 0; double drift = 0; float dv = 0, dtgt = 0;
    float mo[kMods] {}, menv[kMods] {}, mrA[kMods] {}, mrB[kMods] {}; double mph[kMods] {}; long mcyc[kMods] {}; bool matt[kMods] {};
    Step st[kSteps]; long seqIdx = -1; double trigAt = 0, offAt = -1; bool pend = false; int cur = -1, pp = 1; bool trig = false;
    Rng r; std::vector<float> xb, dr; UserSound user;
    std::vector<int16_t> rec; int recN = 0; std::atomic<int> recOn { 0 };          // 0 off, 1 input, 2 master
};

class Engine
{
public:
    std::atomic<float> norm[kParams]; Track t[kTracks]; Library& lib = Library::get();
    float sr = 44100, bpm = 120, hostBpm = 0; double beat = 0, clock = 0; std::atomic<bool> playing { false }; std::atomic<int> focus { 0 };
    float outPk[2] {}; float limG = 1; std::atomic<int> recDone { -1 };
    static constexpr int kRecSec = 16;

    Engine() { for (int i = 0; i < kParams; ++i) norm[i] = toNorm (def (i), def (i).def); for (int k = 0; k < kTracks; ++k) t[k].r.seed ((uint32_t) k + 11); }
    float val (int i) const { return toVal (def (i), norm[i].load (std::memory_order_relaxed)); }
    void prepare (double rate)
    {
        sr = (float) rate; int m = 1; while (m < 3 * sr) m <<= 1; int g = 1; while (g < 5 * sr) g <<= 1;
        static const float L[8] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0617f, .0683f, .0797f };
        for (auto& k : t) { k.dm = m - 1; k.db.assign ((size_t) m * 2, 0); k.gm = g - 1; k.gb.assign ((size_t) g * 2, 0); k.cbm = 8191; k.cb.assign (8192 * 2, 0); for (int i = 0; i < 8; ++i) { k.rn[i] = (int) (L[i] * sr); k.rb[i].assign ((size_t) k.rn[i], 0); k.rp[i] = 0; k.rz[i] = 0; } k.sb.assign (8192, 0); k.xb.assign (CT * 2, 0); k.dr.assign (CT * 2, 0); k.rec.assign ((size_t) (kRecSec * sr) * 2, 0); k.recOn = 0; k.gw = k.dw = 0; k.dt = 0; }
        reset();
    }
    void reset() { for (auto& k : t) { for (auto& v : k.v) v.on = false; for (auto& g : k.g) g.on = false; k.tapeRun = false; k.lastLoop = -1; k.seqIdx = -1; k.pend = false; k.offAt = -1; } }
    void setPlaying (bool p) { if (p == playing) return; playing = p; if (p) { if (hostBpm <= 0) beat = 0; for (auto& k : t) { k.seqIdx = -1; k.lastLoop = -1; k.tapeRun = false; k.pend = false; k.offAt = -1; k.pp = 1; } } else for (auto& k : t) { k.cur = -1; k.tapeRun = false; for (auto& v : k.v) if (v.src != 1) v.gate = false; } }
    void hostSync (bool on, double ppq, double tempo) { hostBpm = (float) tempo; if (on && ! playing) setPlaying (true); else if (! on && playing) setPlaying (false); if (on) beat = ppq; }
    Sound soundOf (int k) const { const int i = (int) t[k].V[SMP]; if (i < kLib) return lib.sound (i); Sound s; const auto& u = t[k].user; if (u.n > 0) { s.d = u.d.data(); s.n = u.n; s.sr = u.sr; } s.kind = OWN; return s; }

    // ---- key and scale ----
    bool key = true; int root = 0, mask = 0x5AD;
    float quant (float s) const { if (! key) return s; const int c = (int) std::floor (s + .5f); for (int d = 0; d < 7; ++d) { if (mask >> (((c - d) % 12 + 12) % 12) & 1) return (float) (c - d); if (mask >> (((c + d) % 12 + 12) % 12) & 1) return (float) (c + d); } return s; }
    float rootShift() const { return key ? (float) (root > 6 ? root - 12 : root) : 0; }

    void noteOn (int ch, int n, float vel) { const int m = (int) val (MIDITO); for (int k = 0; k < kTracks; ++k) if (m == 2 || (m == 1 ? k == ch : k == focus)) { const Sound q = soundOf (k); const float d = (float) (n - (q.kind == TONAL || q.kind == PLUCK || q.kind == PHRASE ? 48 : 60)); start (k, key ? quant (d - rootShift()) : d, vel, 1, n); } }
    void noteOff (int, int n) { for (auto& k : t) for (auto& v : k.v) if (v.on && v.src == 1 && v.key == n) v.gate = false; }
    void allOff() { for (auto& k : t) for (auto& v : k.v) if (v.src == 1) v.gate = false; }

    void process (const float* const* in, float* oL, float* oR, float* (*stems)[2], int n)
    {
        for (int i = 0; i < n;) { const int m = std::min (CT, n - i); const float* ip[2] = { in ? in[0] + i : nullptr, in ? in[1] + i : nullptr }; tick (ip, oL + i, oR + i, stems, i, m); i += m; }
    }
private:
    void start (int k, float s, float vel, int src, int keyNo)
    {
        auto& T = t[k]; const Sound snd = soundOf (k); if ((int) T.V[MODE] == 2) { fire (T); return; } if (snd.n == 0) return; const bool mono = (int) T.V[MODE] == 0; Voice* b = nullptr;
        if (mono) for (auto& v : T.v) if (v.on) { v.kill = true; v.gate = false; }
        for (auto& v : T.v) if (! v.on) { b = &v; break; } if (! b) { b = &T.v[0]; for (auto& v : T.v) if (v.age < b->age) b = &v; }
        *b = Voice(); b->on = b->gate = true; b->note = s; b->vel = vel; b->src = src; b->key = keyNo; b->age = ++T.age; b->loop = T.V[LOOP] > .5f || src == 0; b->rev = T.V[SPEED] < 0; fire (T);
    }
    static void fire (Track& T) { for (int m = 0; m < kMods; ++m) T.matt[m] = true; T.trig = true; }
    static float herm (const int16_t* d, int n, double p, int c) { const int i = (int) p; const float f = (float) (p - i); auto at = [&] (int k) { return (float) d[(size_t) (k < 0 ? 0 : k >= n ? n - 1 : k) * 2 + (size_t) c]; }; const float a = at (i - 1), b = at (i), e = at (i + 1), g = at (i + 2), c1 = .5f * (e - a), c2 = a - 2.5f * b + 2 * e - .5f * g, c3 = .5f * (g - a) + 1.5f * (b - e); return (((c3 * f + c2) * f + c1) * f + b) * (1.f / 32768); }

    void tick (const float* const* in, float* oL, float* oR, float* (*stems)[2], int off, int n)
    {
        bpm = hostBpm > 0 ? hostBpm : val (BPM); key = val (KEYON) > .5f; root = (int) val (ROOT); mask = kScaleMask[(int) val (SCALE)]; const double db = bpm / 60. / sr * n; if (playing) clock = beat; const float swing = val (SWING);
        for (int i = 0; i < n; ++i) oL[i] = oR[i] = 0; bool solo = false; for (int k = 0; k < kTracks; ++k) solo |= val (pid (k, SOLO)) > .5f;
        for (int k = 0; k < kTracks; ++k)
        {
            auto& T = t[k]; mods (k, n); seq (k, swing); source (k, in, n); grain (T, n); filter (T, n); color (T, n); space (T, n);
            const bool mute = T.V[MUTE] > .5f || (solo && T.V[SOLO] < .5f); const float lv = mute ? 0 : T.V[LEVEL] * T.V[LEVEL], pn = (T.V[PAN] + 1) * .785398f, gl = lv * std::cos (pn) * 1.4142f, gr = lv * std::sin (pn) * 1.4142f; float pk = 0;
            for (int i = 0; i < n; ++i) { T.gl += (gl - T.gl) * .01f; T.gr += (gr - T.gr) * .01f; float x[2] = { T.xb[(size_t) i * 2], T.xb[(size_t) i * 2 + 1] }; for (int c = 0; c < 2; ++c) { if (! (std::fabs (x[c]) < 50)) { x[c] = 0; heal (T); } const float y = x[c] - T.dcx[c] + .9985f * T.dcy[c]; T.dcx[c] = x[c]; T.dcy[c] = y; x[c] = y; } const float l = x[0] * T.gl, r = x[1] * T.gr; oL[i] += l; oR[i] += r; pk = std::max (pk, std::max (std::fabs (l), std::fabs (r))); if (stems && stems[k][0]) { stems[k][0][off + i] = l; stems[k][1][off + i] = r; } }
            T.peak = std::max (pk, T.peak * .9985f);
        }
        const float mv = val (MASTER), mg = mv * mv * 1.5f; const float rel = 1 - std::exp (-1 / (.15f * sr));
        for (int i = 0; i < n; ++i)
        {
            float l = oL[i] * mg, r = oR[i] * mg; const float p = std::max (std::fabs (l), std::fabs (r)), want = p > .85f ? .85f / p : 1; limG += (want - limG) * (want < limG ? .2f : rel); l *= limG; r *= limG;
            auto top = [] (float x) { const float a = std::fabs (x); return a < .85f ? x : (x < 0 ? -1.f : 1.f) * (.85f + .13f * std::tanh ((a - .85f) / .13f)); }; oL[i] = top (l); oR[i] = top (r); outPk[0] = std::max (std::fabs (oL[i]), outPk[0] * .9999f); outPk[1] = std::max (std::fabs (oR[i]), outPk[1] * .9999f);
        }
        for (int k = 0; k < kTracks; ++k) { auto& T = t[k]; const int m = T.recOn; if (! m) continue; const int cap = (int) T.rec.size() / 2; for (int i = 0; i < n && T.recN < cap; ++i, ++T.recN) { const float l = m == 2 ? oL[i] : in[0] ? in[0][i] : 0, r = m == 2 ? oR[i] : in[1] ? in[1][i] : 0; T.rec[(size_t) T.recN * 2] = (int16_t) (clampf (l, -1, 1) * 32767); T.rec[(size_t) T.recN * 2 + 1] = (int16_t) (clampf (r, -1, 1) * 32767); } if (T.recN >= cap) { T.recOn = 0; recDone = k; } }
        if (playing) beat += db; clock += db;
    }
    void heal (Track& T) { std::fill (T.db.begin(), T.db.end(), 0.f); for (auto& b : T.rb) std::fill (b.begin(), b.end(), 0.f); std::fill (T.cb.begin(), T.cb.end(), 0.f); std::fill (T.sb.begin(), T.sb.end(), 0.f); std::fill (T.gb.begin(), T.gb.end(), 0.f); for (auto& f : T.f) f = Svf2(); for (float& z : T.rz) z = 0; T.dz[0] = T.dz[1] = T.cz[0] = T.cz[1] = T.tl[0] = T.tl[1] = T.shz = T.hold[0] = T.hold[1] = T.dcx[0] = T.dcx[1] = T.dcy[0] = T.dcy[1] = T.fol = 0; T.comp = 1; }

    void mods (int k, int n)
    {
        auto& T = t[k]; float nv[kTrack]; const int b = pid (k, 0); for (int i = 0; i < kTrack; ++i) nv[i] = norm[b + i].load (std::memory_order_relaxed);
        for (int m = 0; m < kMods; ++m)
        {
            const int o = M1 + m * kMod; float q[kMod]; for (int j = 0; j < kMod; ++j) T.V[o + j] = q[j] = toVal (mdef[j], nv[o + j]); const int ty = (int) q[MTYPE], sy = (int) q[MSYNC]; float out = 0; const float sh = q[MSHAPE];
            const double len = sy ? kDiv[sy - 1] : 0, hz = sy ? bpm / 60. / len : q[MRATE];
            if (ty == 6) { const float at = std::max (.002f, sh * .9f / (float) hz), de = (1.05f - sh) / (float) hz; if (T.matt[m]) { T.menv[m] += n / (at * sr); if (T.menv[m] >= 1) { T.menv[m] = 1; T.matt[m] = false; } } else T.menv[m] *= std::exp (-(float) n / (de * .35f * sr)); out = T.menv[m]; }
            else if (ty == 7) out = clampf (T.fol * 2.5f, 0, 1);
            else
            {
                double ph; long cy; if (sy) { ph = clock / len; } else { T.mph[m] += hz * n / sr; ph = T.mph[m]; } cy = (long) std::floor (ph); float f = (float) (ph - (double) cy);
                if (cy != T.mcyc[m]) { T.mcyc[m] = cy; T.mrA[m] = T.mrB[m]; T.mrB[m] = T.r.bi(); } auto sft = [&] (float a) { a = f + a; return a - std::floor (a); };
                if (ty == 0) out = std::sin (6.2831853f * sft (sh)); else if (ty == 1) { const float x = sft (sh); out = x < .5f ? x * 4 - 1 : 3 - x * 4; } else if (ty == 2) out = 1 - 2 * std::pow (f, 1 + sh * 4); else if (ty == 3) out = f < .5f - sh * .45f ? 1.f : -1.f; else if (ty == 4) out = T.mrB[m]; else { const float x = f * f * (3 - 2 * f); out = T.mrA[m] + (T.mrB[m] - T.mrA[m]) * x; }
            }
            T.mo[m] += (out - T.mo[m]) * (ty == 6 || ty == 7 ? 1.f : .35f); const int d = kDest[(int) q[MDEST]]; if (d >= 0) nv[d] += T.mo[m] * q[MDEPTH] * (ty >= 6 ? 1.f : .5f);
        }
        for (int i = 0; i < M1; ++i) T.V[i] = toVal (tdef[i], nv[i]);
    }

    void seq (int k, float swing)
    {
        auto& T = t[k]; if (! playing || T.V[QON] < .5f) { if (T.offAt >= 0) { for (auto& v : T.v) if (v.src == 2) v.gate = false; T.offAt = -1; } T.cur = -1; T.seqIdx = -1; return; } const double len = kSeqDiv[(int) T.V[QRATE]]; const long ix = (long) std::floor (beat / len + 1e-6);
        if (ix != T.seqIdx) { T.seqIdx = ix; T.pend = true; T.trigAt = (double) ix * len + ((ix & 1) ? swing * .5 * len : 0); }
        if (T.offAt >= 0 && beat >= T.offAt) { for (auto& v : T.v) if (v.src == 2) v.gate = false; T.offAt = -1; }
        if (T.pend && beat >= T.trigAt - 1e-6)
        {
            T.pend = false; const int L = (int) T.V[QLEN], d = (int) T.V[QDIR]; long p = ix % L; if (p < 0) p += L; if (d == 1) p = L - 1 - p; else if (d == 2 && L > 1) { const long c = 2 * L - 2; p = (ix % c + c) % c; if (p >= L) p = c - p; } else if (d == 3) p = T.r.i (L); T.cur = (int) p; const auto& s = T.st[p];
            if (s.on && T.r.f() <= T.V[PROB]) { for (auto& v : T.v) if (v.src == 2) v.gate = false; start (k, quant ((float) s.note) + 12 * T.V[QOCT], (float) s.vel / 127.f, 2, -1); T.offAt = T.trigAt + len * T.V[GATE]; }
        }
    }

    void source (int k, const float* const* in, int n)
    {
        auto& T = t[k]; float* x = T.xb.data(); const int mode = (int) T.V[MODE]; for (int i = 0; i < n * 2; ++i) x[i] = 0; const Sound s = soundOf (k); const bool free = T.V[QON] < .5f && mode == 0;
        if (free && playing && s.n > 0)
        {
            const int sy = (int) T.V[SYNC]; const double B = kDiv[(int) T.V[BEATS]]; const long lp = sy ? (long) std::floor (beat / B + 1e-6) : 0; const bool keys = [&] { for (auto& v : T.v) if (v.on && v.src == 1 && v.gate) return true; return false; }();
            if (! keys && (! T.tapeRun || lp != T.lastLoop)) { start (k, 0, 1, 0, -1); T.tapeRun = true; T.lastLoop = lp; }
        }
        else if (T.tapeRun) { T.tapeRun = false; for (auto& v : T.v) if (v.src == 0) v.gate = false; }
        if (mode == 2) { if (in[0]) for (int i = 0; i < n; ++i) { x[i * 2] = in[0][i]; x[i * 2 + 1] = in[1][i]; } for (auto& v : T.v) v.on = false; return; }
        if (s.n == 0) { for (auto& v : T.v) v.on = false; return; }
        // slow and fast pitch drift
        T.drift += (double) n / sr; if (T.drift > .18) { T.drift = 0; T.dtgt = T.r.bi(); } T.dv += (T.dtgt - T.dv) * .003f * (float) n / 16; const float cents = T.V[DRIFT] * T.V[DRIFT] * 1.6f * T.dv;
        const bool tonal = s.kind != RHYTHM && s.kind != TEXTURE; const float sp = std::fabs (T.V[SPEED]);
        const double st0 = T.V[START] * s.n, L = std::max (400., T.V[LEN] * (s.n - st0)), X = std::min (L * .45, 64 + T.V[FADE] * L * .45); const float aI = 1 / (T.V[ATK] * sr), rD = std::exp (-4.6f / (T.V[REL] * sr)), kD = 1 - 1 / (.004f * sr) * 3;
        for (auto& v : T.v)
        {
            if (! v.on) continue; float pt = tonal ? (key ? quant (v.note + T.V[PITCH]) + rootShift() : v.note + T.V[PITCH]) : v.note + T.V[PITCH];
            double inc = semi (pt + cents) * (double) sp * s.sr / sr; if (v.src == 0 && (int) T.V[SYNC] == 2) inc = L / (kDiv[(int) T.V[BEATS]] * 60. / bpm * sr) * sp * semi (tonal ? 0 : T.V[PITCH]);
            const float vg = .25f + .75f * v.vel;
            for (int i = 0; i < n; ++i)
            {
                if (v.gate) { v.atk = std::min (1.f, v.atk + aI); v.env = v.atk; } else v.env *= v.kill ? kD : rD; if (! v.gate && v.env < 1e-4f) { v.on = false; break; }
                double u = v.u; float w = 0; double u2 = 0; if (v.loop) { if (u >= L) { u -= L - X; if (u >= L) u = 0; v.u = u; } if (u > L - X) { w = (float) ((u - (L - X)) / X); u2 = u - (L - X); } } else if (u >= L - 1) { v.on = false; break; }
                float g1 = 1, g2 = 0; if (w > 0) { g1 = std::cos (w * 1.570796f); g2 = std::sin (w * 1.570796f); } else if (! v.loop && L - u < 200) g1 = (float) ((L - u) / 200); const double p1 = v.rev ? st0 + L - 1 - u : st0 + u, p2 = v.rev ? st0 + L - 1 - u2 : st0 + u2; const float e = v.env * vg;
                for (int c = 0; c < 2; ++c) { float y = herm (s.d, s.n, std::max (0., p1), c) * g1; if (g2 > 0) y += herm (s.d, s.n, std::max (0., p2), c) * g2; x[i * 2 + c] += y * e; } v.u += inc;
            }
        }
    }

    void grain (Track& T, int n)
    {
        float* x = T.xb.data(); const bool on = T.V[GON] > .5f, frz = on && T.V[FREEZE] > .5f; const int w0 = T.gw; if (! frz) for (int i = 0; i < n; ++i) { T.gb[(size_t) T.gw * 2] = x[i * 2]; T.gb[(size_t) T.gw * 2 + 1] = x[i * 2 + 1]; T.gw = (T.gw + 1) & T.gm; } (void) w0; T.active = 0;
        if (! on) { for (auto& g : T.g) g.on = false; return; }
        const int sy = (int) T.V[GSYNC]; const double per = sy ? kGrainDiv[sy] * 60. / bpm * sr : sr / T.V[RATE]; const float size = T.V[SIZE] * sr, spray = T.V[SPRAY]; float* w = T.dr.data(); for (int i = 0; i < n * 2; ++i) w[i] = 0; T.gt -= n;
        for (int guard = 0; T.gt <= 0 && guard < 4; ++guard)
        {
            T.gt += per * (sy ? 1 : 1 + spray * .6f * T.r.bi()); if (T.gt > per * 2) T.gt = per; for (auto& g : T.g) if (! g.on) {
                g = Grain(); g.on = true; g.rev = T.r.f() < T.V[REV]; const float iv = quant (T.V[GPITCH]) + (T.r.f() < T.V[SPARK] ? (T.r.p (.7f) ? 12.f : 24.f) : 0), sz = size * (1 + spray * .3f * T.r.bi()); g.inc = semi (iv); g.dph = 1 / std::max (64.f, sz);
                double d = T.V[POS] * 3.4 * sr + spray * T.r.f() * .7 * sr + 32 + (g.rev ? 0 : std::max (0.f, g.inc - 1) * sz); d = std::min (d, (double) T.gm - 4096. - (g.rev ? sz * g.inc : 0)); g.p = T.gw - d; if (g.p < 0) g.p += T.gm + 1; const float pn = (T.r.bi() * T.V[SPREAD] + 1) * .785398f; g.gl = std::cos (pn) * 1.4142f; g.gr = std::sin (pn) * 1.4142f; break; }
        }
        const float ov = (float) (size / per), nrm = 1.25f / std::sqrt (std::max (1.f, ov * .6f));
        for (auto& g : T.g) if (g.on)
        {
            ++T.active; for (int i = 0; i < n; ++i) { const int a = (int) g.p, b = (a + 1) & T.gm; const float f = (float) (g.p - a), h = g.ph < .5f ? g.ph * 2 : 2 - g.ph * 2, e = h * h * (3 - 2 * h); w[i * 2] += (T.gb[(size_t) a * 2] * (1 - f) + T.gb[(size_t) b * 2] * f) * e * g.gl; w[i * 2 + 1] += (T.gb[(size_t) a * 2 + 1] * (1 - f) + T.gb[(size_t) b * 2 + 1] * f) * e * g.gr; g.p += g.rev ? -g.inc : g.inc; if (g.p < 0) g.p += T.gm + 1; else if (g.p >= T.gm + 1) g.p -= T.gm + 1; g.ph += g.dph; if (g.ph >= 1) { g.on = false; break; } }
        }
        const float m = T.V[GMIX], a = std::cos (m * 1.570796f), b = std::sin (m * 1.570796f) * nrm; for (int i = 0; i < n * 2; ++i) x[i] = x[i] * a + w[i] * b;
    }

    void filter (Track& T, int n)
    {
        float* x = T.xb.data(); float pk = 0; for (int i = 0; i < n * 2; ++i) pk = std::max (pk, std::fabs (x[i])); T.fol += (pk - T.fol) * (pk > T.fol ? .25f : .006f); if (T.V[FON] < .5f) return;
        T.cut += (clampf (T.V[CUT] + T.V[FOLLOW] * std::min (1.f, T.fol * 1.6f), 0, 1) - T.cut) * .25f; const int ty = (int) T.V[FTYPE]; const float res = T.V[RES], sh = T.V[SHAPE], wide = T.V[WIDE], mx = T.V[FMIX], ny = sr * .45f; auto G = [&] (float hz) { return std::tan (3.14159f * std::min (hz, ny) / sr); };
        if (ty < 4) { const float hz = 20 * std::pow (1000.f, T.cut), k = 2 - 1.93f * res; const float g[2] = { G (hz * semi (-wide * 12)), G (hz * semi (wide * 12)) }, two = sh, mk = 1 / (1 + res * .6f); for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const float d = x[i * 2 + c]; float l, b, h; T.f[0].run (c, d, g[c], k, l, b, h); float y = ty == 0 ? l : ty == 1 ? b * k * (1 + res) : ty == 2 ? h : l + h; if (ty != 3) { float l2, b2, h2; T.f[1].run (c, y, g[c], 1.4f, l2, b2, h2); const float z = ty == 0 ? l2 : ty == 1 ? b2 * 1.4f : h2; y += (z - y) * two; } if (ty == 0 || ty == 2) y = softclip (y * mk * 1.1f) * .95f; x[i * 2 + c] = d + (y - d) * mx; } return; }
        if (ty == 4)
        {
            static const float F[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 300, 2250, 3000 }, { 520, 900, 2400 }, { 320, 800, 2240 } }, A[5][3] = { { 1, .6f, .35f }, { 1, .5f, .4f }, { 1, .35f, .3f }, { 1, .55f, .2f }, { 1, .4f, .15f } }; const float p = sh * 3.999f; const int a = (int) p; const float f = p - (float) a, sc = std::exp2 ((T.cut - .5f) * 3), k = 1 / (3 + res * 22);
            float g[3][2], am[3]; for (int j = 0; j < 3; ++j) { const float hz = (F[a][j] + (F[a + 1][j] - F[a][j]) * f) * sc; g[j][0] = G (hz * semi (-wide * 3)); g[j][1] = G (hz * semi (wide * 3)); am[j] = A[a][j] + (A[a + 1][j] - A[a][j]) * f; } const float mk = 2.2f * k * (2.5f + res * 5);
            for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const float d = x[i * 2 + c]; float y = 0, l, b, h; for (int j = 0; j < 3; ++j) { T.f[j].run (c, d, g[j][c], k, l, b, h); y += b * am[j]; } x[i * 2 + c] = d + (y * mk - d) * mx; } return;
        }
        const float note = key ? quant (T.cut * 60 - 24) + rootShift() : T.cut * 60 - 24, f0 = 261.6256f * semi (note);
        if (ty == 5)
        {
            static const float H[3][6] = { { 1, 1.4983f, 2, 2.9966f, 4, 5.9932f }, { 1, 2, 3, 4, 5, 6 }, { 1, 2.756f, 5.404f, 8.933f, 13.34f, 18.64f } }; const float p = sh * 1.999f; const int a = (int) p; const float f = p - (float) a, q = 12 * std::pow (60.f, res); float g[6][2], k[6]; for (int j = 0; j < 6; ++j) { const float hz = f0 * (H[a][j] + (H[a + 1][j] - H[a][j]) * f); g[j][0] = G (hz * (1 - wide * .012f)); g[j][1] = G (hz * (1 + wide * .012f)); k[j] = hz > ny ? 1 : 1 / q; }
            const float mk = 1.1f * std::pow (q, -.45f); for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const float d = x[i * 2 + c]; float y = 0, l, b, h; for (int j = 0; j < 6; ++j) { T.f[j].run (c, d, g[j][c], k[j], l, b, h); y += (j & 1) == c ? b * 1.2f : b * (1 - wide * .6f); } x[i * 2 + c] = d + (softclip (y * mk) * 1.2f - d) * mx; } return;
        }
        const float fb = .5f + .49f * std::sqrt (res), dampc = .08f + .92f * (1 - sh); const float D[2] = { clampf (sr / f0 * (1 - wide * .006f) - .5f, 4, 8000), clampf (sr / f0 * (1 + wide * .006f) - .5f, 4, 8000) };
        for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { T.combD[c] += (D[c] - T.combD[c]) * .004f; double p = T.cw - T.combD[c]; if (p < 0) p += T.cbm + 1; const int a = (int) p; const float f = (float) (p - a), y = T.cb[(size_t) a * 2 + (size_t) c] * (1 - f) + T.cb[(size_t) ((a + 1) & T.cbm) * 2 + (size_t) c] * f; T.cz[c] += (y - T.cz[c]) * dampc; const float d = x[i * 2 + c]; T.cb[(size_t) T.cw * 2 + (size_t) c] = softclip (d * .5f + T.cz[c] * fb); x[i * 2 + c] = d + (y * (1.5f - fb * .7f) + d * .3f - d) * mx; } T.cw = (T.cw + 1) & T.cbm; }
    }

    void color (Track& T, int n)
    {
        if (T.V[CON] < .5f) return; float* x = T.xb.data(); const int ty = (int) T.V[CTYPE]; const float dr = T.V[DRIVE], g = 1 + dr * dr * 24, mk = 1 / std::pow (g, .62f), mx = T.V[CMIX], sq = T.V[SQUASH], cr = T.V[CRUSH], q = std::exp2 (15 - 12.5f * std::sqrt (cr)), ds = 1 / (1 + T.V[DOWN] * T.V[DOWN] * 40), tn = T.V[TONE], tc = 1 - std::exp (-6.2831853f * 900 / sr), lo = tn < 0 ? 1 - tn * .5f : 1 - tn * .85f, hi = tn > 0 ? 1 + tn * 1.2f : 1 + tn * .92f, nz = T.V[NOISE] * .12f * (.35f + std::min (1.f, T.fol * 3));
        const float th = .5f - sq * .42f; const float want = T.fol > th ? std::pow (th / T.fol, .3f + sq * .6f) : 1; T.comp += (want * (1 + sq * 1.1f) - T.comp) * (want < T.comp ? .12f : .01f); const float cg = sq > 0 ? T.comp : 1; if (sq <= 0) T.comp = 1;
        for (int i = 0; i < n; ++i)
        {
            bool h = true; if (ds < .999f) { T.hc += ds; if (T.hc >= 1) T.hc -= 1; else h = false; }
            for (int c = 0; c < 2; ++c)
            {
                const float d = x[i * 2 + c]; float y = d * cg * g; if (ty == 0) y = softclip (y) + .06f * dr * y / (1 + y * y); else if (ty == 1) y = std::tanh (y + .28f * dr) - std::tanh (.28f * dr); else if (ty == 2) { y *= .55f; y = std::sin (y * 1.5707963f * (1 + dr)); } else if (ty == 3) y = clampf (y * 1.2f, -.9f, .9f); else y = softclip (y * (1 - dr) + (std::fabs (y) - .15f) * dr * 1.4f); y *= mk;
                if (cr > 0) y = std::floor (y * q + .5f) / q; if (ds < .999f) { if (h) T.hold[c] = y; y = T.hold[c]; } if (nz > 0) y += T.r.bi() * nz; T.tl[c] += (y - T.tl[c]) * tc; y = T.tl[c] * lo + (y - T.tl[c]) * hi; x[i * 2 + c] = d + (y - d) * mx;
            }
        }
    }

    void space (Track& T, int n)
    {
        float* x = T.xb.data(); const bool on = T.V[SON] > .5f; float want = kDelDiv[(int) T.V[DTIME]] * 60 / bpm * sr; while (want > (float) T.dm - 100) want *= .5f; if (T.dt == 0) T.dt = want; const float dmx = on ? T.V[DMIX] : 0, fb = T.V[FDBK], ping = T.V[PING], damp = T.V[DAMP], dc = 1 - damp * .85f, rm = on ? T.V[RMIX] : 0, shim = T.V[SHIM], dec = T.V[RSIZE], rc = 1 - std::pow (damp, .7f) * .82f;
        float fbk[8]; for (int j = 0; j < 8; ++j) fbk[j] = std::pow (.001f, (float) T.rn[j] / (dec * sr)); const float rin = on ? .35f : 0, rg = rm * 1.6f * (dec > 4 ? std::sqrt (4 / dec) : 1), dry = 1 - rm * rm * .75f; const float sl = 1 - std::exp (-1 / (.12f * sr)); const float win = std::min (.09f * sr, 8000.f);
        for (int i = 0; i < n; ++i)
        {
            T.dt += (want - T.dt) * sl; const float l = x[i * 2], r = x[i * 2 + 1]; double p = T.dw - T.dt; if (p < 0) p += T.dm + 1; const int a = (int) p, b = (a + 1) & T.dm; const float f = (float) (p - a), dl = T.db[(size_t) a * 2] * (1 - f) + T.db[(size_t) b * 2] * f, dq = T.db[(size_t) a * 2 + 1] * (1 - f) + T.db[(size_t) b * 2 + 1] * f; T.dz[0] += (dl - T.dz[0]) * dc; T.dz[1] += (dq - T.dz[1]) * dc;
            const float il = l * (1 - ping * .5f) + r * ping * .5f, ir = r * (1 - ping), fl = T.dz[0] * (1 - ping) + T.dz[1] * ping, fr = T.dz[1] * (1 - ping) + T.dz[0] * ping, in = on ? 1.f : 0.f; T.db[(size_t) T.dw * 2] = softclip (il * in + fl * fb); T.db[(size_t) T.dw * 2 + 1] = softclip (ir * in + fr * fb); T.dw = (T.dw + 1) & T.dm;
            const float wl = l + dl * dmx, wr = r + dq * dmx;
            // octave-up shifter for the shimmer
            float sh = 0; if (shim > 0) { T.sph += 1 / win; if (T.sph >= 1) T.sph -= 1; for (int j = 0; j < 2; ++j) { float q = T.sph + (float) j * .5f; if (q >= 1) q -= 1; const float dd = (1 - q) * win + 2; double z = T.sw - dd; if (z < 0) z += 8192; const int za = (int) z; const float zf = (float) (z - za); sh += (T.sb[(size_t) za & 8191] * (1 - zf) + T.sb[(size_t) (za + 1) & 8191] * zf) * std::sin (q * 3.14159f); } }
            float s[8], sum = 0; for (int j = 0; j < 8; ++j) { const float y = T.rb[j][(size_t) T.rp[j]]; T.rz[j] += (y - T.rz[j]) * rc; s[j] = T.rz[j] * fbk[j]; sum += s[j]; } sum *= .25f; const float oL = s[0] + s[2] - s[4] + s[6], oR = s[1] + s[3] - s[5] + s[7]; T.shz += ((oL + oR) * .5f - T.shz) * .5f; T.sb[(size_t) T.sw] = T.shz; T.sw = (T.sw + 1) & 8191; const float zi = sh * shim * .55f;
            for (int j = 0; j < 8; ++j) { T.rb[j][(size_t) T.rp[j]] = softclip (((j & 1 ? wr : wl) * rin + zi * .35f + s[j] - sum) * .5f) * 2; if (++T.rp[j] >= T.rn[j]) T.rp[j] = 0; }
            x[i * 2] = wl * dry + oL * rg; x[i * 2 + 1] = wr * dry + oR * rg;
        }
    }
};
}
