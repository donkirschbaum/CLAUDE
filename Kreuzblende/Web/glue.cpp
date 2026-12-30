// Verbindung zwischen Klangkern und Browser
#include "../Source/Trims.h"
using namespace kb;
static Engine& E() { static Engine* e = new Engine(); return *e; }
static Bridge* B = nullptr; static std::string cmd, res; static float in[2][2048], out[2][2048], st[8][2][2048]; static bool stems = false;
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
X(process) void process (int n) { const float* i[2] = { in[0], in[1] }; float* p[8][2]; for (int t = 0; t < 8; ++t) for (int c = 0; c < 2; ++c) p[t][c] = st[t][c]; E().process (i, out[0], out[1], stems ? p : nullptr, n); }
