/* SPDX-License-Identifier: GPL-3.0-or-later */
/* SHRUTHI-4 on fm1-base: the panel, the screen, the programs and the glue to the engine (dsp/shr.c, its own -O2
 * unit). Part of fm1-base's unity build, after the platform: gfx.c and announce.c are in scope.
 *
 *   HOME  play page (cutoff, resonance, amp attack, amp release)      EDIT  osc 1 / osc 2 / mixer / filter
 *   FX    filter board / board 2                                      ENV   env 1 / env 2
 *   LFO   lfo 1 / lfo 2                                               SEL   mod matrix / operator 1 / operator 2
 *   GLO   voices / system                                             ARP   arpeggiator / clock
 *   SEQ   steps / sequence                                            PLAY  hold (the Shruthi's jam)
 *   REC   step record (keys write the sequence)                       SAVE  to a user slot (SAVE again to confirm)
 *   OCT-/OCT+ the keys' octave. A section's button again, or ALGO: its next page; SELECT: every page in turn;
 *   PRESET: the programs (32 user slots, then the Shruthi's 128 and 228 from the community); K1..K4: the page's values. */
#include "fastmath.h"

/* ------------------------------------------------------------------------------------------- names --- */
static const char *const SHAPE[35] = {"NONE","SAW","SQUARE","TRIANG","ZSAW","ZRESO","ZTRI","ZPULSE","ZSYNC","PAD","FM","WAVES","TAMPUR","DIGITL","METALL","BOWED","SLAP","ORGAN","MALE","USER","8BITS","CRUSH","PWM","NOISE","VOWEL","BELISH","POLATD","CELLO","CLPSWP","FEMALE","FMTVOC","FRMNT2","RES3HP","ELECTP","VIBES"};
static const char *const SUBW[11] = {"SQ1","TR1","PL1","SQ2","TR2","PL2","CLICK","GLITCH","BLOW","METAL","POP"};
static const char *const OPN[14] = {"SUM","SYNC","RING","XOR","FUZZ",">>4",">>8","FOLD","BITS","DUO","2STEPS","4STEPS","8STEPS","SEQMIX"};
static const char *const LFOW[21] = {"TRI","SQUARE","S&H","RAMP","STEP","W1","W2","W3","W4","W5","W6","W7","W8","W9","W10","W11","W12","W13","W14","W15","W16"};
static const char *const LFOM[4] = {"FREE","SLAVE","MASTER","1SHOT"};
static const char *const SRC[32] = {"LFO 1","LFO 2","STPSEQ","STPSQ1","STPSQ2","ARP","MWHEEL","AFTTCH","BENDER","OFFSET","CV 1","CV 2","CV 3","CV 4","CC A","CC B","BREATH","PEDAL","NOISE","ENV 1","ENV 2","VELO","RANDOM","NOTE","GATE","AUDIO","OP. 1","OP. 2","= 4","= 8","= 16","= 32"};
static const char *const DST[27] = {"CUTOFF","VCA","PWM1","PWM2","OSC1","OSC2","OSC1+2","FINE","MIX","NOISE","SUBOSC","RESO","CV 1","CV 2","ATK1+2","LFO 1","LFO 2","TRG E1","TRG E2","ATK. 1","DEC. 1","SUS. 1","REL. 1","ATK. 2","DEC. 2","SUS. 2","REL. 2"};
static const char *const OPR[10] = {"OFF","ADD","PROD","MAX","MIN","XOR",">=","<=","QUANTZ","LAG"};
static const char *const MODE[3] = {"KEYS","ARP","SEQ"};
static const char *const GRV[6] = {"SWING","SHUFFL","PUSH","LAG","HUMAN","MONKEY"};
static const char *const ADIR[5] = {"UP","DOWN","UP&DN","RANDOM","PLAYED"};
static const char *const DIVN[12] = {"1/1","1/2","1/3","1/4","1/6","1/8","1/12","1/16","1/24","1/32","1/48","1/96"};
static const char *const BOARD[8] = {"SMR4 LPF","SSM 2044","DUAL SVF","DSP + FX","POLIVOKS","4P MISSN","AN DELAY","SP MULTI"};
static const char *const RAGA[33] = {"EQUAL","JUST","PYTHAG","1/4 EB","1/4 E","1/4 EA","BHAIRAV","GUNAKRI","MARWA","SHREE","PURVI","BILAWAL","YAMAN","KAFI","BHIMPAL","DARBARI","BAGESHR","RAGESHR","KHAMAJ","MI'MAL","PARAMSH","RANGESH","GANGESH","KAMESH","PALAS K","NATBHRV","M.KAUNS","BAIRAGI","B.TODI","CHANDRA","K.TODI","JOGESH","RASIA"};
static const char *const THEME[5] = {"GREEN","AMBER","CYAN","RED","MONO"};
/* the filter boards' four extra values (cut2, res2, fm1, fm2): their names on each board, NULL unused */
static const char *const BRD_P[8][4] = {
    {0, 0, 0, 0}, {"SSM HPF", 0, 0, 0}, {"CUTOFF 2", "RESO 2", "MODE 1", "MODE 2"}, {"FX PRM 1", "FX PRM 2", "FLT MODE", "FX PROG"},
    {"OVERDRV", "FM FDBK", "PVK MODE", 0}, {0, 0, "4PM MODE", "FLAVOUR"}, {"TIME", "LEVEL", "FEEDBACK", "FDBK EQ"}, {"SP FDBK", 0, "SP MODE", 0}};
