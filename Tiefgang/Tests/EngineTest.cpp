// Test von Generator, Sequencer und Klang. Mit "levels" gibt er passende Lautstärken aus.
#include "Engine.h"
#include <cstdio>
#include <memory>
#include <vector>
using namespace tiefgang;
static int bad = 0; static void ok (bool c, const char* t) { std::printf ("%s  %s\n", c ? "ok    " : "FEHLER", t); if (! c) ++bad; }
static int count (const float* a, int n = STEPS) { int c = 0; for (int i = 0; i < n; ++i) c += a[i * FIELDS] > .5f; return c; }
int main (int argc, char** argv)
{
    auto E = std::make_unique<Engine>(); std::vector<float> L (48000 * 40), R (L.size());
    if (argc > 1 && std::strcmp (argv[1], "levels") == 0)
    {
        for (int s = 0; s < NSOUND; ++s)
        {
            loadStyle (E->P, s % 12); loadSound (E->P, s); E->P[p_key] = 5; E->P[p_vol] = .5f; E->P[p_host] = 0; E->P[p_bpm] = 125; std::memset (E->pat, 0, sizeof E->pat); for (int i = 0; i < 64; i += 4) { float* c = E->pat[0] + i * FIELDS; c[ON] = 1; c[VEL] = .8f; c[LEN] = 2; } E->prepare (48000); E->setPlay (true); E->process (L.data(), R.data(), 48000 * 4); E->setPlay (false);
            float pk = 0; double z = 0; for (int i = 0; i < 48000 * 4; ++i) { pk = std::max (pk, std::abs (L[(size_t) i])); z += L[(size_t) i] * L[(size_t) i]; } const double rms = std::sqrt (z / 192000); const double g = std::min (.2 / rms, .75 / pk); std::printf ("%-16s peak %.3f rms %.3f  vol %.2f\n", kSounds[s].name, pk, rms, std::min (1.0, .5 * std::sqrt (g)));
        } return 0;
    }
    float a[PATN] = {}, b[PATN] = {}; bool valid = true, mono = true, scaleOk = true, varied = true; double avg[12] = {};
    for (int st = 0; st < 12; ++st) { loadStyle (E->P, st); int same = 0; for (uint32_t s = 1; s <= 200; ++s)
    {
        for (int sc = 0; sc < 9; ++sc) { E->P[p_scale] = (float) sc; generate (a, E->P, s, 0); for (int i = 0; i < STEPS; ++i) { const float* c = a + i * FIELDS; if (c[ON] > .5f) valid = valid && c[DEG] >= LOW && c[DEG] <= HIGH && c[VEL] > 0 && c[VEL] <= 1 && c[LEN] > 0 && c[LEN] <= 16; } for (int t = 0; t < 4; ++t) valid = valid && count (a + t * 16 * FIELDS, 16) > 0; }
        generate (b, E->P, s + 1, 0); same += std::memcmp (a, b, sizeof a) == 0; avg[st] += count (a) / 800.; int last = 0; const float keep = E->P[p_dens]; for (float d = 0; d <= 1; d += .1f) { E->P[p_dens] = d; generate (b, E->P, s, 0); mono = mono && count (b) >= last; last = count (b); } E->P[p_dens] = keep;
    } varied = varied && same < 8; std::printf ("        %-12s %.1f Noten pro Takt\n", kStyles[st].name, avg[st]); }
    ok (valid, "21600 Linien: Werte im Bereich, kein leerer Takt"); ok (mono, "Mehr Density = nie weniger Noten"); ok (varied, "Neuer Seed = neue Linie");
    for (int sc = 0; sc < 9; ++sc) for (int d = -14; d < 20; ++d) scaleOk = scaleOk && semiToDeg (sc, degToSemi (sc, d)) == d; ok (scaleOk, "Tonleitern hin und zurück");
    E->P[p_scale] = 0; loadStyle (E->P, 4); generate (a, E->P, 5, 0); std::memcpy (b, a, sizeof a); generate (b, E->P, 99, 1); bool sameR = true, diffN = false; for (int i = 0; i < STEPS; ++i) { sameR = sameR && a[i * 5] == b[i * 5] && a[i * 5 + LEN] == b[i * 5 + LEN]; diffN = diffN || a[i * 5 + DEG] != b[i * 5 + DEG]; } ok (sameR && diffN, "Lock Rhythm behält den Rhythmus");
    std::memcpy (b, a, sizeof a); generate (b, E->P, 99, 2); std::vector<float> x, y; for (int i = 0; i < STEPS; ++i) { if (a[i * 5] > .5f) x.push_back (a[i * 5 + DEG]); if (b[i * 5] > .5f) y.push_back (b[i * 5 + DEG]); } bool sameN = true; for (size_t i = 0; i < y.size(); ++i) sameN = sameN && y[i] == x[i % x.size()]; ok (sameN, "Lock Notes behält die Tonfolge");
    // Sequencer: jede Note genau einmal, mit krummen Blockgrößen und Host-Position
    for (int mode = 0; mode < 2; ++mode) { std::memcpy (E->pat[0], a, sizeof a); E->P[p_bars] = 2; E->P[p_swing] = .4f; E->P[p_host] = (float) mode; E->P[p_bpm] = 133; E->prepare (44100); if (! mode) E->setPlay (true); int on = 0, off = 0; const double tot = 32 * 60 / 133. * 44100; double at = 0; int sz = 37; while (at < tot - 600) { if (mode) E->host (true, at / 44100 * 133 / 60); E->process (L.data(), R.data(), sz); for (int i = 0; i < E->nev; ++i) (E->ev[i].on ? on : off)++; at += sz; sz = 1 + (sz * 31 + 7) % 900; } const int w = 2 * count (a); std::printf ("        %d an, %d aus, erwartet %d\n", on, off, w); ok (std::abs (on - w) <= 1 && std::abs (on - off) <= 1, mode ? "Host-Sync: keine Note fehlt oder doppelt" : "Eigenes Tempo: keine Note fehlt oder doppelt"); if (mode) E->host (false, 0); else E->setPlay (false); }
    // Klang: jeder Preset stabil, laut genug, nicht übersteuert, am Ende still; tiefe Stimmung stimmt
    bool snd = true, quiet = true; for (double sr : { 44100., 96000. }) for (int s = 0; s < NSOUND; ++s) { E = std::make_unique<Engine>(); loadSound (E->P, s); loadStyle (E->P, s % 12); E->P[p_host] = 0; generate (E->pat[0], E->P, 7, 0); E->prepare (sr); E->setPlay (true); E->process (L.data(), R.data(), (int) sr * 4); float pk = 0; bool fin = true; for (int i = 0; i < (int) sr * 4; ++i) { fin = fin && std::isfinite (L[(size_t) i]); pk = std::max (pk, std::abs (L[(size_t) i])); } E->setPlay (false); E->process (L.data(), R.data(), (int) sr * 8); float t = 0; for (int i = (int) sr * 7; i < (int) sr * 8; ++i) t = std::max (t, std::abs (L[(size_t) i])); if (! (fin && pk > .2f && pk <= 1.f)) { snd = false; std::printf ("        %s peak %.3f\n", kSounds[s].name, pk); } if (t > .004f) { quiet = false; std::printf ("        %s Rest %.4f\n", kSounds[s].name, t); } }
    ok (snd, "18 Klänge bei 44,1 und 96 kHz: stabil und ohne Übersteuerung"); ok (quiet, "Nach Stop still");
    for (float& p : E->P) p = kParams[&p - E->P].max; E->P[p_host] = 0; E->P[p_oct] = 2; generate (E->pat[7], E->P, 3, 0); E->prepare (48000); E->setPlay (true); E->process (L.data(), R.data(), 48000 * 5); bool fin = true; for (int i = 0; i < 240000; ++i) fin = fin && std::isfinite (L[(size_t) i]) && std::abs (L[(size_t) i]) <= 1.01f; ok (fin, "Alle Regler auf Maximum: stabil");
    E = std::make_unique<Engine>(); loadSound (E->P, 12); E->P[p_host] = 0; E->prepare (48000); E->keyOn (45, 1); E->process (L.data(), R.data(), 96000); int z = 0; for (int i = 48001; i < 96000; ++i) z += L[(size_t) i - 1] < 0 && L[(size_t) i] >= 0; std::printf ("        A2 = %d Hz\n", z); ok (std::abs (z - 110) <= 1, "Stimmung");
    auto r = std::make_unique<Render>(); loadSound (r->e.P, 3); r->e.P[p_bars] = 1; r->e.P[p_bpm] = 120; generate (r->e.pat[0], r->e.P, 3, 0); r->begin (48000); long tot = 0; int n; float lastv = 0, firstv = 0; bool got = false; while ((n = r->next()) != 0) if (n > 0) { if (! got) { firstv = r->b[0][0]; got = true; } tot += n; lastv = r->b[0][n - 1]; } ok (tot == 192000 && std::abs (lastv - firstv) < .1f, "Export: exakte Länge, nahtlos");
    std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
