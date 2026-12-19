// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
using namespace tiefgang;
static Engine E; static Render R; static float B[2][2048]; static uint8_t M[2048];
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr) { E.prepare(sr); }
X(params) float* params() { return E.P; }
X(pattern) float* pattern(int s) { return E.pat[s]; }
X(out) float* out(int c) { return B[c]; }
X(meters) float* meters() { return E.meter; }
X(play) void play(int on) { E.setPlay(on != 0); }
X(key) void key(int n, float v) { if (v > 0) E.keyOn(n, v); else E.keyOff(n); }
X(run) void run(int n) { E.process(B[0], B[1], n); }
X(gen) void gen(int take, int seed, int lock) { generate(E.pat[take], E.P, (uint32_t) seed, lock); }
X(midi) int midi(int take) { return midiFile(E.P, E.pat[take], M); }
X(midibuf) uint8_t* midibuf() { return M; }
X(rbegin) int rbegin(float sr) { std::memcpy(R.e.P, E.P, sizeof E.P); std::memcpy(R.e.pat, E.pat, sizeof E.pat); R.begin(sr); return (int) R.len; }
X(rnext) int rnext() { return R.next(); }
X(rbuf) float* rbuf(int c) { return R.b[c]; }
