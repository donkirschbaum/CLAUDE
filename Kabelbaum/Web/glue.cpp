// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
using namespace kb; static Engine E; static float A[4096], B[4096], M[2 + MaxMods * 5]; static std::string T;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr) { E.prepare(sr); }
X(text) char* text(int n) { T.assign((size_t)n, ' '); return &T[0]; }
X(load) int load(int keep) { return E.load(T, keep != 0); }
X(set) void set(int m, int p, float v) { E.set(m, p, v); }
X(bpm) void bpm(float v) { E.c.bpm = v; E.tempo = v; }
X(transport) void transport(int run) { E.transport(run != 0, 0, false); }
X(note) void note(int n, float v) { E.note(n, v); }
X(outl) float* outl() { return A; }
X(outr) float* outr() { return B; }
X(run) void run(int n) { E.process(A, B, n); }
X(meters) float* meters() { int k = 1; M[k++] = E.peak; for (auto& m : E.live) { M[k++] = (float)m->id; for (float v : m->view) M[k++] = v; } M[0] = (float)k; return M; }
