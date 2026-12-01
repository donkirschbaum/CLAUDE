// Ritmo – Klangerzeugung und Sequencer.
#include "RitmoEngine.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace ritmo
{
static constexpr float kPi = 3.14159265358979f;

const char* const kInstIds[NI] = { "clave", "bell", "guiro", "shaker", "bongo", "conga", "tumba", "timbal", "cajon",
                                   "djembe", "agogo", "shekere", "tambora", "surdo", "tri", "palmas", "cym" };
const char* const kInstVars[NI] = { "x", "xh", "ls", "xg", "olt", "ostb", "os", "xro", "bst",
                                    "bos", "hl", "xg", "orm", "om", "xm", "x", "x" };
static const float kPan[NI] = { 0, .25f, .35f, -.35f, .3f, -.2f, -.3f, .2f, 0, -.15f, .3f, -.3f, .1f, 0, .4f, -.1f, 0 };

const Kit kKits[NKITS] = {
    { 1.f, 1.f, 18000, .22f, false },   // Klassisch
    { 1.08f, .8f, 18000, .12f, false }, // Studio hell
    { .9f, 1.2f, 7000, .25f, false },   // Holz & Fell
    { 1.f, 1.15f, 14000, .45f, false }, // Bühne live
    { .8f, 1.3f, 5000, .3f, false },    // Tief & warm
    { .88f, .9f, 3000, .18f, false },   // Lo-Fi
    { 1.f, .75f, 16000, .15f, true },   // Elektro
    { 1.25f, .9f, 18000, .35f, false }  // Kristall
};

int instIndex (const std::string& id)
{
    for (int i = 0; i < NI; ++i) if (id == kInstIds[i]) return i;
    return -1;
}

Pattern::Pattern() { for (auto& r : t) for (auto& c : r) c = '.'; }
bool Pattern::used (int i) const { for (int s = 0; s < st; ++s) if (t[i][s] != '.') return true; return false; }

Settings::Settings() { for (auto& v : vol) v = .8f; vol[CYM] = .55f; }

void Biquad::set (int type, float f, float q, float srate)
{
    f = std::min (f, srate * .45f);
    q = std::max (q, .1f);
    const float w = 2.f * kPi * f / srate, cs = std::cos (w), sn = std::sin (w), al = sn / (2.f * q);
    float B0, B1, B2;
    const float A0 = 1 + al, A1 = -2 * cs, A2 = 1 - al;
    if (type == LP) { B0 = (1 - cs) / 2; B1 = 1 - cs; B2 = (1 - cs) / 2; }
    else if (type == HP) { B0 = (1 + cs) / 2; B1 = -(1 + cs); B2 = (1 + cs) / 2; }
    else { B0 = al; B1 = 0; B2 = -al; }
    b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
}

/* ---------- Hall (Freeverb-artig) ---------- */
void Reverb::prepare (double srate)
{
    const int cl[4] = { 1116, 1188, 1277, 1356 }, al[2] = { 556, 441 };
    const double k = srate / 44100.0;
    for (int i = 0; i < 4; ++i)
    {
        cL[i].b.assign ((size_t) std::max (8, (int) (cl[i] * k)), 0.f); cL[i].i = 0; cL[i].st = 0;
        cR[i].b.assign ((size_t) std::max (8, (int) ((cl[i] + 23) * k)), 0.f); cR[i].i = 0; cR[i].st = 0;
    }
    for (int i = 0; i < 2; ++i)
    {
        aL[i].b.assign ((size_t) std::max (8, (int) (al[i] * k)), 0.f); aL[i].i = 0;
        aR[i].b.assign ((size_t) std::max (8, (int) ((al[i] + 23) * k)), 0.f); aR[i].i = 0;
    }
}

void Reverb::process (float in, float& l, float& r)
{
    auto comb = [] (Comb& c, float x) {
        const float y = c.b[(size_t) c.i];
        c.st = y * .75f + c.st * .25f;
        c.b[(size_t) c.i] = x + c.st * .84f;
        if (++c.i >= (int) c.b.size()) c.i = 0;
        return y;
    };
    auto ap = [] (AP& a, float x) {
        const float y = a.b[(size_t) a.i];
        a.b[(size_t) a.i] = x + y * .5f;
        if (++a.i >= (int) a.b.size()) a.i = 0;
        return y - x;
    };
    float sl = 0, sr2 = 0;
    for (int i = 0; i < 4; ++i) { sl += comb (cL[i], in); sr2 += comb (cR[i], in); }
    for (int i = 0; i < 2; ++i) { sl = ap (aL[i], sl); sr2 = ap (aR[i], sr2); }
    l = sl * .25f; r = sr2 * .25f;
}

/* ---------- Engine ---------- */
void Engine::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& p : parts) p.on = false;
    verb.prepare (sr);
    lpFreq = -1;
    for (int i = 0; i < NI; ++i)
    {
        panL[i] = std::sqrt (1.f - kPan[i]) ; panR[i] = std::sqrt (1.f + kPan[i]);
        panL[i] *= .7071f; panR[i] *= .7071f;
    }
    setSettings (S);
    for (int i = 0; i < NI; ++i) cg[i] = tg[i];
}

