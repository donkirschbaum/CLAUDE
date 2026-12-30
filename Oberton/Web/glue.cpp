// Brücke vom Klangkern nach WebAssembly
#include "../Source/Engine.h"
#define X(n) extern "C" __attribute__((export_name(#n)))
using namespace ob; static Engine* e; static float L[128], R[128], S[SF];
X(init) void init(float sr) { if (!e) e = new Engine(); e->prepare(sr); }
X(gl) void gl(int i, float v) { if (i >= 0 && i < NGP) e->G[i] = v; }
X(tp) void tp(int t, int i, float v) { if (t >= 0 && t < NT && i >= 0 && i < NTP) e->T[t].P[i] = v; }
X(sbuf) float* sbuf() { return S; }
X(stp) void stp(int p, int t, int s) { if (p >= 0 && p < NPAT && t >= 0 && t < NT && s >= 0 && s < MAXSTEP) std::memcpy(e->pat[p][t].st[s], S, sizeof S); }
X(ptl) void ptl(int p, int t, float len, float spd) { if (p >= 0 && p < NPAT && t >= 0 && t < NT) { e->pat[p][t].len = len; e->pat[p][t].spd = spd; } }
X(wipe) void wipe() { for (auto& p : e->pat) for (auto& t : p) for (auto& s : t.st) Engine::blank(s); }
X(chn) void chn(int i, int v) { if (i >= 0 && i < NCHAIN && v >= 0 && v < NPAT) e->chain[i] = v; }
X(chl) void chl(int n) { e->nchain = n < 0 ? 0 : n > NCHAIN ? NCHAIN : n; }
X(note) void note(int t, int n, float v) { if (t >= 0 && t < NT) e->noteOn(t, n, v); }
X(alloff) void alloff() { e->allOff(); }
X(bnd) void bnd(float v) { e->bend(v); }
X(sel) void sel(int t) { e->sel = t; }
X(rec) void rec(int on) { e->recOn = on != 0; }
X(nrec) int nrec() { const int n = e->nrec; e->nrec = 0; return n; }
X(recp) Rec* recp() { return e->rec; }
X(run) void run() { e->process(L, R, 128); }
X(bl) float* bl() { return L; }
X(br) float* br() { return R; }
X(met) float* met() { return e->met; }
X(scp) float* scp() { return e->scope; }
