#include "Engine.h"
#include <cstdio>
#include <memory>
#include <set>
using namespace glut;
static int bad = 0; static void ok (bool c, const char* t) { if (! c) { std::printf ("FEHLER: %s\n", t); ++bad; } }
static float run (Engine& e, int blocks, float& energy)
{
    float L[512], R[512], pk = 0; energy = 0;
    for (int b = 0; b < blocks; ++b) { e.process (L, R, 512); for (int i = 0; i < 512; ++i) { ok (std::isfinite (L[i]) && std::isfinite (R[i]), "NaN"); pk = std::max (pk, std::abs (L[i])); energy += L[i] * L[i]; } }
    return pk;
}
int main()
{
    auto e = std::make_unique<Engine>(); std::set<std::string> kits, seqs; float en;
    for (int n = 0; n < NPRESET; ++n)
    {
        kits.insert (presetName (false, n)); seqs.insert (presetName (true, n));
        loadKit (e->st, n); loadSeq (e->st, n); e->prepare (48000); e->setPlay (false); e->setPlay (true);
        const float pk = run (*e, 200, en); ok (pk > .05f && pk <= 1.f, "Preset stumm oder zu laut"); if (bad) { std::printf ("bei %d\n", n); break; }
    }
    ok (kits.size() == 200 && seqs.size() == 200, "Namen nicht eindeutig");
    {
        std::set<std::string> all; auto a = std::make_unique<State>(); initState (*a);
        for (int n = 0; n < NPRESET; ++n) { command (*a, opKIT, n, 0, 0, 0, 1); all.insert (std::string ((const char*) a->S, sizeof a->S)); }
        ok (all.size() == NPRESET, "Sequenzen nicht alle verschieden"); all.clear();
        for (uint32_t s = 1; s <= 500; ++s) { command (*a, opRNDALL, 0, 0, 0, 0, s); all.insert (std::string ((const char*) a->S, sizeof a->S)); }
        ok (all.size() == 500, "Random wiederholt sich");
    }
    for (uint32_t s = 1; s < 60; ++s) { command (e->st, opRNDALL, 0, 0, 0, 0, s); e->prepare (44100); e->setPlay (false); e->setPlay (true); ok (run (*e, 150, en) > .02f, "Random stumm"); }
    for (int i = 0; i < NP; ++i) command (e->st, opSET, i, 0, 0, 1e9f, 1); run (*e, 100, en);
    for (int i = 0; i < NP; ++i) command (e->st, opSET, i, 0, 0, -1e9f, 1); run (*e, 100, en);
    ok (degree (2, 7) == 12 && degree (2, -1) == -2, "Skala");
    std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
