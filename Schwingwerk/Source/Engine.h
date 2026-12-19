// SCHWINGWERK – Klangkern
// Zwei schwingende Objekte, jedes eine Reihe gedämpfter Teilschwingungen. An einem gemeinsamen Punkt sind sie
// durch eine Feder verbunden: die Kraft wirkt auf beide zurück (actio = reactio), Energie wandert hin und her.
// Alles ist trapezförmig integriert und in jedem Sample ohne Verzögerung gelöst, damit bei jeder Einstellung stabil.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "Params.h"

namespace sw {
constexpr int MAXM = 48, NV = 12, NTYPE = 9, CTRL = 32;
constexpr double PI = 3.14159265358979323846;

struct Rng { uint32_t s = 0x1234567; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float uni() { return (float) (next() >> 8) / 16777216.f; } float bi() { return uni() * 2 - 1; } };

// ---------- Schwingungsformen ----------
struct Mode { float ratio; float a, b; };                   // a, b: Kennzahlen der Form (z. B. m und n)
inline double bessel (int m, double x) { double s = 0; const int n = 96; for (int i = 0; i < n; ++i) { const double t = PI * (i + .5) / n; s += std::cos (m * t - x * std::sin (t)); } return s / n; }
inline double beamShape (double bl, double x)               // freier Stab, x = 0..1
{
    const double sg = (std::cosh (bl) - std::cos (bl)) / (std::sinh (bl) - std::sin (bl)), y = bl * x;
    return .5 * (std::cos (y) - sg * std::sin (y) + .5 * ((1 - sg) * std::exp (y) + (1 + sg) * std::exp (-y)));
}
struct Tables
{
    std::vector<Mode> drum;
    Tables()
    {
        for (int m = 0; m < 12; ++m)
        {
            double px = .5 + m * .9, pv = bessel (m, px); int k = 0;
            for (double x = px + .05; x < 26 && k < 8; x += .05) { const double v = bessel (m, x); if (pv * v < 0) { double a = x - .05, b = x; for (int i = 0; i < 40; ++i) { const double c = .5 * (a + b); if (bessel (m, a) * bessel (m, c) <= 0) b = c; else a = c; } drum.push_back ({ (float) (.5 * (a + b)), (float) m, (float) (++k) }); } pv = v; }
        }
        std::sort (drum.begin(), drum.end(), [] (const Mode& x, const Mode& y) { return x.ratio < y.ratio; });
        drum.resize (MAXM);
    }
};
inline const Tables& tables() { static const Tables t; return t; }

// Tonhöhenverhältnisse. shape: je nach Objekt Steifheit, Stimmung, Seitenverhältnis oder Wölbung
inline int modes (int type, float shape, int want, Mode* out)
{
    const int n = std::clamp (want, 1, MAXM); const double s = shape;
    switch (type)
    {
        case 0: { const double B = .012 * s * s * s; for (int k = 1; k <= n; ++k) out[k - 1] = { (float) (k * std::sqrt ((1 + B * k * k) / (1 + B))), (float) k, 0 }; break; }
        case 1: case 2:
        {
            for (int k = 1; k <= n; ++k)
            {
                const double bl = k == 1 ? 4.730041 : k == 2 ? 7.853205 : (k + .5) * PI; double r = bl * bl / (4.730041 * 4.730041);
                if (type == 1) r = std::pow (r, 1 + .25 * (s - .2));                         // .2 = idealer Stab
                else { const double cut[3] = { 1, 4, 10 }; const double t = k <= 3 ? cut[k - 1] : 10 * std::pow (r / 5.404, .82); r = t + (r - t) * std::max (0.0, (s - .2) / .8); }  // unten ausgehöhlt: 1 : 4 : 10
                out[k - 1] = { (float) r, (float) bl, 0 };
            }
            break;
        }
        case 3:
        {
            const double q = 1 + 1.2 * s; std::vector<Mode> v; for (int a = 1; a < 16; ++a) for (int b = 1; b < 16; ++b) v.push_back ({ (float) ((a * a + b * b * q * q) / (1 + q * q)), (float) a, (float) b });
            std::sort (v.begin(), v.end(), [] (const Mode& x, const Mode& y) { return x.ratio < y.ratio; }); std::copy (v.begin(), v.begin() + n, out); break;
        }
        case 4: { const auto& d = tables().drum; for (int k = 0; k < n; ++k) { out[k] = d[(size_t) k]; out[k].ratio = (float) std::pow (d[(size_t) k].ratio / d[0].ratio, 1 + .35 * (s - .2)); } break; }
        case 5: for (int k = 1; k <= n; ++k) out[k - 1] = { (float) (k * (1 + .01 * (s - .2) * (k - 1))), (float) k, 0 }; break;
        case 6: for (int k = 1; k <= n; ++k) out[k - 1] = { (float) ((2 * k - 1) * (1 + .01 * (s - .2) * (k - 1))), (float) k, 0 }; break;
        case 7:
        {
            static const double r[] = { .5, 1, 1.2, 1.5, 2, 2.51, 2.66, 3.01, 4.17, 5.43, 6.80, 8.21, 9.7, 11.2, 12.8, 14.5 };
            for (int k = 0; k < n; ++k) { double x = k < 16 ? r[k] : 14.5 * std::pow ((k + 1) / 16.0, 1.35); x = std::pow (x, 1 + .3 * (s - .2)); out[k] = { (float) x, (float) (2 + k / 2), (float) (k % 3) }; } break;
        }
        default: for (int k = 0; k < n; ++k) { const double m = k + 2; out[k] = { (float) std::pow (m * (m * m - 1) / std::sqrt (m * m + 1) / (6 / std::sqrt (5.0)), .9 + .4 * s), (float) m, 0 }; } break;
    }
    return n;
}
// Auslenkung einer Form am Anschlagpunkt x = 0 (Rand) bis .5 (Mitte)
inline float shapeAt (int type, const Mode& m, double x)
{
    switch (type)
    {
        case 0: case 5: return (float) std::sin (m.a * PI * x);
        case 1: case 2: return (float) beamShape (m.a, x);
        case 3: return (float) (std::sin (m.a * PI * x) * std::sin (m.b * PI * (.5 * x + .21)));
        case 4: { const double r = 1 - 2 * x; return (float) (bessel ((int) m.a, m.ratio > 0 ? r * tables().drum[0].ratio * 1.0 * m.ratio : 0) * 1.6); }
        case 6: return (float) std::sin ((m.a - .5) * PI * x);
        case 7: return (float) (std::cos (m.a * PI * x * .9) * (m.b == 1 ? .75 : 1) * (.35 + .65 * std::cos (m.b * 1.1 * x)));
        default: return (float) std::cos (m.a * PI * x * .8);
    }
}

// ---------- ein Objekt ----------
struct Reso
{
    alignas (16) float a1[MAXM], a2[MAXM], g[MAXM], z1[MAXM], z2[MAXM], in[MAXM], cp[MAXM], oL[MAXM], oR[MAXM], v[MAXM];
    float phiH[MAXM], phiC[MAXM], dec[MAXM]; Mode md[MAXM]; double G = 0, f0 = 0; int n = 0, act = 0; int type = -1; float shape = -1;
    void clear() { std::memset (z1, 0, sizeof z1); std::memset (z2, 0, sizeof z2); std::memset (v, 0, sizeof v); }
    // Form: nur beim Anschlag. mass: Wurzel der Gewichtung (leichtes Objekt reagiert stärker)
    void form (const float* p, float mass, float width, int flip)
    {
        type = (int) (p[1] + .5f); shape = p[7]; n = modes (type, shape, (int) (p[8] + .5f), md);
        const double hit = p[5]; const double f1 = type == 7 ? 1.0 : md[0].ratio;
        for (int k = 0; k < MAXM; ++k)
        {
            if (k >= n) { a1[k] = a2[k] = g[k] = in[k] = cp[k] = oL[k] = oR[k] = 0; continue; }
            Mode m = md[k]; if (type == 4) m.ratio = tables().drum[(size_t) k].ratio / tables().drum[0].ratio;
            phiH[k] = shapeAt (type, m, hit) * mass;
            phiC[k] = shapeAt (type, m, type == 1 || type == 2 ? .5 : type == 4 ? .42 : .31) * mass;         // Verbindungspunkt
            const float o = shapeAt (type, m, type == 1 || type == 2 ? .03 : .13) * std::pow ((float) std::max (.25, m.ratio / f1), p[6] * 1.1f - .25f);
            const float w = width * (k == 0 ? .25f : .8f) * (((k + flip) & 1) ? 1.f : -1.f); oL[k] = o * (1 - w) * .9f; oR[k] = o * (1 + w) * .9f;
        }
    }
    // Frequenz und Dämpfung: im Steuertakt
    void tune (const float* p, double f, double sr, double damp, float mass)
    {
        f0 = f; G = 0; act = 0; const double T = 1 / sr, base = 6.91 / p[2]; const float loss = p[3];
        for (int k = 0; k < n; ++k)
        {
            const double r = md[k].ratio, fk = f * r; if (fk > .46 * sr || fk < 8) { a1[k] = a2[k] = g[k] = in[k] = cp[k] = 0; z1[k] = z2[k] = 0; continue; }
            // höhere Teiltöne klingen schneller aus, dazu ein fester Verlust weit oben
            const double sg = damp * base * (std::pow (std::max (1.0, r), loss * 2.2) + loss * 3e-8 * fk * fk * p[2]);
            const double w = 2 * PI * fk, gg = std::tan (PI * fk * T), q = 2 * sg / w, d = 1 / (1 + gg * (gg + q));
            g[k] = (float) gg; a1[k] = (float) d; a2[k] = (float) (gg * d);
            const float s = (float) (1000 / w); in[k] = phiH[k] * s; cp[k] = phiC[k] * s;                       // Kraft in Einheiten von 1000
            G += a2[k] * cp[k] * phiC[k]; act = k + 1;
        }
        (void) mass; act = (act + 3) & ~3;
    }
    // Geschwindigkeit am Verbindungspunkt, bevor die Feder wirkt
    inline float predict (float force)
    {
        float s = 0; for (int k = 0; k < act; ++k) { v[k] = a1[k] * z1[k] + a2[k] * (in[k] * force - z2[k]); s += v[k] * phi (k); } return s;
    }
    inline float phi (int k) const { return phiC[k]; }
    inline void finish (float F, float& L, float& R)
    {
        float l = 0, r = 0;
        for (int k = 0; k < act; ++k)
        {
            const float x = v[k] + a2[k] * cp[k] * F; z1[k] = 2 * x - z1[k]; z2[k] += 2 * g[k] * x; l += oL[k] * x; r += oR[k] * x;
        }
        L += l; R += r;
    }
    float energy() const { float e = 0; for (int k = 0; k < act; ++k) e += z1[k] * z1[k] + z2[k] * z2[k]; return e; }
};

struct Adsr
{
    float v = 0; int st = 0; void on() { st = 1; } void off() { if (st) st = 3; }
    float next (float a, float d, float s, float r) { if (st == 1) { v += a * (1.2f - v); if (v >= 1) { v = 1; st = 2; } } else if (st == 2) v += d * (s - v); else if (st == 3) { v += r * (0 - v); if (v < 1e-4f) { v = 0; st = 0; } } return v; }
};

struct Voice
{
    Reso A, B; bool on = false, held = false, sus = false; int note = 0; float vel = 0; uint64_t age = 0; double comp = 1; float K = 0, Rd = 0, sx = 0;
    int pulseN = 0, pulseI = 0; float pulseA = 0, rollT = 0; double pitchEnv = 0; Adsr ne; float nz1 = 0, nz2 = 0, hp = 0, mn = 0; int quiet = 0; float fade = 1; float dampA = 1, dampB = 1; float lastL = 0, lastR = 0;
    float gvel = 1; bool shadow = false;
};

struct Engine
{
    float P[NP]; double sr = 48000; Voice V[NV]; Rng rnd; uint64_t clock = 0; float bend = 0, wheel = 0; bool pedal = false; float meter[40] {}; int cc = 0;
    double lfo = 0; float lfoV = 0; int last = 0; float hitA = -1; float levS = 0;
    // Arp
    int heldN[32], nHeld = 0, phys = 0; float heldV[32]; double arpT = 0; int arpI = 0, arpNote = -1; double arpOff = 0; bool arpWas = false, holdWas = false; double hostPpq = -1; bool hostPlay = false;
    // Effekte
    std::vector<float> dl[2], ch[2], rv[8], ap[4]; int dp = 0, cpn = 0, rp = 0, rl[8] {}, al[4] {}; float rf[8] {}, dlp[2] {}, loz[2] {}, hiz[2] {}, dcx[2] {}, dcy[2] {}; double chP = 0; float dlen = 10000, lim = 1;

