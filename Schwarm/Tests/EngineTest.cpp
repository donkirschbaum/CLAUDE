#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <memory>
#define CHECK(x) do { if (! (x)) { std::printf ("FEHLER Zeile %d: %s\n", __LINE__, #x); return 1; } } while (0)
using namespace schwarm;

int main()
{
    std::array<Sample, kSources> src;
    for (int i = 0; i < kSources; ++i) { src[(size_t) i] = makeSource (i); CHECK (src[(size_t) i].size() == 192000); }
    auto e = std::make_unique<Engine>(); e->prepare (48000);
    std::vector<float> l (512), r (512);
    auto run = [&] (int blocks) { float peak = 0; for (int b = 0; b < blocks; ++b) { e->process (l.data(), r.data(), 512); for (int i = 0; i < 512; ++i) { if (! std::isfinite (l[(size_t) i] + r[(size_t) i])) return -1.0f; peak = std::max ({ peak, std::abs (l[(size_t) i]), std::abs (r[(size_t) i]) }); } } return peak; };

    for (int i = 0; i < kLayers; ++i) e->sample[(size_t) i] = &src[0];
    e->params.layer[0].on = 1;
    CHECK (run (10) == 0);
    for (int s = 0; s < kSources; ++s)
    {
        e->sample[0] = &src[(size_t) s]; e->noteOn (60, 0.8f); const float p = run (60); CHECK (p > 0.02f && p < 4);
        e->noteOff (60); run (300); CHECK (e->activeVoices() == 0 && run (2) == 0);
    }
    e->setPedal (true); e->noteOn (60, 1); e->noteOff (60); run (100); CHECK (e->activeVoices() == 1);
    e->setPedal (false); run (300); CHECK (e->activeVoices() == 0);

    // Zufallseinstellungen: alle Algorithmen, Modi, Ziele; nie NaN, nie aus dem Ruder
    Rng g; float worst = 0;
    for (int t = 0; t < 300; ++t)
    {
        auto& P = e->params; P.algo = t % kAlgos;
        for (auto& p : P.layer)
        {
            p.on = g.uni() < 0.7f; p.mode = g.uni() < 0.3f; p.wave = (int) (g.uni() * 4); p.filter = (int) (g.uni() * 4);
            p.position = g.uni(); p.scan = g.bi() * 2; p.size = 5 + 500 * g.uni(); p.density = 1 + 100 * g.uni(); p.spray = g.uni();
            p.detune = 1200 * g.uni(); p.shape = g.uni(); p.reverse = g.uni(); p.coarse = g.bi() * 36; p.fm = g.uni(); p.reso = g.uni(); p.cutoff = 20 + 19000 * g.uni(); p.filterEnv = g.bi();
        }
        for (auto& f : P.lfo) { f.rate = 20 * g.uni(); f.depth = g.uni(); f.shape = (int) (g.uni() * 5); f.target = (int) (g.uni() * 9); f.layer = (int) (g.uni() * 5); }
        e->noteOn (24 + (int) (g.uni() * 80), g.uni()); e->noteOn (60, 1); const float p = run (8); CHECK (p >= 0); worst = std::max (worst, p);
        if (t % 3 == 0) e->allOff();
    }
    CHECK (worst < 60);

    // Volllast: 8 Stimmen x 4 Layer
    e->reset(); e->params = {};
    for (auto& p : e->params.layer) { p.on = 1; p.size = 300; p.density = 80; p.filter = 1; p.cutoff = 3000; }
    for (int i = 0; i < 8; ++i) e->noteOn (48 + i * 3, 1);
    const auto t0 = std::chrono::steady_clock::now(); run (188);
    const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    std::printf ("Volllast: 2 s Audio in %.2f s, Spitze Zufall %.1f\nEnginetest bestanden\n", sec, worst);
    return 0;
}
