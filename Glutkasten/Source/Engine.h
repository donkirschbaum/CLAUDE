// GLUTKASTEN – Klangerzeugung und Sequencer
#pragma once
#include <vector>
#include "Model.h"

namespace glut {
constexpr float TAU = 6.283185307f;
constexpr int SMAX = 192000;                                  // eigene Samples: max. 4 s bei 48 kHz

struct SVF
{
    float a = 0, b = 0;
    float run (float x, float g, float k, int mode)           // 0 Tief, 1 Band, 2 Hoch
    {
        const float h = (x - (g + k) * a - b) / (1 + g * (g + k)); const float bp = g * h + a; a = g * h + bp; const float lp = g * bp + b; b = g * bp + lp;
        return mode == 0 ? lp : mode == 1 ? bp : h;
    }
};

struct Voice
{
    bool active = false; float t = 0, gate = 0, rel = 1, vel = 1, freq = 110, mot = 0, ph[6] = {}; double pos = 0, end = 0; SVF f, n, n2; uint32_t seed = 22222;
    float noise() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (int32_t) seed / 2147483648.f; }
};

struct Sample { std::vector<float> d; float rate = 48000; };

class Engine
{
public:
    State st; Sample smp[NPART]; bool playing = false; int curStep = -1; float level = 0;

    Engine() { initState (st); }
    void prepare (double rate)
    {
        sr = (float) rate; dl.assign ((size_t) (sr * 4), 0); dr = dl; ch.assign ((size_t) (sr * .05f), 0);
        const int lens[8] = { 1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116 };
        for (int i = 0; i < 8; ++i) { comb[i].assign ((size_t) (lens[i] * sr / 44100), 0); ci[i] = 0; cl[i] = 0; }
        for (auto& v : voice) v = Voice();
        di = chi = 0; dcx = dcy = 0; hold = 0; holdL = holdR = 0; makeLoop();
    }
    void setPlay (bool on) { if (on && ! playing) { beat = 0; last = -1; } playing = on; if (! on) { curStep = -1; rolls = 0; for (auto& v : voice) v.gate = 0; } }
    void host (bool on, double ppq)                            // Position der DAW übernehmen
    {
        if (on) { if (! hosted || std::abs (ppq - beat) > .2) last = (long) std::floor (ppq * 4 - .001); beat = ppq; }
        else if (hosted) { playing = false; curStep = -1; }
        hosted = on; if (on) playing = true;
    }

    void trigger (int t, float vel, int noteDeg = 0, float gateSec = .15f, float mot = 0)
    {
        if (t < 0 || t >= NPART) return; Voice& v = voice[t]; const float* p = st.P + PI (t, 0);
        v.active = true; v.t = 0; v.rel = 1; v.vel = vel; v.mot = mot; v.gate = gateSec; for (float& x : v.ph) x = 0; v.n = {}; v.n2 = {}; v.seed = 22222u + (uint32_t) t * 977u;
        const int root = (int) st.P[gROOT]; const float tune = p[pTUNE] + st.P[gTUNE];
        if (t == 9 || t == 10) { const float midi = (t == 9 ? 36.f : 48.f) + root + degree ((int) st.P[gSCALE], noteDeg) + tune; v.freq = 440 * std::pow (2.f, (midi - 69) / 12); }
        else if (t == 0) { const float midi = 24.f + (float) ((root + 8) % 12) + 4 + tune; v.freq = 440 * std::pow (2.f, (midi - 69) / 12); }   // Kick auf dem Grundton, E1 bis D#2
        else v.freq = std::pow (2.f, (tune + (t >= 6 && t <= 8 ? (float) (root > 6 ? root - 12 : root) : 0.f)) / 12);
        const Sample& s = smp[t];
        const double total = ! s.d.empty() ? (double) s.d.size() : t == 11 ? (double) loop.size() : 0;
        const float srcRate = ! s.d.empty() ? s.rate : sr;
        if (total > 0)
        {
            const double ratio = std::pow (2.0, (double) tune / 12) * srcRate / sr * (t == 11 ? st.P[gBPM] / 120.0 : 1.0);
            inc[t] = ratio;
            if (t == 11) { const int sl = ((noteDeg % 16) + 16) % 16; v.pos = total * sl / 16; v.end = total * (sl + 1) / 16; }
            else { v.pos = 0; v.end = total; }
            rev[t] = t == 11 ? p[pMODEL] >= 4 : p[pMODEL] >= 4;
            if (rev[t]) v.pos = v.end - 1, v.end = t == 11 ? v.end - total / 16 : 0;
        }
        if (t == 2) voice[3].rel = std::min (voice[3].rel, .2f);   // Closed Hat beendet Open Hat
    }