static const int8_t BRD_MAX[8][4] = {{127,63,14,15},{127,63,14,15},{127,63,5,5},{127,63,4,15},{1,1,1,15},{127,63,14,3},{127,63,15,15},{127,63,3,15}};
static const char *const FM1N2[6] = {"LPF","BPF","HPF","LP<","BP<","HP<"}, *const FM2N2[6] = {"+LP","+BP","+HP",">LP",">BP",">HP"};
static const char *const FM1N3[5] = {"LP","BP","HP","NOTCH","AP"};
static const char *const FM2N3[16] = {"DIST","CRUSH","+COMB","-COMB","RING","DELAY","FB DLY","DUB","SYNC FB","SYNC DUB","1/16 DL","1/12 DL","1/8 DL","3/16 DL","LOOPER","PITCH"};
static const char *const FM1N4[2] = {"LP","BP"}, *const FM1N7[4] = {"LP","BP","HP","AP"};
static const char *const FM1N5[15] = {"LP4","LP3","LP2","LP1","HP1","HP2","HP3","BP2","BP4","NOTCH","PHASER","H2LP","H3LP","N+LP","P+LP"};
static const char *const FM2N5[4] = {"LIQUID","MS","WOBBLY","WHACKY"};
static const char *const NOTEN[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

/* --------------------------------------------------------------------------------------- settings --- */
#define SET_MAGIC 0x34524853u            /* "SHR4" */
typedef struct {
    uint32_t magic;
    int16_t prog;                        /* 0..NUSER-1 user slots, then the programs */
    int8_t voices, koct;                 /* 1..4; the keys' octave -3..3 */
    int8_t soct, raga, tune, lofi;       /* the Shruthi's system settings */
    int8_t theme, rsv[3];
} settings_t;
static settings_t set;
static shr_patch_t bank[2][BANK_N];      /* the user slots, as saved (name[0] == 0: empty) */

/* ------------------------------------------------------------------------- the engine's mailbox --- */
/* the UI's notes and new patches reach the engine at the top of the next render (the audio interrupt on the FM-1) */
#define EVQ 64
static volatile uint32_t evq[EVQ];
static volatile uint32_t evw, evr;
enum { Q_ON, Q_OFF, Q_HOLD, Q_PANIC, Q_VOICES, Q_AFT };
static void ev_put(uint32_t type, uint32_t a, uint32_t b)
{
    uint32_t w = evw;
    if (w - evr >= EVQ) return;
    evq[w % EVQ] = type | a << 8 | b << 16;
    evw = w + 1;
}
static shr_patch_t pend_patch;
static volatile uint8_t pend;            /* 1: pend_patch is the new patch */

static void midi_in(void);
void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12)
{
    while (evr != evw) {
        uint32_t e = evq[evr % EVQ], a = e >> 8 & 0xFFu, b = e >> 16 & 0xFFu;
        switch (e & 0xFFu) {
            case Q_ON: shr_note_on((int)a, (int)b); break;
            case Q_OFF: shr_note_off((int)a); break;
            case Q_HOLD: shr_set_hold((int)a); break;
            case Q_PANIC: shr_panic(); break;
            case Q_VOICES: shr_set_voices((int)a); break;
            case Q_AFT: shr_after((float)a / 127.0f); break;
        }
        evr++;
    }
    if (pend) {
        *shr_patch() = pend_patch;
        shr_patch_changed();
        pend = 0;
    }
    midi_in();
    shr_render(lr, n, gain_q12);
}
void app_panic(void) { shr_panic(); }

static volatile int midi_prog = -1;      /* a program change: the UI loads it */
static void midi_in(void)                /* audio interrupt: what came in (USB, TRS, Bluetooth), every channel */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xF0u, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        if (st == 0x90u && d2) shr_note_on((int)d1, (int)d2);
        else if (st == 0x80u || st == 0x90u) shr_note_off((int)d1);
        else if (st == 0xE0u) shr_bend((float)((int)(d2 << 7 | d1) - 8192) / 8192.0f);
        else if (st == 0xD0u) shr_after((float)d1 / 127.0f);
        else if (st == 0xC0u) midi_prog = (int)d1;
        else if (st == 0xB0u) {
            if (d1 == 1) shr_wheel((float)d2 / 127.0f);
            else if (d1 == 2) shr_cc(2, (float)d2 / 127.0f);      /* breath */
            else if (d1 == 4) shr_cc(3, (float)d2 / 127.0f);      /* pedal */
            else if (d1 == 16 || d1 == 17) shr_cc((int)d1 - 16, (float)d2 / 127.0f);   /* cc A, cc B */
            else if (d1 == 120 || d1 == 123) shr_panic();
        }
    }
}

/* -------------------------------------------------------------------------------------- programs --- */
static shr_patch_t edit;                 /* the patch as the UI knows it (the engine's is its copy) */
static uint8_t edited;                   /* changed since it was loaded */
static int prog_count(void) { return NUSER + shr_nfactory(); }
static shr_patch_t *user_slot(int i) { return &bank[i / BANK_N][i % BANK_N]; }