void Engine::setSettings (const Settings& s)
{
    S = s;
    K = kKits[std::clamp (S.kit, 0, NKITS - 1)];
    bool anySolo = false;
    for (int i = 0; i < NI; ++i) anySolo |= S.solo[i];
    for (int i = 0; i < NI; ++i) tg[i] = (S.mute[i] || (anySolo && ! S.solo[i])) ? 0.f : std::clamp (S.vol[i], 0.f, 1.f);
    revAmt = S.rev ? K.rev : 0.f;
    if (std::abs (lpFreq - K.lp) > 1.f) { lpFreq = K.lp; lpL.set (Biquad::LP, K.lp, .707f, (float) sr); lpR.set (Biquad::LP, K.lp, .707f, (float) sr);
        for (int i = 0; i <= NI; ++i) { stL[i].set (Biquad::LP, K.lp, .707f, (float) sr); stR[i].set (Biquad::LP, K.lp, .707f, (float) sr); } }
}

void Engine::setPattern (const Pattern& p) { pat = p; hasQ = false; }

void Engine::queuePattern (const Pattern& p, bool withFill)
{
    qpat = p; hasQ = true;
    if (withFill) triggerFill (true);
}

void Engine::resetSequencer() { fillAct = fillArm = crash = false; lastPos = -1; fillFlag.store (false); }

void Engine::stopSequencer()
{
    resetSequencer();
    curStep.store (-1);
    if (hasQ) { pat = qpat; hasQ = false; swapCount.fetch_add (1); }
}

float Engine::rnd()
{
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return (seed >> 8) * (1.f / 16777216.f);
}

void Engine::calcFill()
{
    static const int dr[] = { CONGA, TUMBA, BONGO, TIMBAL, DJEMBE, CAJON, SURDO, TAMBORA };
    bool any = false;
    for (auto& f : fillSet) f = false;
    for (int i : dr) if (pat.used (i)) { fillSet[i] = true; any = true; }
    if (! any) fillSet[CONGA] = fillSet[TUMBA] = true;
}

void Engine::triggerFill (bool playing)
{
    if (! playing) return;
    const int next = lastPos + 1, rem = pat.st - next;
    calcFill();
    if (rem >= 4 && ! fillAct) { fillAct = true; fillStart = std::max (next, pat.st / 2); }
    else fillArm = true;
    fillFlag.store (true);
}

