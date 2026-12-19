/* SPDX-License-Identifier: GPL-3.0-or-later
 * SHRUTHI-4: the Shruthi XT engine in C (a line-for-line port of donkirschbaum/CLAUDE Source/ShruthiEngine.cpp,
 * GPL v3.0) and four voices of it. Modulation, envelope, LFO, sequencer and arpeggiator logic follow the Shruthi-1
 * firmware (c) Emilie Gillet / Mutable Instruments, GPL v3.0. Its own -O2 unit (fm1.toml o2). */
#include "shr.h"
#include <math.h>
#include <string.h>
#include "shr_data.h"
#include "shr_bank.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const shr_pinfo_t shr_pinfo[SHR_NPARAMS] = {
#define X(n, a, b, d) {#n, a, b, d},
    SHR_PARAMS(X)
#undef X
};

static const int8_t kInitMtx[12][3] = {{0,6,0},{1,2,0},{1,3,0},{1,8,0},{2,8,0},{21,2,0},{21,3,0},{20,1,63},{21,1,16},{8,7,32},{0,7,0},{0,0,0}};

void shr_patch_init(shr_patch_t *p)
{
    int i, j;
    memset(p, 0, sizeof *p);
    for (i = 0; i < SHR_NPARAMS; ++i) p->v[i] = shr_pinfo[i].def;
    for (i = 0; i < 12; ++i) for (j = 0; j < 3; ++j) p->mtx[i][j] = kInitMtx[i][j];
    for (i = 0; i < 16; ++i) { p->steps[i].g = 1; p->steps[i].n = 48; p->steps[i].v = 5; p->steps[i].c = 0; }
    strcpy(p->name, "init");
}

