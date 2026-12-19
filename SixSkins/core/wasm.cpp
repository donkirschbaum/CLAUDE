// Browser entry points for the DSP core
#include "groove.h"
#include <cstdlib>
#define X(n) extern "C" __attribute__((export_name(#n)))
static gb::Core c;
static float out[16][1024];
X(init) void init(float sr) { c.init(sr); }
X(reset) void reset_() { c.reset(); }
X(params) float* params() { return c.P; }
X(steps) uint32_t* steps() { return &c.S[0][0]; }
X(output) float* output() { return &out[0][0]; }
X(events) gb::Event* events() { return c.ev; }
X(event_count) int event_count() { return c.nev; }
X(play) void play(int on, double ppq) { c.playing = on; c.ppq = ppq; if (!on) for (auto& t : c.tr) t.curStep = -1; }
X(position) double position() { return c.ppq; }
X(step) int step(int t) { return c.tr[t].curStep; }
X(meter) float meter(int t) { return c.tr[t].meter; }
X(busy) int busy() { return c.busy(); }
X(trigger) void trigger(int t, float vel, float pitch, int stroke) { c.trigger(t, vel, pitch, stroke); }
X(alloc) void* alloc_(int bytes) { return malloc(bytes); }
X(release) void release_(void* p) { free(p); }
X(sample) void sample(int t, float* d, int len, int ch, float sr, float root) { for (auto& v : c.tr[t].v) v.sStage = -1; c.tr[t].smp = {d, len, ch, sr, root}; }
X(render) void render(int n, int stems) {
  float* s[14]; for (int i = 0; i < 14; i++) s[i] = out[2 + i];
  c.process(out[0], out[1], stems ? s : nullptr, n);
}
