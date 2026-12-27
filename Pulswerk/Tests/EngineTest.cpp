// Ohne JUCE: alle Presets und alle Effekttypen rechnen, Pegel und NaN pruefen.
#include "Presets.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <memory>
using namespace pw;

static int fails = 0;
static void check (bool ok, const std::string& what) { if (! ok) { std::printf ("FEHLER: %s\n", what.c_str()); ++fails; } }

struct Result { float peak = 0, rms = 0, diff = 0; };
static Result run (Engine& e, double seconds = 4.0)
{
    Result r; e.reset();
    float l[256], rr[256], dl[256];
    Rng rng (5);
    const int blocks = (int) (seconds * 48000 / 256);
    double sum = 0, df = 0; long t = 0;
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < 256; ++i, ++t)
            dl[i] = l[i] = rr[i] = 0.35f * std::sin (6.2831853f * 220 * (float) t / 48000) + 0.1f * (rng.f() - 0.5f);
        e.process (l, rr, 256, 124.0, t / 48000.0 * 0 + (double) (t - 256) * 124.0 / 60.0 / 48000.0);
        for (int i = 0; i < 256; ++i)
        {
            if (! std::isfinite (l[i]) || ! std::isfinite (rr[i])) r.peak = 1e9f;
            r.peak = std::max (r.peak, std::max (std::abs (l[i]), std::abs (rr[i])));
            sum += l[i] * l[i]; df += (l[i] - dl[i]) * (l[i] - dl[i]);
        }
    }
    r.rms = (float) std::sqrt (sum / (blocks * 256)); r.diff = (float) std::sqrt (df / (blocks * 256));
    return r;
}

int main()
{
    auto e = std::make_unique<Engine>();
    e->prepare (48000);
    auto r = run (*e);
    check (r.diff < 1e-5f, "Alles aus = Signal unveraendert");

    std::set<std::string> names;
    for (int i = 0; i < kPresets; ++i)
    {
        const auto d = makePreset (i);
        e->p = d.p; applyPatterns (*e, d);
        r = run (*e);
        names.insert (presetName (i));
        const std::string n = presetName (i);
        check (r.peak <= 1.0f, n + " Pegel " + std::to_string (r.peak));
        check (r.rms > 0.02f, n + " zu leise " + std::to_string (r.rms));
        check (r.diff > 0.01f, n + " ohne hoerbaren Effekt " + std::to_string (r.diff));
    }
    check (names.size() == kPresets, "Namen eindeutig");

    for (int l = 0; l < kLanes; ++l)
    {
        int types = 1; for (const char* c = typeChoices (l); *c; ++c) types += *c == '|';
        for (int t = 0; t < types; ++t)
        {
            auto f = std::make_unique<Engine>(); f->prepare (48000);
            f->p[(size_t) laneParam (l, On)] = 1; f->p[(size_t) laneParam (l, Type)] = (float) t;
            for (int i = 0; i < kSteps; ++i) f->pat[(size_t) l][0].v[(size_t) i] = i % 3 ? 0.9f : 0.0f;
            r = run (*f);
            check (r.peak <= 1.0f && r.diff > 0.003f, std::string (laneName (l)) + " Typ " + std::to_string (t) + " " + std::to_string (r.diff) + " " + std::to_string (r.peak));
        }
    }
    for (double sr : { 44100.0, 96000.0, 192000.0 })
    {
        e->prepare (sr);
        for (int l = 0; l < kLanes; ++l) { e->p[(size_t) laneParam (l, On)] = 1; e->p[(size_t) laneParam (l, P2)] = 1; e->p[(size_t) laneParam (l, P1)] = 1; }
        check (run (*e, 1.0).peak <= 1.0f, "Extremwerte");
    }
    std::printf (fails ? "%d Fehler\n" : "Alle Engine-Tests bestanden\n", fails);
    return fails ? 1 : 0;
}