char Engine::jamHit (int i, char c, int s)
{
    const float r = rnd(), jam = S.jam;
    if (c == '.')
    {
        char gh = 0;
        switch (i) { case CONGA: case BONGO: case CAJON: gh = 't'; break; case SHAKER: case SHEKERE: gh = 'g'; break;
                     case TIMBAL: gh = 'x'; break; case TAMBORA: case TRI: gh = 'm'; break; default: break; }
        if (gh && r < jam * .18f) return gh;
        if (i == TUMBA && s % 2 == 0 && r < jam * .05f) return 'o';
        return '.';
    }
    if (r < jam * .12f)
    {
        const char* k = kInstVars[i]; const int n = (int) std::strlen (k);
        return k[std::min (n - 1, (int) (rnd() * n))];
    }
    if (r > 1.f - jam * .06f && i != BELL) return '.';
    return c;
}

char Engine::fillHit (int i, int s, char c)
{
    const int L = pat.st;
    if (i == CLAVE) return c;
    if (! fillSet[i]) return '.';
    switch (i)
    {
        case DJEMBE:  return s % 2 ? 's' : 'o';
        case CAJON:   return s >= L - 4 ? 's' : (s % 2 ? 't' : 'b');
        case SURDO:   return (s >= L - 2 || s % 4 == 0) ? 'o' : '.';
        case TAMBORA: return s % 2 ? 'r' : 'o';
        case CONGA:   return s % 2 ? 's' : 'o';
        case BONGO:   return s % 2 ? 'l' : 'o';
        case TUMBA:   return s >= L - 3 ? 'o' : (s % 4 == 2 ? 'o' : '.');
        case TIMBAL:  return s >= L - 4 ? (s % 2 ? 'r' : 'o') : (s % 2 ? '.' : 'r');
        default:      return '.';
    }
}

void Engine::doStep (int s, bool swapFirst)
{
    if (s == 0)
    {
        if (fillAct) { fillAct = false; crash = true; }
        if (swapFirst && hasQ) { pat = qpat; hasQ = false; swapCount.fetch_add (1); }
        if (fillArm) { fillArm = false; fillAct = true; fillStart = pat.st / 2; calcFill(); }
        fillFlag.store (fillAct || fillArm);
    }
    if (s < 0 || s >= pat.st) return;
    lastPos = s;
    curStep.store (s);
    const int sb = sub();
    const float acc = s == 0 ? 1.1f : (s % sb == 0 ? 1.f : .85f), base = .45f + .6f * S.inten;
    for (int i = 0; i < NI; ++i)
    {
        char c = pat.t[i][s];
        if (fillAct && s >= fillStart) c = fillHit (i, s, c);
        else if (S.jam > 0 && i != CLAVE && i != CYM) c = jamHit (i, c, s);
        if (i == CYM && crash && s == 0) c = 'x';
        else if (S.inten < .25f && (i == TIMBAL || i == BELL || i == CYM)) c = '.';
        if (S.inten < .4f && i == SHAKER && c == 'g') c = '.';
        if (c == '.') continue;
        const float v = base * acc * ((c == 'g' || c == 't' || c == 'm') ? .6f : 1.f) * (1.f - S.jam * .2f * rnd());
        hit (i, c, v);
    }
    if (s == 0) crash = false;
    if (! fillAct && ! fillArm) fillFlag.store (false);
}

/* ---------- Stimmen ---------- */
Partial* Engine::alloc (int inst)
{
    Partial* best = nullptr; float bestT = -1;
    for (auto& p : parts)
    {
        if (! p.on) { best = &p; break; }
        if (p.t > bestT) { bestT = p.t; best = &p; }
    }
    *best = Partial();
    best->on = true; best->inst = (uint8_t) inst;
    best->rng = 0x9E3779B9u ^ (uint32_t) (rnd() * 4294967000.f) ^ 1u;
    return best;
}

void Engine::initEnv (Partial& p, float v, float a, float d)
{
    p.v = std::max (v, 2e-4f); p.a = a; p.d = std::max (d, .005f);
    p.g = p.v; p.gm = std::exp (std::log (1e-4f / p.v) / (p.d * (float) sr));
    p.end = a + p.d;
}

