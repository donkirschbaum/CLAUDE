// SANDBANK - 48 berechnete Wellenform-Tabellen mit je 32 Bildern, in 8 Stufen bandbegrenzt
#pragma once
#include "Params.h"
#include <vector>
namespace sb {
struct Waves {
  static constexpr int Tables = 48, Frames = 32, H = 256, Levels = 8, Stride = 1024 + 512 + 256 + 128 + 64 * 4;
  static int sizeOf (int l) { return std::max (64, 1024 >> l); } static int offOf (int l) { static const int o[] = { 0, 1024, 1536, 1792, 1920, 1984, 2048, 2112 }; return o[l]; }
  std::vector<int16_t> d;
  static const Waves& get() { static const Waves w; return w; }
  float read (int tab, float col, int lev, float ph) const { // ph 0..1, kubisch in der Phase, linear im Bild
    const float fr = col * (Frames - 1); const int f = std::min ((int) fr, Frames - 2); const int n = sizeOf (lev), m = n - 1; const float x = ph * (float) n; const int i = (int) x; const float t = x - (float) i;
    const int16_t* a = d.data() + (size_t) ((tab * Frames + f) * Stride + offOf (lev)); const int16_t* b = a + Stride; const int i0 = (i - 1) & m, i1 = i & m, i2 = (i + 1) & m, i3 = (i + 2) & m;
    const float c0 = -.5f * t + t * t - .5f * t * t * t, c1 = 1 - 2.5f * t * t + 1.5f * t * t * t, c2 = .5f * t + 2 * t * t - 1.5f * t * t * t, c3 = -.5f * t * t + .5f * t * t * t, g = fr - (float) f;
    return ((c0 * a[i0] + c1 * a[i1] + c2 * a[i2] + c3 * a[i3]) * (1 - g) + (c0 * b[i0] + c1 * b[i1] + c2 * b[i2] + c3 * b[i3]) * g) * (1.f / 32767);
  }
private:
  static constexpr double pi2 = 6.283185307179586;
  static void fft (double* re, double* im, int n, bool inv) {
    for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); } }
    for (int len = 2; len <= n; len <<= 1) { const double a = pi2 / len * (inv ? 1 : -1), wr = std::cos (a), wi = std::sin (a); for (int i = 0; i < n; i += len) { double cr = 1, ci = 0; for (int k = 0; k < len / 2; ++k) { const int p = i + k, q = p + len / 2; const double xr = re[q] * cr - im[q] * ci, xi = re[q] * ci + im[q] * cr; re[q] = re[p] - xr; im[q] = im[p] - xi; re[p] += xr; im[p] += xi; const double t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t; } } }
  }
  static double rnd (uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (double) (s & 0xffffff) / 0xffffff; }
  static double tri (double p) { p -= std::floor (p); return p < .25 ? 4 * p : p < .75 ? 2 - 4 * p : 4 * p - 4; }
  static double frac (double p) { return p - std::floor (p); }
  static double shape (int k, double p, double t) { // Zeitbereich
    const int v = k % 4;
    switch (k / 4) {
      case 0: { const double g = 1 + t * 6; if (v == 0) return std::sin (g * 1.5707963 * std::sin (pi2 * p)); if (v == 1) return tri (.25 * g * tri (p)); if (v == 2) { double x = std::sin (pi2 * p); for (int i = 0; i < 3; ++i) x = x * (1 + t) - t * 1.333 * x * x * x; return x; } return std::sin (g * 1.5707963 * (std::sin (pi2 * p) + t * .4)); }
      case 1: { const double m = .5 - t * .47; if (v == 0) return -std::cos (pi2 * (p < m ? p * .5 / m : .5 + (p - m) * .5 / (1 - m))); if (v == 1) { const double q = frac (p * 2), h = p < .5 ? 0 : .5, w = std::max (.03, 1 - t * .97); return -std::cos (pi2 * (h + std::min (1., q / w) * .5)); } if (v == 2) { const double w = 1 - t * .93; return p < w ? -std::cos (pi2 * p / w) : -1; } return (1 - p) * std::sin (pi2 * p * (1 + t * 15)); }
      case 2: { const double q = frac (p * (1 + t * 7)), win = std::min (1., (1 - p) * 24); if (v == 0) return (1 - 2 * q) * win; if (v == 1) return std::sin (pi2 * q) * win; if (v == 2) return (q < .5 ? 1 : -1) * win; return tri (q) * win; }
      case 3: { static const double r[] = { 1, 2, 3, 1 }; const double m = std::sin (pi2 * p * r[v]) * t * 5; return v < 3 ? std::sin (pi2 * p + m) : std::sin (pi2 * p + m * .6 + t * 2 * std::sin (pi2 * p * 4 + m * .5)); }
      case 9: { if (v == 0) { const double s = std::exp2 (6 - t * 5.2); return std::round (std::sin (pi2 * p) * s) / s; } if (v == 1) { const double s = std::floor (64 * std::exp2 (-t * 5) + 1); return 1 - 2 * std::floor (p * s) / s; }
        if (v == 2) { const int n = 16, i = (int) (p * n); static const double a[16] = { .2, .9, .5, -.3, .7, 1, -.1, -.8, -.4, .3, -1, -.6, .1, -.9, .4, -.2 }; const double b = std::sin (pi2 * (i + .5) / n); return b * (1 - t) + a[i] * t; }
        const int a = (int) (p * 255), b = (int) (frac (p * (1 + std::floor (t * 7))) * 255 * t); return (a ^ b) / 127.5 - 1; }
      default: return 0;
    }
  }
  static void spectrum (int k, double t, double* a, double* ph) { // Obertoene direkt
    const int v = k % 4, fam = k / 4; for (int h = 1; h <= H; ++h) { double x = 0; const double L = std::log2 ((double) h);
      const auto peak = [] (double f, double c, double w) { const double z = (f - c) / w; return std::exp (-z * z); };
      if (fam == 4) { static const double F[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } }; const double q = t * 4; const int i = std::min (3, (int) q); const double u = q - i, base = v == 0 ? 82 : v == 1 ? 165 : v == 2 ? 130 : 55, sc = v == 1 ? 1.17 : 1, w = v == 2 ? 190 : v == 3 ? 70 : 110, f = h * base;
        for (int j = 0; j < 3; ++j) x += peak (f, (F[i][j] * (1 - u) + F[i + 1][j] * u) * sc, w * (1 + j * .35)) * (j == 0 ? 1 : j == 1 ? .6 : .32); x += .03 / h; if (v == 3) x += h % 2 ? .1 / std::sqrt (h) : 0; }
      else if (fam == 5) { static const int bar[9] = { 1, 2, 3, 4, 6, 8, 10, 12, 16 }; for (int j = 0; j < 9; ++j) if (h == bar[j]) { const double open = lim (t * 9 - j + 1, 0., 1.); x = open * (v == 0 ? .9 : v == 1 ? 1. / (1 + j) : v == 2 ? (j % 2 ? .3 : .8) : (j == 0 || j > 5 ? .8 : .15)); } if (v == 2) x += t * .4 / h * (h % 2); }
      else if (fam == 6) { static const int P[4][8] = { { 1, 3, 7, 12, 19, 27, 36, 48 }, { 2, 5, 6, 9, 13, 17, 22, 31 }, { 1, 4, 11, 21, 34, 50, 69, 91 }, { 1, 2, 8, 9, 23, 24, 45, 46 } }; for (int j = 0; j < 8; ++j) if (h == P[v][j]) x = std::exp (-j * (1.7 - t * 1.5)) * (.75 + .25 * std::cos (j * 2.1 + t * 9)); }
      else if (fam == 7) { const double c = v == 0 ? .5 + .5 * std::cos (h * t * 2.2) : v == 1 ? .5 + .5 * std::cos (h * (.3 + t * 5)) : v == 2 ? (h % 2 ? .5 + .5 * std::cos (h * t * 1.6) : t * .2) : std::pow (std::fabs (std::sin (h * (.35 + t * 1.2))), 3); x = c / h; if (h == 1) x = std::max (x, .35); }
      else if (fam == 8) { const double c = t * 6.2; if (v == 0) x = peak (L, c, .45) + (h == 1 ? .5 : .12 / h); if (v == 1) x = peak (L, c * .6, .3) + .7 * peak (L, 1.5 + c * .8, .3) + (h == 1 ? .4 : 0); if (v == 2) x = 1. / h / (1 + std::pow (h / std::exp2 (t * 7.5), 4)); if (v == 3) x = 1. / h * (1 - .97 / (1 + std::pow (h / std::exp2 (t * 5), 4))) + (h == 1 ? .25 : 0); }
      else if (fam == 10) { uint32_t s = (uint32_t) (h * 7919 + v * 104729 + 17); double r[6]; for (double& z : r) z = std::pow (rnd (s), 3.); const double q = t * 5; const int i = std::min (4, (int) q); const double u = q - i; x = (r[i] * (1 - u) + r[i + 1] * u) / std::pow (h, v == 0 ? 1.1 : v == 1 ? .8 : v == 2 ? .6 : .95) + (h == 1 ? .25 : 0); if (h > (v == 2 ? 40 : 90)) x *= .3; }
      else if (fam == 11) { static const int S[4][4] = { { 4, 5, 6, 8 }, { 10, 12, 15, 20 }, { 2, 3, 4, 6 }, { 4, 5, 6, 7 } }; for (int j = 0; j < 4; ++j) if (h % S[v][j] == 0) { const int n = h / S[v][j]; x += 1. / n / (1 + std::pow (n / (1 + t * 14), 4)) * (j == 0 ? 1 : .75); } }
      a[h] = x; uint32_t s = (uint32_t) (h * 2654435 + k * 31); ph[h] = fam == 4 || fam == 10 || fam == 11 ? rnd (s) * pi2 : 0; }
  }
  Waves() : d ((size_t) (Tables * Frames * Stride)) {
    constexpr int N = 2048; std::vector<double> re (N), im (N), cr (H + 1), ci (H + 1), a (H + 1), p (H + 1);
    for (int k = 0; k < Tables; ++k) for (int f = 0; f < Frames; ++f) {
      const double t = (double) f / (Frames - 1); const int fam = k / 4;
      if (fam < 4 || fam == 9) { for (int i = 0; i < N; ++i) { re[(size_t) i] = shape (k, (double) i / N, t); im[(size_t) i] = 0; } fft (re.data(), im.data(), N, false); for (size_t h = 1; h <= H; ++h) { cr[h] = re[h] / N; ci[h] = im[h] / N; } }
      else { spectrum (k, t, a.data(), p.data()); for (size_t h = 1; h <= H; ++h) { cr[h] = a[h] * std::sin (p[h]) * .5; ci[h] = -a[h] * std::cos (p[h]) * .5; } }
      double e = 0; for (size_t h = 1; h <= H; ++h) e += cr[h] * cr[h] + ci[h] * ci[h]; double g = e > 1e-12 ? .32 / std::sqrt (2 * e) : 0;
      for (int l = 0; l < Levels; ++l) { const int n = sizeOf (l), hm = H >> l; std::fill (re.begin(), re.begin() + n, 0.); std::fill (im.begin(), im.begin() + n, 0.);
        for (int h = 1; h <= hm; ++h) { const size_t u = (size_t) h, w = (size_t) (n - h); const double z = h > hm * 3 / 4 ? .5 + .5 * std::cos (3.14159265 * (h - hm * .75) / (hm * .25 + 1)) : 1; re[u] = cr[u] * z; im[u] = ci[u] * z; re[w] = re[u]; im[w] = -im[u]; }
        fft (re.data(), im.data(), n, true); if (l == 0) { double pk = 0; for (int i = 0; i < n; ++i) pk = std::max (pk, std::fabs (re[(size_t) i])); if (pk * g > .82) g = .82 / pk; }
        auto* o = d.data() + (size_t) ((k * Frames + f) * Stride + offOf (l)); for (int i = 0; i < n; ++i) o[i] = (int16_t) lim (re[(size_t) i] * g * 32767, -32767., 32767.); }
    }
  }
};
}
