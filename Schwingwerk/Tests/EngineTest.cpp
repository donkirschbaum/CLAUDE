// Prüft den Klangkern: Tonhöhe, Stabilität, Kopplung, Pegel aller Klänge, Arpeggiator.
// "levels": misst alle Klänge und gibt die Pegelanpassung als JSON aus.  "wav <Nr> <Note> <Datei>": schreibt einen Klang.
#include "../Source/Engine.h"
#include "../Source/Bank.h"
#include <cstdio>
#include <chrono>
#include <memory>
#include <string>
using namespace sw; static int fails = 0;
static void check (bool ok, const std::string& s) { std::printf ("%s %s\n", ok ? "ok     " : "FEHLER ", s.c_str()); if (! ok) ++fails; }
using Buf = std::vector<float>;
static void run (Engine& e, Buf& o, double sec, int blk = 128) { Buf l ((size_t) blk), r ((size_t) blk); for (int n = (int) (sec * e.sr); n > 0; n -= blk) { e.process (l.data(), r.data(), blk); for (int i = 0; i < blk; ++i) { o.push_back (l[(size_t) i]); o.push_back (r[(size_t) i]); } } }
static std::unique_ptr<Engine> make (const float* v, double sr = 48000) { auto e = std::make_unique<Engine>(); if (v) std::memcpy (e->P, v, sizeof e->P); e->prepare (sr); return e; }
static double rms (const Buf& b, size_t a, size_t z) { double s = 0; for (size_t i = a; i < z && i < b.size(); ++i) s += b[i] * b[i]; return std::sqrt (s / (double) std::max<size_t> (1, z - a)); }
static double loud (const Buf& b) { double m = 0; for (size_t a = 0; a + 9600 <= b.size(); a += 4800) m = std::max (m, rms (b, a, a + 9600)); return m; }   // lauteste 100 ms
static double peakHz (const Buf& b, double sr, double lo, double hi) { const size_t n = std::min<size_t> (b.size() / 2, (size_t) sr); double best = 0, bf = 0; for (double f = lo; f < hi; f *= 1.0004) { double c = 0, s = 0; const double w = 2 * PI * f / sr; for (size_t i = 0; i < n; i += 4) { const double h = .5 - .5 * std::cos (2 * PI * (double) i / (double) n), x = (b[2 * i] + b[2 * i + 1]) * h; c += x * std::cos (w * (double) i); s += x * std::sin (w * (double) i); } const double p = c * c + s * s; if (p > best) { best = p; bf = f; } } return bf; }
static double cents (double a, double b) { return 1200 * std::log2 (a / b); }
static Buf play (const float* v, int note, double hold, double tail, float vel = .8f, double sr = 48000) { auto e = make (v, sr); Buf o; run (*e, o, .02); o.clear(); e->noteOn (note, vel); run (*e, o, hold); e->noteOff (note); run (*e, o, tail); return o; }
static void dry (float* p) { for (int i = 0; i < NP; ++i) p[i] = kParams[i].def; p[prvb] = 0; p[pmvs] = 0; p[pwid] = 0; p[plev] = 8; p[5] = p[17] = .4f; }