    Engine() { for (int i = 0; i < NP; ++i) P[i] = kParams[i].def; }
    void prepare (double s)
    {
        sr = s; tables(); for (auto& v : V) { v.A.clear(); v.B.clear(); v.on = false; } const double k = s / 48000;
        for (auto& d : dl) d.assign ((size_t) (s * 6.1) + 8, 0.f); for (auto& c : ch) c.assign (4096, 0.f);
        static const int R[8] = { 1423, 1747, 2063, 2399, 2767, 3163, 3571, 3989 }, AP[4] = { 229, 347, 557, 811 };
        for (int i = 0; i < 8; ++i) { rl[i] = (int) (R[i] * k * 1.3); rv[i].assign ((size_t) rl[i], 0.f); } for (int i = 0; i < 4; ++i) { al[i] = (int) (AP[i] * k); ap[i].assign ((size_t) al[i], 0.f); }
        dp = cpn = rp = 0; cc = 0; std::memset (rf, 0, sizeof rf); dlp[0] = dlp[1] = 0; lim = 1; levS = -1; dlen = -1; lfo = 0; allOff();
    }
    void allOff() { for (auto& v : V) { v.held = v.sus = false; v.ne.off(); } nHeld = phys = 0; arpNote = -1; pedal = false; }
    void panic() { allOff(); for (auto& v : V) v.on = false; }
    static double divBeats (int i) { static const double d[] = { 4, 2, 1, 2 / 3., .5, 1 / 3., .25, 1 / 6., .125 }; return d[std::clamp (i, 0, 8)]; }

