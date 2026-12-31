// Test des Klangkerns
#include "../Source/Engine.h"
#include <cstdio>
#include <chrono>
#include <memory>
using namespace es; static int bad = 0; static void ok(bool c, const char* t, double v = 0) { std::printf("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (!c) ++bad; }
static std::vector<float> rec; static float run(Engine& e, double sec) { static float L[480], R[480]; float pk = 0; rec.clear(); for (int i = 0; i < (int)(sec * e.sr / 480); ++i) { e.process(L, R, 480); for (int k = 0; k < 480; ++k) { if (!(std::fabs(L[k]) <= 1.f) || !(std::fabs(R[k]) <= 1.f)) pk = 99; pk = std::max(pk, std::fabs(L[k])); rec.push_back(L[k]); } } return pk; }
static float pitch() { int n = 0, a = -1, z = 0; for (size_t i = 1; i < rec.size(); ++i) if (rec[i - 1] <= 0 && rec[i] > 0) { if (a < 0) a = (int)i; else ++n; z = (int)i; } return n ? 48000.f * n / (z - a) : 0; }
int main() {
    auto E = std::make_unique<Engine>(); auto& e = *E; e.prepare(48000); ok(run(e, 1) < 1e-5f, "Stille ohne Note");
    e.set(fxB, 0); e.set(timbre, 0); e.set(gLevel, 0); e.set(eShape, .4f); e.note(69, 1); const float a = run(e, 1); ok(a > .2f && a < 1, "Note klingt und haelt", a); run(e, 1); ok(std::fabs(pitch() - 440) < 2, "Stimmung A4", pitch()); e.set(tune, -12); run(e, 1); ok(std::fabs(pitch() - 220) < 1, "Master Tune -12", pitch()); e.set(tune, 24); run(e, 1); ok(std::fabs(pitch() - 1760) < 4, "Master Tune +24", pitch()); e.set(tune, 0); e.note(69, 0); run(e, 4); ok(run(e, .5) < .001f, "Note verklingt");
    e.set(eShape, .1f); e.set(cSync, 5); e.p[bpm] = 120; e.start(true); run(e, 4); ok(e.ticks == 8 || e.ticks == 9, "Vier Viertel in zwei Sekunden", e.ticks); { int on = 0, q = 9999; for (float x : rec) { if (std::fabs(x) > .15f) { if (q > 6000) ++on; q = 0; } else ++q; } ok(on == 8, "Acht Anschlaege", on); } e.start(false); run(e, 3);
    e.start(true); e.host(0); run(e, 2); ok(e.ticks == 4 || e.ticks == 5, "Folgt der DAW-Position", e.ticks); e.host(-1); e.start(false);
    for (int i = 0; i < matrix; ++i) { const auto& t = table[i]; if (std::fabs(toVal(t, toNorm(t, t.def)) - t.def) > 1e-3f) ok(false, t.id); }
    e.set(voices, 2); for (int i = 0; i < 6; ++i) e.note(48 + i * 4, .9f); ok(run(e, .4) > .1f, "Sechs Tasten auf vier Stimmen"); e.off(); e.kill();
    Rng q; q.s = 99; float worst = 0; int dead = 0; for (int k = 0; k < 400; ++k) { for (int i = 0; i < NumPar; ++i) e.set(i, i < matrix ? toVal(table[i], q.u()) : q.u() < .3f ? q.b() : 0); e.start(k & 1); e.note(24 + (int)(q.n() % 84), q.u()); const float w = run(e, .3); worst = std::max(worst, w); dead += w < .001f; if (k % 3 == 0) e.off(); } ok(worst <= 1, "400 wilde Einstellungen bleiben im Rahmen", worst); std::printf("still: %d\n", dead);
    for (float s : { 44100.f, 96000.f, 192000.f }) { e.prepare(s); ok(run(e, .5) <= 1, "Abtastrate", s); }
    e.prepare(48000); for (int i = 0; i < NumPar; ++i) e.set(i, i < matrix ? table[i].def : .1f); e.set(voices, 2); e.set(gLevel, .3f); e.set(fxA, 5); e.set(eShape, .4f); for (int i = 0; i < 4; ++i) e.note(40 + i * 5, 1); const auto t0 = std::chrono::steady_clock::now(); run(e, 10); const double c = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 10; ok(c < 40, "Rechenlast in Prozent eines Kerns, vier Stimmen", c);
    std::printf(bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
