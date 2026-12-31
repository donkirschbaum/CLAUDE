// Bridge between engine and browser
#include "../Source/Engine.h"
using namespace r1; static Engine E; static Render* Q = nullptr; static float A[4096], B[4096], M[64], T[NT * NTP]; static std::string D; static std::vector<float> F; static std::vector<uint8_t> MF; static Smp S[NT][2], X[NT]; static int Sw[NT];
#define X_(n) extern "C" __attribute__((export_name(#n)))
X_(init) void init (float sr) { E.prepare (sr); }
X_(params) float* params() { return E.p; }
X_(mem) uint8_t* memory() { return E.mem; }
X_(memsize) int memsize() { return MemSize; }
X_(target) float* target() { return T; }
X_(settarget) void settarget (int on) { E.setTarget (on ? T : nullptr); }
X_(play) void play (int on) { E.start (on != 0); }
X_(host) void host (double q) { E.host (q); }
X_(trig) void trig (int t, float v, float semi) { E.trig (t, v, semi); }
X_(panic) void panic() { E.panic(); }
X_(relocate) void relocate() { if (! E.playing) E.cur = (int) E.p[pattern]; }
X_(outl) float* outl() { return A; }
X_(outr) float* outr() { return B; }
X_(run) void run (int n) { E.process (A, B, n); }
X_(meters) float* meters_() { meters (E, M); return M; }
// samples: alloc returns the buffer to fill, commit swaps it in
X_(alloc) float* alloc (int t, int n, int ch) { auto& s = S[t][Sw[t] ^ 1]; s.l.assign ((size_t) n, 0); s.r.assign (ch > 1 ? (size_t) n : 0, 0); return s.l.data(); }
X_(allocr) float* allocr (int t) { return S[t][Sw[t] ^ 1].r.data(); }
X_(commit) void commit (int t, float sr) { Sw[t] ^= 1; auto& s = S[t][Sw[t]]; s.sr = sr; E.t[t].sOn = false; E.smp[t] = s.l.empty() ? nullptr : &s; }
X_(fac) float* fac (int i) { F = renderFactory (i); return F.data(); }
X_(facn) int facn() { return (int) F.size(); }
// offline render with the current state of this instance
X_(rbegin) void rbegin (float sr, int bars, int only, int loop, int fx) { delete Q; Q = new Render(); for (int i = 0; i < NT; ++i) Q->e.smp[i] = E.smp[i].load(); Q->begin (E.p, E.hasTarget ? E.target : nullptr, E.mem, sr, bars, only, loop != 0, fx != 0); }
X_(rstep) int rstep (int blocks) { return Q && Q->step (blocks); }
X_(rprog) float rprog() { return Q ? (float) ((double) Q->done / (double) (Q->len + Q->tail)) : 0; }
X_(rlen) int rlen() { return Q ? (int) Q->l.size() : 0; }
X_(rl) float* rl() { return Q->l.data(); }
X_(rr) float* rr() { return Q->r.data(); }
X_(rmidi) uint8_t* rmidi (int only) { MF = midiFile (Q->ev, E.p[bpm], only); return MF.data(); }
X_(rmidin) int rmidin() { return (int) MF.size(); }
X_(rfree) void rfree() { delete Q; Q = nullptr; }
X_(desc) const char* desc()
{
    if (D.empty()) { auto n = [] (float v) { return std::to_string (v); }; auto add = [&] (const Par& p, float def) { D += std::string (p.id) + "\t" + p.sec + "\t" + p.name + "\t" + n (p.lo) + "\t" + n (p.hi) + "\t" + n (def) + "\t" + std::to_string ((int) p.kind) + "\t" + p.opt + "\n"; };
        for (int i = 0; i < NTP; ++i) add (tpar[i], tpar[i].def); D += "#\n"; for (int i = NT * NTP; i < NumPar; ++i) add (par (i), par (i).def); D += "#\n"; for (auto& f : factory) D += std::string (f.cat) + "\t" + f.name + "\n"; D += "#\n"; for (int i = 0; i < NT * NTP; ++i) D += n (defVal (i)) + " "; }
    return D.c_str();
}