    // ---------- Noten ----------
    void noteOn (int n, float v)
    {
        if (v <= 0) { noteOff (n); return; }
        if (P[pron] > .5f)
        {
            if (P[prhl] > .5f && phys == 0) nHeld = 0;
            ++phys; for (int i = 0; i < nHeld; ++i) if (heldN[i] == n) { heldV[i] = v; return; }
            if (nHeld < 32) { if (nHeld == 0 && ! hostPlay) { arpT = 0; arpI = 0; } heldN[nHeld] = n; heldV[nHeld++] = v; } return;
        }
        start (n, v);
    }
    void noteOff (int n)
    {
        if (P[pron] > .5f || nHeld > 0) { phys = std::max (0, phys - 1); if (P[prhl] < .5f) drop (n); if (P[pron] > .5f) return; }
        stop (n);
    }
    void drop (int n) { for (int i = 0; i < nHeld; ++i) if (heldN[i] == n) { for (int j = i + 1; j < nHeld; ++j) { heldN[j - 1] = heldN[j]; heldV[j - 1] = heldV[j]; } --nHeld; return; } }
    void stop (int n) { for (auto& v : V) if (v.on && v.held && v.note == n) { v.held = false; if (pedal) v.sus = true; else v.ne.off(); } }
    void sustain (bool b) { pedal = b; if (! b) for (auto& v : V) if (v.sus) { v.sus = false; v.ne.off(); } }

