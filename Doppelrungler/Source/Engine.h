// DOPPELRUNGLER - Klangkern fuer Browser (WebAssembly) und Plugin.
// Zwei Einheiten nach dem Schaltungsprinzip von Rob Hordijks Benjolin: zwei VCOs, die sich
// gegenseitig modulieren, ein Rungler (8-Bit-Schieberegister mit XOR und 3-Bit-Wandler),
// ein PWM-Komparator und ein State-Variable-Filter. Alles eigener Code.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace dr
{
enum Kind { Lin, Pick };
struct Par { const char* id; const char* name; float lo, hi, def; Kind kind; const char* opt; };

// Reihenfolge je Einheit; danach folgen die gemeinsamen Regler
enum UnitPar { F1, R1, X1, C1, G1, F2, R2, X2, C2, G2, CUT, RES, RCUT, SWEEP, CCUT, LEVEL, MODE, LOOP, UnitPars };
enum GlobalPar { AB = UnitPars * 2, BA, SPREAD, VOLUME, ATT1, ATT2, TEMPO, POWER, NumPar };

#define DR_UNIT(U, f1, f2, cut) \
    { U "_f1", U " Osc 1 Freq", 0, 1, f1, Lin, "" }, { U "_r1", U " Osc 1 Rungler", 0, 1, .35f, Lin, "" }, { U "_x1", U " Osc 1 Cross Mod", 0, 1, .15f, Lin, "" }, \
    { U "_c1", U " Osc 1 CV", -1, 1, .5f, Lin, "" }, { U "_g1", U " Osc 1 Range", 0, 1, 1, Pick, "Low|High" }, \
    { U "_f2", U " Osc 2 Freq", 0, 1, f2, Lin, "" }, { U "_r2", U " Osc 2 Rungler", 0, 1, .2f, Lin, "" }, { U "_x2", U " Osc 2 Cross Mod", 0, 1, .1f, Lin, "" }, \
    { U "_c2", U " Osc 2 CV", -1, 1, .5f, Lin, "" }, { U "_g2", U " Osc 2 Range", 0, 1, 0, Pick, "Low|High" }, \
    { U "_cut", U " Filter Cutoff", 0, 1, cut, Lin, "" }, { U "_res", U " Filter Resonance", 0, 1, .55f, Lin, "" }, { U "_rcut", U " Filter Rungler", 0, 1, .4f, Lin, "" }, \
    { U "_sweep", U " Filter Sweep", 0, 1, .15f, Lin, "" }, { U "_ccut", U " Filter CV", -1, 1, .5f, Lin, "" }, { U "_level", U " Level", 0, 1, .7f, Lin, "" }, \
    { U "_mode", U " Filter Output", 0, 2, 0, Pick, "LP|BP|HP" }, { U "_loop", U " Rungler Mode", 0, 1, 0, Pick, "Chaos|Loop" }

inline constexpr Par table[] = {
    DR_UNIT ("A", .42f, .68f, .55f), DR_UNIT ("B", .28f, .6f, .48f),
    { "ab", "Rungler A to B", 0, 1, 0, Lin, "" }, { "ba", "Rungler B to A", 0, 1, 0, Lin, "" },
    { "spread", "Stereo Spread", 0, 1, .7f, Lin, "" }, { "volume", "Volume", 0, 1, .7f, Lin, "" },
    { "att1", "Attenuator 1", -1, 1, .5f, Lin, "" }, { "att2", "Attenuator 2", -1, 1, -.5f, Lin, "" },
    { "tempo", "Clock Tempo", 40, 240, 120, Lin, "" },
    { "power", "Power", 0, 2, 1, Pick, "Off|On|With DAW" } };
#undef DR_UNIT
static_assert (sizeof (table) / sizeof (Par) == NumPar, "Tabelle und Aufzaehlung passen nicht zusammen");

// Buchsen
enum UnitOut { TRI1, PUL1, TRI2, PUL2, XOR, RUN, INV, BIT8, PWM, LP, BP, HP, UnitOuts };
enum GlobalOut { ATT1O = UnitOuts * 2, ATT2O, NOTE, GATE, CLOCK, NumOut };
enum UnitIn { CV1, CV2, CLK, DATA, FIN, CVF, VCA, UnitIns };
enum GlobalIn { ATT1I = UnitIns * 2, ATT2I, NumIn };
inline constexpr const char* outName[UnitOuts] = { "TRI1", "PUL1", "TRI2", "PUL2", "XOR", "RUN", "INV", "BIT8", "PWM", "LP", "BP", "HP" };
inline constexpr const char* inName[UnitIns] = { "CV1", "CV2", "CLK", "DATA", "FIN", "CVF", "VCA" };
static_assert (NumOut <= 32, "Kabel stecken in einer 32-Bit-Maske");

inline float lim (float x, float a, float b) { return x < a ? a : (x > b ? b : x); } // NaN wird zu b
inline float clampPar (int i, float v)
{
    const auto& p = table[i]; if (! (v == v)) v = p.def;
    v = lim (v, p.lo, p.hi); return p.kind == Pick ? std::round (v) : v;
}
inline float soft (float x) { x = lim (x, -3, 3); return x * (27 + x * x) / (27 + 9 * x * x); }

struct Unit
{
    float ph1 = 0, ph2 = .3f, s1 = 0, s2 = 0, vca = 1; uint32_t reg = 0x5a; bool high = false;
    float out[UnitOuts] {};

    void reset (uint32_t seed) { ph1 = .1f; ph2 = .3f; s1 = s2 = 0; vca = 1; reg = seed; high = false; std::memset (out, 0, sizeof (out)); }

    // Oktavlage -> Phasenschritt
    static float inc (float oct, float base, float isr) { return std::min (base * std::exp2 (lim (oct, -8, 12)) * isr, .45f); }

    float step (const float* p, const float* in, const bool* plugged, float cross, float isr)
    {
        const float r = out[RUN], t1 = out[TRI1], t2 = out[TRI2];
        ph1 += inc (p[F1] * 9.6f + p[R1] * r * 3 + p[X1] * t2 * 3 + p[C1] * in[CV1] * 4 + cross, p[G1] > .5f ? 16.f : .08f, isr); if (ph1 >= 1) ph1 -= 1;
        ph2 += inc (p[F2] * 9.6f + p[R2] * r * 3 + p[X2] * t1 * 3 + p[C2] * in[CV2] * 4 + cross, p[G2] > .5f ? 16.f : .08f, isr); if (ph2 >= 1) ph2 -= 1;
        const float n1 = 1 - 4 * std::fabs (ph1 - .5f), n2 = 1 - 4 * std::fabs (ph2 - .5f);
        out[TRI1] = n1; out[TRI2] = n2; out[PUL1] = ph1 < .5f ? 1.f : -1.f; out[PUL2] = ph2 < .5f ? 1.f : -1.f;

        // Rungler: Oszillator 2 taktet, Oszillator 1 liefert die Daten, XOR mit dem letzten Bit
        const float clk = plugged[CLK] ? in[CLK] : out[PUL2]; const uint32_t last = (reg >> 7) & 1u;
        const uint32_t data = (plugged[DATA] ? in[DATA] : out[PUL1]) > .1f ? 1u : 0u, x = data ^ last;
        if (! high && clk > .2f)
        {
            high = true; const bool stuck = reg == 0 || reg == 255; // eine leere Schleife bliebe fuer immer stehen
            reg = ((reg << 1) | (p[LOOP] > .5f && ! stuck ? last : x)) & 255u;
        }
        else if (high && clk < .1f) high = false;
        const float dac = (float) (((reg >> 7) & 1) * 4 + ((reg >> 6) & 1) * 2 + ((reg >> 5) & 1)) / 3.5f - 1;
        out[XOR] = x ? 1.f : -1.f; out[RUN] = dac; out[INV] = -dac; out[BIT8] = (reg >> 7) & 1 ? 1.f : -1.f; out[PWM] = n1 > n2 ? 1.f : -1.f;

        // Filter: zustandsvariabel, implizit geloest, weiche Begrenzung im Resonanzweg
        const float x0 = plugged[FIN] ? in[FIN] : out[PWM] * .8f + dac * .2f;
        const float f = std::min (20.f * std::exp2 (lim (p[CUT] * 9.8f + p[RCUT] * dac * 3 + p[SWEEP] * n2 * 3 + p[CCUT] * in[CVF] * 5, -1, 10)) * isr, .2f);
        const float w = 3.14159265f * f, w2 = w * w, g = w * (1 + w2 * (1.f / 3 + w2 * (2.f / 15))), k = 1.9f * (1 - p[RES]) * (1 - p[RES]) + .1f - .13f * p[RES];
        const float hp = (x0 * .8f - (k + g) * s1 - s2) / (1 + k * g + g * g), bp = g * hp + s1, lp = g * bp + s2;
        s1 = 1.6f * soft ((g * hp + bp) * .625f); s2 = lim (g * bp + lp, -4, 4);
        if (! (std::fabs (s1) < 10)) s1 = s2 = 0;
        out[LP] = lp; out[BP] = bp; out[HP] = hp;

        const float target = plugged[VCA] ? lim (in[VCA], 0, 1) : 1.f; vca += (target - vca) * std::min (1.f, isr * 700);
        const float y = p[MODE] < .5f ? lp : (p[MODE] < 1.5f ? bp : hp); return y * vca;
    }
};

class Engine
{
public:
    static constexpr int Taps = 64, Scope = 256;
    float p[NumPar] {}; std::atomic<uint32_t> cable[NumIn] {}; // je Eingang: Bitmaske der gesteckten Ausgaenge
    Unit u[2]; float peak = 0, scope[Scope] {}; int scopeW = 0; bool rolling = false; // rolling: die DAW spielt

    Engine() { for (int i = 0; i < NumPar; ++i) p[i] = q[i] = table[i].def; for (auto& c : cable) c = 0; prepare (48000); }

    void prepare (float rate)
    {
        sr = lim (rate, 8000, 768000); os = sr < 50000 ? 4 : (sr < 100000 ? 2 : 1); isr = 1 / (sr * (float) os); glide = 1 - std::exp (-1 / (.012f * sr)); dc = 1 - 2 * 3.14159265f * 8 / sr;
        float sum = 0; for (int i = 0; i < Taps; ++i) // Tiefpass fuer die Rueckfuehrung auf die Ausgaberate
        {
            const float t = (float) i - (Taps - 1) * .5f, c = .42f / (float) os, a = 2 * 3.14159265f * c * t, w = 6.2831853f * ((float) i + .5f) / Taps;
            fir[i] = std::sin (a) / a * (.42f - .5f * std::cos (w) + .08f * std::cos (2 * w)); sum += fir[i];
        }
        for (float& f : fir) f /= sum; reset();
    }
    void reset() { u[0].reset (0x5a); u[1].reset (0x36); std::memset (o, 0, sizeof (o)); std::memset (hist, 0, sizeof (hist)); std::memset (dx, 0, sizeof (dx)); std::memset (dy, 0, sizeof (dy)); hp = 0; clockPh = 0; for (int i = 0; i < NumPar; ++i) q[i] = p[i]; }
    void set (int i, float v) { if (i >= 0 && i < NumPar) p[i] = clampPar (i, v); }
    void patch (int in, uint32_t mask) { if (in >= 0 && in < NumIn) cable[in].store (mask & ((1u << NumOut) - 1), std::memory_order_relaxed); }
    void note (int n, float vel) { if (vel > 0) { held = n; pitch = (float) (n - 60) / 48.f; gate = 1; } else if (n == held) gate = 0; } // CV-Regler ganz auf = 1 Oktave pro Oktave
    void allOff() { gate = 0; }
    void host (double sixteenths) { if (sixteenths >= 0) clockPh = sixteenths - std::floor (sixteenths); } // Position der DAW in Sechzehnteln

    void process (float* L, float* R, int n)
    {
        uint32_t m[NumIn]; bool plug[NumIn]; for (int i = 0; i < NumIn; ++i) { m[i] = cable[i].load (std::memory_order_relaxed); plug[i] = m[i] != 0; }
        for (int s = 0; s < n; ++s)
        {
            for (int i = 0; i < NumPar; ++i) q[i] += table[i].kind == Pick ? p[i] - q[i] : (p[i] - q[i]) * glide;
            clockPh += (double) (q[TEMPO] / 15.f / sr); if (clockPh >= 1) clockPh -= 1;
            o[NOTE] = pitch; o[GATE] = gate; o[CLOCK] = clockPh < .5 ? 1.f : -1.f;
            for (int k = 0; k < os; ++k)
            {
                float in[NumIn]; for (int i = 0; i < NumIn; ++i) { float v = 0; for (uint32_t b = m[i]; b; b &= b - 1) v += o[index (b)]; in[i] = lim (v, -3, 3); }
                const float ra = u[0].out[RUN], rb = u[1].out[RUN]; hp = (hp + 1) & (Taps - 1);
                hist[0][hp] = u[0].step (q, in, plug, q[BA] * rb * 2.5f, isr); hist[1][hp] = u[1].step (q + UnitPars, in + UnitIns, plug + UnitIns, q[AB] * ra * 2.5f, isr);
                std::memcpy (o, u[0].out, sizeof (u[0].out)); std::memcpy (o + UnitOuts, u[1].out, sizeof (u[1].out));
                o[ATT1O] = lim (in[ATT1I] * q[ATT1], -3, 3); o[ATT2O] = lim (in[ATT2I] * q[ATT2], -3, 3);
            }
            float y[2]; for (int c = 0; c < 2; ++c)
            {
                float a = 0; for (int i = 0; i < Taps; ++i) a += fir[i] * hist[c][(hp - i) & (Taps - 1)];
                const float lv = q[c * UnitPars + LEVEL]; a *= lv * lv * 1.4f; const float d = a - dx[c] + dc * dy[c]; dx[c] = a; dy[c] = std::fabs (d) < 1e-15f ? 0 : d; y[c] = d;
            }
            const float on = p[POWER] > 1.5f ? (rolling ? 1.f : 0.f) : p[POWER]; amp += (on - amp) * glide;
            const float w = .5f - .5f * q[SPREAD], g = amp * q[VOLUME] * q[VOLUME] * 1.3f; // Spread 0 = mono, 1 = A links und B rechts
            L[s] = .95f * soft ((y[0] * (1 - w) + y[1] * w) * g * 1.2f); R[s] = .95f * soft ((y[1] * (1 - w) + y[0] * w) * g * 1.2f);
            peak = std::max (peak * .9997f, std::max (std::fabs (L[s]), std::fabs (R[s])));
            if (++scopeN >= std::max (1, (int) (sr / 12000))) { scopeN = 0; scope[scopeW] = (L[s] + R[s]) * .5f; scopeW = (scopeW + 1) & (Scope - 1); }
        }
    }

private:
    static int index (uint32_t b) { int n = 0; if (! (b & 0xffff)) { n += 16; b >>= 16; } if (! (b & 0xff)) { n += 8; b >>= 8; } if (! (b & 0xf)) { n += 4; b >>= 4; } if (! (b & 3)) { n += 2; b >>= 2; } return n + ((b & 1) ? 0 : 1); }
    float q[NumPar] {}, o[NumOut] {}, fir[Taps] {}, hist[2][Taps] {}, dx[2] {}, dy[2] {}, sr = 48000, isr = 0, glide = 0, dc = 0, pitch = 0, gate = 0, amp = 0;
    double clockPh = 0; int os = 4, hp = 0, held = -1, scopeN = 0;
};
}
