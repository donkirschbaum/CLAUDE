// WebAssembly-Schnittstelle
#include <stddef.h>
extern "C" { void* memset (void* d, int c, size_t n) { unsigned char* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) c; return d; }
void* memcpy (void* d, const void* s, size_t n) { unsigned char* p = (unsigned char*) d; const unsigned char* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; } }
#include "gratwerk.h"
using namespace gw;
alignas (16) static Tables T; alignas (16) static unsigned char mem[sizeof (Engine)]; static float out[2][4096]; static uint8_t img[65536];
static Engine& E() { return *reinterpret_cast<Engine*> (mem); }
#define X extern "C" __attribute__ ((visibility ("default")))
X void gw_init (float sr) { auto& e = E(); for (auto& q : e.part) for (auto& v : q.v) for (auto& f : v.fr) f.f0 = -1; e.init (&T, sr); }
X void gw_reset() { E().reset(); }
X int gw_np() { return NP; } X int gw_ng() { return NG; }
X const void* gw_def (int g, int i, int f) { const ParamDef& d = g ? GLOBALS[i] : PARAMS[i]; return f == 0 ? d.id : f == 1 ? d.name : f == 2 ? d.group : f == 3 ? d.unit : d.opts; }
X float gw_num (int g, int i, int f) { const ParamDef& d = g ? GLOBALS[i] : PARAMS[i]; return f == 0 ? d.mn : f == 1 ? d.mx : f == 2 ? d.def : (float) d.curve; }
X void gw_set (int p, int i, float v) { E().setParam (p, i, v); } X void gw_glob (int i, float v) { E().setGlobal (i, v); }
X void gw_on (int c, int n, float v) { E().noteOn (c, n, v); } X void gw_off (int c, int n) { E().noteOff (c, n); }
X void gw_ctl (int c, int t, float v) { E().control (c, t, v); } X void gw_panic() { E().panic(); }
X float* gw_render (int n) { E().render (out[0], out[1], n > 4096 ? 4096 : n); return out[0]; } X float* gw_right() { return out[1]; }
X uint8_t* gw_img() { return img; } X void gw_user (int s) { T.setUser (s, img); }
X float* gw_terrain (int t) { return T.h[t]; } X float* gw_path (int p, int y) { return y ? T.py[p] : T.px[p]; }
X float* gw_snap (int p) { return E().part[p].snap[0]; } X float gw_level (int p) { return E().part[p].level; } X float gw_live (int p) { return E().part[p].snapOn; } X int gw_step (int p) { return E().part[p].curStep; }