    void start (int n, float vel)
    {
        Voice* t = nullptr; for (auto& v : V) if (v.on && v.note == n && ! v.shadow) { t = &v; break; }                   // gleiche Taste: Objekt klingt weiter und wird neu angeschlagen
        if (t == nullptr) for (auto& v : V) if (! v.on) { t = &v; break; }
        if (t == nullptr) { double best = 1e30; for (auto& v : V) { const double e = (v.held ? 1e6 : 1) * (1e-6 + v.A.energy() + v.B.energy()); if (e < best) { best = e; t = &v; } } t->on = false; }
        const bool fresh = ! t->on; if (fresh) { t->A.clear(); t->B.clear(); t->sx = 0; t->ne.v = 0; t->nz1 = t->nz2 = 0; t->dampA = t->dampB = 1; }
        t->on = t->held = true; t->sus = false; t->note = n; t->vel = vel; t->age = ++clock; t->quiet = 0; t->pitchEnv = 1; t->ne.on(); t->rollT = 0;
        last = (int) (t - V); t->gvel = 1 - P[pvel] + P[pvel] * vel * vel; shape (*t); control (*t, true); strike (*t, 1);
    }
    void shape (Voice& v)
    {
        const float b = P[pbal]; float pa[12], pb[12]; std::memcpy (pa, P + paon_i, sizeof pa); std::memcpy (pb, P + pbon_i, sizeof pb); if (hitA >= 0) { pa[5] = hitA; }
        v.A.form (pa, std::pow (2.f, -b), P[pwid], 0); v.B.form (pb, std::pow (2.f, b), P[pwid], 1); v.comp = 1;
    }
    enum { paon_i = 0, pbon_i = 12 };
    double freq (const Voice& v, int o) const
    {
        const float* p = P + o; const double vib = lfoV * (P[plvi] + wheel * .5) * 1.0; const double env = P[ppen] * v.pitchEnv;
        const double k = 60 + (v.note - 60) * (double) p[11] + p[9] + p[10] * .01 + bend * P[pbnd] + P[ptra] + vib + env; return 440 * std::pow (2.0, (std::clamp (k, -20.0, 135.0) - 69) / 12);
    }
    // Die Feder hebt den Grundton. Hier wird er so nachgestellt, dass die Taste stimmt.
    void compensate (Voice& v, double fa, double fb)
    {
        v.comp = 1; if (v.K <= 0) return; const double want = (v.A.type == 7 ? 1.0 : v.A.md[0].ratio);
        double c = 1; const int base = v.A.type == 7 ? 1 : 0;
        for (int it = 0; it < 4; ++it)
        {
            const double w0 = fa * c * v.A.md[base].ratio; double hi = w0 * 8; const double eps = 1e-5;
            for (int k = 0; k < v.A.n; ++k) { const double f = fa * c * v.A.md[k].ratio; if (f > w0 * (1 + eps) && f < hi && std::abs (v.A.phiC[k]) > 1e-3) hi = f; }
            for (int k = 0; k < v.B.n; ++k) { const double f = fb * (P[pbon_i + 11] > .5f ? c : 1) * v.B.md[k].ratio; if (std::abs (f / w0 - 1) < eps) return; if (f > w0 * (1 + eps) && f < hi && std::abs (v.B.phiC[k]) > 1e-3) hi = f; }
            const double K = v.K * 1.0, fs = 1 / (4 * PI * PI); double a = w0 * (1 + 1e-9), b = hi * (1 - 1e-9);
            auto W = [&] (double f) { double s = 1 / (K * c * c); for (int k = 0; k < v.A.n; ++k) { const double x = fa * c * v.A.md[k].ratio; s += fs * v.A.phiC[k] * v.A.phiC[k] / (x * x - f * f); } for (int k = 0; k < v.B.n; ++k) { const double x = fb * (P[pbon_i + 11] > .5f ? c : 1) * v.B.md[k].ratio; s += fs * v.B.phiC[k] * v.B.phiC[k] / (x * x - f * f); } return s; };
            for (int i = 0; i < 40; ++i) { const double m = .5 * (a + b); if (W (m) < 0) a = m; else b = m; }
            const double got = .5 * (a + b), target = fa * v.A.md[base].ratio; c *= target / got; c = std::clamp (c, .4, 1.0);
        }
        (void) want; v.comp = c;
    }
    void control (Voice& v, bool first)
    {
        const float *pa = P + paon_i, *pb = P + pbon_i; const bool both = pa[0] > .5f && pb[0] > .5f; double fa = freq (v, paon_i), fb = freq (v, pbon_i);
        const float c = both ? P[pcpl] : 0.f; const double w = 2 * PI * fa; v.K = (float) (1.6 * std::pow (c, 3.2) * w * w);
        // Gleich gestimmte Objekte: Reibung an der Verbindung lässt das Gegeneinander ausklingen, übrig bleibt der gemeinsame, reine Ton
        { const double x = std::log (fa * v.A.md[v.A.type == 7].ratio / (fb * v.B.md[v.B.type == 7].ratio)) / .03; v.Rd = (float) (.6 * v.K / w * std::exp (-x * x)); } if (first) compensate (v, fa, fb);
        fa *= v.comp; if (pb[11] > .5f) fb *= v.comp; v.K *= (float) (v.comp * v.comp); v.Rd *= (float) v.comp;
        // Loslassen dämpft die Objekte, mit kurzem Übergang
        const bool hold = v.held || v.sus; const auto tgt = [&] (float rel, float dec) { return hold ? 1.f : std::max (1.f, 1 + std::pow (1 - rel, 3.f) * dec * 45.f); };
        const float k = first ? 1.f : .25f; v.dampA += k * (tgt (pa[4], pa[2]) - v.dampA); v.dampB += k * (tgt (pb[4], pb[2]) - v.dampB);
        v.A.tune (pa, fa, sr, v.dampA, 1); v.B.tune (pb, fb, sr, v.dampB, 1); v.pitchEnv *= std::exp (-CTRL / (sr * P[ppti]));
    }
    void strike (Voice& v, float amp)
    {
        const float st = std::clamp (P[pmst] + P[pmvs] * (v.vel - .6f), 0.f, 1.f); const double T = .009 * std::pow (.012, (double) st);      // Kontaktzeit 9 ms (Filz) bis 0,1 ms (Stahl)
        v.pulseN = std::max (2, (int) (T * sr)); v.pulseI = 0; v.pulseA = (float) (sr / 48000) * amp * P[pmlv] * P[pmlv] * v.gvel * (float) (2.0 / v.pulseN) * (1 + .6f * (1 - st));
    }

