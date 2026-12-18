// Brücke vom Klangkern nach WebAssembly
#include "../Source/Engine.h"
#define X(n) extern "C" __attribute__((export_name(#n)))
static dub::Engine* e; static float L[128], R[128]; 
X(init) void init(float sr) { e = new dub::Engine(); e->prepare(sr); }
X(par) void par(int i, float v) { if (i >= 0 && i < dub::NP) e->P[i] = v; }
X(stp) void stp(int s, int f, float v) { if (s >= 0 && s < 32 && f >= 0 && f < 8) e->step[s][f] = v; }
X(note) void note(int n, float v) { e->noteOn(n, v); }
X(alloff) void alloff() { e->allOff(); }
X(restart) void restart() { e->restart(); }
X(run) void run() { e->process(L, R, 128); }
X(bl) float* bl() { return L; }
X(br) float* br() { return R; }
X(met) float* met() { return e->meter; }
X(lit) uint8_t* lit() { return e->lit; }
