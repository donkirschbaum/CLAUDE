// BANDECHO – Engine-Test: Kopfzeiten, Modi, Stabilität bei Selbstoszillation.
// clang++ -std=c++17 -O2 -ISource Tests/EngineTest.cpp -o engine-test && ./engine-test
#include "BandechoEngine.h"
#include <cstdio>
#include <cstdlib>

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { std::printf ("FEHLER: " __VA_ARGS__); std::printf ("\n"); ++failures; } } while (0)

static std::vector<float> run (be::Params p, const std::vector<float>& in, float sr = 48000)
{
    be::Engine e;
    e.prepare (sr);
    e.setParams (p);
    e.snapToTargets();
    std::vector<float> l (in.size()), r (in.size());
    const int block = 256;
    for (size_t i = 0; i < in.size(); i += block)
    {
        int n = (int) std::min<size_t> (block, in.size() - i);
        e.process (in.data() + i, in.data() + i, l.data() + i, r.data() + i, n);
    }
    std::vector<float> m (in.size());
    for (size_t i = 0; i < in.size(); ++i) m[i] = 0.5f * (l[i] + r[i]);
    return m;
}

// Position der lautesten Spitze in [a, b)
static size_t peakPos (const std::vector<float>& x, size_t a, size_t b)
{
    size_t best = a; float bv = 0;
    for (size_t i = a; i < b && i < x.size(); ++i)
        if (std::abs (x[i]) > bv) { bv = std::abs (x[i]); best = i; }
    return best;
}

int main()
{
    const float sr = 48000;
    std::vector<float> imp ((size_t) sr * 2, 0.0f);
    for (int i = 0; i < 48; ++i) imp[(size_t) i] = 0.5f * std::sin (be::kPi * i / 48.0f);

    be::Params p;
    p.dry = 0; p.reverb = 0; p.intensity = 0; p.wow = 0; p.age = 0; p.spread = 0;
    p.rate = 0.0f; // 175 ms Kopf 1

    // 1) Jeder Einzelkopf erscheint an der erwarteten Stelle
    for (int mode = 1; mode <= 3; ++mode)
    {
        p.mode = mode;
        auto y = run (p, imp);
        const float expMs = 175.0f * be::kHeadRatio[mode - 1];
        const size_t pos = peakPos (y, 2000, y.size());
        const float ms = pos / sr * 1000.0f;
        std::printf ("Modus %d: Echo bei %.1f ms (erwartet ~%.1f)\n", mode, ms, expMs);
        CHECK (std::abs (ms - expMs) < 6.0f, "Modus %d Echozeit %.1f statt %.1f", mode, ms, expMs);
    }

    // 2) Modus 12: kein Echo, nur Hall
    {
        p.mode = 12; p.reverb = 0.0f;
        auto y = run (p, imp);
        float mx = 0; for (auto v : y) mx = std::max (mx, std::abs (v));
        CHECK (mx < 1e-3f, "Modus 12 ohne Hall sollte still sein (%.4f)", mx);
        p.reverb = 0.6f;
        y = run (p, imp);
        double e = 0; for (auto v : y) e += v * v;
        std::printf ("Modus 12 Hallenergie: %.4f\n", e);
        CHECK (e > 1e-3, "Modus 12 sollte Hall liefern");
        p.reverb = 0;
    }

    // 3) Repeat Rate schnell -> 55 ms
    {
        p.mode = 1; p.rate = 1.0f;
        auto y = run (p, imp);
        const float ms = peakPos (y, 1000, y.size()) / sr * 1000.0f;
        std::printf ("Rate max: Kopf 1 bei %.1f ms\n", ms);
        CHECK (std::abs (ms - 55.0f) < 5.0f, "Rate max %.1f ms", ms);
    }

    // 4) Rückkopplung: Wiederholungen werden leiser (Intensity 0.4)
    {
        p.mode = 1; p.rate = 0.0f; p.intensity = 0.4f;
        auto y = run (p, imp);
        const size_t d = (size_t) (0.175f * sr);
        float a1 = std::abs (y[peakPos (y, d - 300, d + 600)]);
        float a2 = std::abs (y[peakPos (y, 2 * d - 300, 2 * d + 900)]);
        float a3 = std::abs (y[peakPos (y, 3 * d - 300, 3 * d + 1200)]);
        std::printf ("Wiederholungen: %.3f %.3f %.3f\n", a1, a2, a3);
        CHECK (a1 > a2 && a2 > a3 && a3 > 0.002f, "Abklingen der Wiederholungen");
    }

    // 5) Selbstoszillation bleibt begrenzt und endlich (alle Modi, volle Intensität, Bass voll)
    {
        std::vector<float> noise ((size_t) sr * 6, 0.0f);
        uint32_t s = 1;
        for (size_t i = 0; i < 4800; ++i) { s = s * 1664525u + 1013904223u; noise[i] = ((s >> 9) / 4194304.0f - 1.0f) * 0.8f; }
        for (int mode = 1; mode <= 12; ++mode)
        {
            be::Params q; q.mode = mode; q.intensity = 1.0f; q.bass = 1.0f; q.treble = 1.0f; q.age = 1; q.wow = 1;
            q.reverb = 1; q.echo = 1; q.inputDb = 18;
            auto y = run (q, noise);
            float mx = 0; bool finite = true;
            for (auto v : y) { finite &= std::isfinite (v); mx = std::max (mx, std::abs (v)); }
            float tail = 0; for (size_t i = y.size() - 48000; i < y.size(); ++i) tail = std::max (tail, std::abs (y[i]));
            std::printf ("Modus %2d volle Intensität: max %.2f, Ende %.2f\n", mode, mx, tail);
            CHECK (finite && mx < 3.5f, "Modus %d instabil (max %.2f)", mode, mx);
        }
    }

    // 6) Bypass-artig: Echo 0, Hall 0, Dry 1 -> Ausgang == Eingang
    {
        be::Params q; q.echo = 0; q.reverb = 0; q.dry = 1;
        auto y = run (q, imp);
        float err = 0; for (size_t i = 0; i < y.size(); ++i) err = std::max (err, std::abs (y[i] - imp[i]));
        CHECK (err < 1e-5f, "Dry-Durchgang Abweichung %.6f", err);
    }

    // 7) andere Samplerate
    {
        p.mode = 2; p.rate = 0; p.intensity = 0;
        std::vector<float> imp2 ((size_t) 96000 * 2, 0.0f); imp2[0] = 0.5f; imp2[1] = 0.5f;
        auto y = run (p, imp2, 96000);
        const float ms = peakPos (y, 4000, y.size()) / 96000.0f * 1000.0f;
        std::printf ("96 kHz Modus 2: %.1f ms\n", ms);
        CHECK (std::abs (ms - 175 * be::kHeadRatio[1]) < 6, "96k Zeit");
    }

    std::printf (failures ? "\n%d Fehler\n" : "\nAlle Tests bestanden.\n", failures);
    return failures ? 1 : 0;
}