static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
static inline double dmin(double a, double b) { return a < b ? a : b; }
static inline double dmax(double a, double b) { return a > b ? a : b; }
static inline int clip14(int v) { return v < 0 ? 0 : v > 16383 ? 16383 : v; }
static inline int cl(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

/* ======================================================================== the voice (the plugin's Engine) === */
#define MAXK 16
typedef struct { int n, v; int phys; } key_t_;
typedef struct { int st, a, b, ph, pinc, val; int inc[5]; int tgt[5]; } env_t;
typedef struct { int ph, inc, intensity, iinc, sh, os; int run, cyc; } lfo_t;
typedef struct { double ph; int wrap; double p[4]; double m, n, sh; int c; double lf; } osc_t;
typedef struct { double y1,y2,y3,y4,ic1,ic2,lp,bp,hz,spy,dc,bl,tz,dl,tone,ch,rp,ps; int cc,lp0,lpos,lst; } f1_t;
typedef struct { double ic1, ic2; } f2_t;
typedef struct { double g,k,a1,a2,a3,k1,b1,b2,b3,k2,F,q,drv,hpA,spfb,dlyT,dlyLvl,dlyFb,tiltA; int fmfb; int tilt; } fc_t;

typedef struct {
    const shr_patch_t *P; const shr_sys_t *G;
    double sr, DSR, CR, dAcc, dInc, cAcc, cInc;
    float vol; double hostBpm;
    int lastStep;
    /* part */
    key_t_ pressed[MAXK]; int npressed; int jam, relNext, lastNote;
    key_t_ lastChord[MAXK]; int nchord;
    int running, stp, presc, gateCnt; int gen[MAXK]; int ngen;
    int arpNote, arpOct, arpDir, trans, blank;
    int lfoStep[2]; double clkPh; int swing;
    struct { int n, v; } mono[MAXK]; int nmono;
    /* voice */
    int src[32]; int dst[27];
    env_t env[2]; int noAuto[2], trigSt[2];
    lfo_t lfo[2];
    int gate, pv, pt, pinc, bass, trig, volB;
    double inc[2]; int prm[2]; int g1, g2, subG, noiseG; double fmR[2];
    int cutB, resB, cv1, cv2, vcaB; double cutS; int osc2Off;
    osc_t o[2]; double subPh; int trc, trRng, trDec, trGain;
    int noise, crushC, crushV, dOut;
    f1_t f1; f2_t f2; fc_t fc;
    float *buf; int bw; double bpmNow, wob; int lastBrd;
    double dcx, dcy, vcaF, vcaC;
    uint32_t rng;
} eng_t;

static double envExpo[257];
static uint8_t dist[256];
#define P_(k) (e->P->v[k_##k])

static int rnd8(eng_t *e) { e->rng ^= e->rng << 13; e->rng ^= e->rng >> 17; e->rng ^= e->rng << 5; return (int)(e->rng >> 24); }
static double rndf(eng_t *e) { e->rng ^= e->rng << 13; e->rng ^= e->rng >> 17; e->rng ^= e->rng << 5; return (e->rng >> 8) / 16777216.0; }

static void fc_reset(fc_t *c)
{
    memset(c, 0, sizeof *c);
    c->g = .1; c->a1 = 1; c->k1 = 2; c->b1 = 1; c->k2 = 2; c->F = .1; c->q = 2; c->drv = 1; c->dlyT = 1000; c->tilt = 8;
}

static void tables_init(void)
{
    static int done;
    double f[256], mn = 1e9, mxx = -1e9, mx;
    int i;
    if (done) return;
    done = 1;
    mx = 1 - exp(-5.0 * 255 / 256);
    for (i = 0; i < 257; ++i) { double lin = imin(i, 255) / 256.0; envExpo[i] = (1 - exp(-5 * lin)) / mx * 255; }
    for (i = 0; i < 256; ++i) { f[i] = tanh(6 * (i / 128.0 - 1)) * 128 + 128; mn = dmin(mn, f[i]); mxx = dmax(mxx, f[i]); }
    for (i = 0; i < 256; ++i) dist[i] = (uint8_t)lround((f[i] - mn) / (mxx - mn) * 253 + 1);
}

static void e_set_sr(eng_t *e, double s) { e->sr = s; e->dInc = e->DSR / e->sr; e->cInc = e->CR / e->sr; e->vcaC = 1 - exp(-1 / (.0007 * e->sr)); }

static void e_init(eng_t *e, double s, const shr_patch_t *P, const shr_sys_t *G, float *buf, uint32_t seed)
{
    int i;
    memset(e, 0, sizeof *e);
    e->P = P; e->G = G; e->buf = buf; e->rng = seed;
    e->DSR = 39062.5; e->CR = 39062.5 / 40.0; e->dAcc = 1; e->cAcc = 1;
    e->vol = 0.8f; e->lastStep = -1; e->lastNote = 60;
    e->lastChord[0].n = 60; e->lastChord[1].n = 63; e->lastChord[2].n = 67;
    for (i = 0; i < 3; ++i) e->lastChord[i].v = 100;
    e->nchord = 3;
    e->stp = 255;
    for (i = 0; i < 2; ++i) {
        e->env[i].st = 4; e->env[i].tgt[0] = 255;
        e->lfo[i].intensity = 16383; e->lfo[i].sh = 128; e->lfo[i].run = 1;
        e->o[i].p[1] = .25; e->o[i].p[2] = .5; e->o[i].p[3] = .75;
        e->inc[i] = .005; e->fmR[i] = 1;
    }
    e->pv = 60 * 128; e->pt = 60 * 128; e->volB = 255; e->g1 = 255; e->cutB = 128; e->cutS = 128;
    e->noise = 1; e->crushV = 128; e->dOut = 128; e->bpmNow = 120; e->lastBrd = -1;
    fc_reset(&e->fc);
    e->src[28] = 4; e->src[29] = 8; e->src[30] = 16; e->src[31] = 32; e->src[8] = 128; e->src[9] = 255;
    e_set_sr(e, s);
}

/* ---------- part ---------- */
static void iOn(eng_t *e, int n, int v);
static void iOff(eng_t *e, int n);
static void vOff(eng_t *e);
static void e_start(eng_t *e);

static int any_phys(const eng_t *e) { int i; for (i = 0; i < e->npressed; ++i) if (e->pressed[i].phys) return 1; return 0; }
static void drop_unphys(eng_t *e)       /* keep the keys held, release the latched ones */
{
    int i, k = 0, rel[MAXK], nr = 0;
    for (i = 0; i < e->npressed; ++i) { if (e->pressed[i].phys) e->pressed[k++] = e->pressed[i]; else rel[nr++] = e->pressed[i].n; }
    e->npressed = k;
    if (P_(mode) == 0) for (i = 0; i < nr; ++i) iOff(e, rel[i]);
}

static void e_note_on(eng_t *e, int n, int v)
{
    int i, k = 0;
    if (e->relNext) { drop_unphys(e); e->relNext = 0; }
    for (i = 0; i < e->npressed; ++i) if (e->pressed[i].n != n) e->pressed[k++] = e->pressed[i];
    e->npressed = k;
    if (e->npressed == MAXK) { memmove(e->pressed, e->pressed + 1, (MAXK - 1) * sizeof e->pressed[0]); e->npressed--; }
    e->pressed[e->npressed].n = n; e->pressed[e->npressed].v = v; e->pressed[e->npressed].phys = 1; e->npressed++;
    e->lastNote = n; e->nchord = e->npressed;
    for (i = 0; i < e->npressed; ++i) { e->lastChord[i] = e->pressed[i]; e->lastChord[i].phys = 0; }
    if (!e->running) e_start(e);
    if (P_(mode) == 0) iOn(e, n, v);
}

static void e_note_off(eng_t *e, int n)
{
    int i, at = -1;
    for (i = 0; i < e->npressed; ++i) if (e->pressed[i].n == n) { at = i; break; }
    if (at < 0) return;
    if (e->jam) {
        e->pressed[at].phys = 0;
        if (!any_phys(e)) e->relNext = 1;
    } else {
        memmove(e->pressed + at, e->pressed + at + 1, (size_t)(e->npressed - at - 1) * sizeof e->pressed[0]);
        e->npressed--;
        if (P_(mode) == 0) iOff(e, n);
    }
}

static void e_set_jam(eng_t *e, int on)
{
    int i;
    e->jam = on;
    if (on) {
        if (e->npressed == 0) {
            if (P_(mode) == 1) { for (i = 0; i < e->nchord; ++i) e->pressed[i] = e->lastChord[i]; e->npressed = e->nchord; }
            else { e->pressed[0].n = e->lastNote; e->pressed[0].v = 100; e->npressed = 1; }
            for (i = 0; i < e->npressed; ++i) { e->pressed[i].phys = 0; if (P_(mode) == 0) iOn(e, e->pressed[i].n, e->pressed[i].v); }
        }
        if (!e->running) e_start(e);
        e->relNext = !any_phys(e);
    } else {
        drop_unphys(e);
        e->relNext = 0;
    }
}

static void stopGen(eng_t *e) { while (e->ngen) { int n = e->gen[0]; memmove(e->gen, e->gen + 1, (size_t)(e->ngen - 1) * sizeof(int)); e->ngen--; iOff(e, n); } }

static void e_panic(eng_t *e) { e->npressed = 0; e->jam = 0; e->relNext = 0; stopGen(e); e->nmono = 0; vOff(e); e->running = 0; e->lastStep = -1; }

static void e_start(eng_t *e)
{
    e->lfoStep[0] = e->lfoStep[1] = 0;
    if (P_(mode) != 0) { e->nmono = 0; e->ngen = 0; vOff(e); }
    e->presc = 0; e->stp = 255; e->running = 1; e->trans = 0; e->blank = 0; e->clkPh = 1e6;
    if (P_(adir) == 1) { e->arpNote = e->npressed - 1; e->arpOct = P_(arng) - 1; e->arpDir = -1; }
    else { e->arpNote = 0; e->arpOct = 0; e->arpDir = 1; }
}
static void e_stop(eng_t *e) { e->running = 0; if (P_(mode) != 0) { stopGen(e); e->nmono = 0; vOff(e); } e->lastStep = -1; }
static int sdur(const eng_t *e) { static const int d[12] = {96,48,32,24,16,12,8,6,4,3,2,1}; int i = P_(div); return (i >= 0 && i < 12) ? d[i] : 6; }

static void nextStep(eng_t *e)
{
    e->stp = (e->stp + 1) & 255; if (e->stp >= P_(len)) e->stp = 0;
    if (P_(mode) == 2 && e->P->steps[e->stp & 15].g == 2) e->gateCnt += sdur(e);
    e->lastStep = e->stp;
}

static void clockArp(eng_t *e)
{
    const int n = e->stp & 15; int has;
    const int N = e->npressed;
    if (P_(apat) < 15) has = (kArpPatterns[imin(P_(apat), kNumArpPatterns - 1)] >> e->stp) & 1;
    else has = e->P->steps[n].g == 1;
    e->src[5] = has ? 255 : 0;
    if (P_(mode) == 1 && has && N) {
        const int rngA = P_(arng);
        key_t_ list[MAXK]; int i, j, note;
        if (N == 1 && rngA == 1) { e->arpNote = 0; e->arpOct = 0; }
        else if (P_(adir) == 3) { int r = rnd8(e); e->arpOct = (r & 15) % rngA; e->arpNote = ((r >> 4) & 15) % N; }
        else {
            int w = 1, g = 0;
            while (w && g++ < 8) {
                if (e->arpNote >= N || e->arpNote < 0) { e->arpOct += e->arpDir; e->arpNote = e->arpDir > 0 ? 0 : N - 1; }
                w = 0;
                if (e->arpOct >= rngA || e->arpOct < 0) {
                    e->arpOct = e->arpDir > 0 ? 0 : rngA - 1;
                    if (P_(adir) == 2) { e->arpDir = -e->arpDir; e->arpNote = e->arpDir > 0 ? 1 : N - 2; e->arpOct = e->arpDir > 0 ? 0 : rngA - 1; w = 1; }
                }
            }
        }
        stopGen(e);
        for (i = 0; i < N; ++i) list[i] = e->pressed[i];
        if (P_(adir) != 4)                  /* (a stable sort by note, as std::sort on distinct notes) */
            for (i = 1; i < N; ++i) { key_t_ t = list[i]; for (j = i; j > 0 && list[j - 1].n > t.n; --j) list[j] = list[j - 1]; list[j] = t; }
        {
            const key_t_ *k = &list[imax(0, imin(N - 1, e->arpNote))];
            note = k->n + 12 * e->arpOct; while (note > 127) note -= 12;
            if (e->ngen < MAXK) e->gen[e->ngen++] = note;
            iOn(e, note, k->v & 127);
        }
        e->arpNote += e->arpDir; e->gateCnt = (sdur(e) >> 1) + 1;
    }
    if (P_(mode) == 1 && N && P_(apat) == 15) { int m = e->stp + 1; if (m >= P_(len)) m = 0; if (e->P->steps[m & 15].g == 2) e->gateCnt += sdur(e); }
}

static void clockSeq(eng_t *e)
{
    const int n = e->stp & 15;
    e->src[2] = e->P->steps[n].c << 4; e->src[3] = e->P->steps[n & 7].c << 4; e->src[4] = e->P->steps[(n & 7) + 8].c << 4;
    if (P_(mode) == 2) {
        const shr_step_t *st = &e->P->steps[n];
        if (st->g) {
            const int tr = e->npressed ? e->pressed[e->npressed - 1].n - 60 : e->trans;
            int note = st->n + tr, vel, i, found = 0;
            e->trans = tr;
            while (note < 0) note += 12; while (note > 127) note -= 12;
            vel = st->v << 4;
            if (st->g != 2) { stopGen(e); iOn(e, note, vel); }
            else { const int last = e->ngen ? e->gen[e->ngen - 1] : -1; if (last != note) { iOn(e, note, vel); stopGen(e); } }
            for (i = 0; i < e->ngen; ++i) if (e->gen[i] == note) found = 1;
            if (!found && e->ngen < MAXK) e->gen[e->ngen++] = note;
            e->gateCnt = (sdur(e) >> 1) + 1;
        }
    }
}

static void e_clock(eng_t *e)
{
    int sd, i; double bpm, hz;
    if (e->running) {
        if (e->npressed == 0) { if (++e->blank >= 12) { e_stop(e); return; } } else e->blank = 0;
        if (e->presc == 0) { nextStep(e); clockArp(e); clockSeq(e); }
        if (e->gateCnt == 0 && e->ngen) stopGen(e); else e->gateCnt = (e->gateCnt - 1) & 255;
    }
    sd = sdur(e);
    bpm = e->hostBpm > 0 ? e->hostBpm : (P_(bpm) < 40 ? 120 : P_(bpm));
    hz = bpm * 24 / 60;
    for (i = 0; i < 2; ++i) {
        const int r = e->P->v[i ? k_l2r : k_l1r];
        if (r < 16) {
            const int lim = sd * (r + 1); e->lfoStep[i] %= lim;
            e->lfo[i].ph = (int)floor(e->lfoStep[i] * 65536.0 / lim) & 65535;
            e->lfo[i].inc = imax(1, (int)lround(65536.0 / lim * hz / e->CR));
        }
        if (++e->lfoStep[i] >= 1536) e->lfoStep[i] = 0;
    }
    if (++e->presc >= sd) e->presc = 0;
}

static int tune(const eng_t *e, int n)
{
    const int r = e->G->raga; int s;
    if (r <= 0 || r > kNumScales) return n * 128;
    s = kScales[(r - 1) * 12 + n % 12]; return s == 32767 ? 0 : n * 128 + s;
}

static void vOn(eng_t *e, int pitch, int vel, int port, int trg);

static void mono_del(eng_t *e, int n) { int i, k = 0; for (i = 0; i < e->nmono; ++i) if (e->mono[i].n != n) e->mono[k++] = e->mono[i]; e->nmono = k; }

static void iOn(eng_t *e, int n, int v)
{
    const int before = e->nmono ? e->mono[e->nmono - 1].n : -1;
    mono_del(e, n);
    if (e->nmono == MAXK) { memmove(e->mono, e->mono + 1, (MAXK - 1) * sizeof e->mono[0]); e->nmono--; }
    e->mono[e->nmono].n = n; e->mono[e->nmono].v = v; e->nmono++;
    if (before != n) {
        const int leg = e->nmono > 1, b = e->mono[0].n;
        vOn(e, tune(e, n), v, (!P_(lgt) || leg) ? P_(port) : 0, !P_(lgt) || !leg);
        e->bass = b != n ? tune(e, b) : 0;
    }
}

static void iOff(eng_t *e, int n)
{
    int before, an, av, b;
    if (!e->nmono) return;
    before = e->mono[e->nmono - 1].n;
    mono_del(e, n);
    if (!e->nmono) { vOff(e); e->bass = 0; return; }
    an = e->mono[e->nmono - 1].n; av = e->mono[e->nmono - 1].v;
    if (an != before) vOn(e, tune(e, an), av, P_(port), !P_(lgt));
    b = e->mono[0].n; e->bass = b != an ? tune(e, b) : 0;
}

/* ---------- voice ---------- */
static void eTrig(eng_t *e, int i, int st) { env_t *v = &e->env[i]; if (st == 4) v->val = 0; v->a = v->val >> 8; v->b = v->tgt[st]; v->st = st; v->ph = 0; v->pinc = v->inc[st]; }

static void vOn(eng_t *e, int pitch, int vel, int port, int trg)
{
    int i;
    if (!pitch) return;
    e->pt = pitch;
    if (trg || e->pv == 0) {
        for (i = 0; i < 2; ++i) if (!e->noAuto[i]) eTrig(e, i, 0);
        e->trig = (e->trig + 1) & 255; e->gate = 255;
        for (i = 0; i < 2; ++i) { if (e->P->v[i ? k_l2m : k_l1m]) { e->lfo[i].ph = 0; e->lfo[i].cyc = 1; e->lfo[i].run = 1; } e->lfo[i].intensity = 0; }
        e->trc = 255; e->src[21] = imin(254, vel << 1); e->src[22] = rnd8(e);
        e->o[0].ph = 0; e->o[1].ph = 0;
    }
    if (port) { const int d = e->pt - e->pv; e->pinc = (d * (int)kEnvIncrements[port]) >> 16; if (!e->pinc) e->pinc = d < 0 ? -1 : 1; }
    else { e->pv = e->pt; e->pinc = 1; }
}
static void vOff(eng_t *e) { e->gate = 0; eTrig(e, 0, 3); eTrig(e, 1, 3); }

static int eRender(eng_t *e, int i)
{
    env_t *v = &e->env[i];
    if (!v->pinc && v->st != 2 && v->st != 4) v->pinc = v->inc[v->st];
    v->ph += v->pinc;
    if (v->ph > 65535) { v->ph -= 65536; v->val = v->b * 255; eTrig(e, i, imin(4, v->st + 1)); }
    if (v->pinc) { const int k = v->ph >> 8, f = v->ph & 255; const double s = envExpo[k] + (envExpo[k + 1] - envExpo[k]) * f / 256.0; v->val = (int)lround(v->a * (255 - s) + v->b * s); }
    return v->st == 2 ? v->tgt[1] : imin(255, v->val >> 8);
}

static void eUpdate(eng_t *e, int i, int a, int d, int s, int r)
{
    env_t *v = &e->env[i]; v->inc[0] = kEnvIncrements[a]; v->inc[1] = kEnvIncrements[d]; v->inc[3] = kEnvIncrements[r]; v->tgt[1] = s << 1; v->tgt[2] = s << 1;
}

static int lfoRender(eng_t *e, int i)
{
    lfo_t *L = &e->lfo[i]; const int w = e->P->v[i ? k_l2w : k_l1w], md = e->P->v[i ? k_l2m : k_l1m];
    int v;
    if (L->intensity < 16383) { int x = L->intensity + L->iinc; if ((x >> 8) >= 0x40) x = 16383; L->intensity = x; }
    L->cyc = L->ph < L->inc;
    switch (w) {
        case 0: v = (L->ph & 0x8000) ? (L->ph >> 7) & 255 : (~(L->ph >> 7)) & 255; break;
        case 1: v = (L->ph & 0x8000) ? 255 : 0; break;
        case 2: if (L->cyc) L->sh = rnd8(e); v = L->sh; break;
        case 3: v = L->ph >> 8; break;
        case 4: v = e->P->steps[((L->ph >> 8) * P_(len)) >> 8].c << 4; break;
        default: { int off = w - 5; off = off == 0 ? 3 : off + 16; v = kWaves[off * 129 + (L->ph >> 9)]; }
    }
    L->ph = (L->ph + L->inc) & 65535;
    if (md == 3) {
        if (L->run) { if (L->ph < L->inc) { L->run = 0; if (w == 3 || w == 0 || w == 1) v = 255; else if (w == 4) v = 0; L->os = v; } } else v = L->os;
        v = w == 4 ? 128 + (v >> 1) : 255 - (v >> 1);
    }
    return (((v - 128) * (L->intensity >> 6)) >> 8) + 128;
}

static void setFilter(eng_t *e);

static inline int cl7(int v) { return v < 0 ? 0 : v > 127 ? 127 : v; }

static void e_tick(eng_t *e)
{
    int *S = e->src, *D = e->dst, i, vca, cut, am, bp, gg2, gg1, mask, sg, ng, op;
    double bpm, lim;
    e->DSR = e->G->lofi ? 39062.5 : e->sr; e->dInc = e->DSR / e->sr;
    bpm = e->hostBpm > 0 ? e->hostBpm : (P_(bpm) < 40 ? 120 : P_(bpm));
    e->clkPh += bpm * 24 / 60 / e->CR;
    lim = (128 + e->swing) / 128.0;
    if (e->clkPh >= lim) {
        const int gi = imin(5, imax(0, P_(grv)));
        e->clkPh = e->clkPh > 100 ? 0 : e->clkPh - lim;
        e->swing = ((kGrooves[gi * 16 + (e->stp & 15)] * P_(gam)) >> 8) >> 1;
        e_clock(e);
    }
    for (i = 0; i < 2; ++i) S[i] = lfoRender(e, i);
    S[18] = rnd8(e); e->noise = S[18];
    for (i = 0; i < 2; ++i) {
        const int r = e->P->v[i ? k_l2r : k_l1r];
        e->lfo[i].iinc = kEnvIncrements[e->P->v[i ? k_l2a : k_l1a]] >> 1;
        if (r >= 16) { int rt = r + (D[15 + i] >> 8) - 32; rt = rt < 0 ? 0 : rt > 127 ? 127 : rt; e->lfo[i].inc = kLfoIncrements[rt]; }
    }
    for (i = 0; i < 2; ++i) if (e->lfo[i].cyc && e->P->v[i ? k_l2m : k_l1m] == 2) eTrig(e, i, 0);
    S[19] = eRender(e, 0); S[20] = eRender(e, 1);
    S[23] = imin(255, imax(0, e->pv >> 6)); S[24] = e->gate; S[25] = e->dOut;
    for (i = 0; i < 2; ++i) {
        const int o = e->P->v[i ? k_q2o : k_q1o]; int x, y, r = 0;
        if (!o) continue;
        x = S[e->P->v[i ? k_q2a : k_q1a]] & 255; y = S[e->P->v[i ? k_q2b : k_q1b]] & 255;
        switch (o) {
            case 1: r = (x >> 1) + (y >> 1); break; case 2: r = (x * y) >> 8; break;
            case 3: r = imax(x, y); break; case 4: r = imin(x, y); break; case 5: r = x ^ y; break;
            case 6: r = x > y ? 255 : 0; break; case 7: r = x > y ? 0 : 255; break;
            case 8: { int m = 0; while (y >>= 1) m = (m >> 1) | 0x80; r = x & m; } break;
            default: { y = (y >> 2) + 1; r = ((256 - y) * S[26 + i] + y * x) >> 8; }
        }
        S[26 + i] = r;
    }
    D[0] = P_(cut) * 128; D[2] = P_(o1p) * 128; D[3] = P_(o2p) * 128; D[4] = D[5] = D[6] = D[7] = 8192; D[15] = D[16] = 8192; D[17] = D[18] = 0;
    D[11] = P_(res) << 8; D[8] = P_(bal) << 8; D[9] = P_(nse) << 8; D[10] = P_(subl) << 8; D[14] = 8192;
    D[19] = P_(e1a) * 128; D[20] = P_(e1d) * 128; D[21] = P_(e1s) * 128; D[22] = P_(e1r) * 128;
    D[23] = P_(e2a) * 128; D[24] = P_(e2d) * 128; D[25] = P_(e2s) * 128; D[26] = P_(e2r) * 128;
    D[12] = 0; D[13] = 0; if (P_(brd) >= 1) { D[12] = P_(cut2) * 128; D[13] = P_(res2) << 8; }
    e->noAuto[0] = e->noAuto[1] = 0; vca = e->volB;
    for (i = 0; i < 12; ++i) {
        int amt = e->P->mtx[i][2], s, d, sv;
        if (!amt) continue;
        if (i == 11) { amt = (amt * S[6]) >> 8; if (!amt) continue; }
        s = imin(31, imax(0, e->P->mtx[i][0])); d = e->P->mtx[i][1]; if (d < 0 || d > 26) continue;
        if (d == 17 || d == 18) e->noAuto[d - 17] = 1;
        sv = S[s] & 255;
        if (d != 1) { int mod = D[d]; mod += (s <= 1 || s == 8 || s == 23 || s == 25) ? amt * (sv - 128) : amt * sv; D[d] = clip14(mod); }
        else { if (amt < 0) { amt = -amt; sv = 255 - sv; } if (amt != 63) { const int g = amt << 2; sv = (255 * (255 - g) + sv * g) >> 8; } vca = (vca * sv) >> 8; }
    }
    e->vcaB = vca;
    cut = D[0];
    if (P_(op) != 9) cut = clip14(cut + e->pv - 8192 + (P_(brd) == 4 ? 2048 : 0));
    cut = clip14(cut + P_(fenv) * S[19]); cut = clip14(cut + P_(flfo) * (S[1] - 128));
    if (P_(brd) == 2 && P_(fm1) >= 3) D[12] = clip14(D[12] + cut - 8192);
    e->cutB = cut >> 6; e->resB = D[11] >> 6; e->cv1 = D[12] >> 6; e->cv2 = D[13] >> 6;
    for (i = 0; i < 2; ++i) { if (D[17 + i] > 6000) { if (!e->trigSt[i]) eTrig(e, i, 0); e->trigSt[i] = 1; } else e->trigSt[i] = 0; }
    e->prm[0] = D[2] >> 7; e->prm[1] = D[3] >> 7;
    am = ((D[14] >> 7) - 64) << 1;
    eUpdate(e, 0, cl7((D[19] >> 7) - am), D[20] >> 7, D[21] >> 7, D[22] >> 7);
    eUpdate(e, 1, cl7((D[23] >> 7) - am), D[24] >> 7, D[25] >> 7, D[26] >> 7);
    bp = e->pv + e->pinc; if ((e->pinc > 0) != (bp < e->pt)) { bp = e->pt; e->pinc = 0; } e->pv = bp;
    bp += (D[6] - 8192) >> 4; bp += (D[7] - 8192) >> 7; bp += e->G->tune;
    for (i = 0; i < 2; ++i) {
        int p = bp, sh, rg, sec, off;
        if (P_(op) == 9 && i == 0 && e->bass) p = p - e->pv + e->bass;
        sh = e->P->v[i ? k_o2s : k_o1s]; rg = e->P->v[i ? k_o2r : k_o1r];
        p += ((sh != 10 ? rg : 0) + e->G->oct * 12) * 128; if (i == 1) p += P_(o2d); p += (D[4 + i] - 8192) >> 2;
        while (p >= 128 * 128) p -= 12 * 128;
        e->inc[i] = dmin(.45, 440.0 * pow(2.0, (p / 128.0 - 69) / 12) / e->DSR);
        sec = rg + 24; off = sec < 12 ? 0 : sec > 36 ? 24 : sec - 12; e->fmR[i] = kFmRatios[off] / 256.0;
    }
    e->osc2Off = P_(op) == 9 && !e->bass;
    gg2 = D[8] >> 6; gg1 = 255 - gg2; mask = 255; op = P_(op);
    {
        static const int m4[4] = {4,1,8,2}, m8[8] = {4,1,8,8,2,4,8,2};
        if (op == 10) mask = (e->trig & 1) ? 0x0e : 0x0d; else if (op == 11) mask = m4[e->trig & 3]; else if (op == 12) mask = m8[e->trig & 7]; else if (op == 13) mask = S[2] >> 4;
    }
    if (mask != 255 && (mask & 3) != 3) { gg2 = (mask & 1) ? 255 : 0; gg1 = (mask & 2) ? 255 : 0; }
    sg = D[10] >> 7; if (mask != 255) { sg = (mask & 4) ? sg : 0; if ((mask & 3) == 0) sg = imin(255, sg << 1); }
    ng = D[9] >> 8; if (mask != 255) { ng = (mask & 8) ? ng : 0; if (mask == 8) ng = imin(255, ng << 1); }
    e->g1 = gg1; e->g2 = gg2; e->subG = sg; e->noiseG = ng;
    setFilter(e);
}

/* ---------- analog filter section: 8 filter boards ---------- */
static double fcOf(const eng_t *e, double v) { return dmin(13.0 * pow(2.0, v / 24), e->sr * .45); }
static void svf(const eng_t *e, double fr, double k, double *a1, double *a2, double *a3)
{
    const double g = tan(M_PI * dmin(fr, e->sr * .49) / e->sr);
    *a1 = 1 / (1 + g * (g + k)); *a2 = g * *a1; *a3 = g * *a2;
}

static void setFilter(eng_t *e)
{
    const int b = P_(brd);
    fc_t *c = &e->fc;
    double f, r;
    if (b != e->lastBrd) { e->lastBrd = b; memset(&e->f1, 0, sizeof e->f1); memset(&e->f2, 0, sizeof e->f2); memset(e->buf, 0, SHR_BUF * sizeof(float)); }
    e->cutS += (e->cutB - e->cutS) * .5;
    f = fcOf(e, e->cutS); r = e->resB / 255.0;
    e->bpmNow = e->hostBpm > 0 ? e->hostBpm : (P_(bpm) < 40 ? 120 : P_(bpm));
    if (b == 2) { c->k1 = 2 - 2 * r * .985; svf(e, f, c->k1, &c->a1, &c->a2, &c->a3); c->k2 = 2 - 2 * (e->cv2 / 255.0) * .985; svf(e, fcOf(e, e->cv1), c->k2, &c->b1, &c->b2, &c->b3); }
    else if (b == 3) { c->k1 = 2 - 2 * r * .98; svf(e, f, c->k1, &c->a1, &c->a2, &c->a3); }
    else if (b == 4) { c->F = dmin(1.0, 2 * sin(M_PI * f / (4 * e->sr))); c->q = 2 - r * 1.97; c->drv = P_(cut2) > 0 ? 4.5 : 1.2; c->fmfb = P_(res2) > 0; }
    else if (b == 7) { c->k1 = 2 - 2 * r * .97; svf(e, f, c->k1, &c->a1, &c->a2, &c->a3); c->spfb = P_(cut2) / 127.0; }
    else {
        double g = 1 - exp(-2 * M_PI * f / (2 * e->sr)), k = r * 4.1;
        if (b == 1) k = r * 4.4;
        if (b == 5) { const int fl = P_(fm2) & 3; k = (fl & 1) ? r * 4.9 : r * 4.1 * .6; if (fl == 2) { e->wob += 2 * M_PI * .7 / e->CR; g *= 1 + .12 * sin(e->wob); } }
        c->g = dmin(.95, g); c->k = k;
        if (b == 1) c->hpA = exp(-2 * M_PI * fcOf(e, e->cv1) / e->sr);
        if (b == 6) {
            const double t = .02 + pow(P_(cut2) / 127.0, 1.5) * .98;
            const int tl = imin(15, P_(fm2));
            c->dlyT = dmin(t * e->sr, (double)SHR_BUF - 4); c->dlyLvl = P_(res2) / 63.0; c->dlyFb = imin(15, P_(fm1)) / 15.0 * .92;
            c->tilt = tl;
            c->tiltA = tl < 8 ? exp(-2 * M_PI * (700 * pow(2.0, tl * .55)) / e->sr) : tl > 8 ? exp(-2 * M_PI * (60 * pow(2.0, (tl - 8) * .75)) / e->sr) : 0;
        }
    }
}

static double dread(const eng_t *e, double d)
{
    const int N = SHR_BUF, M = N - 1; double p = e->bw - d, fr; int i;
    while (p < 0) p += N;
    i = (int)p; fr = p - i; return e->buf[i & M] + (e->buf[(i + 1) & M] - e->buf[i & M]) * fr;
}
static void dwrite(eng_t *e, double v) { e->buf[e->bw] = (float)v; e->bw = (e->bw + 1) & (SHR_BUF - 1); }

static double bbd(eng_t *e, double y)
{
    f1_t *f = &e->f1; const fc_t *c = &e->fc; double w, fb;
    if (!(f->dc > 0)) f->dc = c->dlyT;
    f->dc += (c->dlyT - f->dc) * .0004;
    w = dread(e, f->dc); f->bl += (w - f->bl) * .45; w = f->bl;
    fb = w;
    if (c->tilt < 8) { f->tz = c->tiltA * f->tz + (1 - c->tiltA) * fb; fb = f->tz; }
    else if (c->tilt > 8) { f->tz = c->tiltA * f->tz + (1 - c->tiltA) * fb; fb = fb - f->tz; }
    dwrite(e, tanh(y + c->dlyFb * fb));
    return y + c->dlyLvl * w;
}

static double echo(eng_t *e, double y, double d, double fb, double mix, int dark)
{
    const double maxD = (double)SHR_BUF - 4; double w;
    d = dmin(maxD, dmax(1.0, d)); w = dread(e, d);
    if (dark) { e->f1.dl += (w - e->f1.dl) * .12; w = e->f1.dl; }
    dwrite(e, tanh(y + fb * w)); return y + mix * w;
}

static double fx(eng_t *e, double y)
{
    f1_t *f = &e->f1;
    const double p1 = P_(cut2) / 127.0, p2 = P_(res2) / 63.0, sr = e->sr, beat = sr * 60 / e->bpmNow, maxD = (double)SHR_BUF - 4;
    const int prog = imin(15, P_(fm2)), N = SHR_BUF;
    switch (prog) {
        case 0: { const double d = tanh(y * (1 + p1 * 30)) * .8; f->tone += (d - f->tone) * dmin(1.0, .03 + p2 * .97); return f->tone; }
        case 1: { const int n = 1 + (int)floor(p1 * 40); if (++f->cc >= n) { const double q = pow(2.0, 15 - p2 * 13); f->cc = 0; f->ch = round(y * q) / q; } return f->ch; }
        case 2: case 3: { const double d = (.0002 + p1 * .02) * sr, w = dread(e, d), fb = (prog == 2 ? 1 : -1) * p2 * .95; const double o = y + fb * w; dwrite(e, o); return o * .7; }
        case 4: { f->rp += (20 * pow(2.0, p1 * 9)) / sr; if (f->rp >= 1) f->rp -= 1; return y * (1 - p2) + y * sin(2 * M_PI * f->rp) * p2; }
        case 5: return echo(e, y, (.05 + p1 * .95) * sr, 0, p2 * .8, 0);
        case 6: return echo(e, y, (.05 + p1 * .95) * sr, p2 * .9, .5, 0);
        case 7: return echo(e, y, (.05 + p1 * .95) * sr, p2 * .95, .5, 1);
        case 8: return echo(e, y, beat / 4 * (1 + floor(p1 * 15)), p2 * .9, .5, 0);
        case 9: return echo(e, y, beat / 4 * (1 + floor(p1 * 15)), p2 * .95, .5, 1);
        case 10: return echo(e, y, beat / 4, p1 * .9, p2, 0);
        case 11: return echo(e, y, beat / 3, p1 * .9, p2, 0);
        case 12: return echo(e, y, beat / 2, p1 * .9, p2, 0);
        case 13: return echo(e, y, beat * .75, p1 * .9, p2, 0);
        case 14: {
            const int len = (int)dmin(maxD, floor((.1 + p1 * 1.9) * sr));
            if (p2 >= .5) {
                int i;
                if (!f->lp0) { f->lp0 = 1; f->lpos = 0; f->lst = e->bw; }
                i = (f->lst - len + f->lpos + N) & (N - 1); f->lpos = (f->lpos + 1) % imax(1, len); return e->buf[i];
            }
            f->lp0 = 0; dwrite(e, y); return y;
        }
        default: {
            const int st = (int)lround(p1 * 24) - 12; const double ratio = pow(2.0, st / 12.0), win = .05 * sr;
            double ps2, w;
            dwrite(e, y);
            f->ps += 1 - ratio; if (f->ps < 0) f->ps += win; if (f->ps >= win) f->ps -= win;
            ps2 = fmod(f->ps + win / 2, win);
            w = dread(e, f->ps + 2) * sin(M_PI * f->ps / win) + dread(e, ps2 + 2) * sin(M_PI * ps2 / win);
            return y * (1 - p2) + w * p2;
        }
    }
}

static double filt(eng_t *e, double x)
{
    static const double P4[15][5] = {{0,0,0,0,1},{0,0,0,1,0},{0,0,1,0,0},{0,1,0,0,0},{1,-1,0,0,0},{1,-2,1,0,0},{1,-3,3,-1,0},{0,2,-2,0,0},{0,0,4,-8,4},{1,-2,2,0,0},{1,-4,8,-8,4},{0,0,1,-2,1},{0,1,-3,3,-1},{.5,-1,1,0,.5},{.5,-2,4,-4,2.5}};
    const int b = P_(brd);
    f1_t *f = &e->f1; f2_t *g2 = &e->f2; const fc_t *c = &e->fc;
    double g, k, u = 0, y, sat; int j, fl;
    if (b == 2) {
        const double v3 = x - f->ic2, v1 = c->a1 * f->ic1 + c->a2 * v3, v2 = f->ic2 + c->a2 * f->ic1 + c->a3 * v3;
        int m1, serial, m2; double y1, in, w3, w1, w2, y2;
        f->ic1 = 2 * v1 - f->ic1; f->ic2 = 2 * v2 - f->ic2;
        m1 = P_(fm1) % 3; y1 = m1 == 0 ? v2 : m1 == 1 ? v1 : x - c->k1 * v1 - v2;
        serial = P_(fm2) >= 3; in = serial ? y1 : x;
        w3 = in - g2->ic2; w1 = c->b1 * g2->ic1 + c->b2 * w3; w2 = g2->ic2 + c->b2 * g2->ic1 + c->b3 * w3;
        g2->ic1 = 2 * w1 - g2->ic1; g2->ic2 = 2 * w2 - g2->ic2;
        m2 = P_(fm2) % 3; y2 = m2 == 0 ? w2 : m2 == 1 ? w1 : in - c->k2 * w1 - w2;
        f->ic1 = tanh(f->ic1 * .5) * 2; g2->ic1 = tanh(g2->ic1 * .5) * 2;
        return serial ? y2 : (y1 + y2) * .6;
    }
    if (b == 3 || b == 7) {
        const double inx = b == 7 ? x + c->spfb * 1.6 * tanh(2 * f->spy) : x;
        const double v3 = inx - f->ic2, v1 = c->a1 * f->ic1 + c->a2 * v3, v2 = f->ic2 + c->a2 * f->ic1 + c->a3 * v3;
        double hp; int m;
        f->ic1 = 2 * v1 - f->ic1; f->ic2 = 2 * v2 - f->ic2;
        hp = inx - c->k1 * v1 - v2;
        if (b == 3) { m = imin(4, P_(fm1)); y = m == 0 ? v2 : m == 1 ? v1 : m == 2 ? hp : m == 3 ? v2 + hp : inx - 2 * c->k1 * v1; return fx(e, y); }
        m = P_(fm1) & 3; y = m == 0 ? v2 : m == 1 ? v1 : m == 2 ? hp : inx - 2 * c->k1 * v1;
        f->ic1 = tanh(f->ic1 * .4) * 2.5; f->spy = y; return y * .8;
    }
    if (b == 4) {
        double hp = 0;
        x = tanh(x * c->drv);
        for (j = 0; j < 2; ++j) {
            double F = c->F; if (c->fmfb) F = dmin(1.0, dmax(.002, F * (1 + .9 * f->lp)));
            f->lp += F * f->bp; hp = x - f->lp - c->q * f->bp; f->bp += F * hp;
            f->bp = dmax(-1.3, dmin(1.3, f->bp)); f->lp = dmax(-2.0, dmin(2.0, f->lp));
        }
        return (P_(fm1) % 2) ? f->bp : f->lp;
    }
    g = c->g; k = c->k;
    fl = P_(fm2) & 3;
    sat = b == 1 ? .7 : b == 5 ? (fl == 3 ? 2.2 : fl == 1 ? 1.4 : 1) : 1;
    for (j = 0; j < 2; ++j) { u = tanh((x * (1 + k * .4) - k * f->y4) * sat) / sat; f->y1 += g * (u - f->y1); f->y2 += g * (f->y1 - f->y2); f->y3 += g * (f->y2 - f->y3); f->y4 += g * (f->y3 - f->y4); }
    y = f->y4;
    if (b == 5) { const double *m = P4[imin(14, P_(fm1))]; y = (m[0] * u + m[1] * f->y1 + m[2] * f->y2 + m[3] * f->y3 + m[4] * f->y4) * .8; }
    if (b == 1) { f->hz = c->hpA * f->hz + (1 - c->hpA) * y; y -= f->hz; }
    if (b == 6) y = bbd(e, y);
    return y;
}

/* ---------- digital oscillators ---------- */
static double blep(double t, double dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }

static double osc(eng_t *e, osc_t *O, int sh, double dt, int pr, int i)
{
    static const double FORM[5][3] = {{730,1090,2440},{530,1840,2480},{270,2290,3010},{570,840,2410},{300,870,2240}};
    const double TAU = 6.283185307179586, pf = pr / 127.0;
    double ph = O->ph + dt, y = 0;
    O->wrap = 0; if (ph >= 1) { ph -= 1; O->wrap = 1; } O->ph = ph;
    switch (sh) {
        case 0: return 128;
        case 1: { double p2 = ph + .5; if (p2 >= 1) p2 -= 1; y = (2 * ph - 1 - blep(ph, dt) + pf * (2 * p2 - 1 - blep(p2, dt))) / (1 + pf * .5); } break;
        case 2: { const double pw = .5 - pf * .46; double q = ph - pw; if (q < 0) q += 1; y = (ph < pw ? 1 : -1) + blep(ph, dt) - blep(q, dt); } break;
        case 3: { const double tri = ph < .5 ? 4 * ph - 1 : 3 - 4 * ph, c = -1 + pf * 1.6, v = tri < c ? c : tri; y = (v - c) / (1 - c) * 2 - 1; } break;
        case 4: { const double d = .5 - pf * .48, q = ph < d ? ph / d * .5 : .5 + (ph - d) / (1 - d) * .5; y = -cos(TAU * q); } break;
        case 5: y = (1 - ph) * cos(TAU * ph * (1 + pf * 14)) * 1.4; break;
        case 6: { const double w = ph < .5 ? 2 * ph : 2 - 2 * ph; y = w * cos(TAU * ph * (1 + pf * 14)) * 1.4; } break;
        case 7: { const double q = ph < .5 ? ph * 2 : ph * 2 - 1; y = (ph < .5 ? 1 : -1) * (1 - q) * cos(TAU * q * (1 + pf * 14)) * 1.2; } break;
        case 8: y = sin(TAU * ph * (1 + pf * 12)) * (ph < .5 ? 1 : -1); break;
        case 9: { const double d = pf * .03, R[4] = {1, 1 + d, 1 - d * .8, 1 + d * 2.1}; double s = 0; int k; for (k = 0; k < 4; ++k) { double p = O->p[k] + dt * R[k]; if (p >= 1) p -= 1; O->p[k] = p; s += 2 * p - 1; } y = s * .42; } break;
        case 10: { double m8; O->m += dt * e->fmR[i]; if (O->m >= 1) O->m -= floor(O->m); m8 = (sin(TAU * O->m) + 1) * 127.5; y = sin(TAU * (ph + m8 * pr * 2 / 65536.0)); } break;
        case 19: { const int wi = pr >> 4, g = (pr & 15) << 4, w2 = wi < 7 ? wi + 1 : wi; const double pos = ph * 128; const int pi = (int)pos; const double fr = pos - pi;
            const double a = kWaves[wi * 129 + pi] + (kWaves[wi * 129 + pi + 1] - kWaves[wi * 129 + pi]) * fr, b = kWaves[w2 * 129 + pi] + (kWaves[w2 * 129 + pi + 1] - kWaves[w2 * 129 + pi]) * fr;
            return (a * (255 - g) + b * g) / 255; }
        case 20: { const int x = (int)(ph * 256), m = 1 + (pr >> 3); return (x ^ ((x * m) >> 3)) & 255; }
        case 21: { const int hold = 1 + (int)(pf * pf * 48); O->c++; if (O->c >= hold) { const double q = pow(2.0, imax(1, 7 - (int)(pf * 6))); O->c = 0; O->sh = round(sin(TAU * ph) * q) / q; } y = O->sh; } break;
        case 22: { double lt, pw, q; O->lf += (.15 + pf * 5) / e->DSR; if (O->lf >= 1) O->lf -= 1; lt = O->lf < .5 ? 4 * O->lf - 1 : 3 - 4 * O->lf; pw = .5 + lt * (.08 + pf * .38); q = ph - pw; if (q < 0) q += 1; y = (ph < pw ? 1 : -1) + blep(ph, dt) - blep(q, dt); } break;
        case 23: { const double w = rndf(e) * 2 - 1, c = 1 - pf * .96; O->n += (w - O->n) * c; y = O->n * (1 + pf * 2.5); } break;
        case 24: { const double f0 = dt * e->DSR, v = pf * 4; const int vi = imin(3, (int)v); const double vf = v - vi, win = (1 - ph) * (1 - ph), Gk[3] = {1, .5, .25}; double s = 0; int k;
            for (k = 0; k < 3; ++k) { const double c = FORM[vi][k] * (1 - vf) + FORM[vi + 1][k] * vf; s += Gk[k] * sin(TAU * ph * c / f0); } y = s * win * 1.1; } break;
        default: {
            const int idx = sh >= 25 ? sh - 25 + 8 : sh - 11;
            int b, ns, ptr, w1, w2, g, pi, i1, i2; double pos, fr, a, c;
            if (idx < 0 || idx > 17) return 128;
            b = idx * 18; ns = kWavetables[b]; ptr = (pr << 1) * ns; w1 = kWavetables[b + 1 + (ptr >> 8)]; w2 = kWavetables[b + 2 + (ptr >> 8)]; g = ptr & 255;
            pos = ph * 128; pi = (int)pos; fr = pos - pi; i1 = w1 * 129 + pi; i2 = w2 * 129 + pi;
            a = kWaves[i1] + (kWaves[i1 + 1] - kWaves[i1]) * fr; c = kWaves[i2] + (kWaves[i2 + 1] - kWaves[i2]) * fr;
            return (a * (255 - g) + c * g) / 255;
        }
    }
    y = y * 127.5 + 127.5; return y < 0 ? 0 : y > 255 ? 255 : y;
}

static int trGen(eng_t *e, int sb)
{
    int v = 0;
    switch (sb) {
        case 6: e->trGain = e->trc; e->trc--; v = e->trc < 32 ? 255 : 0; break;
        case 7: e->trGain = e->trc; e->trc--; e->trRng = (e->trRng * 73 + e->trc) & 255; v = e->trRng; break;
        case 8: e->trDec = (e->trDec + 2) & 255; if (e->trDec >= 16) { e->trDec = (e->trDec - 17) & 255; e->trRng = (e->trRng * 73 + e->trc) & 255; if (e->trDec == 0) { e->trc--; e->trGain = (e->trc & 0x80) ? (~e->trc) & 255 : e->trc; } } v = e->trRng; break;
        case 9: e->trc--; e->trGain = e->trc >= 64 ? 255 : (e->trc << 2); v = (e->trc * 57) & 255; break;
        default: e->trc--; e->trGain = e->trc > 0 ? 255 : 0; v = 0;
    }
    return v;
}

static int digital(eng_t *e)
{
    const int a = (int)lround(osc(e, &e->o[0], P_(o1s), e->inc[0], e->prm[0], 0)) & 255;
    int b, x, sb;
    if (P_(op) == 1 && e->o[0].wrap) e->o[1].ph = 0;
    b = e->osc2Off ? 128 : (int)lround(osc(e, &e->o[1], P_(o2s), e->inc[1], e->prm[1], 1)) & 255;
    if (!e->g1 && !e->g2) x = 128;
    else switch (P_(op)) {
        case 2: { const int r = ((((a - 128) * (b - 128)) >> 8) + 128) & 255; x = (a * e->g1 + r * e->g2) >> 8; } break;
        case 3: x = (a ^ b ^ e->g2) & 255; break;
        case 4: { const int y = (a >> 1) + (b >> 1); x = (y * e->g1 + dist[y] * e->g2) >> 8; } break;
        case 7: { const int y = (a >> 1) + (b >> 1); x = (y * e->g1 + ((y + 128) & 255) * e->g2) >> 8; } break;
        case 8: { const int s = e->g2 >> 5, m = 255 - ((1 << s) - 1); x = ((a >> 1) + (b >> 1)) & m; } break;
        default: x = (a * e->g1 + b * e->g2) >> 8;
    }
    sb = P_(sub);
    if (sb < 6) {
        double si = e->inc[0] / 2; int s = sb, v;
        if (s >= 3) { si /= 2; s -= 3; }
        e->subPh += si; if (e->subPh >= 1) e->subPh -= 1;
        if (s != 1) v = e->subPh < (s == 0 ? .5 : .25) ? 0 : 255; else { const int t = (int)(e->subPh * 512) & 255; v = e->subPh >= .5 ? t : 255 - t; }
        x = (x * (255 - e->subG) + v * e->subG) >> 8;
    } else if (e->trc > 0) { int sg = e->subG, v, amp; if (sg < 128) sg <<= 1; v = trGen(e, sb); amp = (e->trGain * sg) >> 8; x = (x * (255 - amp) + v * amp) >> 8; }
    if (P_(op) == 5 || P_(op) == 6) { const int dec = P_(op) == 5 ? 4 : 8; if (e->crushC == 0) e->crushV = x; else x = e->crushV; e->crushC = (e->crushC + 1) % dec; }
    e->noise = (e->noise * 73 + 1) & 255;
    x = (x * (255 - e->noiseG) + e->noise * e->noiseG) >> 8;
    return x;
}

/* one sample of a voice, -1.5 .. 1.5 */
static inline double e_sample(eng_t *e)
{
    double y, yy, out;
    e->cAcc += e->cInc; if (e->cAcc >= 1) { e->cAcc -= 1; e_tick(e); }
    e->dAcc += e->dInc; while (e->dAcc >= 1) { e->dAcc -= 1; e->dOut = digital(e); }
    y = filt(e, (e->dOut - 128) / 128.0);
    e->vcaF += (e->vcaB / 255.0 - e->vcaF) * e->vcaC; y *= e->vcaF;
    yy = y - e->dcx + .995 * e->dcy; e->dcx = y; e->dcy = yy;
    out = yy * e->vol * .9; out = out > 1.5 ? 1 : out < -1.5 ? -1 : out - out * out * out / 6.75;
    if (!isfinite(out)) { out = 0; memset(&e->f1, 0, sizeof e->f1); memset(&e->f2, 0, sizeof e->f2); e->dcx = e->dcy = 0; memset(e->buf, 0, SHR_BUF * sizeof(float)); }
    return out;
}

/* ======================================================================== four voices === */
static struct {
    shr_patch_t patch;
    shr_sys_t sys;
    eng_t v[SHR_NVOICE];
    int8_t note[SHR_NVOICE];            /* the key each voice plays (poly), -1 free */
    uint32_t age[SHR_NVOICE], clock;
    int8_t held[128];                   /* poly hold: a key let go while PLAY holds */
    int nvoice, hold;
    double gain_now;
} S;
static float shr_bufs[SHR_NVOICE][SHR_BUF];

static int mono_mode(void) { return S.nvoice == 1 || S.patch.v[k_mode] != 0; }

void shr_init(double sample_rate)
{
    int i;
    tables_init();
    shr_patch_init(&S.patch);
    S.sys.oct = 0; S.sys.raga = 0; S.sys.tune = 0; S.sys.lofi = 1;
    for (i = 0; i < SHR_NVOICE; ++i) { e_init(&S.v[i], sample_rate, &S.patch, &S.sys, shr_bufs[i], 0x12345678u + 0x9E3779B9u * (uint32_t)i); S.note[i] = -1; }
    S.nvoice = SHR_NVOICE;
}
shr_patch_t *shr_patch(void) { return &S.patch; }
shr_sys_t *shr_sys(void) { return &S.sys; }
int shr_voices(void) { return S.nvoice; }
int shr_hold(void) { return S.hold; }

void shr_panic(void)
{
    int i;
    for (i = 0; i < SHR_NVOICE; ++i) { e_panic(&S.v[i]); S.note[i] = -1; }
    memset(S.held, 0, sizeof S.held);
    S.hold = 0;
}
void shr_patch_changed(void) { shr_panic(); }
void shr_set_voices(int n) { n = cl(n, 1, SHR_NVOICE); if (n != S.nvoice) { shr_panic(); S.nvoice = n; } }

void shr_note_on(int n, int v)
{
    int i, best = -1;
    if (n < 0 || n > 127) return;
    if (!v) { shr_note_off(n); return; }
    if (mono_mode()) { e_note_on(&S.v[0], n, v); return; }
    S.held[n] = 0;
    for (i = 0; i < S.nvoice; ++i) if (S.note[i] == n) best = i;              /* the same key again: its voice */
    if (best < 0) for (i = 0; i < S.nvoice; ++i)                              /* a free voice, the longest free */
        if (S.note[i] < 0 && (best < 0 || S.age[i] < S.age[best])) best = i;
    if (best < 0) for (i = 0; i < S.nvoice; ++i)                              /* all busy: the oldest note */
        if (best < 0 || S.age[i] < S.age[best]) best = i;
    if (S.note[best] >= 0 && S.note[best] != n) { e_note_off(&S.v[best], S.note[best]); S.held[S.note[best]] = 0; }
    S.note[best] = (int8_t)n; S.age[best] = ++S.clock;
    e_note_on(&S.v[best], n, v);
}

void shr_note_off(int n)
{
    int i;
    if (n < 0 || n > 127) return;
    if (mono_mode()) { e_note_off(&S.v[0], n); return; }
    if (S.hold) { for (i = 0; i < S.nvoice; ++i) if (S.note[i] == n) S.held[n] = 1; return; }
    for (i = 0; i < S.nvoice; ++i) if (S.note[i] == n) { e_note_off(&S.v[i], n); S.note[i] = -1; S.age[i] = ++S.clock; }
}

void shr_set_hold(int on)
{
    int n;
    S.hold = on;
    if (mono_mode()) { e_set_jam(&S.v[0], on); return; }
    if (!on) for (n = 0; n < 128; ++n) if (S.held[n]) { S.held[n] = 0; shr_note_off(n); }
}

static void all_src(int i, int v) { int k; for (k = 0; k < SHR_NVOICE; ++k) S.v[k].src[i] = v; }
void shr_bend(float v) { all_src(8, cl((int)lround((v + 1) * 127.5), 0, 255)); }
void shr_wheel(float v) { all_src(6, (int)lround(v * 254)); }
void shr_after(float v) { all_src(7, (int)lround(v * 254)); }
void shr_cc(int i, float v) { if (i >= 0 && i < 4) all_src(14 + i, (int)lround(v * 254)); }

int shr_step(void) { return S.v[0].running && S.patch.v[k_mode] != 0 ? S.v[0].lastStep : -1; }

uint32_t shr_voice_notes(int8_t *notes)
{
    uint32_t on = 0; int i;
    for (i = 0; i < SHR_NVOICE; ++i) {
        const eng_t *e = &S.v[i];
        notes[i] = (int8_t)(mono_mode() ? (i == 0 && e->nmono ? e->mono[e->nmono - 1].n : -1) : S.note[i]);
        if (i < S.nvoice && (e->gate || e->vcaF > 0.01)) on |= 1u << i;
    }
    return on;
}

void shr_render(int32_t *lr, uint32_t n, uint32_t gain_q12)
{
    uint32_t i;
    int k, nv = mono_mode() ? 1 : S.nvoice;
    const double gain = (double)gain_q12 / 4096.0 * 8300000.0 * (nv == 1 ? 0.95 : 0.8);
    for (i = 0; i < n; ++i) {
        double s = 0, o;
        for (k = 0; k < nv; ++k) s += e_sample(&S.v[k]);
        /* voices past the used ones: their tails (an echo, a release) die out */
        for (; k < SHR_NVOICE; ++k) if (S.v[k].vcaF > 1e-4 || S.v[k].gate) s += e_sample(&S.v[k]);
        S.gain_now += (gain - S.gain_now) * 0.004;
        o = s * (nv == 1 ? 1.0 : 0.6);
        o = o > 1.5 ? 1 : o < -1.5 ? -1 : o - o * o * o / 6.75;
        o *= S.gain_now;
        lr[2 * i] = lr[2 * i + 1] = (int32_t)o;
    }
}

/* ======================================================================== the bank === */
int shr_nfactory(void) { return kNumPrograms; }
const char *shr_factory_name(int i) { return (i >= 0 && i < kNumPrograms) ? kPrograms[i].name : ""; }
const char *shr_factory_cat(int i) { return (i >= 0 && i < kNumPrograms) ? kPrograms[i].category : ""; }

static int hexbytes(const char *h, uint8_t *b, int max)
{
    int n = 0;
#define NIB(c) ((c) <= '9' ? (c) - '0' : ((c) | 32) - 'a' + 10)
    for (; h[0] && h[1] && n < max; h += 2) b[n++] = (uint8_t)((NIB(h[0]) << 4) | NIB(h[1]));
#undef NIB
    return n;
}
static int s8(int v) { return v > 127 ? v - 256 : v; }

/* a firmware patch (92 bytes) and its sequence (32 bytes) into P (ShruthiBank.cpp decodePatch) */
static int decode(const uint8_t *in, int nin, const uint8_t *seq, int nseq, shr_patch_t *P, const shr_patch_t *keep)
{
    static const int envK[8] = {k_e1a,k_e1d,k_e1s,k_e1r,k_e2a,k_e2d,k_e2s,k_e2r};
    static const int lK[2][4] = {{k_l1w,k_l1r,k_l1a,k_l1m},{k_l2w,k_l2r,k_l2a,k_l2m}};
    static const int qK[2][3] = {{k_q1a,k_q1b,k_q1o},{k_q2a,k_q2b,k_q2o}};
    static const int ks[10] = {k_mode,k_bpm,k_grv,k_gam,k_adir,k_arng,k_apat,k_div,k_port,k_lgt};
    uint8_t b[92]; int16_t *v; int i, j, hasSeq, nl;
    if (nin < 92) return 0;
    memcpy(b, in, 92);
    if (b[89] == 0x6e && b[90] == 0x67) for (i = 84; i < 92; ++i) b[i] = 0;
    shr_patch_init(P);
    v = P->v;
    v[k_o1s] = cl(b[0],0,34); v[k_o1p] = cl(b[1],0,127); v[k_o1r] = cl(s8(b[2]),-24,24); v[k_op] = cl(b[3],0,13);
    v[k_o2s] = cl(b[4],0,34); v[k_o2p] = cl(b[5],0,127); v[k_o2r] = cl(s8(b[6]),-24,24); v[k_o2d] = cl(b[7],0,127);
    v[k_bal] = cl(b[8],0,63); v[k_subl] = cl(b[9],0,63); v[k_nse] = cl(b[10],0,63); v[k_sub] = cl(b[11],0,10);
    v[k_cut] = cl(b[12],0,127); v[k_res] = cl(b[13],0,63); v[k_fenv] = cl(s8(b[14]),0,63); v[k_flfo] = cl(s8(b[15]),0,63);
    for (i = 0; i < 8; ++i) v[envK[i]] = cl(b[16 + i], 0, 127);
    for (j = 0; j < 2; ++j) { const int o = 24 + j * 4; v[lK[j][0]] = cl(b[o],0,20); v[lK[j][1]] = cl(b[o+1],0,143); v[lK[j][2]] = cl(b[o+2],0,127); v[lK[j][3]] = cl(b[o+3],0,3); }
    for (i = 0; i < 12; ++i) { P->mtx[i][0] = cl(b[32+i*3],0,31); P->mtx[i][1] = cl(b[33+i*3],0,26); P->mtx[i][2] = cl(s8(b[34+i*3]),-63,63); }
    for (i = 0; i < 8; ++i) { char c = (char)b[68 + i]; P->name[i] = (c >= 32 && c < 127) ? c : '_'; }
    P->name[8] = 0;
    for (nl = 8; nl > 0 && P->name[nl - 1] == ' '; --nl) P->name[nl - 1] = 0;
    v[k_cut2] = cl(b[84],0,127); v[k_res2] = cl(b[85],0,63); v[k_fm1] = cl(b[86] >> 4,0,14); v[k_fm2] = cl(b[86] & 15,0,15);
    {
        const int od[4] = {b[87], b[88], b[89], b[90]};
        for (j = 0; j < 2; ++j) {
            const int x = od[j*2], y = od[j*2+1]; int a = x & 0x3f, bb = y >> 3, o = y & 7;
            if (x & 0x80) o |= 8;
            if (x & 0x40) bb |= 0x20;
            v[qK[j][0]] = cl(a,0,31); v[qK[j][1]] = cl(bb,0,31); v[qK[j][2]] = cl(o,0,9);
        }
    }
    hasSeq = b[91] == 0x25;
    if (hasSeq) {
        v[k_lgt] = (b[76] & 0x40) ? 1 : 0; v[k_port] = cl(b[76] & 0x3f,0,63); v[k_mode] = cl(b[77],0,2);
        v[k_bpm] = b[78] < 40 ? 120 : cl(b[78],40,240); v[k_grv] = cl(b[79],0,5); v[k_gam] = cl(b[80],0,127);
        v[k_adir] = cl(b[81] >> 4,0,4); v[k_arng] = cl(b[81] & 15,1,4); v[k_apat] = cl(b[82],0,15); v[k_div] = cl(b[83],0,11);
    } else if (keep) {
        for (i = 0; i < 10; ++i) v[ks[i]] = keep->v[ks[i]];
    }
    if (seq && nseq >= 32) {
        for (i = 0; i < 16; ++i) {
            const int a = seq[i*2], c = seq[i*2+1];
            P->steps[i].g = (a & 0x80) ? ((c & 0x80) ? 2 : 1) : 0; P->steps[i].n = a & 0x7f; P->steps[i].v = (c & 0x70) >> 4; P->steps[i].c = c & 15;
        }
        v[k_len] = keep ? keep->v[k_len] : 16;
    } else if (keep) { for (i = 0; i < 16; ++i) P->steps[i] = keep->steps[i]; v[k_len] = keep->v[k_len]; }
    if (keep) v[k_brd] = keep->v[k_brd];   /* the filter board is the instrument's, as on the Shruthi */
    return hasSeq;
}

int shr_factory_load(int i, shr_patch_t *out, const shr_patch_t *keep)
{
    uint8_t p[100], s[40]; int np, ns;
    shr_patch_t tmp;
    if (i < 0 || i >= kNumPrograms) return 0;
    np = hexbytes(kPrograms[i].patch, p, (int)sizeof p);
    ns = hexbytes(kPrograms[i].sequence, s, (int)sizeof s);
    decode(p, np, s, ns, &tmp, keep);
    strncpy(tmp.name, kPrograms[i].name, sizeof tmp.name - 1);
    tmp.name[sizeof tmp.name - 1] = 0;
    *out = tmp;
    return 1;
}

#ifdef SHR_TEST
/* the first voice's samples as the plugin's Engine::process writes them (the port's check against it) */
void shr_render_raw(float *out, uint32_t n) { uint32_t i; for (i = 0; i < n; ++i) out[i] = (float)e_sample(&S.v[0]); }
#endif
