// Prüft den Klangkern: alle 200 Sounds mit ihrer Sequenz, Pegel, Stabilität, Hänger. "levels" schreibt Tools/levels.json.
#include "../Source/Render.h"
#include "../Source/Bank.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <string>
using namespace dub;
static void loadSound(Engine& e, int i, bool trim = true) { for (int p = 0; p < NSOUND; ++p) e.P[p] = kParams[p].def; for (int k = 0; k < kSounds[i].n; ++k) e.P[kSounds[i].set[k].p] = kSounds[i].set[k].v; if (!trim) e.P[plev] = -14; }
static void loadSeq(Engine& e, int i) { for (int p = 0; p < NSEQP; ++p) e.P[SEQ0 + p] = kSeqs[i].p[p]; for (auto& s : e.step) s[0] = 0; for (int s = 0; s < 32; ++s) std::memcpy(e.step[s], kSeqs[i].s[s].v, sizeof(float) * 8); }
static void wav(const char* f, const std::vector<float>& d, int sr) { FILE* o = fopen(f, "wb"); auto w4 = [&](uint32_t v) { fwrite(&v, 4, 1, o); }; auto w2 = [&](uint16_t v) { fwrite(&v, 2, 1, o); }; const uint32_t n = (uint32_t)d.size() * 2; fwrite("RIFF", 1, 4, o); w4(36 + n); fwrite("WAVEfmt ", 1, 8, o); w4(16); w2(1); w2(2); w4((uint32_t)sr); w4((uint32_t)sr * 4); w2(4); w2(16); fwrite("data", 1, 4, o); w4(n); for (float x : d) w2((uint16_t)(int16_t)(x * 32000)); fclose(o); }
int main(int argc, char** argv) {
    const int sr = 48000; const bool lev = argc > 1 && std::string(argv[1]) == "levels"; const char* dump = argc > 2 ? argv[2] : nullptr; int fail = 0; FILE* js = lev ? fopen("Tools/levels.json", "w") : nullptr; if (js) fputs("{", js);
    float lo = 1e9f, hi = 0; double worst = 0; std::vector<float> L(512), R(512);
    for (int i = 0; i < NBANK; ++i) {
        Engine e; loadSound(e, i, !lev); loadSeq(e, i); e.P[pson] = 1; e.prepare(sr); const double bar = 60. / e.P[pbpm] * 4; const int N = (int)(sr * (bar * 4 < 10 ? 10 : bar * 2 > 14 ? 14 : bar * 4 > 14 ? 14 : bar * 4)) / 512; double sum = 0, dc = 0; float pk = 0; std::vector<double> win; std::vector<float> d; const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < N; ++b) { e.process(L.data(), R.data(), 512); double w = 0; for (int k = 0; k < 512; ++k) { const float a = L[(size_t)k], c = R[(size_t)k]; if (!std::isfinite(a) || !std::isfinite(c)) { printf("NaN: %s\n", kSounds[i].name); ++fail; return 1; } w += a * a + c * c; dc += a; pk = std::fmax(pk, std::fmax(std::fabs(a), std::fabs(c))); if (dump) { d.push_back(a); d.push_back(c); } } sum += w; win.push_back(w / 1024); }
        const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / ((double)N * 512 / sr); worst = std::fmax(worst, el);
        double g = 0; int c = 0; std::vector<double> m; for (size_t k = 0; k + 37 < win.size(); k += 18) { double q = 0; for (size_t j = k; j < k + 37; ++j) q += win[j]; m.push_back(q / 37); } double mx = 0; for (double q : m) mx = std::fmax(mx, q); for (double q : m) if (q > mx * .1) { g += q; ++c; } const float rms = (float)std::sqrt(g / (c ? c : 1));
        dc /= (double)N * 512; if (lev) { const float t = clampf(20 * std::log10(.115f / rms) - 14, -30, 24); fprintf(js, "%s\"%s\":%.1f", i ? "," : "", kSounds[i].name, t); }
        else { if (pk > .985f || pk < .12f || std::fabs(dc) > .01 || rms < .04f || rms > .3f) { printf("Pegel: %-22s rms %.3f peak %.3f dc %.4f\n", kSounds[i].name, rms, pk, dc); ++fail; } }
        lo = std::fmin(lo, rms); hi = std::fmax(hi, rms); if (dump) wav((std::string(dump) + "/" + std::to_string(i) + ".wav").c_str(), d, sr);
    }
    if (js) { fputs("}", js); fclose(js); }
    printf("RMS %.3f bis %.3f (%.1f dB), CPU max %.1f %%\n", lo, hi, 20 * std::log10(hi / lo), worst * 100);
    // Stille nach dem Loslassen, Werte an den Anschlägen, Presetwechsel mitten im Klang
    { Engine e; e.prepare(sr); e.noteOn(60, .9f); float pk = 0, q = 0; for (int b = 0; b < 100; ++b) { e.process(L.data(), R.data(), 512); for (float x : L) pk = std::fmax(pk, std::fabs(x)); } e.noteOff(60); for (int b = 0; b < 2400; ++b) { e.process(L.data(), R.data(), 512); if (b > 2300) for (float x : L) q = std::fmax(q, std::fabs(x)); } if (pk < .05f || q > .001f) { printf("Ausklang: %.4f -> %.5f\n", pk, q); ++fail; } }
    { Rng r; Engine e; e.prepare(44100); e.P[pson] = 1; for (int t = 0; t < 400; ++t) { for (int p = 0; p < NP; ++p) if (p != pson && p != pvol && r.uni() < .3f) { const auto& k = kParams[p]; e.P[p] = k.min + (k.max - k.min) * (r.uni() < .3f ? std::floor(r.uni() + .5f) : r.uni()); if (k.kind == 'c' || k.kind == 'b' || k.kind == 'i') e.P[p] = std::round(e.P[p]); } loadSeq(e, (int)(r.uni() * 199)); if (t % 5 == 0) e.noteOn(40 + (int)(r.uni() * 40), .8f); if (t % 7 == 0) e.allOff(); for (int b = 0; b < 40; ++b) { e.process(L.data(), R.data(), 512); for (int k = 0; k < 512; ++k) if (!std::isfinite(L[(size_t)k]) || std::fabs(L[(size_t)k]) > 1) { printf("Zufallstest\n"); return 1; } } } }
    // Host-Sync: DAW steht -> wartet, Start -> läuft, Schalter aus -> eigener Takt; 64 Schritte
    { Engine e; e.prepare(sr); loadSeq(e, 0); e.P[psle] = 64; e.P[psra] = 2; e.P[pbpm] = 120; e.P[pson] = 1; e.host(false, 0); e.process(L.data(), R.data(), 480); if (e.meter[13] < .5f) { printf("Host: wartet nicht\n"); ++fail; }
      int top = 0; for (int b = 0; b < 1000; ++b) { e.host(true, b * .02); e.process(L.data(), R.data(), 480); if (e.playingStep() > top) top = e.playingStep(); } if (top != 63) { printf("64 Schritte: %d\n", top); ++fail; }
      e.host(false, 0); e.process(L.data(), R.data(), 480); if (e.meter[13] < .5f) { printf("Host: Stopp\n"); ++fail; } e.restart(); e.process(L.data(), R.data(), 480); if (e.meter[13] > .5f || e.playingStep() < 0) { printf("Start erzwingen\n"); ++fail; }
      e.P[phst] = 0; e.host(true, 500); e.P[pbpm] = 60; e.restart(); int s0 = e.playingStep(); for (int b = 0; b < 50; ++b) { e.host(true, 500); e.process(L.data(), R.data(), 480); } if (e.playingStep() == s0 || e.meter[13] > .5f) { printf("Frei: läuft nicht\n"); ++fail; } }
    // Modulations-Spuren: neutral = unverändert, Anschlag 0 = Stille, Länge wirkt, eigene Schrittzahl läuft gegen die Sequenz
    { auto run = [&](auto setup, long* on) { Engine e; loadSound(e, 0); loadSeq(e, 0); e.P[pson] = 1; setup(e); e.prepare(sr); double s = 0; long c = 0; for (int b = 0; b < 800; ++b) { e.process(L.data(), R.data(), 480); for (int k = 0; k < 480; ++k) s += L[(size_t)k] * L[(size_t)k]; for (int k = 0; k < 128; ++k) c += e.lit[k]; } if (on) *on = c; return s; };
      long a0, a1, a2, a3; const double n0 = run([](Engine&) {}, &a0), n1 = run([](Engine& e) { e.P[pmvo] = e.P[pmlo] = 1; }, &a1), z = run([](Engine& e) { e.P[pmvo] = 1; for (auto& s : e.step) s[8] = 0; }, nullptr); run([](Engine& e) { e.P[pmlo] = 1; for (auto& s : e.step) s[9] = 1; }, &a2); run([](Engine& e) { e.P[pmlo] = 1; e.P[pmll] = 3; e.step[0][9] = 1; }, &a3);
      if (n0 != n1 || a0 != a1 || z > 1e-6 || a2 < a0 * 4 || a3 <= a0 || a3 >= a2) { printf("Modulation: %g %g %g, %ld %ld %ld %ld\n", n0, n1, z, a0, a1, a2, a3); ++fail; } }
    // Dub-Filter: misst Tiefen, Mitten und Höhen eines breiten Klangs je Typ
    { auto bands = [&](int type, float fc) { Engine e; loadSound(e, 0); for (int p : {peon, pvon, pcon, pton}) e.P[p] = 0; e.P[pcut] = 18000; e.P[pas] = 1; e.P[pdft] = (float)type; e.P[pdfc] = fc; e.P[pglu] = 0; e.prepare(sr); e.noteOn(36, 1); std::array<double, 3> r{}; OnePole a, b; for (int k = 0; k < 200; ++k) { e.process(L.data(), R.data(), 480); for (int i = 0; i < 480; ++i) { const float lo = a.lp(L[(size_t)i], .026f), hi = L[(size_t)i] - b.lp(L[(size_t)i], .41f); r[0] += lo * lo; r[2] += hi * hi; r[1] += (L[(size_t)i] - lo - hi) * (L[(size_t)i] - lo - hi); } } return r; };
      const auto o = bands(0, 1000), l = bands(1, 300), h = bands(2, 3000), b = bands(3, 1000), n = bands(2, 20); if (l[2] > o[2] * .15 || l[0] < o[0] * .3 || h[0] > o[0] * .02 || h[2] < o[2] * .3 || b[0] > o[0] * .3 || b[2] > o[2] * .7 || b[1] < o[1] * .1 || std::fabs(n[0] / o[0] - 1) > .02) { printf("Dub-Filter %g %g %g | %g %g %g | %g %g %g | %g %g %g\n", o[0], o[1], o[2], l[0], l[1], l[2], h[0], h[1], h[2], b[0], b[1], b[2]); ++fail; } }
    // Global Tune: +12 verdoppelt die Frequenz. Global Step Length: streckt alle Schritte
    { auto zc = [&](float t) { Engine e; e.P[pcty] = 0; e.P[po1w] = 3; e.P[po2l] = e.P[psub] = e.P[peon] = e.P[pvon] = e.P[pdri] = e.P[pdon] = 0; e.P[pas] = 1; e.P[ptun] = t; e.prepare(sr); e.noteOn(60, 1); int c = 0; float q = 0; for (int k = 0; k < 100; ++k) { e.process(L.data(), R.data(), 480); for (int i = 0; i < 480; ++i) { if (q <= 0 && L[(size_t)i] > 0) ++c; q = L[(size_t)i]; } } return c; }; const int a = zc(0), u = zc(12), d = zc(-24); if (std::abs(a - 262) > 3 || std::abs(u - 523) > 4 || std::abs(d - 65) > 2) { printf("Tune %d %d %d\n", a, u, d); ++fail; }
      auto on = [&](float g) { Engine e; loadSound(e, 0); loadSeq(e, 0); e.P[pson] = 1; e.P[pgsl] = g; e.prepare(sr); long c = 0; for (int k = 0; k < 800; ++k) { e.process(L.data(), R.data(), 480); for (int i = 0; i < 128; ++i) c += e.lit[i]; } return c; }; const long x = on(1), y = on(3), z = on(.3f); if (y < x * 2.4 || z > x * .6) { printf("Global Length %ld %ld %ld\n", x, y, z); ++fail; } }
    // Export: exakte Länge, Ton ab dem Anfang, glatte Nahtstelle, Ausklang endet still
    for (int i : {0, 7, 100, 120, 199}) for (int mode = 0; mode < 2; ++mode) {
        Render r; loadSound(r.e, i); loadSeq(r.e, i); r.e.prepare(sr); r.sr = sr; r.begin(2, r.e.P[pbpm], mode == 0, 0); std::vector<float> o; int n; while ((n = r.next(L.data(), R.data(), 512)) >= 0) o.insert(o.end(), L.begin(), L.begin() + n);
        float pk = 0; for (float x : o) pk = std::fmax(pk, std::fabs(x)); bool ok = pk > .05f;
        if (mode == 0) { ok = ok && (long)o.size() == r.len + r.fold; Render::blend(o.data(), r.len, r.fold); o.resize((size_t)r.len); float jump = std::fabs(o[0] - o.back()), typ = 0; for (size_t k = 1; k < o.size(); ++k) typ = std::fmax(typ, std::fabs(o[k] - o[k - 1])); ok = ok && jump <= typ * 1.01f; }
        else ok = ok && (long)o.size() > r.len && std::fabs(o.back()) < .002f; if (!ok) { printf("Export %d/%d: %zu Samples, Spitze %.3f\n", i, mode, o.size(), pk); ++fail; }
    }
    // Takttreue: 16tel bei 120 BPM = 6000 Samples; DAW-Position gibt den Schritt vor
    { Engine e; e.prepare(sr); e.P[pbpm] = 120; e.P[psra] = 2; e.P[pson] = 1; for (int b = 0; b < 100; ++b) { const double ppq = 8.0 + b * 480. / 24000; e.host(true, ppq); e.process(L.data(), R.data(), 480); const int want = (int)((ppq + 470. / 24000) / .25) % 16; if (e.playingStep() != want) { printf("Takt: Schritt %d statt %d\n", e.playingStep(), want); ++fail; break; } } }
    printf(fail ? "%d Fehler\n" : "Alles in Ordnung\n", fail); return fail ? 1 : 0;
}
