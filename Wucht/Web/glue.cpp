// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
using namespace wucht;
static Engine E; static Render R; static float B[6][2048];
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr) { E.prepare(sr); }
X(params) float* params() { return E.P; }
X(pattern) float* pattern(int s) { return E.pat[s]; }
X(out) float* out(int c) { return B[c]; }
X(meters) float* meters() { return E.meter; }
X(play) void play(int on) { E.setPlay(on != 0); }
X(host) void host(int on, double ppq) { E.host(on != 0, ppq); }
X(trig) void trig(int bass, float note, float vel) { if (bass) { if (vel > 0) E.noteOn(note, vel); else E.noteOff(); } else E.trigKick(vel); }
X(run) void run(int n) { float* o[6]; for (int i = 0; i < 6; ++i) o[i] = B[i]; E.process(o, n); }
X(rbegin) int rbegin(float sr, float beats, int loop) { std::memcpy(R.e.P, E.P, sizeof E.P); std::memcpy(R.e.pat, E.pat, sizeof E.pat); R.e.prepare(sr); R.begin(beats, E.P[pbpm], loop != 0); return (int) R.len; }
X(rnext) int rnext() { return R.next(); }
X(rbuf) float* rbuf(int c) { return R.buf[c]; }
X(rfold) int rfold() { return R.fold; }
