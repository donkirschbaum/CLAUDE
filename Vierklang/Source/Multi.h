// VIERKLANG – dritter Oszillator: Rauschen, 2-Operator-FM, acht digitale Modelle
#pragma once
#include "Dsp.h"

namespace vk {

struct Multi {
    float ph = 0, pm = 0, fb = 0, t = 0, hold = 0, holdPh = 1, aux[7] {}, z1 = 0, z2 = 0, lpz = 0;
    Line string; float exc = 0; Rng rng;
    void init(float osr, uint32_t seed) { string.init((int)(osr / 14.f)); rng.s = seed * 7919u + 13u; for (auto& a : aux) a = rng.uni(); }
    void trigger(float osr, float freq, bool hard) { t = 0; exc = osr / std::max(20.f, freq); if (hard) { ph = pm = 0; } }

    static float blep(float p, float dt) {
        if (p < dt) { p /= dt; return p + p - p * p - 1.f; }
        if (p > 1.f - dt) { p = (p - 1.f) / dt; return p * p + p + p + 1.f; }
        return 0;
    }
    static float saw(float p, float dt) { return 2 * p - 1 - blep(p, dt); }
    static float pulse(float p, float pw, float dt) { float q = p + 1 - pw; if (q >= 1) q -= 1; return (p < pw ? 1.f : -1.f) + blep(p, dt) - blep(q, dt); }
    static void adv(float& p, float dt) { p += dt; if (p >= 1) p -= std::floor(p); }

    float noise(int kind, float shape, float freq, float osr) {
        const float n = rng.bi();
        if (kind == 3) {
            holdPh += (200.f * std::pow(120.f, shape)) / osr;
            if (holdPh >= 1) { holdPh -= std::floor(holdPh); hold = n; }
            return hold;
        }
        const float hz = kind == 0 ? 20.f * std::pow(500.f, shape) : kind == 1 ? 60.f * std::pow(300.f, shape) : std::min(freq * 2.f, 14000.f);
        const float g = std::tan(PI * std::min(hz / osr, 0.45f)), k = kind == 2 ? 2.f * std::pow(0.008f, shape) : 1.4f;
        const float a1 = 1.f / (1.f + g * (g + k)), v3 = n - z2, v1 = a1 * (z1 + g * v3), v2 = z2 + g * v1;
        z1 = 2 * v1 - z1; z2 = 2 * v2 - z2;
        if (kind == 0) return n - k * v1 - v2;
        if (kind == 1) return v2 * 1.5f;
        return v1 * (0.5f + k) * (1.f + 3.f * shape);
    }

    float fm(int alg, float shape, float shift, float dt, float osr) {
        // Träger-, Modulatorverhältnis, Feedback, Modulator-Welle(0 Sin,1 Säge,2 Puls), Index, Abklingzeit (0 = aus), 2. Träger
        struct A { float c, m, fb; int w; float idx, dec, c2; };
        static const A al[16] = {
            {1,1,0,0,1.0f,0,0}, {1,2,0.1f,0,1.1f,0,0}, {1,3,0,0,1.2f,0,0}, {1,3.5f,0.15f,0,1.2f,0,0},
            {1,1,0.75f,0,1.2f,0,0}, {1,1,0.5f,1,0.9f,0,0}, {1,2,0.5f,0,1.4f,0,0}, {1,2,0,2,0.6f,0,0},
            {0.5f,1,0.4f,0,1.4f,0,1.005f}, {0.5f,0.5f,0.6f,1,0.8f,0,0.503f}, {2,7.01f,0.2f,0,0.8f,0,0}, {1,11.03f,0.9f,0,0.7f,0,2.004f},
            {1,14,0,0,1.0f,0.35f,1.0f}, {1,3.5f,0.1f,0,2.0f,0.8f,0}, {1,0.501f,0.3f,0,1.6f,-3.f,1.003f}, {1,1,0.2f,0,2.2f,-0.5f,2.0f} };
        const A& a = al[alg];
        t += 1.f / osr;
        const float env = a.dec > 0 ? 0.12f + 0.88f * std::exp(-t / a.dec) : a.dec < 0 ? 1.f - 0.85f * std::exp(t / a.dec) : 1.f;
        const float ratio = a.m + std::round(shift * 16.f) * 0.5f;
        adv(ph, dt * 0.5f); adv(pm, std::min(0.45f, dt * ratio));          // ph läuft eine Oktave tiefer (Verhältnis 0,5 möglich)
        float m = a.w == 0 ? sinp(pm + fb * a.fb * 0.3f) : a.w == 1 ? saw(pm, std::min(0.45f, dt * ratio)) : pulse(pm, 0.5f, std::min(0.45f, dt * ratio));
        m = 0.5f * (m + fb); fb = m;
        const float lim = clampf(0.12f / std::max(0.001f, dt * ratio), 0.1f, 1.f);      // Index bei hohen Noten zurücknehmen
        const float idx = shape * shape * a.idx * 1.6f * env * lim;
        adv(aux[0], dt * (a.c2 > 0 ? a.c2 : 1.f));
        float y = sinp(ph * 2.f * a.c + idx * m);
        if (a.c2 > 0) y = 0.62f * (y + sinp(aux[0] + idx * 0.6f * m));
        return y;
    }

