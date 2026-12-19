// Prüft Generator und Player ohne JUCE: c++ -std=c++17 -O2 -ISource Tests/EngineTest.cpp -o enginetest && ./enginetest
#include "Model.h"
#include "Synth.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#define CHECK(x) do { if (! (x)) { std::printf ("FEHLER Zeile %d: %s\n", __LINE__, #x); std::exit (1); } } while (0)
using namespace traube;

int main()
{
    std::mt19937 g (1);
    auto r = [&] (int a, int b) { return std::uniform_int_distribution<int> (a, b) (g); };
    auto rand01 = [&] { return std::uniform_real_distribution<double> (0, 0.999999) (g); };

    for (int run = 0; run < 3000; ++run)
    {
        Settings s;
        s.scale = r (0, 6); s.root = r (0, 11); s.seed = r (1, 99999); s.density = r (1, 16); s.notes = r (3, 6);
        s.voicing = r (0, 3); s.octave = r (-2, 2); s.sync = (float) r (0, 100); s.length = (float) r (0, 100);
        s.swing = (float) r (0, 100); s.bass = r (0, 1); s.anticipate = r (0, 1);
        if (run % 3 == 0) s.edits[(size_t) r (0, 2)] = (uint32_t) g();
        s.deg = rollHarmony (s, rand01);
        const auto p = build (s);
        if (run % 3) CHECK (p.count == s.density * 4);
        for (auto& c : p.chords)
        {
            CHECK (c.count >= 3 && c.count <= 7);
            for (int i = 0; i < c.count; ++i)
            {
                CHECK (c.note[(size_t) i] > 0 && c.note[(size_t) i] < 128);
                if (i) CHECK (c.note[(size_t) i] > c.note[(size_t) i - 1]);
                bool inScale = false;
                for (int k : kScaleNotes[s.scale]) inScale |= (c.note[(size_t) i] - s.root + 120) % 12 == k;
                CHECK (inScale);
            }
        }
        // Zwei Durchläufe in krummen Blöcken: jede Note genau einmal an und wieder aus, zeitlich geordnet
        Player pl; std::map<int, int> on; double t = 0, lastT = -1; int ons = 0, expect = 0;
        for (int i = 0; i < p.count; ++i) expect += 2 * p.chords[(size_t) p.events[(size_t) i].chord].count;
        auto emit = [&] (double at, int n, int v)
        {
            CHECK (at >= lastT - 1e-6); lastT = at;
            if (v) { ++ons; CHECK (on[n]++ == 0); } else CHECK (--on[n] == 0);
        };
        while (t < 128) { const double e = std::min (128.0, t + 0.013 + rand01() * 0.5); pl.process (p, t > 0 ? t + (rand01() - 0.5) * 1e-4 : 0.0, e, 0, 0, emit); t = e; }
        pl.stop (128, emit);
        for (auto& [n, c] : on) CHECK (c == 0);
        CHECK (ons == expect);
        // Sprung im Host und starkes Verteilen: nichts bleibt hängen
        for (int k = 0; k < 50; ++k) { const double a = rand01() * 64; lastT = -1; pl.process (p, a, a + 2, 0.7, r (-12, 12), emit); }
        lastT = -1; pl.stop (0, emit);
        for (auto& [n, c] : on) CHECK (c == 0);
    }

    for (int sound = 0; sound < 4; ++sound)
    {
        Synth sy; sy.prepare (48000);
        Synth::Params q; q.sound = sound; q.cutoff = 1; q.volume = 1; sy.setParams (q);
        std::vector<float> l (48000 * 4), rr (48000 * 4);
        for (int n : { 45, 57, 60, 64, 67, 71 }) sy.noteOn (n, 120);
        sy.render (l.data(), rr.data(), 48000); sy.allOff();
        sy.render (l.data() + 48000, rr.data() + 48000, 48000 * 3);
        float peak = 0, tail = 0;
        for (size_t i = 0; i < l.size(); ++i) { CHECK (std::isfinite (l[i])); peak = std::max (peak, std::abs (l[i])); if (i > 48000 * 3) tail = std::max (tail, std::abs (l[i])); }
        std::printf ("Klang %d: Spitze %.2f, Rest %.6f\n", sound, peak, tail);
        CHECK (peak > 0.1f && peak <= 1.0f && tail < 0.001f);
    }
    std::puts ("Alle Tests bestanden");
}