static void patch_to_engine(void)        /* a whole new patch: through the mailbox, voices released */
{
    while (pend) {}
    pend_patch = edit;
    pend = 1;
}
static void sys_to_engine(void)
{
    shr_sys_t *g = shr_sys();
    g->oct = set.soct; g->raga = set.raga; g->tune = set.tune; g->lofi = set.lofi;
}

static void prog_load(int i)
{
    i = (i % prog_count() + prog_count()) % prog_count();
    set.prog = (int16_t)i;
    if (i < NUSER) {
        if (user_slot(i)->name[0]) edit = *user_slot(i);
        else { int b = edit.v[k_brd]; shr_patch_init(&edit); edit.v[k_brd] = (int16_t)b; strcpy(edit.name, "init"); }
    } else {
        shr_patch_t keep = edit;
        shr_factory_load(i - NUSER, &edit, &keep);
    }
    edited = 0;
    patch_to_engine();
}

static void bank_load(void)
{
    int b;
    for (b = 0; b < 2; b++)
        if (plat_store_load(OBJ_BANK0 + (uint32_t)b, bank[b], sizeof bank[b]) != (int)sizeof bank[b])
            memset(bank[b], 0, sizeof bank[b]);
}
static void settings_defaults(void)
{
    memset(&set, 0, sizeof set);
    set.magic = SET_MAGIC; set.prog = NUSER; set.voices = 4; set.lofi = 1; set.theme = 1;
}
static void settings_load(void)
{
    if (plat_store_load(OBJ_SET, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC || set.voices < 1 ||
        set.voices > 4 || set.koct < -3 || set.koct > 3 || set.prog < 0 || set.prog >= prog_count() || set.theme < 0 || set.theme > 4)
        settings_defaults();
}
static uint32_t set_saved_at;            /* settings are saved a moment after they change (not on every turn) */
static void settings_touch(void) { set_saved_at = plat_ms() | 1u; }

void app_init(void)
{
    shr_init(44100.0);
    shr_patch_init(&edit);
    settings_load();
    bank_load();
    sys_to_engine();
    shr_set_voices(set.voices);
    prog_load(set.prog);
}

/* ------------------------------------------------------------------------------------------ pages --- */
enum {                                    /* the values that are not the patch's scalars */
    SP_NONE = -1, SP_SLOT = -2, SP_SRC = -3, SP_DST = -4, SP_AMT = -5, SP_VOICES = -6, SP_KOCT = -7, SP_SOCT = -8,
    SP_TUNE = -9, SP_RAGA = -10, SP_LOFI = -11, SP_THEME = -12, SP_STEP = -13, SP_SNOTE = -14, SP_SGATE = -15,
    SP_SVEL = -16, SP_SCTL = -17
};
enum { S_HOME, S_EDIT, S_FX, S_ENV, S_LFO, S_SEL, S_GLO, S_ARP, S_SEQ, NSEC };
typedef struct { const char *name; uint8_t sec; int8_t p[4]; } page_t;
static const page_t PAGES[] = {
    {"PLAY", S_HOME, {k_cut, k_res, k_e2a, k_e2r}},
    {"OSC 1", S_EDIT, {k_o1s, k_o1p, k_o1r, k_sub}},
    {"OSC 2", S_EDIT, {k_o2s, k_o2p, k_o2r, k_o2d}},
    {"MIXER", S_EDIT, {k_op, k_bal, k_subl, k_nse}},
    {"FILTER", S_EDIT, {k_cut, k_res, k_fenv, k_flfo}},
    {"BOARD", S_FX, {k_brd, k_cut2, k_res2, k_fm1}},
    {"BOARD 2", S_FX, {k_fm2, SP_NONE, SP_NONE, SP_NONE}},
    {"ENV 1", S_ENV, {k_e1a, k_e1d, k_e1s, k_e1r}},
    {"ENV 2", S_ENV, {k_e2a, k_e2d, k_e2s, k_e2r}},
    {"LFO 1", S_LFO, {k_l1w, k_l1r, k_l1a, k_l1m}},
    {"LFO 2", S_LFO, {k_l2w, k_l2r, k_l2a, k_l2m}},
    {"MATRIX", S_SEL, {SP_SLOT, SP_SRC, SP_DST, SP_AMT}},
    {"OP 1", S_SEL, {k_q1a, k_q1o, k_q1b, SP_NONE}},
    {"OP 2", S_SEL, {k_q2a, k_q2o, k_q2b, SP_NONE}},
    {"VOICES", S_GLO, {SP_VOICES, SP_KOCT, k_port, k_lgt}},
    {"SYSTEM", S_GLO, {SP_TUNE, SP_RAGA, SP_LOFI, SP_THEME}},
    {"ARP", S_ARP, {k_mode, k_adir, k_arng, k_apat}},
    {"CLOCK", S_ARP, {k_bpm, k_div, k_grv, k_gam}},
    {"STEPS", S_SEQ, {SP_STEP, SP_SNOTE, SP_SGATE, SP_SCTL}},
    {"SEQUENCE", S_SEQ, {k_len, SP_SVEL, k_mode, k_bpm}},
};
#define NPAGES ((int)(sizeof PAGES / sizeof PAGES[0]))
static const uint8_t SEC_BTN[NSEC] = {B_HOME, B_EDIT, B_FX, B_ENV, B_LFO, B_SEL, B_GLO, B_ARP, B_SEQ};

static struct {
    int page, slot, step;                /* the page, the matrix row, the sequencer step shown */
    uint32_t keys, btn;
    int8_t key_note[NKEYS];              /* the note each held key plays */
    int saving, save_to;                 /* SAVE pressed once: the slot it goes to */
    int rec;                             /* step record */
    int hold;
    char msg[2][24];
    uint32_t msg_until, turned_at[4];
    uint8_t redraw, foot;
    int aft;
} ui;

static void text_cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void int_text(int32_t v, char *b)
{
    char t[12]; int n = 0; uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do t[n++] = (char)('0' + u % 10u); while ((u /= 10u) && n < 11);
    if (v < 0) *b++ = '-';
    while (n) *b++ = t[--n];
    *b = 0;
}
static void sint_text(int32_t v, char *b) { if (v > 0) { *b++ = '+'; } int_text(v, b); }
static void upper(char *s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s = (char)(*s - 32); }
static void note_text(int n, char *b) { char o[6]; b[0] = 0; text_cat(b, NOTEN[(n % 12 + 12) % 12]); int_text(n / 12 - 1, o); text_cat(b, o); }

static void prog_text(int i, char *b, int with_name)   /* "U03 NAME", "128 NAME" */
{
    char t[8];
    b[0] = 0;
    if (i < NUSER) { text_cat(b, "U"); if (i + 1 < 10) text_cat(b, "0"); int_text(i + 1, t); }
    else { int f = i - NUSER + 1; if (f < 100) text_cat(b, "0"); if (f < 10) text_cat(b, "0"); int_text(f, t); }
    text_cat(b, t);
    if (with_name) {
        text_cat(b, " ");
        if (i < NUSER) text_cat(b, user_slot(i)->name[0] ? user_slot(i)->name : "(EMPTY)");
        else text_cat(b, shr_factory_name(i - NUSER));
    }
    upper(b);
}

/* a value's range, its getter and setter */
static int brd(void) { return edit.v[k_brd]; }
static int pmin(int p) { return p >= 0 ? shr_pinfo[p].min : p == SP_AMT ? -63 : p == SP_KOCT ? -3 : p == SP_SOCT ? -2 : p == SP_TUNE ? -64 : p == SP_VOICES ? 1 : 0; }
static int pmax(int p)
{
    if (p >= 0) {
        if (p == k_cut2 || p == k_res2 || p == k_fm1 || p == k_fm2) return BRD_MAX[brd()][p - k_cut2];
        return shr_pinfo[p].max;
    }
    switch (p) {
        case SP_SLOT: return 11; case SP_SRC: return 31; case SP_DST: return 26; case SP_AMT: return 63;
        case SP_VOICES: return 4; case SP_KOCT: return 3; case SP_SOCT: return 2; case SP_TUNE: return 64;
        case SP_RAGA: return 32; case SP_LOFI: return 1; case SP_THEME: return 4; case SP_STEP: return 15;
        case SP_SNOTE: return 127; case SP_SGATE: return 2; case SP_SVEL: return 7; case SP_SCTL: return 15;
    }
    return 0;
}
static int pget(int p)
{
    if (p >= 0) return edit.v[p];
    switch (p) {
        case SP_SLOT: return ui.slot; case SP_SRC: return edit.mtx[ui.slot][0]; case SP_DST: return edit.mtx[ui.slot][1];
        case SP_AMT: return edit.mtx[ui.slot][2]; case SP_VOICES: return set.voices; case SP_KOCT: return set.koct;
        case SP_SOCT: return set.soct; case SP_TUNE: return set.tune; case SP_RAGA: return set.raga; case SP_LOFI: return set.lofi;
        case SP_THEME: return set.theme; case SP_STEP: return ui.step; case SP_SNOTE: return edit.steps[ui.step].n;
        case SP_SGATE: return edit.steps[ui.step].g; case SP_SVEL: return edit.steps[ui.step].v; case SP_SCTL: return edit.steps[ui.step].c;
    }
    return 0;
}
static int is_patch(int p) { return p >= 0 || p == SP_SRC || p == SP_DST || p == SP_AMT || p <= SP_SNOTE; }
static void pset(int p, int v)
{
    shr_patch_t *e = shr_patch();        /* the engine reads its patch as it is changed: one value at a time */
    v = clamp(v, pmin(p), pmax(p));
    if (p >= 0) {
        edit.v[p] = (int16_t)v; e->v[p] = (int16_t)v;
        if (p == k_brd) {                /* a board's values in its ranges */
            int k;
            for (k = 0; k < 4; k++) if (edit.v[k_cut2 + k] > pmax(k_cut2 + k)) { edit.v[k_cut2 + k] = (int16_t)pmax(k_cut2 + k); e->v[k_cut2 + k] = edit.v[k_cut2 + k]; }
        }
        if (p == k_mode) ev_put(Q_PANIC, 0, 0), ui.hold = 0;
    } else switch (p) {
        case SP_SLOT: ui.slot = v; break;
        case SP_SRC: edit.mtx[ui.slot][0] = (int8_t)v; e->mtx[ui.slot][0] = (int8_t)v; break;
        case SP_DST: edit.mtx[ui.slot][1] = (int8_t)v; e->mtx[ui.slot][1] = (int8_t)v; break;
        case SP_AMT: edit.mtx[ui.slot][2] = (int8_t)v; e->mtx[ui.slot][2] = (int8_t)v; break;
        case SP_VOICES: set.voices = (int8_t)v; ev_put(Q_VOICES, (uint32_t)v, 0); ui.hold = 0; settings_touch(); break;
        case SP_KOCT: set.koct = (int8_t)v; settings_touch(); break;
        case SP_SOCT: set.soct = (int8_t)v; sys_to_engine(); settings_touch(); break;
        case SP_TUNE: set.tune = (int8_t)v; sys_to_engine(); settings_touch(); break;
        case SP_RAGA: set.raga = (int8_t)v; sys_to_engine(); settings_touch(); break;
        case SP_LOFI: set.lofi = (int8_t)v; sys_to_engine(); settings_touch(); break;
        case SP_THEME: set.theme = (int8_t)v; palette_set((uint32_t)v); settings_touch(); break;
        case SP_STEP: ui.step = v; break;
        case SP_SNOTE: edit.steps[ui.step].n = (int8_t)v; e->steps[ui.step].n = (int8_t)v; break;
        case SP_SGATE: edit.steps[ui.step].g = (int8_t)v; e->steps[ui.step].g = (int8_t)v; break;
        case SP_SVEL: edit.steps[ui.step].v = (int8_t)v; e->steps[ui.step].v = (int8_t)v; break;
        case SP_SCTL: edit.steps[ui.step].c = (int8_t)v; e->steps[ui.step].c = (int8_t)v; break;
    }
    if (is_patch(p)) edited = 1;
}

static const char *plabel(int p)
{
    static const char *const L[SHR_NPARAMS] = {
        "SHAPE","PARAM","RANGE","OPERATOR","SHAPE","PARAM","RANGE","DETUNE","OSC MIX","SUB","NOISE","SUB SHAPE",
        "CUTOFF","RESONANCE","ENV1>VCF","LFO2>VCF","ATTACK","DECAY","SUSTAIN","RELEASE","ATTACK","DECAY","SUSTAIN","RELEASE",
        "SHAPE","RATE","ATTACK","MODE","SHAPE","RATE","ATTACK","MODE","","","","",
        "IN 1","IN 2","OPERATOR","IN 1","IN 2","OPERATOR",
        "PORTAMENTO","LEGATO","MODE","TEMPO","GROOVE","AMOUNT","DIRECTION","RANGE","PATTERN","DIVISION","LENGTH","FILTER BOARD"};
    if (p >= 0) {
        if (p >= k_cut2 && p <= k_fm2) { const char *n = BRD_P[brd()][p - k_cut2]; return n ? n : "-"; }
        if (p == k_e2a && PAGES[ui.page].sec == S_HOME) return "AMP ATK";
        if (p == k_e2r && PAGES[ui.page].sec == S_HOME) return "AMP REL";
        return L[p];
    }
    switch (p) {
        case SP_SLOT: return "SLOT"; case SP_SRC: return "SOURCE"; case SP_DST: return "DEST"; case SP_AMT: return "AMOUNT";
        case SP_VOICES: return "VOICES"; case SP_KOCT: return "KEYS OCT"; case SP_SOCT: return "OCTAVE"; case SP_TUNE: return "FINE TUNE";
        case SP_RAGA: return "SCALE"; case SP_LOFI: return "LO-FI"; case SP_THEME: return "THEME"; case SP_STEP: return "STEP";
        case SP_SNOTE: return "NOTE"; case SP_SGATE: return "GATE"; case SP_SVEL: return "VELOCITY"; case SP_SCTL: return "CONTROL";
    }
    return "";
}

static void pvalue(int p, char *b)       /* the value as the screen shows it (capitals) */
{
    const int v = pget(p);
    b[0] = 0;
    if (p == SP_NONE) return;
    if (p >= k_cut2 && p <= k_fm2 && !BRD_P[brd()][p - k_cut2]) { text_cat(b, "-"); return; }
    switch (p) {
        case k_o1s: case k_o2s: text_cat(b, SHAPE[v]); return;
        case k_sub: text_cat(b, SUBW[v]); return;
        case k_op: text_cat(b, OPN[v]); return;
        case k_o1r: case k_o2r: sint_text(v, b); return;
        case k_l1w: case k_l2w: text_cat(b, LFOW[v]); return;
        case k_l1r: case k_l2r: if (v < 16) { text_cat(b, "X"); int_text(v + 1, b + 1); } else int_text(v - 16, b); return;
        case k_l1m: case k_l2m: text_cat(b, LFOM[v]); return;
        case k_brd: text_cat(b, BOARD[v]); return;
        case k_cut2: case k_res2: if (brd() == 4) { text_cat(b, v ? "ON" : "OFF"); return; } break;
        case k_fm1: {
            const int d = brd();
            const char *n = d == 2 ? FM1N2[v % 6] : d == 3 ? FM1N3[v % 5] : d == 4 ? FM1N4[v % 2] : d == 5 ? FM1N5[v % 15] : d == 7 ? FM1N7[v % 4] : 0;
            if (n) { text_cat(b, n); return; }
            break;
        }
        case k_fm2: {
            const int d = brd();
            const char *n = d == 2 ? FM2N2[v % 6] : d == 3 ? FM2N3[v % 16] : d == 5 ? FM2N5[v % 4] : 0;
            if (n) { text_cat(b, n); return; }
            break;
        }
        case k_q1a: case k_q1b: case k_q2a: case k_q2b: text_cat(b, SRC[v]); return;
        case k_q1o: case k_q2o: text_cat(b, OPR[v]); return;
        case k_lgt: text_cat(b, v ? "ON" : "OFF"); return;
        case k_mode: text_cat(b, MODE[v]); return;
        case k_grv: text_cat(b, GRV[v]); return;
        case k_adir: text_cat(b, ADIR[v]); return;
        case k_apat: if (v == 15) text_cat(b, "SEQ"); else int_text(v + 1, b); return;
        case k_div: text_cat(b, DIVN[v]); return;
        case SP_SLOT: int_text(v + 1, b); return;
        case SP_SRC: text_cat(b, SRC[v]); return;
        case SP_DST: text_cat(b, DST[v]); return;
        case SP_AMT: sint_text(v, b); return;
        case SP_VOICES: int_text(v, b); if (v == 1) text_cat(b, " MONO"); return;
        case SP_KOCT: case SP_SOCT: case SP_TUNE: sint_text(v, b); return;
        case SP_RAGA: text_cat(b, RAGA[v]); return;
        case SP_LOFI: text_cat(b, v ? "ON" : "OFF"); return;
        case SP_THEME: text_cat(b, THEME[v]); return;
        case SP_STEP: int_text(v + 1, b); return;
        case SP_SNOTE: note_text(v, b); return;
        case SP_SGATE: text_cat(b, v == 0 ? "REST" : v == 1 ? "ON" : "TIE"); return;
    }
    int_text(v, b);
}

static int page_first(int sec) { int i; for (i = 0; i < NPAGES; i++) if (PAGES[i].sec == sec) return i; return 0; }
static void page_next_in_section(int d)
{
    const int sec = PAGES[ui.page].sec;
    int i = ui.page;
    do i = (i + d + NPAGES) % NPAGES; while (PAGES[i].sec != sec);
    ui.page = i;
}

/* ----------------------------------------------------------------------------------------- saying --- */
void app_say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++) ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++) ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1200u;
    ui.redraw = 1;
    if (ann_on()) {
        char t[52] = "";
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) { text_cat(t, " "); text_cat(t, ui.msg[1]); }
        ann_say(t, 0, ANN_NOW);
    }
}