    float wave(int model, float shape, float shift, float dt, float osr) {
        dt = std::min(dt, 0.45f);
        adv(ph, dt); t += 1.f / osr;
        switch (model) {
            case 0: {                                                         // Schwarm: sieben verstimmte Sägen
                static const float de[7] = {0,-0.0195f,0.0199f,-0.0622f,0.0616f,-0.1098f,0.1074f};
                float y = 0; const float amt = shape * shape * 0.9f + 0.02f;
                for (int i = 0; i < 7; ++i) { const float d = dt * (1 + de[i] * amt); adv(aux[i], d); y += saw(aux[i], d) * (i ? 0.35f + 0.5f * shift : 1.f); }
                return y * 0.36f;
            }
            case 1: {                                                         // Orgel: neun Sinus-Register
                static const float ra[9] = {1,3,2,4,6,8,10,12,16};
                float y = 0, sum = 0;
                adv(aux[0], dt * 0.5f);
                for (int i = 0; i < 9; ++i) {
                    if (ra[i] * dt * 0.5f > 0.4f) continue;
                    const float g = std::max(0.f, 1.f - std::fabs((float)i - shape * 8.f) * 0.28f) + (i == 2 ? 0.6f : 0.f);
                    y += g * sinp(aux[0] * ra[i]); sum += g * g;
                }
                const float perc = shift * std::exp(-t / 0.18f) * sinp(aux[0] * 6.f);
                return y / std::sqrt(sum + 0.2f) * 1.2f + perc;
            }
            case 2: {                                                         // Vokal: drei Formanten pro Grundperiode
                static const float F[5][3] = {{730,1090,2440},{530,1840,2480},{270,2290,3010},{570,840,2410},{300,870,2240}};
                const float v = shape * 3.999f; const int i = (int)v; const float f = v - (float)i, sh = std::exp2(shift * 1.2f - 0.1f);
                const float per = ph / (dt * osr);                            // Zeit in der Periode (s)
                const float win = std::min(1.f, per * 2500.f) * (1 - ph) * (1 - ph);
                float y = 0; static const float g[3] = {1,0.6f,0.3f};
                for (int k = 0; k < 3; ++k) y += g[k] * sinp(per * lerp(F[i][k], F[i + 1][k], f) * sh);
                return y * win * 1.7f;
            }
            case 3: {                                                         // Saite: Karplus-Strong
                const float len = 1.f / std::max(dt, 14.5f / osr);
                float x = 0; if (exc > 0) { x = rng.bi() * 0.9f; exc -= 1; }
                const float tap = string.read(std::max(1.f, len - 1.2f));
                lpz += (0.12f + 0.85f * shape * shape) * 96000.f / osr * (tap - lpz) * (osr > 96000.f ? 1.f : 0.96f);
                const float y = x + lpz * (0.993f + 0.0065f * shape);
                string.push(clampf(y, -2.f, 2.f));
                return (y - string.read(std::max(1.f, len * (0.5f - 0.42f * shift)))) * 1.1f;
            }
            case 4: { const float k = 0.25f + shape * shape * clampf(0.08f / dt, 0.4f, 2.6f); return sinp(k * sinp(ph) + shift * 0.25f); }
            case 5: {                                                         // Bitwelle
                holdPh += std::exp2(-7.f * shift); if (holdPh >= 1) { holdPh -= std::floor(holdPh); hold = ph; }
                const float q = std::exp2(5.f - 4.3f * shape); return std::round(sinp(hold) * q) / q;
            }
            case 6: {                                                         // PWM-Stapel
                float y = 0; static const float de[3] = {0,0.011f,-0.0093f};
                for (int i = 0; i < 3; ++i) {
                    const float d = dt * (1 + de[i] * (0.1f + shift)); adv(aux[i], d); adv(aux[i + 3], (0.31f + 0.17f * (float)i) / osr);
                    y += pulse(aux[i], 0.5f + 0.44f * shape * sinp(aux[i + 3]), d);
                }
                return y * 0.4f;
            }
            default: {                                                        // Obertöne: wandernder Teilton-Schwerpunkt
                float y = 0; const float c = 1 + shape * 14.f; const bool odd = shift > 0.5f; const float wd = 1.2f + 2.f * std::fabs(shift - 0.5f);
                for (int i = 1; i <= 16; ++i) {
                    if (odd && !(i & 1)) continue; if (dt * (float)i > 0.4f) break;
                    const float x = ((float)i - c) / wd, g = 1.f / (1.f + x * x) + (i == 1 ? 0.5f : 0.f); y += g * sinp(ph * (float)i);
                }
                return y * 0.45f;
            }
        }
    }
};

} // namespace vk
