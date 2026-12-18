// VIERKLANG – rendert die Sequenz offline (ohne JUCE)
#pragma once
#include "Presets.h"
#include <memory>

namespace vk {

inline double cycleBeats(const float* p)                         // Länge eines Durchlaufs in Vierteln
{
    static const double sl[10] = {0.125,1/6.0,0.25,1/3.0,0.375,0.5,0.75,1,2,4};
    return sl[std::min(9, std::max(0, (int)(p[pSRes] + 0.5f)))] * std::max(1, (int)(p[pSLen] + 0.5f));
}
// loop = nahtlos (Ausklang des vorigen Durchlaufs liegt schon auf dem Anfang), sonst ab Stille mit Ausklang am Ende
struct Bouncer {
    std::unique_ptr<Engine> e { new Engine() }; long long pre = 0, body = 0, tail = 0, done = 0; bool tailing = false;
    void begin(const Patch& q, double sr, double bpm, int runs, bool loop) {
        for (int i = 0; i < NUM_PARAMS; ++i) e->p[i] = q.p[i];
        e->p[pSMode] = 1; e->p[pSRun] = 1; e->p[pBpm] = (float)bpm; e->seq = q.seq; e->prepare(sr);
        const double cyc = cycleBeats(q.p) * 60.0 / bpm; body = (long long)std::llround(cyc * runs * sr); done = 0; tailing = false;
        const int n = loop ? std::max(1, (int)std::ceil(4.0 / cyc)) : 0; pre = (long long)std::llround(cyc * n * sr); tail = loop ? 0 : (long long)(sr * 8);
    }
    long long total() const { return body + tail; }
    // liefert n Samples der Ausgabe; der Vorlauf wird beim ersten Aufruf still gerendert
    void render(float* L, float* R, int n) {
        float a[256], b[256]; while (pre > 0) { const int m = (int)std::min<long long>(256, pre); e->process(a, b, m, Transport()); pre -= m; }
        for (int i = 0; i < n;) {
            int m = n - i; if (!tailing && tail > 0) { if (done >= body) { e->p[pSRun] = 0; e->allOff(); tailing = true; } else m = (int)std::min<long long>(m, body - done); }
            e->process(L + i, R + i, m, Transport()); i += m; done += m;
        }
    }
};

} // namespace vk
