// Verbindung zwischen Klangkern und Browser
#include "../Source/Engine.h"
using namespace glut;
static Engine E; static float B[2][2048]; static std::string META;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr) { E.prepare(sr); }
X(params) float* params() { return E.st.P; }
X(steps) float* steps() { return E.st.S; }
X(out) float* out(int c) { return B[c]; }
X(cmd) void cmd(int op, int i, int j, int k, float v, unsigned seed) { command(E.st, op, i, j, k, v, seed); }
X(play) void play(int on) { E.setPlay(on != 0); }
X(trig) void trig(int t, float vel, int note) { E.trigger(t, vel, note, .25f); }
X(sample) float* sample(int t, int n, float rate) { if (t < 0 || t >= NPART) return nullptr; E.smp[t].d.assign((size_t) std::max(0, std::min(SMAX, n)), 0.f); E.smp[t].rate = rate; return E.smp[t].d.data(); }
X(run) void run(int n) { E.process(B[0], B[1], n); }
X(step) int step() { return E.curStep; }
X(level) float level() { return E.level; }
X(meta) const char* meta_() { META = metaJson(); return META.c_str(); }
