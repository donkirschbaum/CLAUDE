// Brücke vom Klangkern nach WebAssembly
#include "../Source/Render.h"
#define X(n) extern "C" __attribute__((export_name(#n)))
static dub::Engine* e; static dub::Render* r; static float L[128], R[128]; 
X(init) void init(float sr) { e = new dub::Engine(); e->prepare(sr); }
X(par) void par(int i, float v) { if (i >= 0 && i < dub::NP) e->P[i] = v; }
X(stp) void stp(int s, int f, float v) { if (s >= 0 && s < dub::MAXSTEP && f >= 0 && f < dub::STEPF) e->step[s][f] = v; }
X(note) void note(int n, float v) { e->noteOn(n, v); }
X(alloff) void alloff() { e->allOff(); }
X(restart) void restart() { e->restart(); }
X(host) void host(int on, float q) { e->host(on != 0, q); }
X(run) void run() { e->process(L, R, 128); }
X(bl) float* bl() { return L; }
X(br) float* br() { return R; }
X(met) float* met() { return e->meter; }
X(lit) uint8_t* lit() { return e->lit; }
// Export: rechnet schneller als Echtzeit in einer eigenen Instanz
X(rinit) void rinit(float sr) { r = new dub::Render(); r->e.prepare(sr); r->sr = sr; e = &r->e; }
X(rbeg) void rbeg(int bars, float bpm, int loop, int trans) { r->begin(bars, bpm, loop != 0, trans); }
X(rnx) int rnx() { return r->next(L, R, 128); }
X(rfold) int rfold() { return r->fold; }