void Engine::osc (int inst, int wave, float f1, float f2, float v, float d, float pd, float delay)
{
    d *= K.d; f1 *= K.p; f2 *= K.p;
    if (wave == 0 && K.tri) wave = 1;
    auto* p = alloc (inst);
    p->kind = 0; p->wave = (uint8_t) wave; p->t = -delay;
    p->f = f1; p->pdEnd = pd;
    p->fm = std::exp (std::log (std::max (f2, 1.f) / std::max (f1, 1.f)) / (pd * (float) sr));
    initEnv (*p, v, .002f, d);
}

void Engine::noise (int inst, int type, float f, float q, float v, float d, float a, float delay)
{
    f *= K.p; d *= K.d;
    auto* p = alloc (inst);
    p->kind = 1; p->t = -delay;
    p->bq.set (type, f, q, (float) sr);
    initEnv (*p, v, a, d);
}

void Engine::bell (int inst, float v, bool low)
{
    const float f = (low ? .8f : 1.f) * K.p, d = (low ? .12f : .28f) * K.d;
    auto* p = alloc (inst);
    p->kind = 3; p->nOsc = 2; p->fr[0] = 560 * f; p->fr[1] = 845 * f;
    p->bq.set (Biquad::BP, 1100 * f, 1.2f, (float) sr);
    p->v = v; p->a = .002f; p->d = d; p->end = d; p->stage = 0;
    p->m1 = std::exp (std::log (.3f) / (.028f * (float) sr));
    p->m2 = std::exp (std::log (1e-4f / (v * .3f + 1e-6f)) / (std::max (d - .03f, .01f) * (float) sr));
}

void Engine::guiro (int inst, float v, bool lng)
{
    auto* p = alloc (inst);
    p->kind = 2; p->v = v; p->glong = lng;
    p->gn = lng ? 11 : 3; p->gr = lng ? .019f : .016f;
    p->bq.set (Biquad::BP, 3200 * K.p, 1.4f, (float) sr);
    p->end = p->gn * p->gr;
}

void Engine::metal (int inst, float v, float d)
{
    const float fs[5] = { 369, 522, 540, 800, 1080 };
    auto* p = alloc (inst);
    p->kind = 4; p->nOsc = 5;
    for (int k = 0; k < 5; ++k) { p->fr[k] = fs[k] * 1.8f * K.p; p->ph[k] = rnd(); }
    p->bq.set (Biquad::HP, 7000, .707f, (float) sr);
    initEnv (*p, v, .002f, d * K.d);
}

