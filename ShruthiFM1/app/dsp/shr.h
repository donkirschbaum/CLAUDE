/* SPDX-License-Identifier: GPL-3.0-or-later
 * SHRUTHI-4 for the M-VAVE FM-1: the Shruthi XT engine (donkirschbaum/CLAUDE, Source/ShruthiEngine.*) in C, four
 * of them as a polyphonic synth. The modulation, envelope, LFO, sequencer and arpeggiator logic follow the Shruthi-1
 * firmware (c) Emilie Gillet / Mutable Instruments, GPL v3.0. */
#pragma once
#include <stdint.h>

/* the patch's scalar parameters: name, min, max, default (the plugin's order and keys) */
#define SHR_PARAMS(X) \
 X(o1s,0,34,1) X(o1p,0,127,0) X(o1r,-24,24,0) X(op,0,13,0) \
 X(o2s,0,34,2) X(o2p,0,127,16) X(o2r,-24,24,-12) X(o2d,0,127,12) \
 X(bal,0,63,32) X(subl,0,63,0) X(nse,0,63,0) X(sub,0,10,0) \
 X(cut,0,127,100) X(res,0,63,20) X(fenv,0,63,0) X(flfo,0,63,0) \
 X(e1a,0,127,0) X(e1d,0,127,50) X(e1s,0,127,20) X(e1r,0,127,60) \
 X(e2a,0,127,0) X(e2d,0,127,40) X(e2s,0,127,80) X(e2r,0,127,40) \
 X(l1w,0,20,0) X(l1r,0,143,96) X(l1a,0,127,0) X(l1m,0,3,0) \
 X(l2w,0,20,0) X(l2r,0,143,80) X(l2a,0,127,0) X(l2m,0,3,0) \
 X(cut2,0,127,0) X(res2,0,63,0) X(fm1,0,14,0) X(fm2,0,15,0) \
 X(q1a,0,31,0) X(q1b,0,31,0) X(q1o,0,9,0) X(q2a,0,31,0) X(q2b,0,31,0) X(q2o,0,9,0) \
 X(port,0,63,0) X(lgt,0,1,0) X(mode,0,2,0) X(bpm,40,240,120) X(grv,0,5,0) X(gam,0,127,0) \
 X(adir,0,4,0) X(arng,1,4,1) X(apat,0,15,0) X(div,0,11,7) X(len,1,16,16) \
 X(brd,0,7,0)

enum {
#define X(n, a, b, d) k_##n,
    SHR_PARAMS(X)
#undef X
    SHR_NPARAMS
};
typedef struct { const char *id; int16_t min, max, def; } shr_pinfo_t;
extern const shr_pinfo_t shr_pinfo[SHR_NPARAMS];

typedef struct { int8_t g, n, v, c; } shr_step_t;   /* gate 0 off 1 on 2 tie, note, velocity 0..7, control 0..15 */
typedef struct {
    int16_t v[SHR_NPARAMS];
    int8_t mtx[12][3];                  /* source 0..31, destination 0..26, amount -63..63 */
    shr_step_t steps[16];
    char name[12];
} shr_patch_t;

typedef struct { int oct, raga, tune, lofi; } shr_sys_t;

#define SHR_NVOICE 4
#define SHR_BUF 131072                  /* each voice's delay line (boards 3 and 6): 2^17 samples */

void shr_patch_init(shr_patch_t *p);
int shr_nfactory(void);
const char *shr_factory_name(int i);
const char *shr_factory_cat(int i);
/* program i into p: the sequencer settings of the current patch kept when the program has none */
int shr_factory_load(int i, shr_patch_t *p, const shr_patch_t *keep);

/* the synth: four voices on one patch */
void shr_init(double sample_rate);
shr_patch_t *shr_patch(void);           /* the playing patch: edit it in place */
shr_sys_t *shr_sys(void);
void shr_patch_changed(void);           /* after a new program (filter state of a new board, voices released) */
void shr_set_voices(int n);             /* 1 (mono, the original) .. 4 */
int shr_voices(void);
void shr_note_on(int n, int v);
void shr_note_off(int n);
void shr_set_hold(int on);              /* PLAY: the Shruthi's jam (latch) in arp / seq, a hold in poly */
int shr_hold(void);
void shr_bend(float v);                 /* -1..1 */
void shr_wheel(float v);                /* 0..1 */
void shr_after(float v);
void shr_cc(int i, float v);            /* i 0..3: cc A, cc B, breath, pedal */
void shr_panic(void);
void shr_render(int32_t *lr, uint32_t n, uint32_t gain_q12);   /* 24-bit interleaved stereo */
int shr_step(void);                     /* the sequencer's step playing, -1 none */
uint32_t shr_voice_notes(int8_t *notes); /* each voice's note (-1 free); bit v: voice v sounding */
