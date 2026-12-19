// Brücke vom Klangkern nach WebAssembly
#include "../Source/Engine.h"
#define X(n) extern "C" __attribute__((export_name(#n)))
static sw::Engine* e; static float L[128], R[128], M[48 * 3];
X(init) void init(float sr) { e = new sw::Engine(); e->prepare(sr); }
X(par) void par(int i, float v) { if (i >= 0 && i < sw::NP) e->P[i] = v; }
X(note) void note(int n, float v) { e->noteOn(n, v); }
X(bend) void bend(float v) { e->bend = v; }
X(wheel) void wheel(float v) { e->wheel = v; }
X(pedal) void pedal(int b) { e->sustain(b != 0); }
X(alloff) void alloff() { e->allOff(); }
X(again) void again(float sr) { e->panic(); e->prepare(sr); }
X(run) void run() { e->process(L, R, 128); }
X(bl) float* bl() { return L; }
X(br) float* br() { return R; }
X(met) float* met() { return e->meter; }
// Für die Anzeige: Kennzahlen der ersten Formen und die Besselfunktion des Fells
X(info) float* info(int type, float shape) { sw::Mode m[sw::MAXM]; sw::modes(type, shape, 16, m); for (int k = 0; k < 16; ++k) { M[k * 3] = m[k].ratio; M[k * 3 + 1] = m[k].a; M[k * 3 + 2] = m[k].b; } return M; }
X(drumz) float drumz(int k) { return sw::tables().drum[(size_t) k].ratio; }
X(bess) float bess(int m, float x) { return (float) sw::bessel(m, x); }
X(form) float form(int type, int k, float x) { sw::Mode m { 1, M[k * 3 + 1], M[k * 3 + 2] }; return sw::shapeAt(type, m, x); }
