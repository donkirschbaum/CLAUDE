/* Sammelsurium engine: hosts Rack-compatible modules without a window. GPL-3.0-or-later. */
#include <common.hpp>
#include <context.hpp>
#include <settings.hpp>
#include <random.hpp>
#include <logger.hpp>
#include <system.hpp>
#include <asset.hpp>
#include <history.hpp>
#include <patch.hpp>
#include <engine/Engine.hpp>
#include <engine/Module.hpp>
#include <engine/Cable.hpp>
#include <plugin/Plugin.hpp>
#include <plugin/Model.hpp>
#include <plugin.hpp>
#include <window/Window.hpp>
#include <app/ModuleWidget.hpp>
#include <widget/event.hpp>
#include <engine/TerminalModule.hpp>
#include <unordered_map>
#include <mutex>
#include "sam.h"
#include "shared.hpp"
using namespace rack;
namespace rack { namespace plugin { void initStaticPlugins(); }
namespace window { struct WindowKeep; } namespace asset { extern std::string root; } }
static bool ready = false;
struct Host {
  Context ctx; std::unordered_map<int, engine::Module*> mods; std::unordered_map<int, engine::Cable*> cables;
  struct Tempo { int p; double base, mul, off; }; std::unordered_map<int, Tempo> tempo; // modules whose own clock follows the transport
  SamShared st; std::string tmp; float buf[SAM_CH * 128] = {}; float* ptr[SAM_CH];
};
static inline void seat() { static thread_local bool r = false; if (!r) { random::init(); r = true; } }
#define H Host* h = (Host*) vp; contextSet(&h->ctx); sam_cur = &h->st; seat();
thread_local SamShared* sam_cur = nullptr;
static void follow(Host* h) { for (auto& t : h->tempo) { auto it = h->mods.find(t.first); if (it == h->mods.end()) continue; auto* m = it->second; const auto& q = t.second; if (q.p >= (int) m->params.size()) continue;
  double v = (h->st.bpm - q.off) / q.mul; if (q.base > 0) v = std::log(v) / std::log(q.base); if (auto* pq = m->paramQuantities[q.p]) v = std::min((double) pq->maxValue, std::max((double) pq->minValue, v)); if (std::isfinite(v) && m->params[q.p].getValue() != (float) v) m->params[q.p].setValue((float) v); } }
