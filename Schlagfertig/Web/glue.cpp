// Verbindung zwischen Klangkern und Browser
#include "../Source/Trims.h"
using namespace sf;
static Engine& E() { static Engine* e = new Engine(); return *e; }
static Bridge* B = nullptr; static std::string cmd, res; static float in[2][2048], out[2][2048], st[4][2][2048]; static bool stems = false;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init (float sr) { E().prepare (sr); B = new Bridge (E()); }
X(cmdbuf) char* cmdbuf (int n) { cmd.assign ((size_t) n, ' '); return &cmd[0]; }
X(run_cmd) int run_cmd() { res = B->exec (cmd); return (int) res.size(); }
X(status) int status() { res = B->status(); return (int) res.size(); }
X(result) const char* result() { return res.data(); }
X(inp) float* inp (int c) { return in[c]; }
X(outp) float* outp (int c) { return out[c]; }
X(stem) float* stem (int t, int c) { return st[t][c]; }
X(use_stems) void use_stems (int on) { stems = on != 0; }
X(process) void process (int n) { const float* i[2] = { in[0], in[1] }; float* p[4][2]; for (int t = 0; t < 4; ++t) for (int c = 0; c < 2; ++c) p[t][c] = st[t][c]; E().process (i, out[0], out[1], stems ? p : nullptr, n); }
// Austausch fertig berechneter Werkssounds zwischen Worker und Audio-Kern
static std::vector<char> gone; static Sample* cur = nullptr; static SamplePtr inj;
X(fresh) int fresh() { auto& L = Library::get(); gone.resize (L.cache.size()); for (size_t i = 0; i < gone.size(); ++i) if (L.cache[i] && ! gone[i]) { gone[i] = 1; cur = L.cache[i].get(); return (int) i; } return -1; }
X(fr_n) int fr_n() { return cur->frames; }
X(fr_c) int fr_c() { return cur->r.empty() ? 1 : 2; }
X(fr_bpm) double fr_bpm() { return cur->bpm; }
X(fr_p) const float* fr_p (int c) { return c ? cur->r.data() : cur->l.data(); }
X(inject) float* inject (int i, int n, int c, double bpm) { auto& L = Library::get(); if (i < 0 || i >= (int) L.cache.size() || L.cache[(size_t) i] || n < 8) return nullptr; inj = std::make_shared<Sample>(); inj->name = L.defs[(size_t) i].name; inj->cat = Library::catName (L.defs[(size_t) i].cat); inj->factory = i; inj->frames = n; inj->bpm = bpm; inj->l.resize ((size_t) n); if (c > 1) inj->r.resize ((size_t) n); inj->gridSlices (16); L.cache[(size_t) i] = inj; return inj->l.data(); }
X(inj_r) float* inj_r() { return inj->r.data(); }