int main (int c, char** a)
{
    if (c > 1 && std::string (a[1]) == "levels") { std::printf ("{"); for (int i = 0; i < NSOUND; ++i) { float v[NP]; std::memcpy (v, kSounds[i].v, sizeof v); double off = 0; for (int it = 0; it < 5; ++it) { v[plev] = (float) off; v[pvol] = -20; double m = 0; for (int n : { 48, 60, 67 }) m += loud (play (v, n, 1.6, .2)) / 3; off = std::clamp (off + 20 * std::log10 (.0135 / (m + 1e-9)), -40., 40.); } std::printf ("%s\"%s\": %.1f", i ? ",\n" : "", kSounds[i].name, off); } std::printf ("}\n"); return 0; }
    if (c > 4) { const Buf o = play (kSounds[atoi (a[2])].v, atoi (a[3]), 1.5, 2.5); FILE* f = fopen (a[4], "wb"); fwrite (o.data(), 4, o.size(), f); fclose (f); return 0; }
    char t[200]; float p[NP];
    for (int ty = 0; ty < NTYPE; ++ty) for (int n : { 45, 60, 76 })
    {
        dry (p); p[0] = 1; p[1] = (float) ty; p[12] = 0; p[2] = 6; const double w = 440 * std::pow (2, (n - 69) / 12.), f = peakHz (play (p, n, 1.2, 0), 48000, w * .94, w * 1.06); std::snprintf (t, sizeof t, "Tonhoehe Objekt %d Note %d: %.1f ct", ty, n, cents (f, w)); check (std::abs (cents (f, w)) < 4, t);
    }
    for (float k : { .2f, .4f, .7f, 1.f }) for (int ty : { 3, 5, 6 })
    {
        dry (p); p[1] = 2; p[2] = 6; p[12 + 1] = (float) ty; p[pcpl] = k; p[pmix] = 0; const double w = 440 * std::pow (2, (57 - 69) / 12.), f = peakHz (play (p, 57, 1.2, 0), 48000, w * .7, w * 1.4); std::snprintf (t, sizeof t, "Kopplung %.0f %% mit Objekt %d: staerkster Ton %+.0f ct", k * 100, ty, cents (f, w)); check (std::abs (cents (f, w)) < 12, t);
    }
    {   // Energie darf ohne Anregung nie wachsen, auch bei stärkster Kopplung
        dry (p); p[pcpl] = 1; p[2] = p[14] = 20; p[3] = p[15] = 0; double worst = 0; for (int ta = 0; ta < NTYPE; ++ta) for (int tb = 0; tb < NTYPE; ++tb) { p[1] = (float) ta; p[13] = (float) tb; auto e = make (p); Buf o; e->noteOn (84, 1); run (*e, o, .1); double m0 = e->V[0].A.energy() + e->V[0].B.energy() , m1 = 0; run (*e, o, .9); for (int i = 0; i < 10; ++i) { run (*e, o, .05); m1 = std::max (m1, (double) (e->V[0].A.energy() + e->V[0].B.energy())); } worst = std::max (worst, m1 / m0); }
        std::snprintf (t, sizeof t, "81 Paare voll gekoppelt stabil (Energie hoechstens x%.2f)", worst); check (worst < 1.6, t);
    }
    {   // B wird nur über die Feder angeregt
        dry (p); p[pmix] = 1; p[pcpl] = 0; const double o0 = loud (play (p, 60, .5, 0)); p[pcpl] = .4f; const double o1 = loud (play (p, 60, .5, 0)); check (o0 < 1e-6 && o1 > 1e-4, "B klingt nur mit Kopplung, wenn A angeschlagen wird");
    }
    double lo = 1e9, hi = 0, pkAll = 0; for (int i = 0; i < NSOUND; ++i) { double m = 0, pk = 0; bool ok = true; for (int n : { 48, 60, 67 }) { const Buf o = play (kSounds[i].v, n, 1.6, .2); m += loud (o) / 3; for (float x : o) { ok = ok && std::isfinite (x); pk = std::max (pk, (double) std::abs (x)); } } lo = std::min (lo, m); hi = std::max (hi, m); pkAll = std::max (pkAll, pk); if (! ok || m < .02 || pk > 1) { std::snprintf (t, sizeof t, "%s: %.1f dB, Spitze %.2f", kSounds[i].name, 20 * std::log10 (m + 1e-9), pk); check (false, t); } }
    std::snprintf (t, sizeof t, "%d Klaenge: lauteste Stelle %.1f bis %.1f dB, Spitze %.2f", NSOUND, 20 * std::log10 (lo), 20 * std::log10 (hi), pkAll); check (pkAll <= 1, t);
    { auto e = make (nullptr); for (int r = 0; r < 3000; ++r) { for (int i = 0; i < NP; ++i) if (e->rnd.uni() < .1f) e->P[i] = kParams[i].kind == 'f' || kParams[i].kind == 'e' ? kParams[i].min + (kParams[i].max - kParams[i].min) * e->rnd.uni() : std::floor (kParams[i].min + (kParams[i].max - kParams[i].min + .999f) * e->rnd.uni()); const int n = 20 + (int) (e->rnd.uni() * 90); if (e->rnd.uni() < .6f) e->noteOn (n, e->rnd.uni()); else e->noteOff (n); float l[64], q[64]; e->process (l, q, 64); for (int i = 0; i < 64; ++i) if (! (std::abs (l[i]) <= 1.0f && std::abs (q[i]) <= 1.0f)) { check (false, "Zufallstest"); r = 9999; break; } } check (true, "Zufallstest mit 3000 wilden Einstellungen"); }
    { dry (p); p[pron] = 1; p[prdi] = 4; p[pbpm] = 120; auto e = make (p); Buf o; e->noteOn (60, 1); e->noteOn (64, 1); int hits = 0; float ag = 0; for (int i = 0; i < 400; ++i) { run (*e, o, .01, 120); if (e->meter[2] != ag) { ag = e->meter[2]; ++hits; } } e->noteOff (60); e->noteOff (64); Buf z; run (*e, z, 1); const float q = e->meter[2]; run (*e, z, 1); std::snprintf (t, sizeof t, "Arpeggiator: %d Anschlaege in 4 s bei 1/8, 120 BPM; steht nach dem Loslassen", hits); check (hits >= 16 && hits <= 17 && q == e->meter[2], t); }
    {   // gleiche Lautstärke bei jeder Abtastrate, und Wechsel der Abtastrate im Betrieb
        bool ok = true; double worst = 0; for (int i : { 0, 7, 19, 30, 34 }) { const double a = loud (play (kSounds[i].v, 60, 1, 0)); for (double q : { 44100., 96000., 192000. }) { auto e = make (kSounds[i].v, q); Buf o; e->noteOn (60, .8f); run (*e, o, 1); double m = 0; const size_t w = (size_t) (q * .1) * 2; for (size_t k = 0; k + w <= o.size(); k += w / 2) m = std::max (m, rms (o, k, k + w)); const double d = std::abs (20 * std::log10 (m / a)); worst = std::max (worst, d); } }
        std::snprintf (t, sizeof t, "Lautstaerke bei 44,1 bis 192 kHz gleich (Abweichung hoechstens %.1f dB)", worst); check (worst < 3, t);
        float v[NP]; std::memcpy (v, kSounds[0].v, sizeof v); v[pdly] = .8f; v[pdti] = 0; v[pbpm] = 40; v[pcho] = 1; auto e = make (v); float l[4096], r[4096]; for (double q : { 192000., 11025., 96000., 8000., 48000., 22050. }) { e->prepare (q); e->noteOn (60, 1); for (int i = 0; i < 200; ++i) { e->process (l, r, 4096); ok = ok && std::abs (l[4095]) <= 1; } } check (ok, "Wechsel der Abtastrate zwischen 8 und 192 kHz");
    }
    for (double sr : { 44100., 96000. }) { dry (p); p[12] = 0; p[2] = 6; const double w = 440, f = peakHz (play (p, 69, 1.2, 0, .8f, sr), sr, w * .94, w * 1.06); std::snprintf (t, sizeof t, "Tonhoehe bei %.0f Hz: %.1f ct", sr, cents (f, w)); check (std::abs (cents (f, w)) < 4, t); }
    { dry (p); p[8] = p[20] = 48; p[2] = p[14] = 20; p[prvb] = .5f; p[pcho] = p[pdly] = .5f; p[pnlv] = .5f; p[pnsu] = 1; auto e = make (p); for (int i = 0; i < NV; ++i) e->noteOn (36 + i * 2, 1); Buf o; const auto s = std::chrono::steady_clock::now(); run (*e, o, 5); const double d = std::chrono::duration<double> (std::chrono::steady_clock::now() - s).count(); std::snprintf (t, sizeof t, "12 Stimmen, 96 Teiltoene je Stimme: %.0f %% eines Kerns", d / 5 * 100); std::printf ("        %s\n", t); }
    std::printf (fails ? "%d Fehler\n" : "Alles in Ordnung\n", fails); return fails != 0;
}
