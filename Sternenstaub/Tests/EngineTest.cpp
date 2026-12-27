#include "Engine.h"
#include <cstdio>
#include <cstdlib>
using namespace stern;

static void check (bool ok, const char* what, int a = 0)
{
    if (! ok) { std::printf ("FEHLER: %s (%d)\n", what, a); std::exit (1); }
}

struct Result { float peak = 0, rms = 0, maxStep = 0; int voices = 0; };

static Result run (Engine& e, double sr, float seconds, bool host, float inputGain = 0.5f)
{
    Result res; double sum = 0; long count = 0; float l[256], r[256], last = 0;
    long t = 0;
    for (int b = 0; b < (int) (seconds * sr / 256); ++b)
    {
        for (int i = 0; i < 256; ++i, ++t) l[i] = r[i] = inputGain * (float) std::sin (2.0 * 3.14159265 * 220.0 * t / sr);
        e.process (l, r, 256, 120.0, host ? (t - 256) / sr * 2.0 : -1.0);
        for (int i = 0; i < 256; ++i)
        {
            check (std::isfinite (l[i]) && std::isfinite (r[i]), "NaN");
            res.peak = std::max ({ res.peak, std::abs (l[i]), std::abs (r[i]) });
            if (t > sr) { sum += l[i] * l[i]; ++count; res.maxStep = std::max (res.maxStep, std::abs (l[i] - last)); }
            last = l[i];
        }
        res.voices = std::max (res.voices, e.activeVoices());
    }
    res.rms = count ? (float) std::sqrt (sum / count) : 0.0f;
    return res;
}

int main()
{
    for (double sr : { 44100.0, 96000.0 })
        for (int m = 0; m < 8; ++m)
        {
            Engine e; e.prepare (sr);
            e.v[engineSel] = (float) m; e.v[mix] = 1.0f;
            auto r = run (e, sr, 4.0f, true);
            check (r.rms > 0.02f, "Modus stumm", m);
            check (r.peak <= 1.0f, "Pegel", m);
            std::printf ("%.0f Hz Modus %d: rms %.3f peak %.3f Stimmen %d\n", sr, m, r.rms, r.peak, r.voices);
        }

    // Klickfreiheit: Sinus, ohne Effekte, darf keine harten Sprünge haben
    for (int m = 0; m < 8; ++m)
    {
        Engine e; e.prepare (48000);
        e.v[engineSel] = (float) m; e.v[mix] = 1.0f; e.v[reverb] = 0; e.v[space] = 0;
        auto r = run (e, 48000, 4.0f, false);
        check (r.maxStep < 0.3f, "Klick", m);
    }

    // Extremwerte und Zufall
    Rng rng;
    for (int round = 0; round < 150; ++round)
    {
        Engine e; e.prepare (48000);
        for (int k = 0; k < kNumParams; ++k)
        {
            const auto& d = params()[(size_t) k];
            const float u = rng.uni();
            float x = u < 0.25f ? d.lo : u < 0.5f ? d.hi : d.lo + rng.uni() * (d.hi - d.lo);
            if (d.choices != nullptr) x = std::round (x);
            e.v[(size_t) k] = x;
        }
        auto r = run (e, 48000, 1.5f, round & 1, 1.0f);
        check (r.peak <= 1.0f, "Zufall Pegel", round);
        check (r.voices <= kMaxVoices, "Stimmen", round);
    }

    // Mix 0 lässt das Signal unverändert
    {
        Engine e; e.prepare (48000); e.v[mix] = 0;
        float l[64], r[64];
        for (int i = 0; i < 64; ++i) l[i] = r[i] = 0.3f;
        e.process (l, r, 64, 120, -1);
        for (int i = 0; i < 64; ++i) check (std::abs (l[i] - 0.3f) < 1.0e-5f, "Trocken");
    }

    // Einfrieren: klingt ohne Eingang weiter
    {
        Engine e; e.prepare (48000); e.v[mix] = 1; e.v[space] = 0; e.v[reverb] = 0;
        run (e, 48000, 3.0f, false);
        e.v[freeze] = 1;
        auto r = run (e, 48000, 6.0f, false, 0.0f);
        check (r.rms > 0.02f, "Freeze stumm");
    }
    std::puts ("Engine OK");
}