    // ---------- Arpeggiator ----------
    int arpPick()
    {
        int s[32]; for (int i = 0; i < nHeld; ++i) s[i] = i; const int pat = (int) (P[prpa] + .5f); if (pat != 4) std::sort (s, s + nHeld, [this] (int a, int b) { return heldN[a] < heldN[b]; });
        const int tot = nHeld * (int) (P[proc] + .5f); int i = arpI++;
        if (pat == 1) i = tot - 1 - i % tot; else if (pat == 2) { const int c = std::max (1, 2 * tot - 2); i %= c; if (i >= tot) i = c - i; } else if (pat == 3) i = (int) (rnd.next() % (uint32_t) tot); else i %= tot;
        const int h = s[i % nHeld]; arpV = heldV[h]; return std::min (127, heldN[h] + 12 * (i / nHeld));
    }
    float arpV = 0;
    void arp (int n)
    {
        const bool on = P[pron] > .5f; if (on != arpWas) { arpWas = on; if (! on) { if (arpNote >= 0) stop (arpNote); arpNote = -1; nHeld = phys = 0; } }
        const bool hl = P[prhl] > .5f; if (holdWas && ! hl && phys == 0) nHeld = 0; holdWas = hl; if (! on) return;
        const double q = n * P[pbpm] / 60 / sr, d = divBeats ((int) (P[prdi] + .5f)); if (arpNote >= 0 && (arpOff -= q) <= 0) { stop (arpNote); arpNote = -1; }
        if (nHeld == 0) { arpT = 0; return; } bool fire = false;
        if (hostPlay) { const double sw = P[prsw] * .5 * d; const double x = hostPpq / d; const int64_t i = (int64_t) std::floor (x + 1e-6); const double at = (double) i * d + ((i & 1) ? sw : 0); if (i != hostI && hostPpq + 1e-6 >= at) { hostI = i; fire = true; } hostPpq += q; }
        else { arpT -= q; if (arpT <= 0) { fire = true; arpT += d * ((arpI & 1) ? 1 - P[prsw] * .5 : 1 + P[prsw] * .5); if (arpT < 0) arpT = 0; } }
        if (fire) { if (arpNote >= 0) stop (arpNote); arpNote = arpPick(); arpOff = d * P[prga]; start (arpNote, arpV); }
    }
    int64_t hostI = -1;
    void host (bool play, double ppq) { if (play && ! hostPlay) hostI = -1; hostPlay = play; if (play) hostPpq = ppq; }

