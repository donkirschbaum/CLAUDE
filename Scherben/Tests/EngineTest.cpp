#include "../Source/Presets.h"
#include <cstdio>
#include <memory>
using namespace scherben;

static int fails = 0;
static void check (bool ok, const char* what) { if (! ok) { std::printf ("FEHLER: %s\n", what); ++fails; } }

// Ergebnis: Spitzenpegel; -1 bei NaN/Inf
static float run (Engine& e, float seconds, float amp, double ppq = -1)
{
    float L[256], R[256], peak = 0;
    static int t = 0;
    const int blocks = (int) (seconds * 48000 / 256);
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < 256; ++i, ++t) L[i] = R[i] = amp * std::sin ((float) (t % 48000) * 2 * kPi * 220 / 48000);
        e.process (L, R, 256, 120, ppq < 0 ? -1.0 : ppq + b * 256 / 24000.0);
        for (int i = 0; i < 256; ++i)
        {
            if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) return -1;
            peak = std::max ({ peak, std::abs (L[i]), std::abs (R[i]) });
        }
    }
    return peak;
}

int main()
{
    auto e = std::make_unique<Engine>();
    e->prepare (48000);
    check (run (*e, 1, 0) < 1.0e-6f, "Stille rein, Stille raus");

    e->p[mix] = 0; e->p[rsend] = 0; e->reset();
    float L[64], R[64];
    for (int i = 0; i < 64; ++i) L[i] = R[i] = 0.01f * i;
    e->process (L, R, 64, 120, -1);
    check (std::abs (L[63] - 0.63f) < 1.0e-4f, "Mix 0 ist unveraendert");

    for (const auto& pr : presets())
    {
        for (int i = 0; i < kNumParams; ++i) e->p[(size_t) i] = params()[(size_t) i].def;
        for (auto& v : pr.values)
        {
            const auto& d = params()[(size_t) v.first];
            check (v.second >= d.lo && v.second <= d.hi, pr.name);
            e->p[(size_t) v.first] = v.second;
        }
        e->p[mix] = 1; e->reset();
        const float a = run (*e, 4, 0.5f), b = run (*e, 2, 0.5f, 0);
        std::printf ("%-18s Spitze %.2f / %.2f\n", pr.name, a, b);
        check (a > 0.05f && a < 4 && b > 0.05f && b < 4, pr.name);
    }

    e->p[mix] = 1; e->p[freeze] = 1;
    check (run (*e, 1, 0) > 0.02f, "Freeze haelt den Klang");

    // Zufallswerte ueber den ganzen Bereich, auch die Extreme
    Rng r;
    for (int it = 0; it < 300; ++it)
    {
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto& d = params()[(size_t) i];
            const float u = r.next();
            float v = u < 0.15f ? d.lo : u < 0.3f ? d.hi : d.lo + r.next() * (d.hi - d.lo);
            e->p[(size_t) i] = d.choices ? std::round (v) : v;
        }
        const float pk = run (*e, 0.3f, 0.9f, it % 2 ? 3.0 : -1.0);
        check (pk >= 0 && pk < 200, "Zufallstest");
    }
    std::printf (fails ? "%d Fehler\n" : "Alle Engine-Tests bestanden\n", fails);
    return fails ? 1 : 0;
}
