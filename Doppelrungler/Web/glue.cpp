// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
#include <string>
using namespace dr; static Engine E; static float A[4096], B[4096], M[8 + 128]; static std::string T;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr) { E.prepare(sr); }
X(set) void set(int i, float v) { E.set(i, v); }
X(patch) void patch(int i, unsigned m) { E.patch(i, m); }
X(note) void note(int n, float v) { E.note(n, v); }
X(outl) float* outl() { return A; }
X(outr) float* outr() { return B; }
X(run) void run(int n) { E.process(A, B, n); }
X(meters) float* meters() { M[0] = E.peak; for (int k = 0; k < 2; ++k) { M[1 + k] = (float)E.u[k].reg; M[3 + k * 2] = E.u[k].out[TRI1]; M[4 + k * 2] = E.u[k].out[TRI2]; } M[7] = 0; for (int i = 0; i < 128; ++i) M[8 + i] = E.scope[(E.scopeW + 128 + i) & 255]; return M; }
X(desc) const char* desc() { if (T.empty()) for (const auto& p : table) T += std::string(p.id) + "\t" + p.name + "\t" + std::to_string(p.lo) + "\t" + std::to_string(p.hi) + "\t" + std::to_string(p.def) + "\t" + std::to_string((int)p.kind) + "\t" + p.opt + "\n"; return T.c_str(); }
