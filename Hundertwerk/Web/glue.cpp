// Bridge between the sound engine and the browser
#include "../Source/Export.h"
using namespace hw; static Engine E; static float A[4096], B[4096], M[2 + MaxMods * 5]; static std::string T; static std::vector<Ev> V; static std::vector<unsigned char> F; static bool rec = false;
#define X(n) extern "C" __attribute__((export_name(#n)))
X(init) void init(float sr) { E.prepare(sr); }
X(text) char* text(int n) { T.assign((size_t)n, ' '); return &T[0]; }
X(load) int load(int keep) { return E.load(T, keep != 0); }
X(set) void set(int m, int p, float v) { E.set(m, p, v); }
X(bpm) void bpm(float v) { E.c.bpm = v; E.tempo = v; }
X(transport) void transport(int run) { E.transport(run != 0, 0, false); }
X(follow) void follow(double beat, float bpm) { E.follow(beat, bpm); }
X(note) void note(int n, float v) { E.note(n, v); }
X(outl) float* outl() { return A; }
X(outr) float* outr() { return B; }
X(run) void run(int n) { E.process(A, B, n); if (rec) V.insert(V.end(), E.ev, E.ev + E.nev); }
X(record) void record(int on) { rec = on != 0; if (rec) V.clear(); }
X(midi) unsigned char* midi(double from, double to) { F = midiFile(V, from, to, E.c.bpm); return F.data(); }
X(midilen) int midilen() { return (int)F.size(); }
X(meters) float* meters() { int k = 1; M[k++] = E.peak; for (auto& m : E.live) { M[k++] = (float)m->id; for (float v : m->view) M[k++] = v; } M[0] = (float)k; return M; }
