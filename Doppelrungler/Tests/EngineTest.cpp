// Test des Klangkerns: Ton, Stabilitaet, Kabel, Rungler, Tempo
#include "../Source/Engine.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <random>
#include <vector>
using namespace dr;
static int bad = 0;
static void ok (bool c, const char* t, double v = 0) { std::printf ("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (! c) ++bad; }
struct Res { double rms = 0, peak = 0; std::vector<float> l, r; };
static Res run (Engine& e, int n)
{
    Res x; x.l.resize ((size_t) n); x.r.resize ((size_t) n);
    for (int i = 0; i < n; i += 256) e.process (x.l.data() + i, x.r.data() + i, std::min (256, n - i));
    for (float v : x.l) { x.rms += v * v; if (! (std::fabs (v) < 1.01)) x.peak = 1e9; x.peak = std::max (x.peak, (double) std::fabs (v)); } x.rms = std::sqrt (x.rms / n); return x;
}
int main()
{
    { Engine e; auto x = run (e, 96000); ok (x.rms > .03 && x.peak < 1, "Grundklang ist hoerbar", x.rms); }
    { // Tonhoehe: Osc 1 allein, Filter offen, Nulldurchgaenge zaehlen
        Engine e; for (int i : { R1, X1, RCUT, SWEEP, RES }) e.set (i, 0); e.set (CUT, 1); e.set (F1, .5f); e.set (SPREAD, 1); e.patch (FIN, 1u << TRI1); e.prepare (48000); run (e, 4800); auto x = run (e, 48000);
        int z = 0; for (size_t i = 1; i < x.l.size(); ++i) z += x.l[i - 1] < 0 && x.l[i] >= 0; const double f = 16 * std::exp2 (4.8); ok (std::fabs (z - f) < 3, "Oszillator trifft die Tonhoehe in Hz", z);
        e.patch (CV1, 1u << NOTE); e.set (C1, 1); e.note (72, 1); run (e, 9600); x = run (e, 48000); int y = 0; for (size_t i = 1; i < x.l.size(); ++i) y += x.l[i - 1] < 0 && x.l[i] >= 0; ok (std::abs (y - 2 * z) < 6, "MIDI-Note eine Oktave hoeher verdoppelt die Frequenz", (double) y / z);
        e.patch (VCA, 1u << GATE); e.note (72, 0); run (e, 9600); x = run (e, 9600); ok (x.rms < 1e-3, "VCA schliesst mit dem Gate", x.rms);
    }
    { // Rungler gegen ein unabhaengiges Modell
        Engine e; e.set (G2, 0); e.set (F2, .7f); e.set (X2, 0); e.set (R2, 0); e.prepare (48000); uint32_t reg = e.u[0].reg; bool same = true; int steps = 0; float l, r;
        for (int i = 0; i < 48000; ++i) { e.process (&l, &r, 1); const uint32_t now = e.u[0].reg; if (now != reg) { same &= (now >> 1) == (reg & 127u); ++steps; reg = now; } }
        ok (same && steps > 5, "Schieberegister schiebt jeweils genau ein Bit", steps);
    }
    { Engine e; e.set (LOOP, 1); e.prepare (48000); float l, r; uint32_t first = e.u[0].reg; int n = 0; bool rot = true; uint32_t reg = first; for (int i = 0; i < 96000; ++i) { e.process (&l, &r, 1); const uint32_t now = e.u[0].reg; if (now != reg) { rot &= now == (((reg << 1) | (reg >> 7)) & 255u); reg = now; ++n; } } ok (rot && n > 8, "Loop laesst das Muster kreisen", n); }
    { Engine e; for (int i = 0; i < 2; ++i) e.set (LEVEL + i * UnitPars, i ? 0.f : .7f); e.set (SPREAD, 1); e.prepare (48000); auto x = run (e, 48000); double r = 0; for (float v : x.r) r = std::max (r, (double) std::fabs (v)); ok (x.peak > .05 && r < 1e-4, "Spread trennt A und B", r); }
    { Engine e; e.set (TEMPO, 120); e.patch (CLK, 1u << CLOCK); e.prepare (48000); float l, r; int n = 0; uint32_t reg = e.u[0].reg; bool h = false; for (int i = 0; i < 96000; ++i) { e.process (&l, &r, 1); if (e.u[0].high && ! h) ++n; h = e.u[0].high; reg = e.u[0].reg; } (void) reg; ok (std::abs (n - 16) <= 1, "Clock-Buchse taktet Sechzehntel", n); }
    { Engine e; e.set (POWER, 2); run (e, 48000); ok (run (e, 4800).peak < 1e-4, "With DAW: still, solange die DAW steht"); e.rolling = true; run (e, 9600); ok (run (e, 9600).peak > .05, "With DAW: klingt, sobald sie spielt"); }
    { // Belastung: zufaellige Regler und Kabel bei allen ueblichen Raten
        std::mt19937 g (7); std::uniform_real_distribution<float> d (0, 1); double pk = 0;
        for (int t = 0; t < 300; ++t) { static const float rates[] = { 44100, 48000, 88200, 96000, 192000, 22050 }; Engine e; for (int i = 0; i < NumPar; ++i) { const auto& a = table[i]; const float v = d (g); if (i != POWER) e.set (i, a.lo + (a.hi - a.lo) * (v < .15f ? 0 : v > .85f ? 1 : v)); } for (int i = 0; i < NumIn; ++i) if (d (g) < .5f) e.patch (i, g() & g() & g()); e.prepare (rates[t % 6]); pk = std::max (pk, run (e, 12000).peak); }
        ok (pk < 1, "300 Zufallspatches bleiben stabil", pk);
    }
    { Engine e; e.set (0, NAN); e.set (-1, 1); e.set (NumPar, 1); e.patch (99, 1); e.patch (0, ~0u); ok (run (e, 4800).peak < 1, "Unsinnige Werte schaden nicht"); }
    { Engine e; const auto t = std::chrono::steady_clock::now(); run (e, 480000); const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count(); ok (s < 5, "Rechenlast in Prozent eines Kerns", s * 10); }
    std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
