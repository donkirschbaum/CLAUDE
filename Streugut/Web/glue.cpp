// Verbindung zwischen Klangkern und Browser
#include "../Source/Sources.h"
using namespace sg;
static Engine* E = nullptr; static float outL[2048], outR[2048], pack[Engine::kPack]; static std::vector<float> buf; static std::string text;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init (float sr, int maxGrains) { E = new Engine(); E->maxGrains = maxGrains; E->prepare (sr); }
X(set) void set (int i, float n) { E->setNorm (i, n); }
X(note) void note (int k, float vel) { if (vel > 0) E->noteOn (k, vel); else E->noteOff (k); }
X(bend) void bend (float v) { E->bend (v); }
X(wheel) void wheel (float v) { E->wheel (v); }
X(sustain) void sustain (int on) { E->setSustain (on != 0); }
X(panic) void panic() { E->allOff(); }
X(transport) void transport (int host, int playing, double ppq, double bpm) { if (host && playing) { const double b = E->position(), d = ppq - b; if (std::abs (d) < .08) ppq = b + d * .1; } E->transport (host != 0, playing != 0, ppq, bpm); }
X(alloc) float* alloc (int n) { buf.assign ((size_t) n, 0.f); return buf.data(); }
X(commit) void commit (float rate) { auto s = std::make_unique<Sample>(); s->set (buf.data(), (int) buf.size(), rate); E->swapSample (std::move (s)); }
X(source) float* source (int i) { buf = SourceMaker::make (i); return buf.data(); }
X(source_len) int source_len() { return (int) buf.size(); }
X(left) float* left() { return outL; }
X(right) float* right() { return outR; }
X(process) void process (int n) { E->process (outL, outR, n); }
X(view) int view() { return E->packView (pack); }
X(view_ptr) float* view_ptr() { return pack; }
X(spec) int spec() { text = specJson() + "|" ; for (int i = 0; i < kNumSources; ++i) { text += kSourceNames[i]; text += i + 1 < kNumSources ? ";" : ""; } return (int) text.size(); }
X(text_ptr) const char* text_ptr() { return text.data(); }
