// Rechnet Grooves: liest Globale, 16 x Regler, dann Schritte; schreibt Pegel je Spur und auf Wunsch eine WAV-Datei. Aufruf: kit [wav-Ordner]
#include "../Source/Engine.h"
#include <cstdio>
#include <memory>
#include <string>
using namespace ob;
int main(int c, char** v) {
    float sec; int id = 0; while (std::scanf("%f", &sec) == 1) {
        auto e = std::make_unique<Engine>(); for (float& g : e->G) if (std::scanf("%f", &g) != 1) return 1; for (auto& t : e->T) for (float& p : t.P) if (std::scanf("%f", &p) != 1) return 1;
        for (int p = 0; p < 2; ++p) for (auto& t : e->pat[p]) if (std::scanf("%f %f", &t.len, &t.spd) != 2) return 1; int n; if (std::scanf("%d", &n) != 1) return 1; while (n--) { int p, t, s; if (std::scanf("%d %d %d", &p, &t, &s) != 3) return 1; for (int i = 0; i < SF; ++i) if (std::scanf("%f", &e->pat[p][t].st[s][i]) != 1) return 1; }
        e->G[g_hst] = 0; e->G[g_play] = 1; const int sr = 44100; e->prepare(sr); std::vector<float> o; float L[256], R[256]; double sum = 0, mx = 0; double tr[NT] {}; int k = 0, lim = 0, mv = 0; for (int i = 0; i < sec * sr; i += 256, ++k) { e->process(L, R, 256); for (int j = 0; j < 256; ++j) { sum += L[j] * L[j] + R[j] * R[j]; mx = std::fmax(mx, std::fabs(L[j])); if (c > 1) { o.push_back(L[j]); o.push_back(R[j]); } } for (int t = 0; t < NT; ++t) tr[t] = std::fmax(tr[t], e->met[t]); if (std::fabs(L[10]) > .9) ++lim; mv = (int) std::fmax(mv, e->met[39]); }
        std::printf("%.5f %.4f %d %d", std::sqrt(sum / (2 * sec * sr)), mx, lim, mv); for (double t : tr) std::printf(" %.4f", t); std::printf("\n");
        if (c > 1) { const std::string f = std::string(v[1]) + "/k" + std::to_string(id) + ".raw"; FILE* w = std::fopen(f.c_str(), "wb"); std::fwrite(o.data(), 4, o.size(), w); std::fclose(w); } ++id;
    }
}
