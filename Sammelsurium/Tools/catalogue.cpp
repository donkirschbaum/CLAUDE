/* Builds every module in its own process, exercises it and writes catalogue lines. Crashing modules are reported and left out. GPL-3.0-or-later. */
#include <rack.hpp>
#include <plugin.hpp>
#include <sys/wait.h>
#include <unistd.h>
#include <csignal>
#include <chrono>
#include "sam.h"
#include "shared.hpp"
using namespace rack;
static std::string esc(const std::string& s) { std::string o; for (unsigned char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += c; } else if (c < 32) o += ' '; else o += c; } return o; }
static std::string num(float v) { if (!std::isfinite(v)) v = 0; char b[32]; snprintf(b, 32, "%.6g", v); return b; }
static std::string desc(plugin::Model* mo, engine::Module* m, float cpu, int nonfinite) {
  std::string s = "{\"p\":\"" + esc(mo->plugin->slug) + "\",\"m\":\"" + esc(mo->slug) + "\",\"cpu\":" + num(cpu) + ",\"bad\":" + std::to_string(nonfinite) + ",\"params\":[";
  for (size_t i = 0; i < m->params.size(); i++) { auto* q = m->paramQuantities[i]; if (i) s += ","; if (!q) { s += "null"; continue; }
    auto* sw = dynamic_cast<engine::SwitchQuantity*>(q); s += "[\"" + esc(q->name) + "\"," + num(q->minValue) + "," + num(q->maxValue) + "," + num(q->defaultValue) + "," + (sw ? (sw->labels.empty() ? "2" : "3") : q->snapEnabled ? "1" : "0") + ",\"" + esc(q->unit) + "\"," + num(q->displayBase) + "," + num(q->displayMultiplier) + "," + num(q->displayOffset);
    if (sw && !sw->labels.empty()) { s += ",["; for (size_t k = 0; k < sw->labels.size(); k++) s += (k ? ",\"" : "\"") + esc(sw->labels[k]) + "\""; s += "]"; } s += "]"; }
  s += "],\"in\":["; for (size_t i = 0; i < m->inputs.size(); i++) s += (i ? ",\"" : "\"") + esc(m->inputInfos[i] ? m->inputInfos[i]->name : "") + "\"";
  s += "],\"out\":["; for (size_t i = 0; i < m->outputs.size(); i++) s += (i ? ",\"" : "\"") + esc(m->outputInfos[i] ? m->outputInfos[i]->name : "") + "\"";
  return s + "],\"l\":" + std::to_string(m->lights.size()) + "}\n"; }
#ifdef SAM_EXTRACT
#include <app/SvgSwitch.hpp>
#include <app/ParamWidget.hpp>
#include <app/PortWidget.hpp>
/* second pass: which controls and jacks sit on the panel, in reading order, and which buttons are momentary */
#include <app/SliderKnob.hpp>
#include <app/SvgSlider.hpp>
#include <app/MultiLightWidget.hpp>
#include <app/ModuleLightWidget.hpp>
// kind, id, centre x, centre y, width, height, shape (0 knob 1 latching switch 2 momentary button 3 slider), visible
static void walk(widget::Widget* w, float x, float y, bool vis, std::string& s) { for (auto* k : w->children) { float X = x + k->box.pos.x, Y = y + k->box.pos.y, cx = X + k->box.size.x / 2, cy = Y + k->box.size.y / 2; bool v = vis && k->visible;
    if (auto* p = dynamic_cast<app::ParamWidget*>(k)) { auto* q = dynamic_cast<app::Switch*>(p); int sh = q ? q->momentary ? 2 : 1 : dynamic_cast<app::SliderKnob*>(p) ? 3 : 0; s += string::f("[\"p\",%d,%.0f,%.0f,%.0f,%.0f,%d,%d],", p->paramId, cx, cy, k->box.size.x, k->box.size.y, sh, v ? 1 : 0); }
    else if (auto* p = dynamic_cast<app::PortWidget*>(k)) s += string::f("[\"%s\",%d,%.0f,%.0f,%.0f,%.0f,0,%d],", p->type == engine::Port::INPUT ? "i" : "o", p->portId, cx, cy, k->box.size.x, k->box.size.y, v ? 1 : 0);
    if (auto* p = dynamic_cast<app::ModuleLightWidget*>(k)) { s += string::f("[\"l\",%d,%.0f,%.0f,%.0f,%.0f,0,%d,\"", p->firstLightId, cx, cy, k->box.size.x, k->box.size.y, v ? 1 : 0); for (auto& c : p->baseColors) s += string::f("%02x%02x%02x", (int) (c.r * 255) & 255, (int) (c.g * 255) & 255, (int) (c.b * 255) & 255); s += "\"],"; }
    else if (!dynamic_cast<app::PortWidget*>(k)) walk(k, X, Y, v, s); } }