static void say_prog(void) { char t[32]; prog_text(set.prog, t, 1); app_say("PROGRAM", t); }

/* ----------------------------------------------------------------------------------------- saving --- */
static int first_empty(void) { int i; for (i = 0; i < NUSER; i++) if (!user_slot(i)->name[0]) return i; return 0; }
static void save_begin(void)
{
    ui.saving = 1;
    ui.msg_until = 0;
    ui.save_to = set.prog < NUSER ? set.prog : first_empty();
    ui.redraw = 1;
}
static void save_commit(void)
{
    const int i = ui.save_to, b = i / BANK_N;
    char t[24];
    if (!edit.name[0]) strcpy(edit.name, "init");
    *user_slot(i) = edit;
    ui.saving = 0;
    if (plat_store_save(OBJ_BANK0 + (uint32_t)b, bank[b], sizeof bank[b]) == 0) {
        set.prog = (int16_t)i;
        edited = 0;
        settings_touch();
        prog_text(i, t, 0);
        app_say("SAVED TO", t);
    } else {
        bank_load();
        app_say("SAVE", "FAILED");
    }
}

/* ------------------------------------------------------------------------------------------ input --- */
static void key_down(uint32_t k, uint32_t vel)
{
    int note = 53 + (int)k + 12 * set.koct;
    note = clamp(note, 0, 127);
    ui.key_note[k] = (int8_t)note;
    if (ui.rec) {                        /* step record: the note into the step, then the next step */
        shr_patch_t *e = shr_patch();
        edit.steps[ui.step].n = (int8_t)note; edit.steps[ui.step].g = 1;
        edit.steps[ui.step].v = (int8_t)clamp((int)(vel >> 4), 1, 7);
        e->steps[ui.step] = edit.steps[ui.step];
        edited = 1;
        ui.step = (ui.step + 1) % edit.v[k_len];
        ui.redraw = 1;
    }
    ev_put(Q_ON, (uint32_t)note, vel ? vel : 100u);
    plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)note << 16 | (vel ? vel : 100u) << 24, TO_USB | TO_BLE);
}
static void key_up(uint32_t k)
{
    const int note = ui.key_note[k];
    ev_put(Q_OFF, (uint32_t)note, 0);
    plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)note << 16, TO_USB | TO_BLE);
}

