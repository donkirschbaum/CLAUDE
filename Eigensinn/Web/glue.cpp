// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
#include <string>
using namespace es; static Engine E; static float A[4096], B[4096], M[8 + 128]; static std::string T;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr) { E.prepare(sr); }
X(params) float* params() { return E.p; }
X(count) int count() { return NumPar; }
X(set) void set(int i, float v) { E.set(i, v); }
X(play) void play(int on) { E.start(on != 0); }
X(host) void host(double q, float tempo) { E.host(q); if (tempo > 0) E.p[bpm] = lim(tempo, 20, 400); }
X(note) void note(int n, float v) { E.note(n, v); }
X(press) void press(float v) { E.press = v; }
X(bendTo) void bendTo(float v) { E.bendV = v; }
X(kill) void kill() { E.kill(); E.fa.clear(); E.fb.clear(); }
X(outl) float* outl() { return A; }
X(outr) float* outr() { return B; }
X(run) void run(int n) { E.process(A, B, n); }
X(meters) float* meters() { M[0] = E.peak; M[1] = E.cp; M[2] = E.cyc; M[3] = E.xl; M[4] = E.un; M[5] = E.v[0].ev; M[6] = (float)E.step; M[7] = E.run ? 1.f : 0.f; for (int i = 0; i < 128; ++i) M[8 + i] = E.scope[(E.scopeW + 128 + i) & 255]; return M; }
X(desc) const char* desc() { if (T.empty()) for (int i = 0; i < matrix; ++i) { const auto& p = table[i]; T += std::string(p.id) + "\t" + p.sec + "\t" + p.name + "\t" + std::to_string(p.lo) + "\t" + std::to_string(p.hi) + "\t" + std::to_string(p.def) + "\t" + std::to_string((int)p.kind) + "\t" + p.opt + "\n"; } return T.c_str(); }
