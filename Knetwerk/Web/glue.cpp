// Connects the engine to the browser
#include "../Source/Bridge.h"
using namespace kw;
static Engine& E() { static Engine* e = new Engine(); return *e; }
static Bridge* B = nullptr; static std::string cmd, res; static float in[2][2048], out[2][2048];
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init (float sr) { for (int i = 0; i < kLib; ++i) Library::get().make (i); E().prepare (sr); B = new Bridge (E()); B->preset (0); }
X(cmdbuf) char* cmdbuf (int n) { cmd.assign ((size_t) n, ' '); return &cmd[0]; }
X(run_cmd) int run_cmd() { res = B->exec (cmd); return (int) res.size(); }
X(status) int status() { res = B->status(); return (int) res.size(); }
X(result) const char* result() { return res.data(); }
X(inp) float* inp (int c) { return in[c]; }
X(outp) float* outp (int c) { return out[c]; }
X(process) void process (int n) { const float* i[2] = { in[0], in[1] }; E().process (i, out[0], out[1], nullptr, n); }