static void button(uint32_t b)
{
    int s;
    if (ui.saving && b != B_SAVE) { ui.saving = 0; app_say("SAVE", "CANCELLED"); return; }
    for (s = 0; s < NSEC; s++)
        if (SEC_BTN[s] == b) {
            if (PAGES[ui.page].sec == s) page_next_in_section(1);
            else ui.page = page_first(s);
            ui.redraw = 1;
            return;
        }
    switch (b) {
        case B_SAVE: if (ui.saving) save_commit(); else save_begin(); break;
        case B_PLAY:
            ui.hold = !ui.hold;
            ev_put(Q_HOLD, (uint32_t)ui.hold, 0);
            app_say(edit.v[k_mode] ? "JAM" : "HOLD", ui.hold ? "ON" : "OFF");
            break;
        case B_REC:
            ui.rec = !ui.rec;
            if (ui.rec) ui.page = page_first(S_SEQ);
            app_say("STEP RECORD", ui.rec ? "ON" : "OFF");
            break;
        case B_OCTDN: case B_OCTUP: {
            char t[6];
            set.koct = (int8_t)clamp(set.koct + (b == B_OCTUP ? 1 : -1), -3, 3);
            settings_touch();
            sint_text(set.koct, t);
            app_say("OCTAVE", t);
            break;
        }
    }
}

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    int aft = 0;
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        const uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit)) key_down(k, touch_vel(k));
        else if (!(keys & bit) && (ui.keys & bit)) key_up(k);
        if (keys & bit) aft = touch_pressure(k) > aft ? touch_pressure(k) : aft;
    }
    if (aft != ui.aft) { ui.aft = aft; ev_put(Q_AFT, (uint32_t)aft, 0); }
    for (k = 0; k < NB; k++) if ((btn >> k & 1u) && !(ui.btn >> k & 1u)) button(k);
    if ((e = plat_enc(EN_PRESET)) != 0) {
        if (ui.saving) { ui.save_to = (ui.save_to + e % NUSER + NUSER) % NUSER; ui.redraw = 1; }
        else { prog_load(set.prog + e); settings_touch(); say_prog(); }
    }
    if ((e = plat_enc(EN_SELECT)) != 0) { ui.page = ((ui.page + e) % NPAGES + NPAGES) % NPAGES; ui.redraw = 1; }
    if ((e = plat_enc(EN_ALGO)) != 0) { page_next_in_section(e > 0 ? 1 : -1); ui.redraw = 1; }
    for (k = 0; k < 4; k++) {
        const int p = PAGES[ui.page].p[k];
        if ((e = plat_enc(EN_K1 + (int)k)) == 0 || p == SP_NONE) continue;
        pset(p, pget(p) + e);
        ui.turned_at[k] = plat_ms();
        ui.redraw = 1;
    }
    if (midi_prog >= 0) { prog_load(NUSER + midi_prog); midi_prog = -1; settings_touch(); say_prog(); }
    if (keys != ui.keys) ui.foot = 1;
    ui.keys = keys;
    ui.btn = btn;
    {                                    /* the lights: the section, PLAY held, REC, SAVE when edited, the keys */
        uint32_t lit = 1u << SEC_BTN[PAGES[ui.page].sec];
        int st = shr_step();
        uint32_t klit = keys;
        static const uint8_t WK[16] = PLAT_WHITE_KEYS;
        if (ui.hold) lit |= 1u << B_PLAY;
        if (ui.rec) lit |= 1u << B_REC;
        if (edited || ui.saving) lit |= 1u << B_SAVE;
        if (st >= 0 && st < 16) klit |= 1u << WK[st];          /* the sequencer's step on the white keys */
        if (ui.rec) klit |= 1u << WK[ui.step & 15];
        plat_glow(1);
        plat_leds(btn | lit, klit);
    }
}
void app_input_only(void) { input(); }