    void release (int t) { if (t >= 0 && t < NPART) voice[t].gate = 0; }
    void midiNote (int note, float vel)                        // chromatisch auf Synth 1
    {
        const float sc = st.P[gSCALE]; st.P[gSCALE] = 0; trigger (9, vel, note - 36 - (int) st.P[gROOT], 1e6f); st.P[gSCALE] = sc;
    }
    void process (float* L, float* R, int n)
    {
        const float bpm = std::max (20.f, st.P[gBPM]); const double perSample = bpm / 60.0 / sr;
        bool anySolo = false; for (int t = 0; t < NPART; ++t) anySolo = anySolo || st.P[PI (t, pSOLO)] > .5f;
        const float dt[6] = { .125f, .25f, .5f, .75f, 1.f, 1.5f };
        const size_t dlen = dl.size(); const size_t dly = std::min (dlen - 1, (size_t) (dt[(int) st.P[gDTIME]] * 60 / bpm * sr));
        const float fb = st.P[gDFB], rfb = .7f + .27f * st.P[gRSIZE], drive = st.P[gDRIVE], crush = st.P[gCRUSH], chor = st.P[gCHORUS], master = st.P[gMASTER];
        const float pre = 1 + drive * 7, post = 1 / std::tanh (std::max (1.f, pre * .6f)); float peak = 0;
        for (int i = 0; i < n; ++i)
        {
            if (playing) { sequence (bpm); beat += perSample; }
            float l = 0, r = 0, sdL = 0, sdR = 0, sr_ = 0;
            for (int t = 0; t < NPART; ++t)
            {
                Voice& v = voice[t]; if (! v.active) continue; const float* p = st.P + PI (t, 0);
                float x = render (t, v, p);
                const bool mute = p[pMUTE] > .5f || (anySolo && p[pSOLO] < .5f);
                x *= v.vel * p[pLEVEL] * p[pLEVEL] * (mute ? 0.f : 1.f);
                const float pan = (p[pPAN] + 1) * .5f; const float xl = x * std::cos (pan * TAU / 4) * 1.2f, xr = x * std::sin (pan * TAU / 4) * 1.2f;
                l += xl; r += xr; sdL += xl * p[pDLY]; sdR += xr * p[pDLY]; sr_ += x * p[pREV];
            }
            // Delay (Ping-Pong) und Hall
            const float el = dl[(di + dlen - dly) % dlen], er = dr[(di + dlen - dly) % dlen];
            dl[di] = sdL + er * fb; dr[di] = sdR + el * fb; di = (di + 1) % dlen; l += el; r += er;
            float wl = 0, wr = 0;
            for (int c = 0; c < 8; ++c) { auto& b = comb[c]; const float y = b[ci[c]]; cl[c] = y * .7f + cl[c] * .3f; b[ci[c]] = sr_ * .12f + cl[c] * rfb; if (++ci[c] >= b.size()) ci[c] = 0; (c & 1 ? wr : wl) += y; }
            l += wl; r += wr;
            // Chorus
            ch[chi] = (l + r) * .5f; lfo += .7f / sr; if (lfo > 1) lfo -= 1;
            if (chor > 0) { const float a = tap (sr * (.012f + .005f * std::sin (lfo * TAU))), b = tap (sr * (.012f + .005f * std::cos (lfo * TAU))); l += (a - l * .3f) * chor; r += (b - r * .3f) * chor; }
            chi = (chi + 1) % ch.size();
            if (crush > 0) { hold -= 1; if (hold <= 0) { hold += 1 + crush * crush * 30; const float q = 2.f + 60.f * (1 - crush); holdL = std::round (l * q) / q; holdR = std::round (r * q) / q; } l = holdL; r = holdR; }
            // Röhrenstufe: unsymmetrische Sättigung, danach Gleichanteil entfernen
            l = (std::tanh (l * pre * .6f + drive * .2f) - std::tanh (drive * .2f)) * post;
            r = (std::tanh (r * pre * .6f + drive * .2f) - std::tanh (drive * .2f)) * post;
            const float m = (l + r) * .5f; dcy = m - dcx + .9995f * dcy; dcx = m; const float off = m - dcy; l -= off; r -= off;
            l = std::tanh (l * master * 1.3f); r = std::tanh (r * master * 1.3f);
            if (! std::isfinite (l) || ! std::isfinite (r)) { l = r = 0; }
            L[i] = l; R[i] = r; peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
        }
        level = peak;
    }

private:
    Voice voice[NPART]; std::vector<float> dl, dr, ch, comb[8], loop; size_t di = 0, chi = 0, ci[8] = {}; float cl[8] = {}, lfo = 0, hold = 0, holdL = 0, holdR = 0, dcx = 0, dcy = 0, sr = 48000;
    double beat = 0, inc[NPART] = {}; long last = -1; bool hosted = false, rev[NPART] = {};
    struct Roll { int t, note; float vel, mot, gate; double at; } roll[48] = {}; int rolls = 0;

