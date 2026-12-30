// Test des Klangkerns: jede Maschine, Sequencer-Logik, Locks, Szenen, Extremwerte
#include "../Source/Engine.h"
#include <chrono>
#include <cstdio>
using namespace hw;
static int bad = 0; static void ok (bool c, const char* t, double v = 0) { std::printf ("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (! c) ++bad; }
struct Run { std::vector<float> l, r; float pk = 0; double sum = 0; bool fin = true; };
static Run go (Engine& e, double sec) { Run o; const int n = (int) (sec * e.sr); o.l.resize ((size_t) n); o.r.resize ((size_t) n); for (int i = 0; i < n; i += 480) e.process (&o.l[(size_t) i], &o.r[(size_t) i], std::min (480, n - i)); for (int i = 0; i < n; ++i) { const float x = o.l[(size_t) i]; o.fin = o.fin && std::isfinite (x) && std::isfinite (o.r[(size_t) i]); o.pk = std::max (o.pk, std::abs (x)); o.sum += (double) x * x; } return o; }
static uint32_t st (int kind = 1, int vel = 110, int cond = 0, int rtg = 0, int micro = 0, int note = 0) { Step s; s.kind = kind; s.vel = vel; s.cond = cond; s.rtg = rtg; s.micro = micro; s.note = note; return pack (s); }
static int countHits (Engine& e, int t, double sec) { const auto a = (uint32_t) e.hits[t]; go (e, sec); return (int) ((uint32_t) e.hits[t] - a); }
int main (int argc, char**)
{
    const bool lv = argc > 1; if (lv) std::printf ("[");
    for (int m = 0; m < NumMach; ++m)
    {
        auto e = std::make_unique<Engine>(); e->prepare (48000); for (int k : { DST, CMU }) e->p[Base + k] = 0; e->p[Base + CMX] = 0; e->p[Base + MVL] = .7559f; e->p[MACH] = (float) m; e->p[SLV] = 1; e->p[VOL] = .8f; float best = 0, pk = 0; bool fin = true;
        for (int q = 0; q < 6; ++q) { for (int k = 0; k < 5; ++k) e->p[MA + k] = (float) ((q * 7 + k * 5 + 3) % 11) / 11.f; e->play (0, 1, 0); auto o = go (*e, .6); fin = fin && o.fin; pk = std::max (pk, o.pk); double b = 0; for (size_t i = 0; i + 2400 < o.l.size(); i += 1200) { double s = 0; for (size_t j = 0; j < 2400; ++j) s += o.l[i + j] * o.l[i + j]; b = std::max (b, s / 2400); } best += (float) std::sqrt (b) / 6; go (*e, .4); }
        if (lv) { const float w = (m < 7 || (m > 17 && m < 21) || m > 33) ? .2f : m > 20 && m < 29 ? .1f : .14f; const float g = std::min (w / best, .62f / pk) * mgain[m]; std::printf ("%s%.3f", m ? "," : "", std::min (6.f, g)); }
        else { char b[64]; std::snprintf (b, 64, "Maschine %d klingt, Spitze", m); ok (fin && pk > .1f && pk < .97f, b, pk); }
    }
    if (lv) { std::printf ("]\n"); return 0; }
    { auto e = std::make_unique<Engine>(); e->prepare (48000); for (int i = 2; i < NumSamples; ++i) { e->p[SMP] = (float) i; e->p[SLV] = 0; e->play (0, 1, 0); const auto o = go (*e, i == 31 ? 1.5 : .3); if (o.pk < .02f || ! o.fin) ok (false, "Sample", i); } ok (bank().s.size() == NumSamples, "Eingebaute Samples", (double) bank().s.size()); }
    auto E1 = std::make_unique<Engine>(); auto& e = *E1; e.prepare (48000); e.bpm = 120; e.p[Base + BPM] = 120;
    for (int i = 0; i < 16; i += 4) e.pat[0].st[0][i] = st(); e.pat[0].st[1][2] = st (1, 100, 16); e.pat[0].st[2][0] = st (1, 100, 0, 3); e.pat[0].st[3][0] = st (1, 100, 0, 0, -10); e.pat[0].st[4][1] = st (1, 100, 8); e.pat[0].st[5][0] = st (1, 100, 14); e.pat[0].len[6] = 5; e.pat[0].st[6][0] = st();
    e.restart = true; e.run = true; uint32_t h[12]; for (int i = 0; i < 12; ++i) h[i] = e.hits[i]; go (e, 7.99); auto d = [&] (int i) { return (int) ((uint32_t) e.hits[i] - h[i]); };
    ok (d (0) == 16, "4 Takte Kick", d (0)); ok (d (1) == 2, "Bedingung 1:2", d (1)); ok (d (2) == 16, "Retrig x4", d (2)); ok (d (3) == 5, "Mikro-Timing nach vorn, auch beim Start", d (3)); ok (d (4) == 0, "Fill aus", d (4)); ok (d (5) == 1, "Erster Durchlauf", d (5)); ok (d (6) == 13, "Polymetrik 5 Steps", d (6));
    e.p[Base + FIL] = 1; ok (countHits (e, 4, 2) == 1, "Fill an"); e.p[Base + FIL] = 0; e.p[MUT] = 1; ok (countHits (e, 0, 2) == 0, "Stumm"); e.p[MUT] = 0; e.solo = 2; ok (countHits (e, 0, 2) == 0, "Solo"); e.solo = 0;
    e.pat[1].st[7][0] = st(); e.want = 1; go (e, 2.02); ok (e.curPat == 1, "Patternwechsel am Taktende", e.curPat); ok (countHits (e, 7, 2) == 1, "Neues Pattern laeuft"); e.want = 0;
    e.chain[0] = 0; e.chain[1] = 1; e.chainN = 2; e.restart = true; { int a = countHits (e, 7, 8); ok (a == 2, "Kette A-B", a); } e.chainN = 0; e.run = false;
    { auto X = std::make_unique<Engine>(); X->prepare (48000); X->p[Base + BPM] = 120; auto& P = X->pat[0]; P.st[0][0] = st(); P.st[0][8] = st(); P.st[12][4] = st(); P.lk[0] = { 0 * 64 + 8, TUNE, 12 }; P.lk[1] = { 12 * 64 + 4, DLV, .11f }; P.nl = 2; X->run = true; X->restart = true; go (*X, .4); ok (X->v[0].v[TUNE] == 0, "ohne Lock", X->v[0].v[TUNE]); go (*X, .3); ok (std::abs (X->eff[Base + DLV] - .11f) < 1e-5f, "FX-Lock", X->eff[Base + DLV]); go (*X, .4); ok (X->v[0].v[TUNE] == 12, "Parameter-Lock", X->v[0].v[TUNE]); go (*X, 1); ok (X->v[0].v[TUNE] == 0, "Lock endet beim naechsten Trig");
      X->perf.scene[2][0] = { CUT, .25f }; X->p[Base + SCN] = 3; go (*X, .1); ok (X->v[0].v[CUT] == .25f, "Szene"); X->p[Base + SCN] = 0; X->perf.perf[1][0] = { NT + REV, .5f }; X->p[Base + PF1 + 1] = 1; go (*X, .1); ok (std::abs (X->v[1].v[REV] - .5f) < 1e-4f, "Performance-Makro", X->v[1].v[REV]);
      X->rec = true; X->p[Base + PF1 + 1] = 0; X->play (5, .5f, 3); int n = 0; for (int i = 0; i < 16; ++i) n += (P.st[5][i] & 3) == 1; ok (n == 1 && X->ringW == 1, "Aufnahme", n); }
    { auto X = std::make_unique<Engine>(); X->prepare (44100); Rng r; r.s = 77; bool fin = true; float pk = 0; for (int i = 0; i < 160; ++i) { for (int k = 0; k < NP; ++k) { if (k == Base + MVL || k % NT == MUT) continue; const float x = r.u() < .25f ? (r.u() < .5f ? 0.f : 1.f) : r.u(); const float y = loOf (k) + x * (hiOf (k) - loOf (k)); X->p[k] = defOfP (k).kind == 'f' ? y : std::round (y); } for (int t = 0; t < 12; ++t) X->play (t, r.u(), std::floor (r.n() * 24)); const auto o = go (*X, .25); fin = fin && o.fin; pk = std::max (pk, o.pk); } ok (fin && pk <= 1.f, "Extremwerte bleiben stabil, Spitze", pk);
      for (int k = 0; k < NP; ++k) X->p[k] = defOf (k); X->panic(); go (*X, 3); const auto o = go (*X, .5); ok (o.pk < 1e-3f, "danach still", o.pk); }
    { auto X = std::make_unique<Engine>(); X->prepare (48000); for (int t = 0; t < 12; ++t) { X->p[t * NT + MACH] = (float) (t < 3 ? 39 : 20 + t); X->p[t * NT + DRV] = .4f; X->p[t * NT + REV] = .4f; X->p[t * NT + CUT] = .8f; X->p[t * NT + SMP] = (float) (20 + t); for (int i = 0; i < 16; ++i) X->pat[0].st[t][i] = st(); } X->run = true; const auto a = std::chrono::steady_clock::now(); go (*X, 10); const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - a).count(); ok (s < 5, "Rechenlast bei 12 dauernd spielenden Spuren in %", s * 10); }
    std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
