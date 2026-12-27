#include <cmath>
#include "Engine.h"
#include <cstdio>
#include <cstdlib>
static ks::Engine e;
#define CHECK(c) do { if (!(c)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #c); return 1; } } while (0)
static float run(int blocks) { float L[128], R[128], pk = 0; for (int b = 0; b < blocks; ++b) { e.process(L, R, nullptr, 128);
  for (int i = 0; i < 128; ++i) { if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { printf("NaN\n"); exit(1); } pk = fmaxf(pk, fmaxf(fabsf(L[i]), fabsf(R[i]))); } } return pk; }
int main() {
  e.prepare(48000);
  CHECK(run(10) < 1e-6f);
  for (int i = 0; i < 16; ++i) { e.sample[4][i] = .5f; } e.slen[4] = 16;
  for (int type = 0; type < 16; ++type) for (int m = 0; m < 4; ++m) {
    e.reset(); e.T(4, ks::T_type) = type; e.T(4, ks::T_mode) = m;
    if (type == 15) for (int i = 0; i < 24000; ++i) { e.sample[4][i] = sinf(i * .05f); e.slen[4] = 24000; }
    e.trigger(4, 1); const float pk = run(60); if (!(pk > .01f)) { printf("stumm: Typ %d Variante %d (%f)\n", type, m, pk); return 1; } }
  e.prepare(48000); e.step(0, 0, 0)[ks::S_on] = 1; e.start(); CHECK(run(20) > .05f); CHECK(e.curStep[0] == 0);
  // Zufallswerte dürfen den Kern nie sprengen
  ks::Rng r;
  for (int n = 0; n < 300; ++n) {
    for (int i = 0; i < ks::NP; ++i) { const auto& in = i < ks::NG ? ks::GINFO[i] : ks::TINFO[(i - ks::NG) % ks::NT]; float x = in.lo + (in.hi - in.lo) * r.uni(); e.P[i] = in.isInt ? floorf(x + .5f) : x; }
    for (int i = 0; i < ks::NSTEPS; ++i) { const int f = i % ks::NSF; e.steps[i] = f == ks::S_micro ? r.bi() : f == ks::S_ratch ? 1 + (int) (r.uni() * 4) : f == ks::S_cond ? (int) (r.uni() * 7) : f == ks::S_on ? (r.uni() < .4f) : r.uni(); }
    e.start(r.uni() * 100); CHECK(run(100) <= 1.0f); }
  printf("Engine-Test OK\n"); return 0;
}