    float tap (float d) const { const size_t n = ch.size(); return ch[(chi + n - std::min (n - 1, (size_t) d)) % n]; }

    void sequence (float bpm)
    {
        const double pos = beat * 4; const float swing = st.P[gSWING] * .33f;
        for (int i = 0; i < rolls; ++i) if (pos >= roll[i].at) { trigger (roll[i].t, roll[i].vel, roll[i].note, roll[i].gate, roll[i].mot); roll[i--] = roll[--rolls]; }
        long s = (long) std::floor (pos); if (s >= 0 && (s & 1) && pos - s < swing) --s;
        if (s < 0 || s <= last) return;
        last = s; const int len = std::max (1, (int) st.P[gLEN]); const int k = (int) (s % len); curStep = k; rolls = 0;
        const float stepSec = 15 / bpm, acc = st.P[gACCENT];
        for (int t = 0; t < NPART; ++t)
        {
            const int on = (int) st.s (t, k, fON); if (! on) continue;
            const float vel = on > 1 ? 1.f : 1.f - acc * .45f; const int note = (int) st.s (t, k, fNOTE), nr = std::max (1, std::min (4, (int) st.s (t, k, fROLL)));
            const float gate = st.s (t, k, fGATE) * stepSec / nr, mot = st.s (t, k, fMOT);
            trigger (t, vel, note, gate, mot);
            for (int q = 1; q < nr && rolls < 48; ++q) roll[rolls++] = { t, note, vel * (1 - .1f * q), mot, gate, s + (double) q / nr };
        }
    }

