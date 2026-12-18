// Prüft den Klangkern: alle 200 Sounds mit ihrer Sequenz, Pegel, Stabilität, Hänger. "levels" schreibt Tools/levels.json.
#include "../Source/Engine.h"
#include "../Source/Bank.h"
#include <chrono>
#include <cstdio>
#include <string>
using namespace dub;
static void loadSound(Engine& e, int i, bool trim = true) { for (int p = 0; p < NSOUND; ++p) e.P[p] = kParams[p].def; for (int k = 0; k < kSounds[i].n; ++k) e.P[kSounds[i].set[k].p] = kSounds[i].set[k].v; if (!trim) e.P[plev] = -14; }
static void loadSeq(Engine& e, int i) { for (int p = 0; p < NSEQP; ++p) e.P[SEQ0 + p] = kSeqs[i].p[p]; for (int s = 0; s < 32; ++s) std::memcpy(e.step[s], kSeqs[i].s[s].v, sizeof(float) * 8); }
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
    // Takttreue: 16tel bei 120 BPM = 6000 Samples; DAW-Position gibt den Schritt vor
    { Engine e; e.prepare(sr); e.P[pbpm] = 120; e.P[psra] = 2; e.P[pson] = 1; for (int b = 0; b < 100; ++b) { const double ppq = 8.0 + b * 480. / 24000; e.host(true, ppq); e.process(L.data(), R.data(), 480); const int want = (int)((ppq + 470. / 24000) / .25) % 16; if (e.playingStep() != want) { printf("Takt: Schritt %d statt %d\n", e.playingStep(), want); ++fail; break; } } }
    printf(fail ? "%d Fehler\n" : "Alles in Ordnung\n", fail); return fail ? 1 : 0;
}