/* ------------------------------------------------------------------------------------------- draw --- */
static void cell(int32_t x, int32_t y, int k)
{
    const int p = PAGES[ui.page].p[k];
    char v[24], l[16] = "K";
    const felucca_font_t *f = &FONT_M;
    int lit = ui.turned_at[k] && plat_ms() - ui.turned_at[k] < 600u;
    int_text(k + 1, l + 1);
    cv_rect(x, y, 116, 70, C_LINE);
    cv_rect(x + 1, y + 1, 114, 68, C_BLACK);
    if (p == SP_NONE) return;
    cv_text(x + 6, y + 4, &FONT_T, l, C_DIM);
    cv_text(x + 24, y + 3, &FONT_XS, plabel(p), lit ? C_WHITE : C_GRAY);
    pvalue(p, v);
    if (text_w(f, v) > 106) f = &FONT_B;
    cv_text(x + 6, y + (f == &FONT_M ? 24 : 30), f, v, lit ? C_WHITE : C_HI);
    {                                    /* where the value sits in its range */
        const int lo = pmin(p), hi = pmax(p), w = hi > lo ? (pget(p) - lo) * 104 / (hi - lo) : 0;
        cv_rect(x + 6, y + 60, 104, 3, C_LINE);
        if (lo < 0 && hi > 0) { const int z = (0 - lo) * 104 / (hi - lo); const int a = w < z ? w : z, b2 = w < z ? z : w; cv_rect(x + 6 + a, y + 59, b2 - a + 1, 5, C_AMB); }
        else cv_rect(x + 6, y + 59, w + 1, 5, C_AMB);
    }
}

