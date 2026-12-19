// Kolben - kick drum voice. Portable, header only, no allocation in the audio path.
#pragma once
#include <cmath>
#include <cstdint>

namespace kolben {

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

enum Param { kDecay, kPitch, kBend, kTime, kFmFreq, kFmInt, kAttack, kNoise, kWave, kPunch, kVolume,
             kSoundParams, kVelocity = kSoundParams, kKeyTrack, kParamCount };

// 31 tap half band decimator (2x -> 1x). Only odd taps and the centre are non zero.
struct Decimator {
    double z[32]; int w;
    double h[8];
    Decimator() {
        const double pi = 3.14159265358979323846;
        double sum = 0;
        for (int k = 0; k < 8; ++k) {
            const int n = 2 * k + 1;
            const double win = 0.42 + 0.5 * std::cos(pi * n / 16.0) + 0.08 * std::cos(2 * pi * n / 16.0);
            h[k] = ((k & 1) ? -1.0 : 1.0) / (pi * n) * win;
            sum += 2 * h[k];
        }
        for (int k = 0; k < 8; ++k) h[k] *= 0.5 / sum;
        reset();
    }
    void reset() { for (int i = 0; i < 32; ++i) z[i] = 0; w = 0; }
    double process(double a, double b) {
        z[w] = a; w = (w + 1) & 31;
        z[w] = b; w = (w + 1) & 31;
        const int c = w - 16;                       // centre tap
        double y = 0.5 * z[c & 31];
        for (int k = 0; k < 8; ++k) { const int n = 2 * k + 1; y += h[k] * (z[(c - n) & 31] + z[(c + n) & 31]); }
        return y;
    }
};

struct Voice {
    double fs = 48000;                              // host rate; the voice runs at 2x
    float p[kParamCount] = {.5f,.35f,.5f,.35f,.4f,0,.3f,0,0,.3f,.7f,1,0};
    bool active = false;

    void setSampleRate(double r) { fs = r; active = false; residual = 0; last = 0; }

    void trigger(double velocity, double semitones, uint32_t seed) {
        residual += last;                           // old tail fades out in ~1 ms: no click on retrigger
        gain = velocity; track = std::pow(2.0, semitones / 12.0);
        t = 0; phase = 0; lfo = 0.25; rng = seed ? seed : 1u;
        nlp = 0; hx = hy = 0; lowz = 0; dec.reset();
        active = true;
    }

    float tick() {
        double out = 0;
        if (active) {
            const double dt = 0.5 / fs;
            const double a = step(dt), b = step(dt);
            out = dec.process(a, b) * gain * p[kVolume] * p[kVolume] * 1.6;
            if (t > 1.0 + 0.0) active = false;
        }
        residual *= std::exp(-1.0 / (0.001 * fs));
        out += residual;
        if (std::fabs(residual) < 1e-7) residual = 0;
        last = out;
        return (float)out;
    }

private:
    double t = 0, phase = 0, lfo = 0, gain = 1, track = 1, residual = 0, last = 0;
    double nlp = 0, hx = 0, hy = 0, lowz = 0, sec = 0;
    uint32_t rng = 1;
    Decimator dec;

    // RC discharge that really reaches zero, like a capacitor emptied by a transistor
    static double discharge(double x) {
        if (x >= 1) return 0;
        const double e = 0.030197383422318501;      // exp(-3.5)
        return (std::exp(-3.5 * x) - e) / (1 - e);
    }

    // t is the position in the amplitude envelope (0..1), sec the time in seconds
    double step(double dt) {
        const double pi2 = 6.283185307179586;
        if (t == 0) sec = 0;
        const double T = 0.05 * std::pow(80.0, (double)p[kDecay]);
        const double Tp = 0.005 * std::pow(300.0, (double)p[kTime]);
        // slow analogue style triangle LFO, 3 Hz .. 3 kHz
        lfo += 3.0 * std::pow(1000.0, (double)p[kFmFreq]) * dt; lfo -= std::floor(lfo);
        const double tri = 1 - 4 * std::fabs(lfo - 0.5);
        const double fi = p[kFmInt];
        double f = 20.0 * std::pow(12.5, (double)p[kPitch]) * track
                 * std::pow(2.0, 5.5 * p[kBend] * discharge(sec / Tp) + 3.0 * fi * fi * tri);
        if (f > 16000) f = 16000;
        const double s = std::sin(phase * pi2);
        phase += f * dt; phase -= std::floor(phase);
        const double w = p[kWave];
        double x = s * (1 - w) + 0.72 * w * std::tanh(9 * s);
        // needle pulse
        const double at = p[kAttack];
        x += 2.4 * at * at * std::exp(-sec / 0.0007) * (1 - std::exp(-sec / 0.00004));
        // white noise, gently rounded
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        const double n = (double)rng / 2147483648.0 - 1.0;
        nlp += (1 - std::exp(-pi2 * 9000 * dt)) * (n - nlp);
        const double nz = p[kNoise];
        x += 1.5 * nz * nz * nlp;
        // VCA, 0.3 ms attack
        x *= discharge(t) * (1 - std::exp(-sec / 0.0003));
        // punch: low end lift into an asymmetric saturator
        const double u = p[kPunch];
        lowz += (1 - std::exp(-pi2 * 110 * dt)) * (x - lowz);
        const double bias = 0.22 * u;
        const double d = 1 + 9 * u * u;
        x = (std::tanh(d * (x + 0.9 * u * lowz) + bias) - std::tanh(bias)) / std::tanh(1.0 + 1.6 * u);
        // DC blocker, 9 Hz
        const double r = std::exp(-pi2 * 9 * dt);
        hy = r * (hy + x - hx); hx = x;
        sec += dt; t += dt / T;
        return hy * (t > 0.96 ? (t < 1 ? (1 - t) * 25 : 0.0) : 1.0);
    }
};

} // namespace kolben
