// Test des Klangkerns ohne JUCE
#include "../Source/Sets.h"
#include <cstdio>
#include <memory>
#include <chrono>
using namespace sw; static int bad = 0; static void ok (bool c, const char* t, double v = 0) { std::printf ("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (! c) ++bad; }
static float L[8192], R[8192]; static void feed (Engine& e) { for (int i; (i = e.missing()) >= 0;) e.install (i, makeSample (i)); }
static float play (Engine& e, double sec, int bs = 256) { float pk = 0; for (int i = 0, n = (int) (sec * e.sr / bs); i < n; ++i) { e.process (L, R, bs); for (int k = 0; k < bs; ++k) { if (! (std::abs (L[k]) <= 1) || ! (std::abs (R[k]) <= 1)) return 99; pk = std::max (pk, std::max (std::abs (L[k]), std::abs (R[k]))); } } return pk; }
int main()
{
    auto p = std::make_unique<Project>(), q = std::make_unique<Project>(); auto ep = std::make_unique<Engine> (p.get()); auto& e = *ep; e.prepare (48000); ok (play (e, .2) == 0, "leer ist still");
    applySound (*p, 0, 0); feed (e); e.noteOn (0, 60, .8f); const float a = play (e, .4); ok (a > .05f, "Note klingt", a); e.noteOff (0, 60); play (e, 10); ok (play (e, .2) < .001f, "klingt aus");
    // Zeitraster: ein Klick auf Step 4 kommt nach 3 Sechzehnteln, auch mit krummen Bloecken
    p->reset(); applySound (*p, 0, findBase ("Machine Kit", 11) * NVAR); p->at (0, X1T) = 0; feed (e); p->st[0][16][4].on = 1; p->lane[0][16].len = 16; for (int bs : { 32, 100, 441 }) { e.panic(); e.fxClear(); e.run = true; e.restart = true; int at = -1, n = 0; while (at < 0 && n < 96000) { e.process (L, R, bs); for (int i = 0; i < bs && at < 0; ++i) if (std::abs (L[i]) > .004f) at = n + i; n += bs; } ok (std::abs (at - 24000) < 40, "Step sitzt im Raster, Samples daneben", at - 24000); e.run = false; play (e, 3); }
    // Host-Sync: gleiche Anzahl Schlaege mit zitternder Host-Position
    { int hits = 0; double pos = 0; for (int i = 0; i < 1500; ++i) { e.hostSync (true, pos + ((i % 3) - 1) * .004, 120, 512); const uint32_t was = e.age; e.process (L, R, 512); hits += (int) (e.age - was); pos += 512 * 8.0 / 48000; } ok (hits == 8, "Host-Sync ohne doppelte Schlaege", hits); e.hostSync (false, 0, 120, 512); play (e, 2); }
    makeSet (*p, 200); std::vector<uint8_t> b ((size_t) p->size()); p->save (b.data()); ok (q->load (b.data(), (int) b.size()), "Speichern und Laden, KB", (double) b.size() / 1024); std::vector<uint8_t> c ((size_t) q->size()); q->save (c.data()); ok (b == c, "Speicherformat stabil"); ok (! q->load (b.data(), 100), "kaputte Daten werden abgelehnt");
    { Rng r; r.s = 5; for (int k = 0; k < 40; ++k) { auto d = b; for (int j = 0; j < 400; ++j) d[4 + r.next() % (d.size() - 4)] = (uint8_t) r.next(); q->load (d.data(), (int) d.size()); e.pr = q.get(); feed (e); e.panic(); e.run = true; e.restart = true; if (play (e, .3) > 1) { ok (false, "zufaellige Daten bleiben im Pegel", k); break; } } e.pr = p.get(); ok (true, "zufaellige Daten ohne Absturz"); }
    float worst = 0, least = 9; double cpu = 0; for (int i = 5; i < nSets(); i += 37) { makeSet (*p, i); feed (e); e.panic(); e.fxClear(); e.want = 3; e.run = true; e.restart = true; const auto t0 = std::chrono::steady_clock::now(); const float k = play (e, 6); cpu = std::max (cpu, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 6); worst = std::max (worst, k); least = std::min (least, k); } ok (worst <= 1, "Sets ohne Uebersteuern", worst); ok (least > .1f, "alle Sets klingen", least); ok (cpu < .7, "Rechenlast eines Kerns", cpu);
    int note = 0; for (int i = 0; i < nSounds(); i += 11) { p->reset(); applySound (*p, 0, i); feed (e); e.panic(); e.fxClear(); e.run = false; const bool kit = snds[i / NVAR].mach == 2; e.noteOn (0, kit ? 36 : 60, .9f); const float k = play (e, 2); if (k > 1 || k < .001f) { ++note; std::printf ("  %s %g\n", p->tn[0], k); } } ok (note == 0, "Sounds klingen", note); p->g (SONG) = 0;
    makeSet (*p, 3); p->g (SONG) = 1; feed (e); e.panic(); e.run = true; e.restart = true; p->g (BPM) = 240; int seen = 0; for (int i = 0; i < 60; ++i) { play (e, .5); seen |= 1 << e.pat; } ok (seen == 15, "Song spielt alle vier Patterns", seen); std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