static void draw_head(void)
{
    char t[32];
    const page_t *pg = &PAGES[ui.page];
    int i, n = 0, at = 0;
    cv_begin(240, 40, C_BLACK);
    if (plat_ms() < ui.msg_until) {
        int32_t x = cv_text(8, 10, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 10, &FONT_B, ui.msg[1], C_HI);
    } else if (ui.saving) {
        cv_text(8, 2, &FONT_XS, "SAVE TO (PRESET) - SAVE AGAIN", C_GRAY);
        prog_text(ui.save_to, t, 1);
        cv_text(8, 18, &FONT_B, t, C_WHITE);
    } else {
        cv_text(8, 6, &FONT_M, pg->name, C_HI);
        for (i = 0; i < NPAGES; i++) if (PAGES[i].sec == pg->sec) { if (i == ui.page) at = n; n++; }
        for (i = 0; i < n && n > 1; i++) cv_rect(232 - (n - i) * 12, 16, 8, 8, i == at ? C_HI : C_LINE);
    }
    cv_rect(0, 38, 240, 1, C_LINE);
    cv_blit(0, 0);
}

static void draw_body(void)
{
    cv_begin(240, 74, C_BLACK);
    cell(2, 2, 0);
    cell(122, 2, 1);
    cv_blit(0, 42);
    cv_begin(240, 74, C_BLACK);
    cell(2, 0, 2);
    cell(122, 0, 3);
    cv_blit(0, 116);
}

