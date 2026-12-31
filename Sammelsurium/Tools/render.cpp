/* Offline renderer used for preset checks: render <resources> <patch.json> <seconds> <out.wav|-> ; prints level statistics. GPL-3.0-or-later. */
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <chrono>
#include "sam.h"
extern "C" int sam_load(void*, const char*);
int main(int c, char** v) { sam_root(v[1]); const float SR = 44100; void* h = sam_create(SR); std::string line; double secs = atof(v[3]);
  std::ifstream f(v[2]); int n = 0; while (std::getline(f, line)) { if (line.empty()) continue; int bad = sam_load(h, line.c_str()); sam_transport(h, 0, 1, -1); int N = secs * SR / 128; std::vector<float> L, R; double e[17] = {}, pk = 0; auto t0 = std::chrono::steady_clock::now(); double lo = 0, zc = 0; float lp = 0;
    std::vector<double> bl; double acc = 0; for (int i = 0; i < N; i++) { sam_block(h, 128); float* b = sam_buffer(h); for (int k = 0; k < 128; k++) { float l = b[k], r = b[128 + k]; double q = (l * l + r * r) * .5; if (i > N / 8) e[16] += q; acc += q; lp += (l - lp) * .02f; lo += lp * lp; pk = std::max(pk, (double) std::max(std::fabs(l), std::fabs(r))); L.push_back(l); R.push_back(r); for (int m = 0; m < 16; m++) { float x = b[(2 + 2 * m) * 128 + k]; float y = b[(3 + 2 * m) * 128 + k]; e[m] += (x * x + y * y) * .5; } } if (i % 86 == 85) { bl.push_back(std::sqrt(acc / 11008)); acc = 0; } }
    double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); double tot = N * 128.; double mn = 1e9, mx = 0; for (size_t i = 1; i < bl.size(); i++) { mn = std::min(mn, bl[i]); mx = std::max(mx, bl[i]); }
    auto db = [](double x) { return x > 1e-12 ? 10 * std::log10(x) : -120.; }; printf("{\"i\":%d,\"bad\":%d,\"rms\":%.1f,\"peak\":%.2f,\"low\":%.2f,\"min\":%.1f,\"max\":%.1f,\"cpu\":%.0f,\"ch\":[", n, bad, db(e[16] / (tot * 7 / 8)), pk, lo / (e[16] + 1e-9), db(mn * mn), db(mx * mx), t / secs * 100); for (int m = 0; m < 16; m++) printf("%s%.0f", m ? "," : "", db(e[m] / tot)); printf("]}\n"); fflush(stdout);
    if (v[4][0] != '-') { FILE* o = fopen(v[4], "wb"); int d = L.size() * 4, x; short s; auto w4 = [&](int a) { fwrite(&a, 4, 1, o); }; auto w2 = [&](short a) { fwrite(&a, 2, 1, o); }; fwrite("RIFF", 1, 4, o); w4(36 + d); fwrite("WAVEfmt ", 1, 8, o); w4(16); w2(1); w2(2); w4((int) SR); w4((int) SR * 4); w2(4); w2(16); fwrite("data", 1, 4, o); w4(d); for (size_t i = 0; i < L.size(); i++) { w2((short) (L[i] * 32767)); w2((short) (R[i] * 32767)); } fclose(o); } n++; } }