extern "C" {
void sam_root(const char* r) { asset::root = r; }
void* sam_create(float sr) {
  Host* h = new Host; contextSet(&h->ctx); sam_cur = &h->st;
  static std::mutex once; std::lock_guard<std::mutex> g(once);
  if (!ready) { settings::devMode = false; settings::cpuMeter = false; settings::isPlugin = true; settings::headless = true; random::init(); logger::init(); plugin::initStaticPlugins(); ready = true; }
  random::init();
  h->ctx.engine = new engine::Engine; h->ctx.engine->setSampleRate(sr);
  h->ctx.history = new history::State; h->ctx.event = new widget::EventState;
  h->ctx.window = new window::Window; h->ctx.scene = nullptr; h->ctx.patch = new patch::Manager; h->ctx.patch->autosavePath = asset::root + "/user/patch"; settings::autosaveInterval = 0;
  for (int i = 0; i < SAM_CH; i++) h->ptr[i] = h->buf + i * 128;
  return h;
}
void sam_clear(void* vp) { H
  h->tempo.clear(); for (auto& c : h->cables) { h->ctx.engine->removeCable(c.second); delete c.second; } h->cables.clear();
  for (auto& m : h->mods) { h->ctx.engine->removeModule(m.second); delete m.second; } h->mods.clear();
}
void sam_destroy(void* vp) { sam_clear(vp); H delete h; contextSet(nullptr); sam_cur = nullptr; }
void sam_rate(void* vp, float sr) { H h->ctx.engine->setSampleRate(sr); }
int sam_add(void* vp, int id, const char* ps, const char* ms) { H
  plugin::Model* mo = plugin::getModel(ps, ms); if (!mo || h->mods.count(id)) return 0;
  engine::Module* m = nullptr;
  try { m = mo->createModule(); } catch (...) { return 0; }
  if (!m) return 0;
  m->id = id; h->ctx.engine->addModule(m); h->mods[id] = m; return 1;
}
void sam_uncable(void* vp, int cid) { H auto i = h->cables.find(cid); if (i == h->cables.end()) return; h->ctx.engine->removeCable(i->second); delete i->second; h->cables.erase(i); }
void sam_remove(void* vp, int id) { H auto i = h->mods.find(id); if (i == h->mods.end()) return;
  std::vector<int> cs; for (auto& c : h->cables) if (c.second->inputModule == i->second || c.second->outputModule == i->second) cs.push_back(c.first);
  for (int c : cs) sam_uncable(vp, c);
  h->tempo.erase(id);
  h->ctx.engine->removeModule(i->second); delete i->second; h->mods.erase(i); }
int sam_cable(void* vp, int cid, int om, int op, int im, int ip) { H
  if (h->cables.count(cid) || !h->mods.count(om) || !h->mods.count(im)) return 0;
  auto *o = h->mods[om], *i = h->mods[im]; if (op < 0 || ip < 0 || op >= (int) o->outputs.size() || ip >= (int) i->inputs.size()) return 0;
  for (auto& c : h->cables) if (c.second->inputModule == i && c.second->inputId == ip) { sam_uncable(vp, c.first); break; }
  auto* c = new engine::Cable; c->id = cid; c->outputModule = o; c->outputId = op; c->inputModule = i; c->inputId = ip;
  h->ctx.engine->addCable(c); h->cables[cid] = c; return 1; }
#define M auto it = h->mods.find(id); if (it == h->mods.end()) 
void sam_param(void* vp, int id, int p, float v) { H M return; auto* m = it->second; if (p >= 0 && p < (int) m->params.size() && std::isfinite(v)) m->params[p].setValue(v); }
float sam_get(void* vp, int id, int p) { H M return 0; auto* m = it->second; return p >= 0 && p < (int) m->params.size() ? m->params[p].getValue() : 0; }
int sam_params(void* vp, int id, float* o, int max) { H M return 0; auto* m = it->second; int n = std::min((int) m->params.size(), max); for (int i = 0; i < n; i++) o[i] = m->params[i].getValue(); return n; }
int sam_lights(void* vp, int id, float* o, int max) { H M return 0; auto* m = it->second; int n = std::min((int) m->lights.size(), max); for (int i = 0; i < n; i++) o[i] = m->lights[i].getBrightness(); return n; }
void sam_action(void* vp, int id, int w) { H M return; auto* e = h->ctx.engine; auto* m = it->second; if (w == 0) e->resetModule(m); else if (w == 1) e->randomizeModule(m); else e->bypassModule(m, w == 2); }
const char* sam_state(void* vp, int id) { H h->tmp = ""; M return ""; auto* m = it->second; engine::Module::SaveEvent ev; m->onSave(ev); json_t* j = m->dataToJson(); if (j) { char* s = json_dumps(j, JSON_COMPACT | JSON_REAL_PRECISION(6)); if (s) { h->tmp = s; free(s); } json_decref(j); } return h->tmp.c_str(); }
void sam_setstate(void* vp, int id, const char* js) { H M return; json_error_t e; json_t* j = json_loads(js, 0, &e); if (!j) return; try { it->second->dataFromJson(j); } catch (...) {} json_decref(j); }
void sam_tempo(void* vp, int id, int p, double base, double mul, double off) { H if (p < 0 || mul == 0) h->tempo.erase(id); else { h->tempo[id] = { p, base, mul, off }; follow(h); } }
void sam_transport(void* vp, float bpm, int play, double ppq) { H if (bpm > 1) h->st.bpm = bpm; if (!h->tempo.empty()) follow(h); if (play && !h->st.playing) { h->st.restart = true; if (ppq < 0) h->st.ppq = 0; } h->st.playing = play; if (ppq >= 0) { h->st.host = true; if (std::fabs(ppq - h->st.ppq) > 0.02) { h->st.jump = true; } h->st.ppq = ppq; } else h->st.host = false; }
void sam_midi(void* vp, int s, int a, int b) { H int n = h->st.mn; if (n < 128) { h->st.midi[n][0] = s; h->st.midi[n][1] = a; h->st.midi[n][2] = b; h->st.mn = n + 1; } }
void sam_process(void* vp, float** out, int n) { H
  auto& s = h->st; double inc = s.bpm / 60.0 / h->ctx.engine->getSampleRate();
  float sr = h->ctx.engine->getSampleRate(); float dec = std::exp(-1.f / (0.25f * sr));
  int done = 0;
  while (done < n) { int k = 1; // one frame at a time keeps the taps sample accurate
    for (int c = 0; c < SAM_CH; c++) s.tap[c] = 0;
    if (s.playing) s.ppq += inc;
    h->ctx.engine->stepBlock(k);
    s.restart = s.jump = false; s.mn = 0;
    for (int c = 0; c < SAM_CH; c++) { float v = s.tap[c]; if (!std::isfinite(v)) v = 0; out[c][done] = v; float a = std::fabs(v); float& m = s.peak[c]; m = a > m ? a : m * dec; }
    done += k; } }
float* sam_buffer(void* vp) { return ((Host*) vp)->buf; }
void sam_block(void* vp, int n) { sam_process(vp, ((Host*) vp)->ptr, n); }
float sam_meter(void* vp, int c) { return ((Host*) vp)->st.peak[c]; }
/* {"bpm":122,"modules":[{"id":1,"p":"plugin","m":"model","v":{"3":0.5} or [..],"s":{state},"b":1}],"cables":[[id,outModule,out,inModule,in],...]} ; returns the number of parts that could not be placed */
int sam_load(void* vp, const char* js) { sam_clear(vp); H json_error_t e; json_t* r = json_loads(js, 0, &e); if (!r) return -1; int bad = 0; size_t i; json_t* m;
  double bpm = json_number_value(json_object_get(r, "bpm")); if (bpm > 1) h->st.bpm = bpm; h->st.ppq = 0; for (float& p : h->st.peak) p = 0;
  json_array_foreach(json_object_get(r, "modules"), i, m) { int id = json_integer_value(json_object_get(m, "id")); const char *p = json_string_value(json_object_get(m, "p")), *n = json_string_value(json_object_get(m, "m")); if (!p || !n || !sam_add(vp, id, p, n)) { bad++; continue; }
    if (json_t* s = json_object_get(m, "s")) { try { h->mods[id]->dataFromJson(s); } catch (...) {} }
    json_t* v = json_object_get(m, "v"); if (json_is_array(v)) { size_t k; json_t* x; json_array_foreach(v, k, x) sam_param(vp, id, k, json_number_value(x)); } else if (json_is_object(v)) { const char* k; json_t* x; json_object_foreach(v, k, x) sam_param(vp, id, atoi(k), json_number_value(x)); }
    if (json_t* t = json_object_get(m, "t")) if (json_array_size(t) == 4) sam_tempo(vp, id, json_integer_value(json_array_get(t, 0)), json_number_value(json_array_get(t, 1)), json_number_value(json_array_get(t, 2)), json_number_value(json_array_get(t, 3)));
    if (json_integer_value(json_object_get(m, "b"))) sam_action(vp, id, 2); }
  json_array_foreach(json_object_get(r, "cables"), i, m) { int a[5]; for (int k = 0; k < 5; k++) a[k] = json_integer_value(json_array_get(m, k)); if (!sam_cable(vp, a[0], a[1], a[2], a[3], a[4])) bad++; }
  json_decref(r); return bad; }
/* resource pack: repeated [u16 path length][path][u8 kind: 0 raw, 1 int16 -> float][u32 byte length][bytes] */
void sam_pack(const unsigned char* d, int n) { int i = 0; while (i + 7 <= n) { int l = d[i] | d[i + 1] << 8; std::string p((const char*) d + i + 2, l); i += 2 + l; int k = d[i++]; uint32_t z = d[i] | d[i + 1] << 8 | d[i + 2] << 16 | (uint32_t) d[i + 3] << 24; i += 4; std::string f = asset::root + "/" + p; system::createDirectories(system::getDirectory(f)); if (FILE* o = std::fopen(f.c_str(), "wb")) { if (!k) fwrite(d + i, 1, z, o); else for (uint32_t q = 0; q + 1 < z; q += 2) { float x = (int16_t) (d[i + q] | d[i + q + 1] << 8) / 32767.f; fwrite(&x, 4, 1, o); } fclose(o); } i += z; } }
}