static void draw_foot(void)
{
    char t[32];
    int8_t notes[SHR_NVOICE];
    const uint32_t on = shr_voice_notes(notes);
    int i, st;
    cv_begin(240, 48, C_BLACK);
    cv_rect(0, 0, 240, 1, C_LINE);
    prog_text(set.prog, t, 1);
    if (edited) text_cat(t, " *");
    cv_text(8, 5, &FONT_B, t, C_WHITE);
    for (i = 0; i < SHR_NVOICE; i++) {   /* the voices: lit while they sound, their notes */
        const int x = 8 + i * 36, used = i < set.voices;
        cv_rect(x, 27, 32, 16, used ? ((on >> i & 1u) ? C_HI : C_LINE) : C_BLACK);
        if (used && notes[i] >= 0) { note_text(notes[i], t); cv_text(x + 3, 28, &FONT_T, t, (on >> i & 1u) ? C_BLACK : C_GRAY); }
    }
    t[0] = 0;
    if (ui.hold) text_cat(t, edit.v[k_mode] ? "JAM " : "HOLD ");
    if (ui.rec) text_cat(t, "REC ");
    st = shr_step();
    if (st >= 0) { char s[4]; int_text(st + 1, s); text_cat(t, s); }
    cv_text(232 - text_w(&FONT_XS, t), 27, &FONT_XS, t, C_HI);
    {
        char o[8] = "OCT ";
        sint_text(set.koct, o + 4);
        cv_text(232 - text_w(&FONT_XS, o), 6, &FONT_XS, o, C_GRAY);
    }
    cv_blit(0, 192);
}

void app_ui_init(void)
{
    touch_on(1);
    palette_set((uint32_t)set.theme);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.page = 0;
    ui.redraw = 1;
    ui.foot = 1;
}

void app_frame(void)
{
    static uint32_t foot_sig, lit_until, last_msg;
    uint32_t now = plat_ms(), sig, k;
    int8_t notes[SHR_NVOICE];
    input();
    ann_tick(now);
    for (k = 0; k < 4; k++)                     /* a value's light goes out */
        if (ui.turned_at[k] && now - ui.turned_at[k] >= 600u && now - ui.turned_at[k] < 700u && now > lit_until) { lit_until = now + 100u; ui.redraw = 1; }
    if ((ui.msg_until && now >= ui.msg_until) || ui.msg_until != last_msg) { if (now >= ui.msg_until) ui.msg_until = 0; last_msg = ui.msg_until; ui.redraw = 1; }
    sig = shr_voice_notes(notes);               /* the footer, when the voices or the step change */
    for (k = 0; k < SHR_NVOICE; k++) sig = sig * 131u + (uint32_t)(notes[k] + 1);
    sig = sig * 31u + (uint32_t)(shr_step() + 1) + (uint32_t)edited * 7919u + (uint32_t)ui.hold * 104729u + (uint32_t)ui.rec * 7u;
    if (sig != foot_sig) { foot_sig = sig; ui.foot = 1; }
    if (set_saved_at && now - set_saved_at > 2000u) {   /* the settings, two seconds after the last change */
        set_saved_at = 0;
        plat_store_save(OBJ_SET, &set, sizeof set);
    }
    if (ui.redraw) { ui.redraw = 0; ui.foot = 1; draw_head(); draw_body(); }
    if (ui.foot) { ui.foot = 0; draw_foot(); }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "prog")) *got = set.prog;
    else if (!strcmp(what, "page")) *got = ui.page;
    else if (!strcmp(what, "voices")) *got = set.voices;
    else if (!strcmp(what, "edited")) *got = edited;
    else if (!strcmp(what, "hold")) *got = ui.hold;
    else if (!strncmp(what, "p.", 2)) { int i; for (i = 0; i < SHR_NPARAMS; i++) if (!strcmp(shr_pinfo[i].id, what + 2)) { *got = edit.v[i]; return 1; } return 0; }
    else return 0;
    return 1;
}
#endif