void Engine::hit (int i, char c, float v)
{
    if (i < 0 || i >= NI) return;
    enum { SIN = 0, TRIW = 1 };
    litMask.fetch_or (1u << i);
    switch (i)
    {
        case CLAVE:  osc (i, SIN, 2600, 2500, v * .7f, .07f); noise (i, Biquad::BP, 2600, 6, v * .4f, .02f); break;
        case BELL:   bell (i, v * .32f, c == 'h'); break;
        case GUIRO:  guiro (i, v * .55f, c == 'l'); break;
        case SHAKER: noise (i, Biquad::HP, 6000, .7f, v * (c == 'g' ? .18f : .38f), .06f, .012f); break;
        case BONGO:
            if (c == 't') osc (i, SIN, 470, 450, v * .3f, .04f);
            else { const float f = c == 'o' ? 470.f : 330.f; osc (i, SIN, f * 1.12f, f, v * .75f, c == 'o' ? .13f : .18f, .02f); noise (i, Biquad::BP, 3500, 1.5f, v * .15f, .015f); }
            break;
        case CONGA:
            if (c == 'o') osc (i, SIN, 245, 220, v * .85f, .33f);
            else if (c == 's') { osc (i, SIN, 360, 320, v * .5f, .06f); noise (i, Biquad::BP, 1900, .9f, v * .75f, .06f); }
            else if (c == 't') osc (i, SIN, 230, 215, v * .3f, .045f);
            else osc (i, SIN, 130, 90, v * .8f, .2f, .06f);
            break;
        case TUMBA:
            if (c == 's') { osc (i, SIN, 280, 250, v * .5f, .07f); noise (i, Biquad::BP, 1500, .9f, v * .6f, .06f); }
            else osc (i, SIN, 185, 160, v * .9f, .45f, .04f);
            break;
        case TIMBAL:
            if (c == 'x') { noise (i, Biquad::BP, 4200, 2.5f, v * .55f, .035f); osc (i, TRIW, 2000, 1900, v * .12f, .03f); }
            else if (c == 'r') { osc (i, SIN, 640, 560, v * .55f, .11f); noise (i, Biquad::BP, 2600, 1, v * .6f, .05f); }
            else { osc (i, SIN, 430, 400, v * .6f, .32f); osc (i, SIN, 860, 820, v * .18f, .18f); }
            break;
        case CAJON:
            if (c == 'b') { osc (i, SIN, 95, 58, v * .95f, .24f, .05f); noise (i, Biquad::LP, 500, .7f, v * .25f, .05f); }
            else if (c == 's') { osc (i, SIN, 320, 280, v * .35f, .05f); noise (i, Biquad::BP, 2400, .7f, v * .7f, .07f); noise (i, Biquad::HP, 4000, .5f, v * .3f, .14f); }
            else noise (i, Biquad::BP, 2200, .8f, v * .28f, .04f);
            break;
        case DJEMBE:
            if (c == 'b') osc (i, SIN, 115, 75, v * .95f, .25f, .05f);
            else if (c == 'o') osc (i, SIN, 360, 320, v * .75f, .16f, .02f);
            else { osc (i, SIN, 560, 480, v * .35f, .05f); noise (i, Biquad::BP, 3000, .9f, v * .75f, .06f); }
            break;
        case AGOGO:
        {
            const float f = c == 'h' ? 980.f : 720.f;
            osc (i, SIN, f, f * .995f, v * .4f, .32f, .01f); osc (i, SIN, f * 2.4f, f * 2.38f, v * .15f, .18f, .01f);
            break;
        }
        case SHEKERE: noise (i, Biquad::BP, 5200, .9f, v * (c == 'g' ? .2f : .45f), .09f, .02f); break;
        case TAMBORA:
            if (c == 'o') osc (i, SIN, 175, 135, v * .9f, .28f, .04f);
            else if (c == 'm') osc (i, SIN, 150, 140, v * .45f, .06f);
            else { noise (i, Biquad::BP, 3200, 1.5f, v * .55f, .035f); osc (i, TRIW, 950, 900, v * .2f, .04f); }
            break;
        case SURDO:
            if (c == 'o') osc (i, SIN, 78, 55, v, .6f, .08f); else osc (i, SIN, 75, 62, v * .7f, .12f, .04f);
            break;
        case TRI:
        {
            const float d = c == 'x' ? .55f : .05f;
            osc (i, SIN, 5200, 5190, v * .13f, d, .01f); osc (i, SIN, 7400, 7390, v * .07f, d * .8f, .01f);
            break;
        }
        case PALMAS:
            noise (i, Biquad::BP, 1250, .9f, v * .45f, .01f, .001f, 0.f);
            noise (i, Biquad::BP, 1250, .9f, v * .45f, .01f, .001f, .008f);
            noise (i, Biquad::BP, 1250, .9f, v * .6f, .09f, .001f, .017f);
            break;
        case CYM:
            noise (i, Biquad::HP, 6500, .5f, v * .35f, 1.4f, .002f);
            metal (i, v * .08f, 1.f);
            break;
        default: break;
    }
}

