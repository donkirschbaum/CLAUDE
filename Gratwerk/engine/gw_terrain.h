// Gratwerk – Gelände (Höhenfelder) und Wege (geschlossene Bahnen)
#pragma once
#include "gw_math.h"
namespace gw {
constexpr int TN = 256, NTERR = 28, NPROC = 24, NPATH = 18, PN = 1024;

inline float hash2 (int x, int y, uint32_t seed)
{ uint32_t h = (uint32_t) x * 374761393u + (uint32_t) y * 668265263u + seed * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (float) (h & 0xffffff) / 8388607.5f - 1.0f; }
inline float vnoise (float x, float y, uint32_t s)
{ const float fx = ffloor (x), fy = ffloor (y); const int ix = (int) fx, iy = (int) fy; const float u = smooth (x - fx), v = smooth (y - fy);
  return lerp (lerp (hash2 (ix, iy, s), hash2 (ix + 1, iy, s), u), lerp (hash2 (ix, iy + 1, s), hash2 (ix + 1, iy + 1, s), u), v); }
inline float fbm (float x, float y, int oct, uint32_t s) { float a = 0.5f, r = 0; for (int i = 0; i < oct; ++i) { r += a * vnoise (x, y, s + (uint32_t) i); x *= 2.03f; y *= 2.03f; a *= 0.5f; } return r; }

inline float terrainFn (int t, float x, float y)
{
    const float r = fsqrt (x * x + y * y), a = atan2v (y, x) / (2 * PI);
    switch (t) {
    case 0:  return sinT (x * 1.0f) * cosT (y * 1.0f);
    case 1:  { const float w = x * 2.2f + 0.35f * sinT (y * 0.8f); const float p = frac (w); return (p < 0.75f ? smooth (p / 0.75f) : smooth ((1 - p) / 0.25f)) + 0.2f * sinT (y * 1.5f); }
    case 2:  { const float d = r / 0.55f; return d < 1 ? d * d * 1.4f - 0.7f : 0.7f * expv (-(d - 1) * 4.0f) + 0.08f * fbm (x * 6, y * 6, 3, 3); }
    case 3:  { float n = 0, am = 0.6f, fx = x * 2, fy = y * 2; for (int i = 0; i < 5; ++i) { n += am * (1 - 2 * fabsv (vnoise (fx, fy, 11 + i))); fx *= 2.1f; fy *= 2.1f; am *= 0.48f; } return n; }
    case 4:  return fbm (x * 1.8f + 3, y * 1.8f - 2, 3, 21);
    case 5:  { const float n = fbm (x * 1.6f, y * 1.6f + 9, 4, 31) * 5; const float f = ffloor (n); return (f + smooth (clampf ((n - f - 0.6f) * 2.5f, 0, 1))) * 0.2f; }
    case 6:  return cosT (r * 3.2f) * expv (-r * 1.1f);
    case 7:  return x * x - y * y + 0.5f * x * y;
    case 8:  { const float n = (x * 0.8f + y * 0.6f) * 5; const float f = ffloor (n); return (f + smooth (clampf ((n - f) * 4 - 1.5f, 0, 1))) * 0.2f; }
    case 9:  return tanhv (4 * sinT (x * 1.5f) * sinT (y * 1.5f));
    case 10: { float d1 = 9, d2 = 9; const float px = x * 3, py = y * 3; const int ix = (int) ffloor (px), iy = (int) ffloor (py); float h = 0;
               for (int j = -1; j < 2; ++j) for (int i = -1; i < 2; ++i) { const float qx = ix + i + 0.5f + 0.42f * hash2 (ix + i, iy + j, 5) - px, qy = iy + j + 0.5f + 0.42f * hash2 (ix + i, iy + j, 6) - py;
                 const float d = fsqrt (qx * qx + qy * qy); if (d < d1) { d2 = d1; d1 = d; h = hash2 (ix + i, iy + j, 7); } else if (d < d2) d2 = d; }
               return h * smooth (clampf ((d2 - d1) * 5, 0, 1)); }
    case 11: return sinT (a * 3 + r * 2.5f) * smooth (clampf (r * 4, 0, 1));
    case 12: { const float d1 = fsqrt ((x - .5f) * (x - .5f) + (y - .2f) * (y - .2f)), d2 = fsqrt ((x + .45f) * (x + .45f) + (y + .35f) * (y + .35f)); return cosT (d1 * 4) + cosT (d2 * 5); }
    case 13: { const float b = sinT (x * 2.5f + 0.25f * ffloor (y * 2.5f)) * sinT (y * 2.5f); return b * b * 2 - 1; }
    case 14: { const float qx = fbm (x * 1.5f, y * 1.5f, 3, 41), qy = fbm (x * 1.5f + 5, y * 1.5f + 1, 3, 42); return fbm (x * 1.5f + 3 * qx, y * 1.5f + 3 * qy, 3, 43); }
    case 15: return 1 - 2 * fabsv (sinT (x * 1.2f + 0.4f * sinT (y * 0.7f)));
    case 16: { const float c = sinT (y * 0.6f) * 0.3f; float h = 0; for (int i = 0; i < 4; ++i) { const float d = x - c * (i - 1.5f) * 1.6f; h -= expv (-d * d * 60.0f); } return h + 0.3f * y + 0.2f * fbm (x * 4, y * 4, 2, 51); }
    case 17: { float h = 0; for (int i = 1; i < 8; ++i) h += sinT (x * 0.5f * i + y * 0.13f * i * i) / i; return h; }
    case 18: return cosT (a * 7) * sinT (r * 1.5f);
    case 19: return tanhv (9 * (x + 0.3f * sinT (y * 1.1f))) + 0.35f * sinT (y * 2.0f);
    case 20: { float h = 0; for (int i = 0; i < 14; ++i) { const float cx = hash2 (i, 1, 61), cy = hash2 (i, 2, 61), w = 40 + 90 * fabsv (hash2 (i, 3, 61)); h += hash2 (i, 4, 61) * expv (-w * ((x - cx) * (x - cx) + (y - cy) * (y - cy))); } return h; }
    case 21: return sinT ((x + 1.1f) * (x + 1.1f) * 1.8f + 0.3f * sinT (y));
    case 22: { const float d = x * 1.5f + 0.5f * y; return 2 * frac (d) - 1 + 0.3f * sinT (y * 2); }
    default: { const float n = 2.6f * (sinT (x * 0.7f + 0.2f) + fbm (x * 1.4f, y * 1.4f, 2, 71)); return sinT (n * 0.6f); }
    }
}

struct Tables
{
    float h[NTERR][(TN + 1) * (TN + 1)];
    float px[NPATH][PN + 1], py[NPATH][PN + 1];
    float tw[2048 * 2];
    bool ready = false;

