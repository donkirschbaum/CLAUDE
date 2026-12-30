// Misst alle Sounds und Sets und schreibt Source/Levels.h (Pegelausgleich in Prozent). Aufruf: levels Teil Teile Ausgabe
#include "../Source/Sets.h"
#include <cstdio>
using namespace sw;
struct Meas { double rms = 0, peak = 0; };
static Smp* cache[NFMAX];
static void feed (Engine& e) { for (int i; (i = e.missing()) >= 0;) { if (! cache[i]) cache[i] = makeSample (i); e.pool[i] = cache[i]; } }
static Meas go (Engine& e, double sec, int skip = 0) { static float L[512], R[512]; Meas m; std::vector<double> w; double acc = 0; int n = 0; const int tot = (int) (sec * e.sr / 512); for (int i = 0; i < tot; ++i) { e.process (L, R, 512); if (i < skip) continue; for (int k = 0; k < 512; ++k) { if (! (std::abs (L[k]) < 4)) { m.peak = 99; return m; } acc += L[k] * L[k] + R[k] * R[k]; m.peak = std::max (m.peak, (double) std::max (std::abs (L[k]), std::abs (R[k]))); } if (++n == 8) { w.push_back (std::sqrt (acc / (8 * 1024))); acc = 0; n = 0; } } std::sort (w.begin(), w.end()); m.rms = w.empty() ? 0 : std::max (w[(size_t) (w.size() * .85)], w.back() * .45); return m; }
int main (int c, char** v)
{
    const int part = c > 1 ? atoi (v[1]) : 0, parts = c > 2 ? atoi (v[2]) : 1; FILE* f = fopen (c > 3 ? v[3] : "levels.txt", "w"); auto* p = new Project(); auto* e = new Engine (p); e->prepare (44100);
    for (int i = part; i < nSounds(); i += parts)
    {
        const char* cat = snds[i / NVAR].cat; p->reset(); applySound (*p, 0, i); p->at (0, VOL) = .75f; p->g (MASTER) = .75f; e->panic(); e->fxClear(); e->limG = 1; feed (*e); const int n = std::strcmp (cat, "Bass") == 0 ? 36 : 60;
        if (snds[i / NVAR].mach == 2) { static const int o[8] = { 36, 39, 37, 39, 36, 40, 38, 41 }; Meas m; for (int k = 0; k < 8; ++k) { e->noteOn (0, o[k], .8f); const Meas q = go (*e, .23); m.rms = std::max (m.rms, q.rms); m.peak = std::max (m.peak, q.peak); } fprintf (f, "S %d %.5f %.4f\n", i, m.rms, m.peak); }
        else { e->noteOn (0, n, .8f); Meas m = go (*e, 2.0); e->noteOff (0, n); fprintf (f, "S %d %.5f %.4f\n", i, m.rms, m.peak); }
    }
    for (int i = part; i < nSets(); i += parts) { makeSet (*p, i); p->g (MASTER) = .75f; e->panic(); e->fxClear(); e->limG = 1; feed (*e); e->want = 3; e->run = true; e->restart = true; Meas m = go (*e, 9); const float lg = e->limG; e->run = false; fprintf (f, "T %d %.5f %.4f %.3f\n", i, m.rms, m.peak, lg); }
    fclose (f); return 0;
}
