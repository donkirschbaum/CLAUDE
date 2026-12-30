// Misst Klänge: je Zeile "Noten Halten Dauer n1..nN  Reglerwerte". Ausgabe: Fenster-RMS, Spitze, 36 Bandpegel, 8 Hüllkurvenwerte, Schwerpunkt
#include "../Source/Engine.h"
#include <cstdio>
#include <memory>
using namespace ob;
int main() {
    int nn; float hold, dur; while (std::scanf("%d %f %f", &nn, &hold, &dur) == 3) {
        int nt[8]; for (int i = 0; i < nn; ++i) if (std::scanf("%d", nt + i) != 1) return 1; auto e = std::make_unique<Engine>(); for (int i = 0; i < NTP; ++i) if (std::scanf("%f", &e->T[0].P[i]) != 1) return 1;
        e->G[g_hst] = 0; e->G[g_cmp] = 0; e->G[g_mdr] = 0; e->G[g_vol] = .767f; const int sr = 44100, N = (int) (dur * sr); e->prepare(sr); std::vector<float> L((size_t) N), R((size_t) N);
        for (int i = 0; i < nn; ++i) e->noteOn(0, nt[i], .8f); const int h = (int) (hold * sr); e->process(L.data(), R.data(), h); for (int i = 0; i < nn; ++i) e->noteOff(0, nt[i]); e->process(L.data() + h, R.data() + h, N - h);
        const int W = sr / 20; std::vector<double> w; double pk = 0, acc = 0; One hp; for (int i = 0; i < N; ++i) { const float m = .5f * (L[(size_t) i] + R[(size_t) i]); const float x = m - .7f * hp.lp(m, .012f); acc += x * x; pk = std::fmax(pk, std::fmax(std::fabs(L[(size_t) i]), std::fabs(R[(size_t) i]))); if (i % W == W - 1) { w.push_back(acc / W); acc = 0; } }
        double best = 0, b1 = 0; for (size_t i = 0; i < w.size(); ++i) { b1 = std::fmax(b1, w[i]); double s = 0; for (size_t j = i; j < i + 6 && j < w.size(); ++j) s += w[j] / 6; best = std::fmax(best, s); }
        std::printf("%.6f %.6f %.4f", std::sqrt(best), std::sqrt(b1), pk); double cn = 0, cd = 0;
        for (int b = 0; b < 12; ++b) { const float f = 45 * std::pow(2.f, b * .72f), g = std::tan(3.14159f * f / sr); Svf s; double q[3] {}; for (int i = 0; i < N; ++i) { float lp, bp, hh; s.tick(.5f * (L[(size_t) i] + R[(size_t) i]), g, .5f, lp, bp, hh); q[i < N / 12 ? 0 : i < N / 3 ? 1 : 2] += bp * bp; } const double n3[3] = { N / 12., N / 4., N * 2 / 3. }; for (int k = 0; k < 3; ++k) { std::printf(" %.2f", 10 * std::log10(q[k] / n3[k] + 1e-9)); if (k < 2) { cn += b * q[k] / n3[k]; cd += q[k] / n3[k]; } } }
        for (int k = 0; k < 8; ++k) { const size_t i = (size_t) (w.size() * k * k / 64); std::printf(" %.2f", 10 * std::log10(w[i] + 1e-9)); } std::printf(" %.3f\n", cn / (cd + 1e-12));
    }
}