    static void normalise (float* d)
    {
        const int n = (TN + 1) * (TN + 1); double m = 0; for (int i = 0; i < n; ++i) m += d[i]; m /= n;
        float pk = 1e-6f; for (int i = 0; i < n; ++i) { d[i] -= (float) m; pk = fmax2 (pk, fabsv (d[i])); }
        for (int i = 0; i < n; ++i) d[i] /= pk;
    }
    void init()
    {
        if (ready) return;
        for (int t = 0; t < NTERR; ++t) {
            for (int j = 0; j <= TN; ++j) for (int i = 0; i <= TN; ++i)
                h[t][j * (TN + 1) + i] = terrainFn (t < NPROC ? t : (t - NPROC) * 5 + 4, i * 2.0f / TN - 1, j * 2.0f / TN - 1);
            normalise (h[t]);
        }
        for (int p = 0; p < NPATH; ++p) {
            float mx = 1e-6f;
            for (int i = 0; i <= PN; ++i) { pathFn (p, (float) (i % PN) / PN, px[p][i], py[p][i]); mx = fmax2 (mx, fmax2 (fabsv (px[p][i]), fabsv (py[p][i]))); }
            for (int i = 0; i <= PN; ++i) { px[p][i] /= mx; py[p][i] /= mx; }
        }
        for (int i = 0; i < 2048; ++i) { tw[2 * i] = cosT (i / 2048.0f); tw[2 * i + 1] = sinT (i / 2048.0f); }
        ready = true;
    }
    // Eigenes Gelände: 256×256 Werte 0..255
    void setUser (int slot, const uint8_t* px8)
    {
        if (slot < 0 || slot > 3) return; float* d = h[NPROC + slot];
        for (int j = 0; j <= TN; ++j) for (int i = 0; i <= TN; ++i) { const int x = i > 255 ? 255 : i, y = j > 255 ? 255 : j; d[j * (TN + 1) + i] = px8[y * 256 + x] / 127.5f - 1; }
        normalise (d);
    }
    static float tri (float t) { t = frac (t); return t < 0.25f ? 4 * t : (t < 0.75f ? 2 - 4 * t : 4 * t - 4); }
    static void poly (int n, int skip, float t, float& x, float& y)
    { const float f = t * n; const int k = (int) ffloor (f); const float u = f - k; const float a0 = (float) (k * skip) / n + 0.25f, a1 = (float) ((k + 1) * skip) / n + 0.25f; x = lerp (cosT (a0), cosT (a1), u); y = lerp (sinT (a0), sinT (a1), u); }
    static void pathFn (int p, float t, float& x, float& y)
    {
        const float c = cosT (t), s = sinT (t); float r;
        switch (p) {
        case 0: x = c; y = s; break;
        case 1: x = c; y = 0.35f * s; break;
        case 2: x = s; y = sinT (2 * t) * 0.6f; break;
        case 3: x = tri (t + 0.25f); y = 0; break;
        case 4: poly (4, 1, t, x, y); break;
        case 5: poly (3, 1, t, x, y); break;
        case 6: poly (5, 2, t, x, y); break;
        case 7: r = cosT (1.5f * t * 2); x = r * c; y = r * s; break;
        case 8: r = 0.65f + 0.35f * cosT (6 * t); x = r * c; y = r * s; break;
        case 9: r = 1 - c; x = r * c + 0.7f; y = r * s; break;
        case 10: x = sinT (3 * t); y = sinT (2 * t + 0.125f); break;
        case 11: x = sinT (5 * t); y = sinT (4 * t + 0.09f); break;
        case 12: r = 0.8f + 0.2f * tanhv (5 * sinT (9 * t)); x = r * c; y = r * s; break;
        case 13: x = c * c * c; y = s * s * s; break;
        case 14: x = c; y = s * sinT (t * 0.5f) * sinT (t * 0.5f); break;
        case 15: { const float u = t < 0.5f ? 2 * t : 2 - 2 * t; const float a = 3 * u; x = u * cosT (a); y = (t < 0.5f ? 1.0f : -1.0f) * u * sinT (a); break; }
        case 16: x = tri (t + 0.25f); y = 0.45f * tri (7 * t); break;
        default: x = c + 0.45f * sinT (2 * t + .3f) + 0.3f * cosT (3 * t + .1f) + 0.12f * sinT (7 * t); y = s + 0.4f * cosT (2 * t + .6f) - 0.25f * sinT (5 * t + .2f) + 0.1f * cosT (8 * t); break;
        }
    }
    // Koordinaten außerhalb des Geländes werden am Rand gespiegelt -> immer stetig
    static float mirror (float v) { v = (v + 1) * 0.25f; v -= ffloor (v); return (v < 0.5f ? v : 1 - v) * 2 * TN; }
    inline float at (int t, float x, float y) const
    {
        const float fx = mirror (x), fy = mirror (y); int ix = (int) fx, iy = (int) fy; if (ix >= TN) ix = TN - 1; if (iy >= TN) iy = TN - 1;
        const float u = fx - ix, v = fy - iy; const float* d = h[t] + iy * (TN + 1) + ix;
        return lerp (lerp (d[0], d[1], u), lerp (d[TN + 1], d[TN + 2], u), v);
    }
};
}
