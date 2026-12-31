// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
#include <string>
using namespace sb; static Engine E; static float A[4096], B[4096], C[4096], D[4096], M[256]; static std::string T; static bool in = false;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr) { E.prepare(sr); }
X(params) float* params() { return E.p; }
X(count) int count() { return NumPar; }
X(set) void set(int i, float v) { E.set(i, v); }
X(patAt) uint8_t* patAt() { return E.pat.d; }
X(put) void put(int i, int v) { E.pat.put(i, v); }
X(play) void play(int on) { E.start(on != 0); }
X(host) void host(double q, float tempo) { E.host(q); if (tempo > 0) E.p[bpm] = lim(tempo, 20.f, 400.f); }
X(note) void note(int n, float v) { E.note(n, v); }
X(wheelTo) void wheelTo(float v) { E.wheel = v; }
X(bendTo) void bendTo(float v) { E.bend = v; }
X(kill) void kill() { E.kill(); }
X(outl) float* outl() { return A; }
X(outr) float* outr() { return B; }
X(inl) float* inl() { return C; }
X(inr) float* inr() { return D; }
X(useIn) void useIn(int on) { in = on != 0; }
X(run) void run(int n) { E.process(in ? C : nullptr, in ? D : nullptr, A, B, n); }
X(meters) float* meters() { E.meters(M); return M; }
X(waveform) float* waveform(int w, float c) { static float o[128]; for (int i = 0; i < 128; ++i) o[i] = E.w.read(w, c, 2, i / 128.f); return o; }
X(desc) const char* desc() { if (T.empty()) { for (const auto& p : table) T += std::string(p.id) + "\t" + p.sec + "\t" + p.name + "\t" + std::to_string(p.lo) + "\t" + std::to_string(p.hi) + "\t" + std::to_string(p.def) + "\t" + std::to_string((int)p.kind) + "\t" + p.opt + "\n"; T += "#"; for (auto* s : waveNames) T += std::string(s) + "|"; T += "#"; for (auto* s : typeNames) T += std::string(s) + "|"; } return T.c_str(); }