/* ---------- Ausgabe ---------- */
void Engine::render (float* L, float* R, int n, float* const* stemL, float* const* stemR)
{
    const float dt = 1.f / (float) sr;
    float acc[NI];
    for (int k = 0; k < n; ++k)
    {
        std::fill (acc, acc + NI, 0.f);
        for (auto& p : parts)
        {
            if (! p.on) continue;
            const float t = p.t;
            p.t += dt;
            if (t < 0) continue;
            if (t >= p.end) { p.on = false; continue; }
            float x = 0;
            auto white = [&p]() { p.rng ^= p.rng << 13; p.rng ^= p.rng >> 17; p.rng ^= p.rng << 5; return (float) (int32_t) p.rng * (1.f / 2147483648.f); };
            auto envStd = [&p, t]() { if (t < p.a) return p.v * t / p.a; const float e = p.g; p.g *= p.gm; return e; };
            switch (p.kind)
            {
                case 0:
                {
                    float w;
                    if (p.wave == 0) w = std::sin (2.f * kPi * p.ph[0]);
                    else if (p.wave == 1) w = 4.f * std::abs (p.ph[0] - .5f) - 1.f;
                    else w = p.ph[0] < .5f ? 1.f : -1.f;
                    p.ph[0] += p.f * dt; if (p.ph[0] >= 1.f) p.ph[0] -= 1.f;
                    if (t < p.pdEnd) p.f *= p.fm;
                    x = w * envStd();
                    break;
                }
                case 1: x = p.bq.proc (white()) * envStd(); break;
                case 2:
                {
                    const int idx = (int) (t / p.gr);
                    const float vv = p.v * (p.glong ? .5f + .5f * (float) idx / (float) p.gn : 1.f);
                    const float gn = (t - idx * p.gr) < p.gr * .55f ? vv : vv * .12f;
                    x = p.bq.proc (white()) * gn;
                    break;
                }
                case 3:
                {
                    float s = 0;
                    for (int o = 0; o < 2; ++o) { s += p.ph[o] < .5f ? 1.f : -1.f; p.ph[o] += p.fr[o] * dt; if (p.ph[o] >= 1.f) p.ph[o] -= 1.f; }
                    float e;
                    if (t < .002f) e = p.v * t / .002f;
                    else if (t < .03f) { if (p.stage == 0) { p.stage = 1; p.g = p.v; } e = p.g; p.g *= p.m1; }
                    else { if (p.stage < 2) { p.stage = 2; p.g = p.v * .3f; } e = p.g; p.g *= p.m2; }
                    x = p.bq.proc (s) * e;
                    break;
                }
                case 4:
                {
                    float s = 0;
                    for (int o = 0; o < 5; ++o) { s += p.ph[o] < .5f ? 1.f : -1.f; p.ph[o] += p.fr[o] * dt; if (p.ph[o] >= 1.f) p.ph[o] -= 1.f; }
                    x = p.bq.proc (s) * envStd();
                    break;
                }
                default: break;
            }
            acc[p.inst] += x;
        }

        float l = 0, r = 0, send = 0;
        for (int i = 0; i < NI; ++i)
        {
            cg[i] += (tg[i] - cg[i]) * .002f;
            const float y = acc[i] * cg[i];
            l += y * panL[i]; r += y * panR[i]; send += y;
            if (stemL)
            {
                float a = y * panL[i], b = y * panR[i];
                if (lpFreq < 17000) { a = stL[i].proc (a); b = stR[i].proc (b); }
                stemL[i][k] = a; stemR[i][k] = b;
            }
        }
        revCur += (revAmt - revCur) * .001f;
        float wl, wr; verb.process (send * revCur, wl, wr);
        if (stemL)
        {
            float a = wl, b = wr;
            if (lpFreq < 17000) { a = stL[NI].proc (a); b = stR[NI].proc (b); }
            stemL[NI][k] = a; stemR[NI][k] = b;
        }
        l += wl; r += wr;
        if (lpFreq < 17000) { l = lpL.proc (l); r = lpR.proc (r); }
        L[k] = std::tanh (l * .7f);
        if (R) R[k] = std::tanh (r * .7f);
    }
}
} // namespace ritmo
