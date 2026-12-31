// Gratwerk – kleine Mathebibliothek ohne Abhängigkeiten (läuft nativ und als WebAssembly)
#pragma once
#include <stdint.h>
#ifdef _MSC_VER
 #include <math.h>
 #include <string.h>
 #define __builtin_floorf floorf
 #define __builtin_fabsf fabsf
 #define __builtin_sqrtf sqrtf
 #define __builtin_memset memset
#endif
namespace gw {
constexpr float PI = 3.14159265358979f;
inline float ffloor (float x) { return __builtin_floorf (x); }
inline float fabsv (float x) { return __builtin_fabsf (x); }
inline float fsqrt (float x) { return __builtin_sqrtf (x); }
inline float fmin2 (float a, float b) { return a < b ? a : b; }
inline float fmax2 (float a, float b) { return a > b ? a : b; }
inline float clampf (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }
inline float frac (float x) { return x - ffloor (x); }
// Sinus, Argument in Umdrehungen
inline float sinT (float t)
{
    t -= ffloor (t + 0.5f);
    if (t > 0.25f) t = 0.5f - t; else if (t < -0.25f) t = -0.5f - t;
    const float x = t * 2.0f * PI, x2 = x * x;
    return x * (1.0f + x2 * (-1.6666667e-1f + x2 * (8.3333310e-3f + x2 * (-1.9840874e-4f + x2 * 2.7525562e-6f))));
}
inline float cosT (float t) { return sinT (t + 0.25f); }
inline float sinR (float r) { return sinT (r / (2.0f * PI)); }
inline float cosR (float r) { return cosT (r / (2.0f * PI)); }
union FI { float f; int32_t i; };
inline float exp2v (float x)
{
    x = clampf (x, -100.0f, 100.0f);
    const float fl = ffloor (x), r = x - fl;
    FI u; u.i = ((int32_t) fl + 127) << 23;
    return u.f * (1.0f + r * (0.69314718f + r * (0.24022651f + r * (0.05550411f + r * (0.00961813f + r * 0.00133336f)))));
}
inline float log2v (float x)
{
    FI u; u.f = fmax2 (x, 1e-30f);
    int e = ((u.i >> 23) & 255) - 127;
    u.i = (u.i & 0x7fffff) | 0x3f800000;
    float m = u.f; if (m > 1.41421356f) { m *= 0.5f; ++e; }
    const float z = (m - 1.0f) / (m + 1.0f), z2 = z * z;
    return (float) e + 2.88539008f * z * (1.0f + z2 * (0.33333333f + z2 * (0.2f + z2 * 0.14285714f)));
}
inline float expv (float x) { return exp2v (x * 1.44269504f); }
inline float powv (float a, float b) { return a <= 0.0f ? 0.0f : exp2v (b * log2v (a)); }
inline float tanhv (float x)
{
    x = clampf (x, -4.97f, 4.97f); const float x2 = x * x;
    return x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2))) / (135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f)));
}
inline float atan2v (float y, float x)
{
    const float ax = fabsv (x), ay = fabsv (y), mx = fmax2 (ax, ay);
    if (mx < 1e-12f) return 0.0f;
    const float a = fmin2 (ax, ay) / mx, s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax) r = PI * 0.5f - r;
    if (x < 0) r = PI - r;
    return y < 0 ? -r : r;
}
inline float smooth (float t) { return t * t * (3.0f - 2.0f * t); }
struct Rng { uint32_t s = 0x9E3779B9u; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); } float bi() { return uni() * 2.0f - 1.0f; } };
}
