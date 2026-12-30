// Verbindung zwischen Klangkern und Browser. Dieselbe Datei laeuft im AudioWorklet (Klang) und auf der Seite (Presets, Samples).
#include "../Source/Sets.h"
extern "C" { void* __cxa_allocate_exception (size_t) noexcept { __builtin_trap(); } void __cxa_throw (void*, void*, void (*) (void*)) { __builtin_trap(); } }
using namespace sw; static Project PR; static Engine* E; static float A[2048], B[2048], M[128]; static std::vector<uint8_t> blob; static Smp* made; static Smp* in; static int inId;
#define X(n) extern "C" __attribute__ ((export_name (#n)))
X(init) void init (float sr) { E = new Engine (&PR); E->prepare (sr); }
X(outl) float* outl() { return A; }
X(outr) float* outr() { return B; }
X(run) void run (int n) { E->process (A, B, n); }
X(set) void set (int i, float v) { if (i >= 0 && i < NP) PR.p[i] = v; }
X(sub) void sub (int t, int s, int k, float v) { PR.sp[t & 7][s & 7][k % NSP] = v; }
X(lane) void lane (int a, int l, int len, int rate, int dir) { auto& q = PR.lane[a & 7][l % NLANE]; q.len = (uint16_t) std::max (1, std::min (len, NSTEP)); q.rate = (uint8_t) (rate & 7); q.dir = (uint8_t) (dir & 3); }
X(steps) uint8_t* steps (int a, int l) { return (uint8_t*) PR.st[a & 7][l % NLANE]; }
X(fixs) void fixs (int a, int l, int i) { Project::fix (PR.st[a & 7][l % NLANE][i & 255]); }
X(plen) void plen (int a, int n) { PR.plen[a & 7] = (uint16_t) std::max (1, std::min (n, NSTEP)); }
X(song) uint8_t* song() { return PR.song; }
X(buf) uint8_t* buf (int n) { blob.resize ((size_t) n); return blob.data(); }
X(load) int load (int n) { return PR.load (blob.data(), n); }
X(save) int save() { blob.resize ((size_t) PR.size()); PR.save (blob.data()); return (int) blob.size(); }
X(bptr) uint8_t* bptr() { return blob.data(); }
X(gen) int gen (int kind, int id, int t) { if (kind == 0) makeSet (PR, id); else applySound (PR, t, id); return save(); }
X(ctl) void ctl (int r, int rec, int fill, int want, int sel) { if (r && ! E->run) E->restart = true; if (! r && E->run) E->allOff(); E->run = r != 0; E->rec = rec != 0; E->fill = fill != 0; E->want = want & 7; E->sel = sel & 7; }
X(note) void note (int t, int n, float v) { if (v > 0) E->noteOn (t & 7, n & 127, v); else E->noteOff (t & 7, n & 127); }
X(bend) void bend (float v) { E->bend = v; }
X(wheel) void wheel (float v) { E->wheel = v; }
X(panic) void panic() { E->run = false; E->panic(); E->fxClear(); }
X(mk) int mk (int id) { delete made; made = makeSample (id); return made ? made->nz : 0; }
X(zd) float* zd (int i) { return made->z[(size_t) i].d.data(); }
X(zi) int zi (int i, int k) { auto& z = made->z[(size_t) i]; switch (k) { case 0: return z.ch; case 1: return (int) z.sr; case 2: return z.root; case 3: return z.ls; case 4: return z.le; default: return (int) z.d.size(); } }
X(sb) void sb (int id) { in = new Smp(); inId = id; }
X(sz) float* sz (int ch, float sr, int root, int ls, int le, int n) { Zone z; z.ch = ch; z.sr = sr; z.root = root; z.ls = ls; z.le = le; z.d.resize ((size_t) n); in->z.push_back (std::move (z)); in->nz = (int) in->z.size(); return in->z.back().d.data(); }
X(se) void se() { if (inId >= NFMAX && inId < NFMAX + NUSER) { E->panic(); delete E->pool[inId].exchange (nullptr); } E->install (inId, in); in = nullptr; }
X(rec) int* rec() { static int q[5]; if (E->rr == E->rw) return nullptr; const auto& r = E->ring[E->rr & 63]; q[0] = r.lane; q[1] = r.step; q[2] = r.note; q[3] = r.vel; q[4] = r.len; ++E->rr; return q; }
X(meters) float* meters() { for (int i = 0; i < 16; ++i) M[i] = E->t[i].meter; M[16] = (float) (E->pos - E->patStart); M[17] = (float) E->pat; M[18] = E->run; M[19] = (float) E->songRow; M[20] = E->cx.bpm; for (int i = 0; i < NLANE; ++i) M[24 + i] = (float) E->stepNow[i]; return M; }
