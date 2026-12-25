// VIERKLANG im Browser: dünne C-Schnittstelle um die Plugin-Engine.
// Ein Klang ist ein flaches Float-Feld: Parameter | on[16] | note[128] | vel[128] | gate[128] | lane[4] | smooth[4] | lval[64]
#include "../Source/Bounce.h"
#include "../Source/Random.h"
#include <emscripten.h>
using namespace vk;
static Engine* E; static float F[NUM_PARAMS + 16 + 3 * 128 + 8 + 64], L[512], R[512]; static uint8_t in[4096]; static char txt[64]; static std::string js;
static void toFlat(const Patch& p) {
    float* f = F; for (float v : p.p) *f++ = v; for (auto& v : p.seq.on) *f++ = (float)v;
    for (auto& a : p.seq.note) for (auto& v : a) *f++ = (float)v; for (auto& a : p.seq.vel) for (auto& v : a) *f++ = (float)v; for (auto& a : p.seq.gate) for (auto& v : a) *f++ = (float)v;
    for (auto& v : p.seq.lane) *f++ = (float)v; for (auto& v : p.seq.laneSmooth) *f++ = (float)v; for (auto& a : p.seq.lval) for (auto& v : a) *f++ = v;
    std::snprintf(txt, sizeof txt, "%s", p.name.c_str());
}
extern "C" {
EMSCRIPTEN_KEEPALIVE void vk_init(float sr) { if (!E) E = new Engine(); E->prepare(sr); }
EMSCRIPTEN_KEEPALIVE float* vk_flat() { return F; }
EMSCRIPTEN_KEEPALIVE int vk_size() { return (int)(sizeof F / sizeof *F); }
EMSCRIPTEN_KEEPALIVE float* vk_l() { return L; }
EMSCRIPTEN_KEEPALIVE float* vk_r() { return R; }
EMSCRIPTEN_KEEPALIVE uint8_t* vk_in() { return in; }
EMSCRIPTEN_KEEPALIVE const char* vk_text() { return txt; }
EMSCRIPTEN_KEEPALIVE void vk_factory(int i) { toFlat(factory(i)); }
EMSCRIPTEN_KEEPALIVE void vk_pattern(int i) { Patch p; applyPattern(p, pattern(i)); toFlat(p); }
static Bouncer* B;
EMSCRIPTEN_KEEPALIVE int vk_bounce(float sr, float bpm, int runs, int loop) { Patch p; const Engine* k = E; (void)k; if (!B) B = new Bouncer(); for (int i = 0; i < NUM_PARAMS; ++i) p.p[i] = E->p[i]; p.seq = E->seq; B->begin(p, sr, bpm, runs, loop != 0); return (int)B->total(); }
EMSCRIPTEN_KEEPALIVE void vk_bounceRun(int n) { B->render(L, R, n); }
static char ptxt[64];
EMSCRIPTEN_KEEPALIVE const char* vk_pat() { return ptxt; }
EMSCRIPTEN_KEEPALIVE void vk_random(int m, int seed) {                // liest und schreibt das flache Feld
    Patch p; const float* f = F; for (float& v : p.p) v = *f++; Seq& q = p.seq; for (auto& v : q.on) v = (uint8_t)*f++;
    for (auto& a : q.note) for (auto& v : a) v = (uint8_t)*f++; for (auto& a : q.vel) for (auto& v : a) v = (uint8_t)*f++; for (auto& a : q.gate) for (auto& v : a) v = (uint8_t)*f++;
    for (auto& v : q.lane) v = (int)*f++; for (auto& v : q.laneSmooth) v = (uint8_t)*f++; for (auto& a : q.lval) for (auto& v : a) v = *f++;
    randomize(p, m, (uint32_t)seed); toFlat(p); std::snprintf(ptxt, sizeof ptxt, "%s", p.pat.c_str());
}
EMSCRIPTEN_KEEPALIVE void vk_restart() { E->restart = true; }
EMSCRIPTEN_KEEPALIVE void vk_neutral() { toFlat(Patch()); }
EMSCRIPTEN_KEEPALIVE int vk_import(int n) { Patch p; if (!importXd(in, (size_t)n, p)) return 0; toFlat(p); return 1; }
EMSCRIPTEN_KEEPALIVE void vk_apply() {
    const float* f = F; for (float& v : E->p) v = *f++; Seq& q = E->seq; for (auto& v : q.on) v = (uint8_t)*f++;
    for (auto& a : q.note) for (auto& v : a) v = (uint8_t)*f++; for (auto& a : q.vel) for (auto& v : a) v = (uint8_t)*f++; for (auto& a : q.gate) for (auto& v : a) v = (uint8_t)*f++;
    for (auto& v : q.lane) v = (int)*f++; for (auto& v : q.laneSmooth) v = (uint8_t)*f++; for (auto& a : q.lval) for (auto& v : a) v = *f++;
}
EMSCRIPTEN_KEEPALIVE void vk_param(int i, float v) { if (i >= 0 && i < NUM_PARAMS) E->p[i] = v; }
EMSCRIPTEN_KEEPALIVE void vk_on(int n, float v) { E->noteOn(n, v); }
EMSCRIPTEN_KEEPALIVE void vk_off(int n) { E->noteOff(n); }
EMSCRIPTEN_KEEPALIVE void vk_ctl(int k, float v) { if (k == 0) E->setBend(v); else if (k == 1) E->setWheel(v); else if (k == 2) E->setSustain(v > 0.5f); else E->allOff(); }
EMSCRIPTEN_KEEPALIVE void vk_run(int n) { E->process(L, R, n, Transport()); }
EMSCRIPTEN_KEEPALIVE void* vk_scope() { return E->scope; }
EMSCRIPTEN_KEEPALIVE int vk_pos() { return E->scopePos.load(); }
EMSCRIPTEN_KEEPALIVE int vk_step() { return E->uiStep.load(); }
EMSCRIPTEN_KEEPALIVE const char* vk_json() {                       // Parametertabelle, Presetnamen, Gruppen, Akkord- und Arp-Namen
    auto s = [](const char* t) { return "\"" + std::string(t ? t : "") + "\""; }; js = "{\"defs\":[";
    for (int i = 0; i < NUM_PARAMS; ++i) { const Def& d = defs()[i]; js += std::string(i ? "," : "") + "[" + s(d.id) + "," + s(d.name) + "," + std::to_string(d.kind) + "," + std::to_string(d.lo) + "," + std::to_string(d.hi) + "," + std::to_string(d.def) + "," + s(d.choices) + "]"; }
    js += "],\"bank\":["; for (int i = 0; i < NBANK; ++i) { const std::string b = bankText(i); js += (i ? "," : "") + s(b.substr(0, b.find(';')).c_str()); }
    js += "],\"groups\":["; for (int g = 0; g < NGROUPS; ++g) js += std::string(g ? "," : "") + "[" + std::to_string(catFirst(g)) + "," + std::to_string(catCount(g)) + "]"; js += "],\"ftset\":["; for (int i = 0; i < NBANK; ++i) js += std::string(i ? "," : "") + (factory(i).hasFType ? "1" : "0"); js += "],\"cats\":["; for (int i = 0; i < NGROUPS; ++i) js += (i ? "," : "") + s(kCats[i]); js += "],\"chords\":["; for (int i = 0; i < 14; ++i) js += (i ? "," : "") + s(kChordNames[i]); js += "],\"arps\":["; for (int i = 0; i < 13; ++i) js += (i ? "," : "") + s(kArpNames[i]); js += "],\"pats\":["; for (int i = 0; i < NPAT; ++i) js += (i ? "," : "") + s(pattern(i).name.c_str());
    js += "],\"pcats\":["; for (int i = 0; i < 10; ++i) js += (i ? "," : "") + s(kPatCats[i]);
    js += "],\"tool\":["; for (int i = 0; i < TOOLCHORDS; ++i) { js += std::string(i ? "," : "") + "[" + s(kTool[i].name) + "," + s(kTool[i].suffix); for (int k = 0; k < kTool[i].n; ++k) js += "," + std::to_string(kTool[i].iv[k]); js += "]"; } js += "],\"scales\":["; for (int i = 0; i < SCALES; ++i) { js += i ? ",[" : "["; for (int k = 0; k < kScales[i].n; ++k) js += (k ? "," : "") + std::to_string(kScales[i].v[k]); js += "]"; }
    js += "],\"rnd\":["; for (int i = 0; i < 28; ++i) js += (i ? "," : "") + s(rndName(i)); js += "]}"; return js.c_str();
}
}
