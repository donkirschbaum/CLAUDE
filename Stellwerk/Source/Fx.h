#pragma once
// STELLWERK - Effekte. Jeder Platz hat einen eigenen Puffer, den sich alle Effekttypen teilen.
#include "Params.h"
#include <vector>
namespace sw {
constexpr int CH = 32; constexpr float PI2 = 6.28318530718f;
inline float clampf (float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat (float x) { x = clampf (x, -3.f, 3.f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float hz (float c) { return 18.f * std::exp2 (c * 10.1f); }
struct Rng { uint32_t s = 0x9e3779b9; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float uni() { return (float) (next() >> 8) * (1.f / 16777216.f); } float bi() { return uni() * 2 - 1; } };
struct Svf { float a = 0, b = 0; inline void step (float x, float g, float k, float& lp, float& bp, float& hp) { const float h = (x - (k + g) * a - b) / (1 + g * (g + k)); const float bb = g * h + a; a = g * h + bb; const float l = g * bb + b; b = g * bb + l; lp = l; bp = bb; hp = h; } };
struct Filter
{
    Svf s[2][3];
    void reset() { for (auto& c : s) for (auto& f : c) f = Svf(); }
    void run (int type, float hzv, float res, float sr, float* L, float* R, int n)
    {
        if (type == 0) return; float* ch[2] = { L, R };
        if (type == 7)      // Vokalfilter: Cutoff wandert durch A E I O U
        {
            static const float F[5][3] = { {800,1150,2900}, {400,1600,2700}, {300,2300,3000}, {450,800,2830}, {325,700,2530} }; const float x = clampf (std::log2 (hzv / 18.f) / 10.1f, 0, 1) * 3.999f; const int i = (int) x; const float fr = x - (float) i; float g[3]; for (int j = 0; j < 3; ++j) g[j] = std::tan (3.14159265f * std::min (.45f, (F[i][j] * (1 - fr) + F[i + 1][j] * fr) / sr)); const float k = .32f - res * .26f; const float amp[3] = { 1, .75f, .5f };
            for (int c = 0; c < 2; ++c) for (int q = 0; q < n; ++q) { const float in = ch[c][q]; float o = 0; for (int j = 0; j < 3; ++j) { float l, b, h; s[c][j].step (in, g[j], k, l, b, h); o += b * k * amp[j]; } ch[c][q] = o * 2.2f + in * .08f; } return;
        }
        const float g = std::tan (3.14159265f * clampf (hzv / sr, .0002f, .46f)); const bool two = type == 1 || type == 5; const float k = two ? 1.85f - res * 1.72f : 1.9f - res * 1.82f, k2 = two ? 1.2f - res * .35f : k, comp = 1 + res * .35f;
        for (int c = 0; c < 2; ++c) { auto& a = s[c][0]; auto& d = s[c][1]; float* x = ch[c]; float l, b, h;
            switch (type) {
                case 1: for (int i = 0; i < n; ++i) { a.step (x[i], g, k, l, b, h); d.step (sat (l * .8f) * 1.25f, g, k2, l, b, h); x[i] = l * comp; } break; case 2: for (int i = 0; i < n; ++i) { a.step (x[i], g, k, l, b, h); x[i] = l; } break;
                case 3: for (int i = 0; i < n; ++i) { a.step (x[i], g, k, l, b, h); x[i] = b * (.6f + k * .5f); } break; case 4: for (int i = 0; i < n; ++i) { a.step (x[i], g, k, l, b, h); x[i] = h; } break;
                case 5: for (int i = 0; i < n; ++i) { a.step (x[i], g, k, l, b, h); d.step (h, g, k2, l, b, h); x[i] = h; } break; case 6: for (int i = 0; i < n; ++i) { a.step (x[i], g, k, l, b, h); x[i] = l + h; } break; } }
        for (auto& c : s) for (auto& f : c) { if (! (std::abs (f.a) < 40)) f = Svf(); }
    }
};
struct Ctx { float sr = 48000, bpm = 120; double pos = 0; bool run = false; float duck = 9; };      // duck: Sekunden seit dem letzten Schlag von Track 1
inline const float echoT[11] = { .125f, 1 / 6.f, .25f, 1 / 3.f, .375f, .5f, 2 / 3.f, .75f, 1, 1.5f, 2 };
inline const float gateT[8] = { 4, 2, 1, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f };
struct Fx
{
    std::vector<float> b; int cap = 0, type = 0, w = 0; float z[40] = {}, len[8] = {}, dl = 0, pa = 0, pb = 0, pm = 0; double ph = 0, ph2 = 0; Rng rng; bool dirty = false;
    void prepare (float sr) { cap = (int) (sr * 2) + 64; b.assign ((size_t) cap * 2, 0.f); type = 0; clear(); }
    void clear() { if (dirty) std::fill (b.begin(), b.end(), 0.f); dirty = false; std::fill (z, z + 40, 0.f); std::fill (len, len + 8, 0.f); w = 0; dl = 0; ph = 0; }
    float rd (const float* q, int size, float d) const { d = clampf (d, 1, (float) size - 3); float x = (float) w - d; int i = (int) std::floor (x); const float f = x - (float) i; i %= size; if (i < 0) i += size; int j = i + 1; if (j >= size) j = 0; return q[i] + (q[j] - q[i]) * f; }
    void run (int t, float a, float bb, float m, float* L, float* R, int n, const Ctx& c)
    {
        if (t != type) { type = t; clear(); pa = a; pb = bb; pm = m; } if (t == 0) return; pa += (a - pa) * .15f; pb += (bb - pb) * .15f; const float m0 = pm; pm += (m - pm) * .25f; const float dm = (pm - m0) / (float) n, sr = c.sr; float mx = m0; float* B0 = b.data(); float* B1 = b.data() + cap;
        auto wrap = [&] { if (++w >= cap) w = 0; };
        switch (t)
        {
            case 1: { const float g = std::exp2 (pa * 6.5f), out = 1 / std::pow (g, .62f), fc = 1 - std::exp (-PI2 * hz (.45f + pb * .55f) / sr), bias = .12f * pa; for (int i = 0; i < n; ++i, mx += dm) { float* x[2] = { L + i, R + i }; for (int k = 0; k < 2; ++k) { const float d = *x[k]; float y = (sat (d * g + bias) - sat (bias)) * out * 1.25f; z[k * 2 + 4] += (y - z[k * 2 + 4]) * .0012f; y -= z[k * 2 + 4]; z[k] += (y - z[k]) * fc; *x[k] = d + (z[k] - d) * mx; } } break; }
            case 2: { const float q = std::exp2 (1 + (1 - pa) * 11), st = std::exp2 (-pb * 5.5f); for (int i = 0; i < n; ++i, mx += dm) { ph += st; if (ph >= 1) { ph -= std::floor (ph); z[0] = std::round (L[i] * q) / q; z[1] = std::round (R[i] * q) / q; } L[i] += (z[0] - L[i]) * mx; R[i] += (z[1] - R[i]) * mx; } break; }
            case 3: { dirty = true; const double inc = (.05 + pa * pa * 5) / sr; const float d = pb * .0045f * sr, base = .009f * sr; for (int i = 0; i < n; ++i, mx += dm) { B0[w] = L[i]; B1[w] = R[i]; ph += inc; if (ph >= 1) ph -= 1; const float p1 = (float) ph; auto s3 = [] (float x) { x -= std::floor (x); x = 4 * std::abs (x - .5f) - 1; return x * (1.5f - .5f * x * x); }; const float l = rd (B0, cap, base + d * (1 + s3 (p1))) + .7f * rd (B1, cap, base * 1.4f + d * (1 + s3 (p1 + .33f))), r = rd (B1, cap, base * 1.1f + d * (1 + s3 (p1 + .5f))) + .7f * rd (B0, cap, base * 1.6f + d * (1 + s3 (p1 + .8f))); wrap(); L[i] += (l * .72f - L[i] * .35f) * mx; R[i] += (r * .72f - R[i] * .35f) * mx; } break; }
            case 4: { const double inc = (.03 + pa * pa * 4) / sr; const float fb = pb * .82f; ph += inc * n; ph -= std::floor (ph); float g[2]; for (int k = 0; k < 2; ++k) { const float f = 260 * std::exp2 (2.2f + 2.2f * std::sin (PI2 * ((float) ph + k * .22f))); const float q = std::tan (3.14159f * std::min (.45f, f / sr)); g[k] = (q - 1) / (q + 1); }
                for (int i = 0; i < n; ++i, mx += dm) { float* x[2] = { L + i, R + i }; for (int k = 0; k < 2; ++k) { float* s = z + k * 10; float y = *x[k] + s[9] * fb; for (int j = 0; j < 6; ++j) { const float o = g[k] * y + s[j]; s[j] = y - g[k] * o; y = o; } s[9] = sat (y); *x[k] += y * mx * .9f - *x[k] * mx * .15f; } } break; }
            case 5: { dirty = true; const double inc = (.03 + pa * pa * 3) / sr; const float fb = pb * .9f; for (int i = 0; i < n; ++i, mx += dm) { ph += inc; if (ph >= 1) ph -= 1; const float s1 = 4 * std::abs ((float) ph - .5f) - 1, s2 = 4 * std::abs ((float) std::fmod (ph + .25, 1.0) - .5f) - 1; const float l = rd (B0, cap, sr * (.0006f + .0028f * (1 + s1))), r = rd (B1, cap, sr * (.0006f + .0028f * (1 + s2))); B0[w] = sat (L[i] + l * fb); B1[w] = sat (R[i] + r * fb); wrap(); L[i] += l * mx * .85f; R[i] += r * mx * .85f; } break; }
            case 6: { dirty = true; const float tgt = std::min ((float) cap - 8, echoT[(int) (clampf (pa, 0, 1) * 10.99f)] * 60 / c.bpm * sr), fb = pb * 1.02f, lp = 1 - std::exp (-PI2 * 4200 / sr), hp = 1 - std::exp (-PI2 * 160 / sr); if (dl < 1) dl = tgt;
                for (int i = 0; i < n; ++i, mx += dm) { dl += (tgt - dl) * .0006f; ph += .7 / sr; if (ph >= 1) ph -= 1; const float wob = 1 + .0012f * std::sin (PI2 * (float) ph); float l = rd (B0, cap, dl * wob), r = rd (B1, cap, dl * wob); auto tone = [&] (float x, float* s) { s[0] += (x - s[0]) * lp; s[1] += (s[0] - s[1]) * hp; return s[0] - s[1]; }; const float fl = tone (l, z), fr = tone (r, z + 2); const float in = (L[i] + R[i]) * .5f; B0[w] = sat (in * .85f + L[i] * .15f + fr * fb); B1[w] = sat (R[i] * .15f + fl * std::max (fb, .35f)); wrap(); L[i] = L[i] * std::min (1.f, 2 - 2 * mx) + l * std::min (1.f, 2 * mx); R[i] = R[i] * std::min (1.f, 2 - 2 * mx) + r * std::min (1.f, 2 * mx); } break; }
            case 7: case 8: hall (t == 8, L, R, n, mx, dm, sr); break;
            case 9: { const float th = std::pow (10.f, -(4 + pa * 30) / 20), at = 1 - std::exp (-1 / (sr * .004f)), re = 1 - std::exp (-1 / (sr * (.03f + pb * .5f))), mk = std::pow (10.f, pa * 11 / 20); for (int i = 0; i < n; ++i, mx += dm) { const float e = std::max (std::abs (L[i]), std::abs (R[i])); z[0] += (e - z[0]) * (e > z[0] ? at : re); const float g = (z[0] > th ? std::pow (th / z[0], .72f) : 1) * mk; const float q = 1 + (g - 1) * mx; L[i] *= q; R[i] *= q; } break; }
            case 10: { const float rel = .06f + pb * .6f; for (int i = 0; i < n; ++i, mx += dm) { const float u = std::min (1.f, (c.duck + (float) i / sr) / rel), e = u * u * (3 - 2 * u); z[0] += ((1 - pa * (1 - e)) - z[0]) * .012f; const float g = 1 + (z[0] - 1) * mx; L[i] *= g; R[i] *= g; } if (z[1] == 0) { z[0] = 1; z[1] = 1; } break; }
            case 11: { const double inc = 20 * std::exp2 (pa * 7.5) / sr; for (int i = 0; i < n; ++i, mx += dm) { ph += inc * (1 + pb * .02 * std::sin (6.283 * ph2)); ph2 += .3 / sr; if (ph >= 1) ph -= 1; if (ph2 >= 1) ph2 -= 1; const float o = std::sin (PI2 * (float) ph), o2 = std::sin (PI2 * ((float) ph + pb * .25f)); L[i] += (L[i] * o * 1.3f - L[i]) * mx; R[i] += (R[i] * o2 * 1.3f - R[i]) * mx; } break; }
            case 12: { dirty = true; const float f = 440 * std::exp2 ((28 + std::round (pa * 60) - 69) / 12), d = sr / f, fb = .6f + pb * .39f; if (dl < 1) dl = d; for (int i = 0; i < n; ++i, mx += dm) { dl += (d - dl) * .002f; float l = rd (B0, cap, dl), r = rd (B1, cap, dl * 1.003f); z[0] += (l - z[0]) * .55f; z[1] += (r - z[1]) * .55f; B0[w] = sat (L[i] * .5f + z[0] * fb); B1[w] = sat (R[i] * .5f + z[1] * fb); wrap(); L[i] += (l - L[i] * .5f) * mx; R[i] += (r - R[i] * .5f) * mx; } break; }
            case 13: { const float per = gateT[(int) (clampf (pa, 0, 1) * 7.99f)]; const double inc = c.bpm / 60 / per / sr; if (c.run) ph = std::fmod (c.pos / 4 / per, 1.0); const float sh = 1 + pb * pb * 24; for (int i = 0; i < n; ++i, mx += dm) { float s = std::sin (PI2 * (float) ph + .2f) * sh; s = .5f + .5f * clampf (s, -1, 1); z[0] += (s - z[0]) * .02f; ph += inc; if (ph >= 1) ph -= 1; const float g = 1 + (z[0] - 1) * mx; L[i] *= g; R[i] *= g; } break; }
            case 14: { dirty = true; const float dep = pa * pa * .0035f * sr, fc = 1 - std::exp (-PI2 * hz (1 - pb * .42f) / sr), g = 1 + pb * 3; for (int i = 0; i < n; ++i, mx += dm) { ph += .55 / sr; ph2 += 6.3 / sr; if (ph >= 1) ph -= 1; if (ph2 >= 1) ph2 -= 1; z[6] += (rng.bi() - z[6]) * .00015f; const float d = 8 + dep * (1.2f + std::sin (PI2 * (float) ph) + .12f * std::sin (PI2 * (float) ph2)) + std::abs (z[6]) * dep * 6; B0[w] = L[i]; B1[w] = R[i]; float x[2] = { rd (B0, cap, d), rd (B1, cap, d * 1.02f) }; wrap(); for (int k = 0; k < 2; ++k) { x[k] = sat (x[k] * g) / (1 + (g - 1) * .75f) + rng.bi() * .0009f * pb * pb; z[k] += (x[k] - z[k]) * fc; } L[i] += (z[0] - L[i]) * mx; R[i] += (z[1] - R[i]) * mx; } break; }
            case 15: { const float lo = std::pow (10.f, (pa - .5f) * 30 / 20) - 1, hi = std::pow (10.f, (pb - .5f) * 30 / 20) - 1, f1 = 1 - std::exp (-PI2 * 180 / sr), f2 = 1 - std::exp (-PI2 * 3200 / sr); for (int i = 0; i < n; ++i, mx += dm) { float* x[2] = { L + i, R + i }; for (int k = 0; k < 2; ++k) { z[k] += (*x[k] - z[k]) * f1; z[k + 2] += (*x[k] - z[k + 2]) * f2; *x[k] += (z[k] * lo + (*x[k] - z[k + 2]) * hi) * mx; } } break; }
            case 16: { const float wd = pa * 2, f1 = 1 - std::exp (-PI2 * (30 + pb * pb * 400) / sr); for (int i = 0; i < n; ++i, mx += dm) { const float mid = (L[i] + R[i]) * .5f; float sd = (L[i] - R[i]) * .5f; z[0] += (sd - z[0]) * f1; const float s2 = (sd - z[0]) * wd; sd += (s2 - sd) * mx; L[i] = mid + sd; R[i] = mid - sd; } break; }
        }
        for (float& x : z) if (! (std::abs (x) < 50)) x = 0; for (int i = 0; i < n; ++i) { if (! (std::abs (L[i]) < 20)) L[i] = 0; if (! (std::abs (R[i]) < 20)) R[i] = 0; }
    }
    void hall (bool cloud, float* L, float* R, int n, float mx, float dm, float sr)      // 8 Leitungen mit Householder-Kopplung; Cloud speist eine Oktave hoeher zurueck
    {
        dirty = true; const int seg = cap * 2 / 12; static const float ms[8] = { 29.7f, 37.1f, 41.9f, 47.3f, 53.9f, 61.3f, 71.9f, 83.3f }; const float size = .45f + pa * 1.1f, t60 = .25f * std::exp2 (pa * (cloud ? 6.2f : 5.4f)), tone = cloud ? .72f : pb, damp = 1 - std::exp (-PI2 * hz (.58f + tone * .4f) / sr), shim = cloud ? pb * .62f : 0; float g[8], tl[8];
        for (int k = 0; k < 8; ++k) { tl[k] = ms[k] * .001f * sr * size; if (len[k] < 1) len[k] = tl[k]; g[k] = std::pow (10.f, -3 * tl[k] / sr / t60); }
        float* B = b.data(); static const float ap[4] = { .0051f, .0077f, .0109f, .0137f }; int ws = w % seg;
        for (int i = 0; i < n; ++i, mx += dm)
        {
            auto rds = [&] (int s, float d) { d = clampf (d, 1, (float) seg - 3); float x = (float) ws - d; if (x < 0) x += (float) seg; const int k = (int) x; const float f = x - (float) k; const float* q = B + s * seg; return q[k] + (q[k + 1 >= seg ? 0 : k + 1] - q[k]) * f; };
            ph += .31 / sr; if (ph >= 1) ph -= 1; float in[2] = { L[i], R[i] };
            for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) { const int s = 8 + c, h = seg / 2 * k; const int d = (int) (ap[c + k * 2] * sr * 1.3f); float* q = B + s * seg + h; const int hw = ws % (seg / 2); int r = hw - d; if (r < 0) r += seg / 2; const float y = q[r] - .62f * in[c]; q[hw] = in[c] + .62f * y; in[c] = y; }
            float o[8], sum = 0; for (int k = 0; k < 8; ++k) { len[k] += (tl[k] - len[k]) * .0002f; const float md = (k & 1) ? 6.f * std::sin (PI2 * ((float) ph + k * .13f)) : 0; float y = rds (k, len[k] + 8 + md); z[k] += (y - z[k]) * damp; z[k + 8] += (z[k] - z[k + 8]) * .0035f; o[k] = (z[k] - z[k + 8]) * g[k]; sum += o[k]; }
            const float l = o[0] + o[2] + o[4] + o[6], r = o[1] + o[3] + o[5] + o[7]; float up = 0;
            if (cloud) { B[10 * seg + ws] = (l + r) * .5f; ph2 += 1; const float W = seg * .5f; if (ph2 >= W) ph2 -= W; const float d1 = W - (float) ph2, d2 = d1 > W * .5f ? d1 - W * .5f : d1 + W * .5f; auto win = [W] (float d) { return .5f - .5f * std::cos (PI2 * d / W); }; up = (rds (10, d1 + 2) * win (d1) + rds (10, d2 + 2) * win (d2)) * shim; }
            sum *= .25f; for (int k = 0; k < 8; ++k) B[k * seg + ws] = sat ((o[k] - sum + in[k & 1] * .42f + up * .4f) * .7f) * 1.42857f;
            if (++ws >= seg) ws = 0; const float dry = std::min (1.f, 2 - 2 * mx), wet = std::min (1.f, 2 * mx); L[i] = L[i] * dry + (l + up * .4f) * wet * .8f; R[i] = R[i] * dry + (r + up * .4f) * wet * .8f;
        }
        w = ws;
    }
};
}