    // ---------- Klang ----------
    void process (float* L, float* R, int n)
    {
        int i = 0; while (i < n)
        {
            if (cc == 0)
            {
                arp (CTRL); lfo += CTRL * P[plra] / sr; lfo -= std::floor (lfo); lfoV = (float) std::sin (2 * PI * lfo);
                for (auto& v : V) if (v.on) control (v, false); cc = CTRL; pulse();
            }
            const int m = std::min (cc, n - i); std::memset (L + i, 0, sizeof (float) * (size_t) m); std::memset (R + i, 0, sizeof (float) * (size_t) m);
            for (auto& v : V) if (v.on) voice (v, L + i, R + i, m); effects (L + i, R + i, m); cc -= m; i += m;
        }
        watch();
    }
    void pulse()                                              // Wirbel: solange die Taste liegt, wird nachgeschlagen
    {
        if (P[prol] < .3f) return; for (auto& v : V) if (v.on && (v.held || v.sus)) { v.rollT += CTRL * P[prol] / (float) sr; if (v.rollT >= 1) { v.rollT = -rnd.uni() * P[prhu] * .6f; strike (v, .75f + P[prhu] * .5f * rnd.bi()); } }
    }
    void voice (Voice& v, float* L, float* R, int n)
    {
        const bool aOn = P[paon_i] > .5f, bOn = P[pbon_i] > .5f; const float sid = aOn && bOn ? P[psid] : aOn ? 0.f : 1.f, fa = aOn ? std::cos (sid * 1.5708f) : 0.f, fb = bOn ? std::sin (sid * 1.5708f) : 0.f;
        const float mix = aOn && bOn ? P[pmix] : aOn ? 0.f : 1.f, ga = std::cos (mix * 1.5708f), gb = std::sin (mix * 1.5708f);
        auto co = [this] (float t) { return (float) (1 - std::exp (-1 / (sr * t * .35))); }; const float ea = co (P[pnat]), ed = co (P[pndc]), er = co (P[pnrl]);
        const float rk = (float) std::sqrt (sr / 48000), nl = rk * P[pnlv] * P[pnlv] * .05f * v.gvel * (1 + P[plno] * lfoV), nw = rk * P[pndi] * P[pnlv] * .25f * v.gvel, dens = P[pnde], cut = (float) std::tan (PI * std::min (P[pncu] * std::pow (2.0, (v.note - 60) / 12. * P[pnky]), sr * .45) / sr), q = .15f + 1.8f * P[pnbw] * P[pnbw], den = 1 / (1 + cut * (cut + q));
        const float prob = dens >= .995f ? 2.f : (float) (20 * std::pow (600.0, (double) dens) / sr), dustA = prob > 1 ? 1.f : std::min (14.f * rk, 1 / std::sqrt (prob));
        const float T2 = (float) (.5 / sr), K = v.K * .001f, KR = K * T2 + v.Rd * .001f, Kd = 1 / (1 + KR * (float) (v.A.G + v.B.G)); const float stick = P[pmno] * P[pmno] * 1.2f; const bool link = v.K > 0; const float fall = (float) std::exp (-168 / sr); float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            float f = 0; if (v.pulseI < v.pulseN) { const float x = (float) (v.pulseI + .5) / (float) v.pulseN, h = .5f - .5f * std::cos (6.2831853f * x); f = v.pulseA * h; v.mn = v.pulseA * (float) v.pulseN * .5f; ++v.pulseI; }
            if (v.mn > 1e-6f) { f += rnd.bi() * v.mn * stick * .12f / rk; v.mn *= fall; }
            float direct = 0; const float e = v.ne.next (ea, ed, P[pnsu], er);
            if (e > 0 && P[pnlv] > 0) { const float w = prob > 1 ? rnd.bi() : rnd.uni() < prob ? rnd.bi() * dustA : 0.f; const float bp = (v.nz1 + cut * (w - v.nz2)) * den, lp = v.nz2 + cut * bp; v.nz1 = 2 * bp - v.nz1; v.nz2 = 2 * lp - v.nz2; const float s = bp * q * e; f += s * nl; direct = s * nw; }
            f *= 1.0f; const float va = v.A.predict (f * fa), vb = v.B.predict (f * fb); float F = 0;
            if (link) { F = -(K * v.sx + KR * (va - vb)) * Kd; }
            float l = 0, r = 0, l2 = 0, r2 = 0; v.A.finish (F, l, r); v.B.finish (-F, l2, r2);
            if (link) { const float rel = (va - vb) + F * (float) (v.A.G + v.B.G); v.sx += 2 * T2 * rel; }
            const float ol = l * ga + l2 * gb + direct, orr = r * ga + r2 * gb + direct; L[i] += ol; R[i] += orr; pk = std::max (pk, std::abs (ol) + std::abs (orr));
        }
        if (! (pk < 1e6f)) { v.A.clear(); v.B.clear(); v.sx = 0; v.on = false; return; }
        if (pk < 2e-6f && v.pulseI >= v.pulseN && (v.ne.st == 0 || P[pnlv] <= 0 || (v.ne.st == 2 && v.ne.v < 1e-4f)) && ! (v.held && P[prol] >= .3f)) { if ((v.quiet += n) > sr * .15) v.on = false; } else v.quiet = 0;
    }
    void effects (float* L, float* R, int n)
    {
        const float g = std::pow (10.f, P[plev] / 20) * 12.f, vol = std::pow (10.f, P[pvol] / 20), dr = P[pdrv], k = 1 + 14 * dr * dr, mk = 1 / std::pow (k, .62f), lo = std::pow (10.f, P[plow] / 20) - 1, hi = std::pow (10.f, P[phig] / 20) - 1;
        const float cl = (float) (1 - std::exp (-2 * PI * 180 / sr)), chh = (float) (1 - std::exp (-2 * PI * 3500 / sr)), trm = P[pltr]; const double beat = 60 / (double) P[pbpm] * sr;
        const float dt = (float) std::min (divBeats ((int) (P[pdti] + .5f)) * beat, (double) dl[0].size() - 8), dw = P[pdly], fb = P[pdfb], co = P[pcho], rw = P[prvb] * P[prvb] * .9f + P[prvb] * .1f, rt = .55f + .425f * std::pow (P[prsz], .6f), rd = .25f + .3f * (1 - P[prsz]); const int dn = (int) dl[0].size(); if (levS < 0) levS = g; if (dlen < 0) dlen = dt;      // nach prepare sofort gültig, sonst weich nachführen
        for (int i = 0; i < n; ++i)
        {
            levS += .002f * (g - levS); float x[2] = { L[i] * levS, R[i] * levS };
            if (trm > 0) { x[0] *= 1 - trm * (.5f + .5f * lfoV); x[1] *= 1 - trm * (.5f - .5f * lfoV); }
            for (int c = 0; c < 2; ++c)
            {
                float y = x[c]; if (dr > 0) { y *= k; y = std::tanh (y + .12f * dr) * mk * 1.1f; } const float d = y - dcx[c] + .9985f * dcy[c]; dcx[c] = y; dcy[c] = d; y = d;
                loz[c] += cl * (y - loz[c]); hiz[c] += chh * (y - hiz[c]); x[c] = y + lo * loz[c] + hi * (y - hiz[c]);
            }
            // Chorus
            ch[0][(size_t) cpn] = x[0]; ch[1][(size_t) cpn] = x[1]; if (co > 0) { chP += .55 / sr; if (chP >= 1) chP -= 1; for (int c = 0; c < 2; ++c) { float a = 0; for (int j = 0; j < 2; ++j) { const float ph = (float) (std::sin (2 * PI * (chP + c * .25 + j * .4))); const float d = (float) (sr * (.011 + .006 * j + .0032 * ph)); const int di = (int) d; const float fr = d - (float) di; const auto& b = ch[(c + j) & 1]; a += b[(size_t) ((cpn - di) & 4095)] * (1 - fr) + b[(size_t) ((cpn - di - 1) & 4095)] * fr; } x[c] = x[c] * (1 - .35f * co) + a * .5f * co; } } cpn = (cpn + 1) & 4095;
            // Pingpong-Delay
            dlen += .0004f * (dt - dlen); float w[2]; const int di = (int) dlen; const float fr = dlen - (float) di; for (int c = 0; c < 2; ++c) { const int a = (dp - di + 2 * dn) % dn, b = (a - 1 + dn) % dn; w[c] = dl[c][(size_t) a] * (1 - fr) + dl[c][(size_t) b] * fr; dlp[c] += .35f * (w[c] - dlp[c]); }
            dl[0][(size_t) dp] = (x[0] + x[1]) * .5f + dlp[1] * fb; dl[1][(size_t) dp] = dlp[0]; if (++dp >= dn) dp = 0; if (dw > 0) { x[0] += w[0] * dw * .8f; x[1] += w[1] * dw * .8f; }
            // Hall: 8 Leitungen über eine Householder-Matrix
            if (rw > 0)
            {
                float a = (x[0] + x[1]) * .35f; for (int j = 0; j < 4; ++j) { auto& b = ap[j]; const int q = rp % al[j]; const float z = b[(size_t) q]; const float u = a + .6f * z; b[(size_t) q] = u; a = z - .6f * u; }
                float o[8], s = 0; for (int j = 0; j < 8; ++j) { const float z = rv[j][(size_t) (rp % rl[j])]; rf[j] += (1 - rd) * (z - rf[j]); o[j] = rf[j] * rt; s += o[j]; } s *= .25f;
                for (int j = 0; j < 8; ++j) rv[j][(size_t) (rp % rl[j])] = a * ((j & 1) ? 1.f : -1.f) + (j < 4 ? x[0] : x[1]) * .12f + o[j] - s + 1e-20f; x[0] += (o[0] - o[2] + o[4] - o[6]) * rw * 1.3f; x[1] += (o[1] - o[3] + o[5] - o[7]) * rw * 1.3f;
            }
            if (++rp >= 1 << 30) rp = 0;
            // Begrenzer: schnell zu, langsam auf, danach weich gekappt
            const float p = std::max (std::abs (x[0]), std::abs (x[1])) * vol; const float want = p > .85f ? .85f / p : 1.f; lim += (want < lim ? .05f : .00008f) * (want - lim); for (float& y : x) { y *= vol * lim; y = y > .85f ? .85f + .14f * std::tanh ((y - .85f) / .14f) : y < -.85f ? -.85f + .14f * std::tanh ((y + .85f) / .14f) : y; }
            L[i] = x[0]; R[i] = x[1]; const float m = std::max (std::abs (x[0]), std::abs (x[1])); meter[0] = std::max (meter[0] * .9998f, m);
        }
    }
    void watch()                                              // für die Anzeige: Stärke der ersten 16 Teiltöne beider Objekte
    {
        auto& v = V[last]; const float g = std::pow (10.f, P[plev] / 20) * 12.f; for (int k = 0; k < 16; ++k) { const auto f = [&] (Reso& r) { return v.on && k < r.act ? g * std::sqrt (r.z1[k] * r.z1[k] + r.z2[k] * r.z2[k]) : 0.f; }; meter[4 + k] = f (v.A); meter[20 + k] = f (v.B); } meter[1] = (float) v.note; meter[2] = (float) v.age; int c = 0; for (auto& x : V) c += x.on; meter[3] = (float) c;
    }
};
}