    static float blep (float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
    float osc (float& ph, float f) { ph += f / sr; if (ph >= 1) ph -= (float) (int) ph; return std::sin (ph * TAU); }
    float g (float hz) const { return std::tan (3.14159265f * std::max (20.f, std::min (sr * .45f, hz)) / sr); }

    float render (int t, Voice& v, const float* p)
    {
        const float time = v.t / sr; v.t += 1;
        const int m = (int) p[pMODEL]; const float col = p[pCOLOR], dec = p[pDECAY];
        const bool synth = t == 9 || t == 10, sampled = ! smp[t].d.empty() || t == 11;
        float x = 0, amp;
        const float tau = synth ? .03f + dec * dec * .9f : .012f + dec * dec * (t == 4 ? 2.5f : t == 0 ? .7f : .9f);
        if (synth)
        {
            if (time > v.gate) v.rel *= std::exp (-1 / (sr * (.008f + dec * dec * .5f)));
            amp = std::min (1.f, time / .003f) * v.rel;
        }
        else if (sampled) amp = std::min (1.f, time / .001f) * std::exp (-std::max (0.f, time - dec * dec * 3) / .05f) * v.rel;
        else amp = std::exp (-time / tau) * v.rel;
        if (amp < .0004f && time > .01f) { v.active = false; return 0; }

        if (sampled && ! synth)
        {
            const std::vector<float>& d = ! smp[t].d.empty() ? smp[t].d : loop;
            if (d.size() < 2 || (rev[t] ? v.pos <= v.end : v.pos >= v.end) || v.pos < 0 || v.pos >= d.size() - 1) { v.active = false; return 0; }
            const size_t i = (size_t) v.pos; x = d[i] + (d[i + 1] - d[i]) * (float) (v.pos - i);
            v.pos += rev[t] ? -inc[t] : inc[t];
            const double left = rev[t] ? v.pos - v.end : v.end - v.pos; if (left < 96) x *= (float) std::max (0.0, left / 96);
        }
        else if (synth)
        {
            const float f = v.freq, d = f / sr; float& ph = v.ph[0]; ph += d; if (ph >= 1) ph -= 1;
            const float saw = 2 * ph - 1 - blep (ph, d);
            auto pulse = [&] (float w) { float q = ph + 1 - w; if (q >= 1) q -= 1; return (ph < w ? 1.f : -1.f) + blep (ph, d) - blep (q, d); };
            switch (m)
            {
                case 0: x = saw; break;
                case 1: x = pulse (.5f) * .8f; break;
                case 2: x = pulse (.1f + .35f * col) * .8f; break;
                case 3: x = (std::abs (ph * 4 - 2) - 1) * 1.2f + osc (v.ph[1], f * .5f) * col; break;
                case 4: { x = saw * .4f; for (int q = 1; q < 5; ++q) { const float det = 1 + (q - 2.5f) * (.004f + .012f * col); float& o = v.ph[q]; o += d * det; if (o >= 1) o -= 1; x += (2 * o - 1 - blep (o, d * det)) * .3f; } } break;
                case 5: { const float mod = osc (v.ph[1], f * (col < .33f ? 1 : col < .66f ? 2 : 3.5f)) * (1 + 3 * col) * std::exp (-time * 6); ph = ph < 0 ? 0 : ph; x = std::sin (ph * TAU + mod); } break;
                case 6: x = saw * .6f + osc (v.ph[1], f * .5f) * .7f; break;
                default: x = v.noise() * .5f + osc (v.ph[1], f) * col; break;
            }
        }
        else if (t == 0)
        {
            const float sweep = 1 + (2.5f + m * .7f) * std::exp (-time / (.008f + .006f * (m & 3) + .02f * col));
            const float s = osc (v.ph[0], v.freq * sweep);
            x = m >= 4 ? std::tanh (s * (1.5f + col * 3)) : s;
            x = x * 1.15f + v.noise() * std::exp (-time / .002f) * (.1f + .5f * col * (m % 3 == 0));
        }
        else if (t == 1)
        {
            const float base = (150 + 18 * m) * v.freq;
            const float tone = osc (v.ph[0], base * (1 + .5f * std::exp (-time / .02f))) + .5f * osc (v.ph[1], base * 1.78f);
            x = tone * std::exp (-time / (.04f + dec * .08f)) * (1 - col * .6f) + v.n.run (v.noise(), g (1500 + 4000 * col), .8f, m & 1 ? 1 : 2) * (.6f + col * .5f);
        }
        else if (t >= 2 && t <= 4)
        {
            static const float hz[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540, 800 };
            float s = 0; for (int q = 0; q < 6; ++q) { float& o = v.ph[q]; o += hz[q] * v.freq * (2 + .35f * m) / sr; o -= (float) (int) o; s += o < .5f ? 1.f : -1.f; }
            s = s / 6 * (1 - col * .6f) + v.noise() * col * .7f;
            x = v.n2.run (v.n.run (s, g (t == 4 ? 4500.f : 8000.f), .7f, 2), g (t == 4 ? 3000.f : 6500.f), 1.2f, 2) * (t == 4 ? 1.1f : 1.6f);
        }
        else if (t == 5)
        {
            const float gap = .009f + .0015f * m; const float e = time < 3 * gap ? std::exp (-std::fmod (time, gap) / .004f) : std::exp (-(time - 3 * gap) / tau);
            x = v.n.run (v.noise(), g ((900 + 1200 * col) * v.freq), .5f, 1) * e * 1.6f; amp = v.rel; if (time > 3 * gap && e < .001f) v.active = false;
        }
        else
        {
            const int kind = (m + (t - 6) * 3) % 8; const float f = v.freq;
            switch (kind)
            {
                case 0: x = osc (v.ph[0], 110 * f * (1 + col * std::exp (-time / .04f))) + v.noise() * .08f; break;                     // Tom
                case 1: x = v.n.run (v.noise() * std::exp (-time / .004f), g (1700 * f), .08f, 1) * 1.5f + osc (v.ph[0], 440 * f) * std::exp (-time / .01f); break;   // Rim
                case 2: { float& a = v.ph[0]; float& b = v.ph[1]; a += 540 * f / sr; b += 800 * f / sr; a -= (int) a; b -= (int) b; x = v.n.run ((a < .5f ? .5f : -.5f) + (b < .5f ? .5f : -.5f), g (800 * f), .4f, 1); } break;   // Glocke
                case 3: x = osc (v.ph[0], 260 * f * (1 + .15f * std::exp (-time / .015f))); break;                                       // Conga
                case 4: x = std::sin (TAU * (v.ph[0] += 320 * f / sr) + 4 * col * osc (v.ph[1], 320 * f * 2.76f)); break;                // FM
                case 5: x = v.n.run (v.noise(), g (5000 + 5000 * col), .6f, 2) * std::min (1.f, time / .02f); break;                     // Shaker
                case 6: x = osc (v.ph[0], 2400 * f) * std::exp (-time / .02f); break;                                                    // Clave
                default: x = osc (v.ph[0], (80 + 1800 * std::exp (-time / (.02f + .05f * col))) * f); break;                             // Zap
            }
        }
        const float cut = std::max (0.f, std::min (1.f, p[pCUT] + v.mot + p[pENV] * std::exp (-time / (.03f + dec * .4f))));
        if (cut < .999f || p[pRES] > .12f || synth) x = v.f.run (x, g (30 * std::pow (600.f, cut)), 1.8f - 1.72f * p[pRES], 0);
        if (p[pDRIVE] > 0) { const float k = 1 + p[pDRIVE] * 12; x = std::tanh (x * k) / std::tanh (std::min (k, 3.f)); }
        return x * amp * (t >= 6 && t <= 8 ? .7f : synth ? .6f : .8f);
    }

    void makeLoop()                                             // eigener Breakbeat für die Slice-Spur: ein Takt bei 120 BPM
    {
        const int len = (int) (sr * 2); loop.assign ((size_t) len, 0); Voice n; const float step = sr * .125f;
        auto add = [&] (int s, int kind, float a)
        {
            float ph = 0; SVF f;
            for (int i = 0; i < (int) (sr * .3f) && (int) (s * step) + i < len; ++i)
            {
                const float t = i / sr; float x = 0;
                if (kind == 0) { ph += (50 + 130 * std::exp (-t / .025f)) / sr; x = std::sin (ph * TAU) * std::exp (-t / .12f); }
                if (kind == 1) { ph += 185 / sr; x = std::sin (ph * TAU) * std::exp (-t / .05f) * .6f + f.run (n.noise(), g (2500), .9f, 2) * std::exp (-t / .09f) * .6f; }
                if (kind == 2) x = f.run (n.noise(), g (8000), .8f, 2) * std::exp (-t / .025f) * .4f;
                loop[(size_t) (s * step) + (size_t) i] += x * a;
            }
        };
        for (int s : { 0, 2, 10, 11 }) add (s, 0, .9f);
        for (int s : { 4, 12 }) add (s, 1, .9f);
        for (int s : { 7, 9, 15 }) add (s, 1, .35f);
        for (int s = 0; s < 16; s += 2) add (s, 2, s % 4 ? 1.f : .6f);
    }
};
}
