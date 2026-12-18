// Audio-Export: rechnet die Sequenz als nahtlosen Loop oder mit Ausklang.
#pragma once
#include "Engine.h"
namespace dub {
struct Render {
    Engine e; double sr = 48000; long len = 0, at = 0, lead = 0, quiet = 0, tail = 0; int fold = 0; bool loop = true, done = false; double bps = 2;
    // Vorher e.P, e.step setzen und e.prepare(sr) aufrufen
    void begin(int bars, double bpm, bool seamless, int trans) {
        loop = seamless; bps = bpm / 60; len = std::lround(bars * 4 / bps * sr); fold = loop ? (int)(.012 * sr) : 0; e.P[pbpm] = (float)bpm; e.P[phst] = 1; e.P[pson] = 1; e.P[psro] += (float)trans; e.P[phol] = e.P[pthr] = e.P[pfrz] = 0; std::memcpy(e.S, e.P, sizeof e.S);
        lead = 0; if (loop) { do lead += len; while (lead < (long)(8 * sr)); } at = -lead; quiet = tail = 0; done = false;
    }
    // Liefert die Zahl fertiger Samples, 0 im Vorlauf, -1 am Ende. Ein Loop liefert len + fold Samples, siehe blend().
    int next(float* L, float* R, int n) {
        if (done) return -1; const long q = ((at % len) + len) % len; if (n > len - q) n = (int)(len - q);
        if (!loop && at >= len) {
            e.P[pson] = 0; e.host(false, 0); e.process(L, R, n); float p = 0; const long mx = (long)(12 * sr), fd = (long)(.4 * sr);
            for (int i = 0; i < n; ++i) { const float g = tail + i > mx - fd ? (float)(mx - tail - i) / (float)fd : 1.f; L[i] *= g > 0 ? g : 0; R[i] *= g > 0 ? g : 0; p = std::fmax(p, std::fmax(std::fabs(L[i]), std::fabs(R[i]))); }
            quiet = p < .0005f ? quiet + n : 0; tail += n; if (tail >= mx || quiet > (long)(.3 * sr)) done = true; at += n; return n;
        }
        if (at >= 0 && loop && at + n > len + fold) n = (int)(len + fold - at); if (at < 0 && at + n > 0) n = (int)-at;
        e.host(true, (double)q / sr * bps); e.process(L, R, n);
        const bool pre = at < 0; at += n; if (loop && at >= len + fold) done = true; return pre ? 0 : n;
    }
    // Das Stück hinter dem Loop-Ende weich auf den Anfang legen: so klickt die Nahtstelle nicht
    static void blend(float* d, long len, int fold) { for (int i = 0; i < fold; ++i) { const float g = (float)i / (float)fold; d[i] = d[len + i] * (1 - g) + d[i] * g; } }
};
} // namespace dub