int main(int c, char** v) { sam_root(v[2]); void* h = sam_create(48000); FILE* out = fopen(v[1], "w"); int ok = 0, bad = 0;
  for (auto* p : plugin::plugins) for (auto* mo : p->models) { int fd[2]; if (pipe(fd)) return 1; pid_t pid = fork(); if (!pid) { alarm(10); for (int sg : {SIGSEGV, SIGABRT, SIGFPE}) signal(sg, SIG_DFL); if (!sam_add(h, 1, p->slug.c_str(), mo->slug.c_str())) _exit(3); auto* w = mo->createModuleWidget(APP->engine->getModule(1)); if (!w) _exit(4); std::string s = "{\"p\":\"" + p->slug + "\",\"m\":\"" + mo->slug + "\",\"w\":["; walk(w, 0, 0, true, s); s += string::f("0],\"W\":%.0f}\n", w->box.size.x); size_t at = 0; while (at < s.size()) { ssize_t n = write(fd[1], s.data() + at, s.size() - at); if (n <= 0) break; at += n; } _exit(0); }
    close(fd[1]); std::string s; char b[4096]; ssize_t n; while ((n = read(fd[0], b, 4096)) > 0) s.append(b, n); close(fd[0]); int st; waitpid(pid, &st, 0); if (s.size() && s.back() == '\n') { fputs(s.c_str(), out); ok++; } else bad++; }
  fclose(out); printf("panels %d, without %d\n", ok, bad); }
#else
int main(int c, char** v) {
  if (c > 2) sam_root(v[2]);
  void* h = sam_create(48000); FILE* out = fopen(v[1], "w"); int ok = 0, bad = 0;
  std::vector<plugin::Model*> ms; for (auto* p : plugin::plugins) for (auto* m : p->models) ms.push_back(m);
  fprintf(stderr, "%zu models in %zu collections\n", ms.size(), plugin::plugins.size());
  if (c > 3) { std::string w = v[3]; std::vector<plugin::Model*> k; for (auto* m : ms) if (w == m->plugin->slug + "/" + m->slug) k.push_back(m); ms = k; }
  for (auto* mo : ms) { int fd[2]; pipe(fd); pid_t pid = c > 3 ? 0 : fork();
    if (!pid) { close(fd[0]); alarm(12); for (int sg : {SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGBUS}) signal(sg, SIG_DFL);
      if (!sam_add(h, 1, mo->plugin->slug.c_str(), mo->slug.c_str())) _exit(3);
      sam_transport(h, 125, 1, -1); auto* e = APP->engine; auto* m = e->getModule(1);
      sam_block(h, 64); auto t0 = std::chrono::steady_clock::now();
      for (int i = 0; i < 300; i++) sam_block(h, 64);
      double cpu = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / (300 * 64 / 48000.) * 100;
      for (int k = 0; k < (int) m->inputs.size(); k++) { sam_add(h, 100 + k, "Sammelsurium", "Transport"); sam_cable(h, 500 + k, 100 + k, k % 13, 1, k); }
      for (int i = 0; i < 400; i++) sam_block(h, 64);
      for (int r = 0; r < 4; r++) { sam_action(h, 1, 1); for (int i = 0; i < 120; i++) sam_block(h, 64); }
      sam_action(h, 1, 0); sam_state(h, 1); for (int i = 0; i < 60; i++) sam_block(h, 64);
      int nf = 0; for (auto& o : m->outputs) for (int k = 0; k < 16; k++) if (!std::isfinite(o.voltages[k])) nf = 1;
      std::string s = desc(mo, m, cpu, nf); size_t at = 0; while (at < s.size()) { ssize_t w = write(fd[1], s.data() + at, s.size() - at); if (w <= 0) break; at += w; }
      sam_remove(h, 1); _exit(0); }
    close(fd[1]); std::string s; char b[4096]; ssize_t n; while ((n = read(fd[0], b, 4096)) > 0) s.append(b, n); close(fd[0]); int st; waitpid(pid, &st, 0);
    if (WIFEXITED(st) && WEXITSTATUS(st) == 0 && !s.empty()) { fputs(s.c_str(), out); ok++; } else { bad++; printf("BAD %s/%s %s %d%s\n", mo->plugin->slug.c_str(), mo->slug.c_str(), WIFSIGNALED(st) ? "signal" : "exit", WIFSIGNALED(st) ? WTERMSIG(st) : WEXITSTATUS(st), s.empty() ? "" : " (on removal)"); } }
  fclose(out); printf("ok %d bad %d\n", ok, bad); }
#endif
