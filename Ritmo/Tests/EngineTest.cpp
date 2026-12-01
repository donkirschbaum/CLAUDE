// Ritmo – schneller Test der Klangerzeugung (läuft im Build vor dem Plugin-Bau).
#include "RitmoEngine.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace ritmo;

int main()
{
    Engine e; e.prepare (48000);
    Pattern p;
    const char* tr[NI] = { "x..x..x...x.x...", "x.h.x.h.x.h.x.h.", "l.ssl.ssl.ssl.ss", "x.g.x.g.x.g.x.g.", "o.tlo.t.o.tlo.tl",
                           "t.t.s.t.t.t.o.o.", "..............o.", "x.x.xx.xx.xx.x.x", "b..sb.s.b..sb.s.", "b.so.ss.o.so.ss.",
                           "h.l.h.lhh.l.hl..", "x.g.x.g.x.g.x.g.", "o..r.o.ro..r.o.r", "m...o...m...o...", "m.x.m.x.m.x.m.x.",
                           "..x...x...x...x.", "x..............." };
    for (int i = 0; i < NI; ++i) std::memcpy (p.t[i], tr[i], 16);
    e.setPattern (p);
    const int sps = 48000 * 60 / 120 / 4;
    std::vector<float> L ((size_t) sps), R ((size_t) sps);
    for (int kit = 0; kit < NKITS; ++kit)
    {
        Settings s; s.kit = kit; s.jam = .5f; e.setSettings (s);
        double peak = 0, sum = 0;
        for (int st = 0; st < 48; ++st)
        {
            e.doStep (st % 16, false);
            if (st == 20) e.triggerFill (true);
            e.render (L.data(), R.data(), sps);
            for (int k = 0; k < sps; ++k)
            {
                if (! std::isfinite (L[(size_t) k]) || ! std::isfinite (R[(size_t) k])) { std::printf ("NaN in kit %d\n", kit); return 1; }
                peak = std::max (peak, (double) std::fabs (L[(size_t) k])); sum += L[(size_t) k] * L[(size_t) k];
            }
        }
        std::printf ("kit %d peak %.3f rms %.3f\n", kit, peak, std::sqrt (sum / (48.0 * sps)));
        if (peak < .05) { std::printf ("zu leise\n"); return 1; }
    }
    std::printf ("ok, lit=%u\n", e.litMask.load());
    return 0;
}
