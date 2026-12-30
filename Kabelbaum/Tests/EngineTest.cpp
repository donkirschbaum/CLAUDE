// Test des Klangkerns: Laden, Klang, Takt, Umstecken, kaputte Eingaben, Zufalls-Verkabelung
#include "../Source/Engine.h"
#include "../Source/Start.h"
#include <chrono>
using namespace kb; static int bad = 0; static void ok(bool c, const char* t, double v = 0) { std::printf("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (!c) ++bad; }
static float run(Engine& e, double sec, double* rms = nullptr) { static float L[512], R[512]; float pk = 0; double s = 0; const int N = (int)(sec * 48000 / 512); for (int i = 0; i < N; ++i) { e.process(L, R, 512); for (int k = 0; k < 512; ++k) { if (!(std::fabs(L[k]) <= 1.f) || !(std::fabs(R[k]) <= 1.f)) pk = 99; pk = std::max(pk, std::fabs(L[k])); s += L[k] * L[k]; } } if (rms) *rms = std::sqrt(s / (N * 512)); return pk; }
int main() {
    Engine e; e.prepare(48000); ok(e.load(startPatch, false), "Startrack laedt", (double)e.live.size()); e.c.bpm = e.tempo; ok(run(e, 1) < .6f, "Stillstand"); e.transport(true, 0, false); double r = 0; const float p = run(e, 8, &r); ok(p > .3f && p <= 1.f && r > .08, "Startrack klingt", r);
    const auto t0 = std::chrono::steady_clock::now(); run(e, 10); const double cpu = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 10; ok(cpu < 40, "Rechenlast in Prozent eines Kerns", cpu);
    const auto a = e.save(); Engine f; f.prepare(44100); ok(f.load(a, false) && f.save() == a, "Speichern und Laden identisch", (double)a.size());
    ok(e.load(a, true) && run(e, 1) > .1f, "Umstecken ohne Neustart");
    { Engine k; k.prepare(48000); std::string z = "KB1 120\nm 1 0 0 0 0\nm 2 6 0 0 .001 .01 0\nm 3 17 0 0 1"; for (int i = 0; i < 35; ++i) z += " 0"; k.load(z + " 1 0\nc 1 2 2 0\nc 2 0 3 0", false); k.c.bpm = 120; k.transport(true, 0, false); static float L[96000], R[96000]; for (int i = 0; i < 96000; i += 500) k.process(L + i, R + i, 500); int n = 0, low = 0; bool hi = false; for (float x : L) { if (!hi && std::fabs(x) > .1f) { hi = true; ++n; } if (hi && ++low > 4800) { hi = false; low = 0; } } ok(n == 4, "Vier Viertel in zwei Sekunden", n); }
    for (const char* s : { "", "KB1", "KB1 x", "KB2 120", "KB1 120\nm 1", "KB1 120\nm 1 99 0 0", "KB1 1e9", "KB1 120\nm 1 0 0 0\nm 1 0 0 0" }) if (e.load(s, false)) { ok(false, s); } ok(run(e, .5) > 0, "Kaputte Racks werden abgelehnt, das alte klingt weiter");
    ok(e.load("KB1 120\nm 1 0 0 0\nc 1 99 5 3\nc 9 0 1 0\nc 1 0 1 -4", false) && e.cables.empty(), "Kabel ins Leere fallen weg"); run(e, .2);
    Rng q; q.s = 77; float worst = 0; for (int i = 0; i < 60; ++i) { std::string s = "KB1 " + std::to_string(60 + q.n() % 120); const int n = 4 + (int)(q.n() % 28); std::vector<int> ty; for (int k = 0; k < n; ++k) { const int t = k == 0 ? (int)SUMME : (int)(q.n() % NumTypes); ty.push_back(t); s += "\nm " + std::to_string(k) + " " + std::to_string(t) + " 0 0"; for (int j = 0; j < info(t).par; ++j) { char b[32]; std::snprintf(b, sizeof b, " %.3f", (double)(q.u() < .1f ? q.b() * 9000 : q.b() * 3)); s += b; } }
        for (int k = 0; k < n * 5; ++k) { const int o = (int)(q.n() % (uint32_t)n), m = (int)(q.n() % (uint32_t)n); if (info(ty[(size_t)m]).in) s += "\nc " + std::to_string(o) + " " + std::to_string(q.n() % (uint32_t)info(ty[(size_t)o]).out) + " " + std::to_string(m) + " " + std::to_string(q.n() % (uint32_t)info(ty[(size_t)m]).in); }
        ok(e.load(s, i % 3 == 1), "Zufallsrack") ; e.transport(false, 0, false); e.transport(true, 0, false); e.note(40 + i % 40, .8f); worst = std::max(worst, run(e, .6)); } ok(worst <= 1.f, "60 wilde Racks bleiben im Rahmen", worst);
    ok(e.load(startPatch, false) && (e.c.bpm = e.tempo, run(e, 4)) > .3f, "Danach klingt das Startrack wieder");
    std::printf(bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
