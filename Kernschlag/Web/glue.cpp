// Brücke vom Klangkern nach WebAssembly
#include "../Source/Engine.h"
#define X(n) extern "C" __attribute__((export_name(#n)))
static ks::Engine* e; static float L[128], R[128], info[ks::NTRK * 2 + 2];
X(init) void init(float sr) { e = new ks::Engine(); e->prepare(sr); }
X(par) float* par() { return e->P; }
X(bsc) float* bsc() { return e->B; }
X(stp) float* stp() { return e->steps; }
X(smp) float* smp(int t) { return e->sample[t]; }
X(smpset) void smpset(int t, int n, float rate) { e->slen[t] = n; e->srate[t] = rate; }
X(trig) void trig(int t, float v) { e->trigger(t, v); }
X(start) void start() { e->start(0); }
X(stop) void stop() { e->stop(); }
X(run) void run() { e->process(L, R, nullptr, 128); }
X(bl) float* bl() { return L; }
X(br) float* br() { return R; }
X(inf) float* inf() { for (int t = 0; t < ks::NTRK; ++t) { info[t] = (float) e->curStep[t]; info[8 + t] = e->meter[t]; } info[16] = (float) e->curPat; info[17] = e->playing; return info; }
