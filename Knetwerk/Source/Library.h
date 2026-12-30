// KNETWERK - 64 factory sounds, all synthesised here. Tonal sounds hold only root, fifth and octave, so they fit every scale.
#pragma once
#include "Params.h"
namespace kw {
struct Sound { const int16_t* d = nullptr; int n = 0; float sr = 44100; int kind = 0; };   // interleaved stereo
enum Kind { TONAL, PLUCK, RHYTHM, TEXTURE, PHRASE, OWN };
struct LibInfo { const char* name; int kind; };
static const LibInfo kInfo[kLib] = {
    { "Warm Saws", 0 }, { "Glass Pad", 0 }, { "Hollow Reed", 0 }, { "Bowed Metal", 0 }, { "Choir Ah", 0 }, { "Choir Oo", 0 }, { "Organ Drone", 0 }, { "Sub Hum", 0 }, { "Slow Strings", 0 }, { "Pulse Haze", 0 }, { "Bell Pad", 0 }, { "Harmonium", 0 }, { "Tape Flute", 0 }, { "Dark Fifth", 0 }, { "Octave Stack", 0 }, { "Overtones", 0 },
    { "Kalimba", 1 }, { "Music Box", 1 }, { "Felt Keys", 1 }, { "Nylon", 1 }, { "Glass Bell", 1 }, { "Tine Keys", 1 }, { "Marimba", 1 }, { "Steel Pluck", 1 }, { "FM Bass", 1 }, { "Round Bass", 1 }, { "Acid Bass", 1 }, { "Dub Stab", 1 }, { "Fifth Stab", 1 }, { "Harp", 1 },
    { "Four Floor", 2 }, { "House Kit", 2 }, { "Techno Kit", 2 }, { "Broken Kit", 2 }, { "Break Kit", 2 }, { "Hats Only", 2 }, { "Shaker Loop", 2 }, { "Dub Kit", 2 }, { "Electro Kit", 2 }, { "Glitch Kit", 2 }, { "Tom Circle", 2 }, { "Rim Clave", 2 }, { "Dusty Kit", 2 }, { "Halftime Kit", 2 }, { "Metal Perc", 2 }, { "Click Loop", 2 },
    { "Rain", 3 }, { "Ocean", 3 }, { "Vinyl", 3 }, { "Wind", 3 }, { "Fire", 3 }, { "Radio", 3 }, { "Room Hum", 3 }, { "Crickets", 3 }, { "Steam", 3 }, { "Train", 3 }, { "Bubbles", 3 }, { "Static", 3 }, { "Gravel", 3 }, { "Night Air", 3 },
    { "Fifth Arp", 4 }, { "Bell Phrase", 4 }, { "Bass Line", 4 }, { "Keys Phrase", 4 } };

class Library
{
public:
    static Library& get() { static Library l; return l; }
    std::atomic<bool> ready[kLib] {};
    Sound sound (int i) const { Sound s; if (i >= 0 && i < kLib && ready[i].load (std::memory_order_acquire)) { s.d = data[i].data(); s.n = (int) data[i].size() / 2; s.kind = kInfo[i].kind; } return s; }
    void make (int i)                                            // caller holds a lock when several threads can call
    {
        if (i < 0 || i >= kLib || ready[i]) return; Gen g (i); g.run (i); auto& o = data[i]; const int n = (int) g.L.size(); o.resize ((size_t) n * 2); float dl = 0, dr = 0, pk = 1e-6f; double e = 0;
        for (int k = 0; k < n; ++k) { dl += (g.L[(size_t) k] - dl) * .0008f; dr += (g.R[(size_t) k] - dr) * .0008f; auto& a = g.L[(size_t) k]; auto& b = g.R[(size_t) k]; a -= dl; b -= dr; pk = std::max (pk, std::max (std::fabs (a), std::fabs (b))); e += a * a + b * b; }
        const float rms = (float) std::sqrt (e / (2. * n)) + 1e-6f, want = kInfo[i].kind == TONAL ? .2f : kInfo[i].kind == TEXTURE ? .13f : .19f, gain = std::min (.93f / pk, want / rms);
        for (int k = 0; k < n; ++k) { o[(size_t) k * 2] = (int16_t) (g.L[(size_t) k] * gain * 32767); o[(size_t) k * 2 + 1] = (int16_t) (g.R[(size_t) k] * gain * 32767); }
        ready[i].store (true, std::memory_order_release);
    }
private:
    std::vector<int16_t> data[kLib];
    struct Gen
    {
        static constexpr float SR = 44100, PI2 = 6.2831853f; std::vector<float> L, R; Rng r; int n = 0;
        explicit Gen (int i) : r ((uint32_t) i * 77 + 5) {}
        void size (float sec) { n = (int) (sec * SR); L.assign ((size_t) n, 0); R.assign ((size_t) n, 0); }
        struct Svf { float a = 0, b = 0, g = .1f, k = 1; void set (float f, float q) { g = std::tan (3.14159f * std::min (f, 19000.f) / SR); k = 1 / q; } float lp = 0, bp = 0, hp = 0; void run (float x) { const float a1 = 1 / (1 + g * (g + k)), v3 = x - b, v1 = a1 * a + g * a1 * v3, v2 = b + g * v1; a = 2 * v1 - a; b = 2 * v2 - b; bp = v1; lp = v2; hp = x - k * v1 - v2; } };
        // one partial with slow beating, wraps over the end so hits can ring into the loop start
        void part (float f, float amp, float pan, float dec = 0, float beat = 0, float t0 = 0, float att = .002f, float len = 0)
        {
            if (f > 17000 || amp < 1e-4f) return; const float w = PI2 * f / SR, c = std::cos (w), s = std::sin (w), ph = dec > 0 ? 0 : r.f() * PI2, bp = r.f() * PI2; float x = std::cos (ph), y = std::sin (ph), e = 1; const float d = dec > 0 ? std::exp (-1 / (dec * SR)) : 1, gl = std::sqrt (.5f - pan * .5f) * amp, gr = std::sqrt (.5f + pan * .5f) * amp; const int off = (int) (t0 * SR), m = len > 0 ? std::min (n, (int) (len * SR)) : dec > 0 ? std::min (n, (int) (dec * 7 * SR)) : n, at = std::max (1, (int) (att * SR));
            for (int i = 0; i < m; ++i) { const float nx = x * c - y * s; y = x * s + y * c; x = nx; e *= d; float a = i < at ? (float) i / (float) at : 1; if (beat > 0 && (i & 31) == 0) bm = .6f + .4f * std::sin (bp + PI2 * beat * (float) i / SR); if (beat > 0) a *= bm; if (m - i < 300) a *= (float) (m - i) / 300; const size_t k = (size_t) ((off + i) % n); L[k] += y * e * a * gl; R[k] += y * e * a * gr; }
        }
        float bm = 1;
        void saws (float f, int v, float det, float pw, float amp) // pw>0: pulse
        {
            for (int k = 0; k < v; ++k) { const float d = v > 1 ? (float) k / (float) (v - 1) * 2 - 1 : 0, inc = f * std::pow (2.f, d * det / 1200) / SR; float p = r.f(); const float pan = d * .8f, gl = std::sqrt (.5f - pan * .5f) * amp, gr = std::sqrt (.5f + pan * .5f) * amp; auto bl = [inc] (float x) { if (x < inc) { x /= inc; return x + x - x * x - 1; } if (x > 1 - inc) { x = (x - 1) / inc; return x * x + x + x + 1; } return 0.f; };
                for (int i = 0; i < n; ++i) { p += inc; if (p >= 1) p -= 1; float s = 2 * p - 1 - bl (p); if (pw > 0) { float q = p + pw + .1f * std::sin (PI2 * .25f * (float) i / SR); if (q >= 1) q -= 1; s -= 2 * q - 1 - bl (q); } L[(size_t) i] += s * gl; R[(size_t) i] += s * gr; } }
        }
        void filt (float f0, float f1, float q, int type, float lfo = .25f) { Svf a, b; for (int i = 0; i < n; ++i) { if ((i & 31) == 0) { const float m = .5f - .5f * std::cos (PI2 * lfo * (float) i / SR), f = f0 * std::pow (f1 / f0, m); a.set (f, q); b.set (f * 1.03f, q); } a.run (L[(size_t) i]); b.run (R[(size_t) i]); L[(size_t) i] = type == 0 ? a.lp : type == 1 ? a.bp : a.hp; R[(size_t) i] = type == 0 ? b.lp : type == 1 ? b.bp : b.hp; } }
        void vowel (const float* f, const float* g) { auto l = L, q = R; std::fill (L.begin(), L.end(), 0.f); std::fill (R.begin(), R.end(), 0.f); for (int k = 0; k < 4; ++k) { Svf a, b; a.set (f[k], 9); b.set (f[k] * 1.015f, 9); for (int i = 0; i < n; ++i) { a.run (l[(size_t) i]); b.run (q[(size_t) i]); L[(size_t) i] += a.bp * g[k]; R[(size_t) i] += b.bp * g[k]; } } }
        void breath (float f, float q, float amp) { Svf a, b; a.set (f, q); b.set (f * 1.1f, q); for (int i = 0; i < n; ++i) { a.run (r.bi()); b.run (r.bi()); L[(size_t) i] += a.bp * amp; R[(size_t) i] += b.bp * amp; } }
        void string (float f, float dec, float bright, float amp, float pan, float t0) { const int d = (int) (SR / f - .5f); std::vector<float> b ((size_t) d); float lp = 0; for (auto& x : b) { lp += (r.bi() - lp) * bright; x = lp; } const float fb = std::pow (.001f, 1 / (f * dec)); int p = 0; float z = 0; const int m = std::min (n, (int) (dec * SR)); const float gl = std::sqrt (.5f - pan * .5f) * amp, gr = std::sqrt (.5f + pan * .5f) * amp; for (int i = 0; i < m; ++i) { const float x = b[(size_t) p]; const float y = (x + z) * .5f; z = x; b[(size_t) p] = y * fb; if (++p >= d) p = 0; const size_t k = (size_t) (((int) (t0 * SR) + i) % n); const float e = std::min (1.f, (float) (m - i) / 2000); L[k] += x * e * gl; R[k] += x * e * gr; } }
        void fm (float f, float ratio, float idx, float dec, float idec, float amp, float pan, float t0) { const int m = std::min (n, (int) (dec * 6 * SR)); float p = 0, q = 0; const float gl = std::sqrt (.5f - pan * .5f) * amp, gr = std::sqrt (.5f + pan * .5f) * amp; float e = 1, ie = 1; const float d = std::exp (-1 / (dec * SR)), id = std::exp (-1 / (idec * SR)); for (int i = 0; i < m; ++i) { q += PI2 * f * ratio / SR; if (q > PI2) q -= PI2; p += PI2 * f / SR; if (p > PI2) p -= PI2; const float s = std::sin (p + std::sin (q) * idx * ie) * e * std::min (1.f, (float) i / 60) * std::min (1.f, (float) (m - i) / 300); e *= d; ie *= id; const size_t k = (size_t) (((int) (t0 * SR) + i) % n); L[k] += s * gl; R[k] += s * gr; } }
        // ---- drums ----
        void kick (float t, float g, float f = 48, float dec = .22f, float sweep = 180, float click = .3f) { float p = 0; const int m = (int) (dec * 5 * SR); for (int i = 0; i < m; ++i) { const float s = (float) i / SR; p += (f + sweep * std::exp (-s / .022f)) / SR; const float x = std::tanh (1.6f * std::sin (PI2 * p) * std::exp (-s / dec)) * g + (i < 90 ? r.bi() * click * g * (1 - (float) i / 90) : 0); put (t, i, x, x); } }
        void put (float t, int i, float l, float q) { const size_t k = (size_t) (((int) (t * SR) + i) % n); L[k] += l; R[k] += q; }
        void nz (float t, float g, float f, float q, float dec, int type, float pan = 0, float att = 0) { Svf a; a.set (f, q); const int m = (int) (dec * 6 * SR); const float gl = g * (1 - std::max (0.f, pan)), gr = g * (1 + std::min (0.f, pan)); for (int i = 0; i < m; ++i) { const float s = (float) i / SR; a.run (r.bi()); const float x = (type == 0 ? a.lp : type == 1 ? a.bp : a.hp) * std::exp (-s / dec) * (att > 0 ? std::min (1.f, s / att) : 1); put (t, i, x * gl, x * gr); } }
        void snare (float t, float g, float f = 190, float dec = .1f) { nz (t, g * .8f, 1800, .7f, dec, 2); tom (t, g * .6f, f, .07f, 40); }
        void tom (float t, float g, float f, float dec, float sw = 60, float pan = 0) { float p = 0; const int m = (int) (dec * 6 * SR); for (int i = 0; i < m; ++i) { const float s = (float) i / SR; p += (f + sw * std::exp (-s / .03f)) / SR; const float x = std::sin (PI2 * p) * std::exp (-s / dec) * g; put (t, i, x * (1 - std::max (0.f, pan)), x * (1 + std::min (0.f, pan))); } }
        void clap (float t, float g) { for (int k = 0; k < 3; ++k) nz (t + (float) k * .011f, g * .7f, 1200, 1.4f, .008f, 1, (float) (k - 1) * .4f); nz (t + .033f, g, 1300, 1.1f, .09f, 1); }
        void hat (float t, float g, bool open, float pan = .15f) { nz (t, g * .5f, 8200, .9f, open ? .13f : .022f, 2, pan); static const float q[4] = { 5400, 6240, 7520, 8890 }; for (float f : q) tom (t, g * .06f, f, open ? .1f : .02f, 0, pan); }
        void metal (float t, float g, float f, float dec, float pan) { static const float q[5] = { 1, 1.483f, 1.932f, 2.546f, 3.17f }; for (float m : q) tom (t, g * .3f, f * m, dec / m, 0, pan); }
        // two bars of sixteenths at 120 BPM: K kick, S snare, C clap, H hat, O open, P rim/perc, T tom, M metal
        void beat (const char* const* row, int rows, int style)
        {
            size (4); for (int k = 0; k < rows; ++k) { const char c = row[k][0]; const char* s = row[k] + 1; const int len = (int) std::strlen (s); for (int i = 0; i < 32; ++i) { const char x = s[i % len]; if (x == '.') continue; const float g = (x == 'x' ? .9f : x == 'o' ? .5f : .28f) * r.r (.88f, 1.f), t = (float) i * .125f + (i % 2 && style == 3 ? .022f : 0) + (style == 3 ? r.f() * .008f : 0);
                if (c == 'K') kick (t, g, style == 1 ? 44.f : style == 2 ? 52.f : 48.f, style == 1 ? .3f : style == 3 ? .14f : .2f, style == 2 ? 260.f : 170.f); else if (c == 'S') snare (t, g * .8f, style == 3 ? 170.f : 200.f, style == 2 ? .07f : .11f); else if (c == 'C') clap (t, g * .8f); else if (c == 'H') hat (t, g * .6f, false, i % 4 == 2 ? .3f : -.15f); else if (c == 'O') hat (t, g * .6f, true, .2f); else if (c == 'P') { nz (t, g * .5f, 1750, 7, .02f, 1, .3f); tom (t, g * .35f, 1680, .015f, 0, .3f); } else if (c == 'T') tom (t, g * .8f, (i % 3 == 0 ? 98.f : i % 3 == 1 ? 131.f : 196.f), .16f, 50, (float) (i % 3 - 1) * .5f); else if (c == 'M') metal (t, g * .7f, 420 + 170 * (float) (i % 5), .12f, r.bi() * .7f); } }
            if (style == 3) { for (int i = 0; i < n; ++i) { L[(size_t) i] = std::tanh (L[(size_t) i] * 2.2f) + r.bi() * .006f; R[(size_t) i] = std::tanh (R[(size_t) i] * 2.2f) + r.bi() * .006f; } filt (5200, 5200, .7f, 0); }
        }
        void swell (float hz, float lo) { const float p = r.f() * PI2; for (int i = 0; i < n; ++i) { const float a = lo + (1 - lo) * (.5f - .5f * std::cos (p + PI2 * hz * (float) i / SR)); L[(size_t) i] *= a; R[(size_t) i] *= a; } }
        void run (int id)
        {
            const float C = 130.813f; if (id < 16) size (id == 13 || id == 8 ? 6.f : 4.f); else if (id < 30) size (2.6f); else size (4);
            switch (id)
            {
                case 0: saws (C, 5, 16, 0, .3f); saws (C / 2, 1, 0, 0, .25f); filt (500, 1700, .8f, 0); break;
                case 1: for (int k = 1; k < 12; ++k) part (C * 2 * (float) k * (1 + r.bi() * .0012f), .5f / (float) k, r.bi() * .8f, 0, r.r (.25f, 1)); part (C, .4f, 0, 0, .25f); break;
                case 2: for (int k = 1; k < 24; k += 2) part (C * (float) k * (1 + r.bi() * .0006f), .7f / std::pow ((float) k, 1.1f), r.bi() * .3f, 0, r.r (.2f, .6f)); breath (C * 6, 2, .05f); break;
                case 3: { static const float q[9] = { 1, 2.01f, 2.99f, 4.03f, 5.97f, 8.05f, 9.1f, 12.04f, 16.1f }; for (float m : q) { part (C * m, .5f / std::sqrt (m), r.bi() * .9f, 0, r.r (.3f, 1.4f)); part (C * m * 1.0025f, .3f / std::sqrt (m), r.bi() * .9f, 0, r.r (.2f, .9f)); } breath (2400, 3, .04f); break; }
                case 4: case 5: { static const float fa[4] = { 730, 1090, 2440, 3300 }, fo[4] = { 320, 780, 2300, 3000 }, ga[4] = { 1, .6f, .3f, .15f }, go[4] = { 1, .4f, .08f, .04f }; saws (C * 2, 6, 24, 0, .3f); saws (C, 3, 14, 0, .22f); vowel (id == 4 ? fa : fo, id == 4 ? ga : go); breath (id == 4 ? 2600.f : 1500.f, 1.5f, .02f); break; }
                case 6: { static const float q[7] = { .5f, 1, 1.5f, 2, 3, 4, 8 }; for (float m : q) for (int k = -1; k < 2; k += 2) part (C * m * (1 + (float) k * .0011f), .4f / std::pow (m + .5f, .6f), (float) k * .5f, 0); break; }
                case 7: part (C / 2, 1, 0, 0, .25f); part (C, .35f, .2f, 0, .5f); part (C * 1.5f, .1f, -.3f, 0, .25f); part (C / 2 * 1.004f, .5f, 0, 0, .3f); break;
                case 8: saws (C, 7, 22, 0, .3f); saws (C * 2, 5, 18, 0, .12f); saws (C * 1.4983f, 3, 12, 0, .1f); filt (900, 3000, .7f, 0, 1 / 6.f); break;
                case 9: saws (C, 3, 10, .35f, .3f); saws (C * 2, 2, 14, .25f, .12f); filt (700, 2600, 1.2f, 0); break;
                case 10: for (int k = 0; k < 8; ++k) fm (C * (k % 3 == 2 ? 3.f : k % 2 ? 2.f : 1.f), 3.5f, 2.2f, 2, .8f, .3f, r.bi() * .7f, (float) k * .5f); for (int k = 1; k < 5; ++k) part (C * (float) k, .2f / (float) k, r.bi(), 0, .5f); break;
                case 11: saws (C, 3, 6, .42f, .3f); saws (C * 2, 2, 5, .3f, .2f); saws (C * 1.4983f, 1, 0, .4f, .12f); filt (1400, 2200, .9f, 0, .5f); breath (1800, 1, .015f); break;
                case 12: part (C * 2, 1, 0, 0, .8f); part (C * 4, .25f, .2f, 0, .9f); part (C * 6, .1f, -.2f, 0, .7f); part (C * 2 * 1.003f, .4f, .4f, 0, .5f); breath (C * 4, 3, .16f); break;
                case 13: saws (C / 2, 4, 12, 0, .35f); saws (C * .75f, 4, 12, 0, .25f); filt (160, 700, 1.4f, 0, 1 / 6.f); break;
                case 14: for (int k = 0; k < 6; ++k) for (int j = 0; j < 3; ++j) part (C * .5f * (float) (1 << k) * (1 + r.bi() * .0018f), .5f / (float) (k + 1), r.bi() * .8f, 0, r.r (.25f, .8f)); break;
                case 15: for (int k = 1; k < 20; ++k) part (C * .5f * (float) k, .5f / std::sqrt ((float) k), r.bi() * .7f, 0, .1f + .06f * (float) k); break;
                // plucks at C3
                case 16: part (C * 2, 1, 0, .5f); part (C * 2 * 2.75f, .3f, .2f, .12f); part (C * 2 * 5.4f, .14f, -.2f, .05f); nz (0, .15f, 2500, 2, .006f, 1); break;
                case 17: part (C * 4, 1, 0, .6f); part (C * 4 * 3, .3f, .3f, .3f); part (C * 4 * 6.2f, .2f, -.3f, .1f); part (C * 4 * 1.002f, .5f, .4f, .5f); break;
                case 18: for (int k = 1; k < 12; ++k) part (C * (float) k * (1 + .00035f * (float) (k * k)), std::pow (.62f, (float) k - 1), r.bi() * .4f, 1.3f / (1 + .35f * (float) k), 0, 0, .006f); nz (0, .1f, 500, 1, .02f, 0); break;
                case 19: string (C, 2.4f, .5f, 1, 0, 0); break;
                case 20: { static const float q[6] = { 1, 2, 4, 3, 5.2f, 8.1f }; for (float m : q) part (C * 4 * m * .5f, .6f / m, r.bi() * .7f, 1.1f / std::sqrt (m)); break; }
                case 21: fm (C, 1, 1.1f, .9f, .4f, .8f, -.1f, 0); fm (C * 1.002f, 14, .35f, .7f, .08f, .5f, .2f, 0); break;
                case 22: part (C, 1, 0, .3f); part (C * 3.98f, .4f, .2f, .09f); part (C * 9.9f, .15f, -.2f, .03f); nz (0, .2f, 900, 1, .008f, 1); break;
                case 23: string (C, 2.4f, .95f, 1, -.2f, 0); string (C * 1.003f, 2.2f, .9f, .7f, .4f, 0); break;
                case 24: fm (C / 2, 1, 3.2f, .5f, .15f, 1, 0, 0); fm (C / 2, 2, 1, .35f, .06f, .3f, 0, 0); break;
                case 25: part (C / 2, 1, 0, .55f, 0, 0, .004f); part (C, .3f, 0, .25f); part (C * 1.5f, .1f, 0, .12f); break;
                case 26: { saws (C / 2, 1, 0, 0, .8f); Svf a, b; for (int i = 0; i < n; ++i) { const float s = (float) i / SR; if ((i & 15) == 0) { a.set (180 + 2600 * std::exp (-s / .14f), 5); b.set (180 + 2600 * std::exp (-s / .14f), 1); } a.run (L[(size_t) i]); b.run (a.lp); const float x = std::tanh (b.lp * 1.5f) * std::exp (-s / .5f); L[(size_t) i] = R[(size_t) i] = x; } break; }
                case 27: case 28: { saws (C, 3, 12, 0, .3f); saws (C * 1.4983f, 3, 12, 0, .3f); saws (C * 2, 3, 14, 0, .22f); if (id == 28) saws (C * 4, 2, 10, 0, .1f); const float d = id == 27 ? .16f : .28f, top = id == 27 ? 1500.f : 4200.f; Svf a, b; for (int i = 0; i < n; ++i) { const float s = (float) i / SR; if ((i & 15) == 0) { a.set (220 + top * std::exp (-s / (d * .6f)), 1.6f); b.set (230 + top * std::exp (-s / (d * .6f)), 1.6f); } a.run (L[(size_t) i]); b.run (R[(size_t) i]); const float e = std::exp (-s / d); L[(size_t) i] = a.lp * e; R[(size_t) i] = b.lp * e; } break; }
                case 29: string (C * 2, 2.5f, .35f, 1, .2f, 0); part (C * 2, .3f, -.2f, .8f); break;
                // rhythm
                case 30: { static const char* q[] = { "Kx...", "H..o." }; beat (q, 2, 0); break; }
                case 31: { static const char* q[] = { "Kx...", "C....x...", "O..x.", "H.o.o", "P...o..o...o....o" }; beat (q, 4, 0); break; }
                case 32: { static const char* q[] = { "Kx...", "Hoooo", "O..x.", "P...x..x..x..x...", "C............x..." }; beat (q, 5, 2); break; }
                case 33: { static const char* q[] = { "Kx.....x...x.....x..x......x.....", "S....x.......x..o", "Ho.oo.oo.", "P..o....o.o......" }; beat (q, 4, 0); break; }
                case 34: { static const char* q[] = { "Kx.x.......xx....x.x......x......", "S....x..o.o..x..o", "Hx.x.", "O..............x." }; beat (q, 4, 3); break; }
                case 35: { static const char* q[] = { "Hxoxo", "O..x...x...x..xo." }; beat (q, 2, 0); break; }
                case 36: size (4); for (int i = 0; i < 32; ++i) nz ((float) i * .125f, i % 4 == 2 ? .6f : .3f, 6000, 1.2f, .03f, 1, i % 2 ? .3f : -.3f, .015f); break;
                case 37: { static const char* q[] = { "Kx.......o.......", "P....x.......x...", "O......o.......o.", "H..o." }; beat (q, 4, 1); filt (4000, 6500, .8f, 0); break; }
                case 38: { static const char* q[] = { "Kx.....x...x.....x.x...x..x......", "C....x.......x...", "Hx.xxx.xo", "T..............x.x" }; beat (q, 4, 2); break; }
                case 39: size (4); for (int i = 0; i < 46; ++i) { const float t = (float) r.i (64) * .0625f; const int k = r.i (5); if (k == 0) nz (t, .6f, r.r (900, 9000), 6, .008f, 1, r.bi()); else if (k == 1) tom (t, .4f, r.r (300, 5000), .01f, 0, r.bi()); else if (k == 2) for (int j = 0; j < 5; ++j) nz (t + (float) j * .0156f, .4f, 5000, 2, .004f, 1, r.bi()); else if (k == 3) metal (t, .4f, r.r (300, 1400), .03f, r.bi()); else kick (t, .4f, 60, .05f, 200, .2f); } break;
                case 40: { static const char* q[] = { "Tx..x..x.x.x..x.." }; beat (q, 1, 0); break; }
                case 41: { static const char* q[] = { "Px..x..x...x.x...", "H..o." }; beat (q, 2, 0); break; }
                case 42: { static const char* q[] = { "Kx......x..x.....", "S....x.......x...", "Hx.o.x.oo" }; beat (q, 3, 3); break; }
                case 43: { static const char* q[] = { "Kx.........x...........x.........", "S........x.......", "Ho.o.o.oo", "O......o........." }; beat (q, 4, 1); break; }
                case 44: { static const char* q[] = { "Mx..o..x..o.x..o." }; beat (q, 1, 0); break; }
                case 45: size (4); for (int i = 0; i < 32; ++i) if (i % 4 == 0 || r.p (.45f)) nz ((float) i * .125f, i % 4 ? .35f : .7f, i % 8 == 4 ? 5000.f : 2600.f, 8, .004f, 1, r.bi() * .8f); break;
                // textures
                case 46: breath (6500, .5f, .1f); for (int i = 0; i < 700; ++i) nz (r.f() * 4, r.f() * .3f, r.r (2500, 11000), 5, .0025f, 1, r.bi()); break;
                case 47: size (6); breath (420, .5f, .7f); breath (2500, .5f, .18f); swell (1 / 6.f, .12f); break;
                case 48: breath (900, .4f, .012f); for (int i = 0; i < 90; ++i) nz (r.f() * 4, r.f() * r.f() * .8f, r.r (1200, 7000), 2, .0012f, 1, r.bi()); break;
                case 49: breath (600, 5, .4f); filt (350, 1500, 3, 1, .5f); swell (.25f, .4f); break;
                case 50: breath (250, .6f, .12f); for (int i = 0; i < 260; ++i) nz (r.f() * 4, r.f() * r.f() * .9f, r.r (700, 5000), 3, .003f, 1, r.bi() * .8f); break;
                case 51: breath (2100, 2, .2f); for (int i = 0; i < 9; ++i) part (r.r (400, 2400), .12f, r.bi(), 0, r.r (1, 6), r.f() * 4, .05f, r.r (.2f, .8f)); break;
                case 52: for (int k = 1; k < 9; ++k) part (55 * (float) k, .3f / (float) k, r.bi() * .4f, 0, .25f); breath (180, .6f, .2f); break;
                case 53: for (int i = 0; i < 44; ++i) { const float t = r.f() * 4, f = r.r (3900, 5200), p = r.bi(); for (int k = 0; k < 4; ++k) part (f, .2f, p, .012f, 0, t + (float) k * .028f, .004f); } breath (5000, 1, .012f); break;
                case 54: breath (7000, .8f, .35f); filt (3000, 9000, .9f, 1, .5f); break;
                case 55: breath (300, .8f, .25f); for (int i = 0; i < 8; ++i) { nz ((float) i * .5f, .7f, 420, 2, .05f, 1); nz ((float) i * .5f + .14f, .5f, 520, 2, .05f, 1); } break;
                case 56: for (int i = 0; i < 90; ++i) tom (r.f() * 4, r.f() * .5f, r.r (350, 1800), .02f, r.r (-200, 500), r.bi() * .8f); break;
                case 57: for (int i = 0; i < n; ++i) if (r.p (.03f)) { L[(size_t) i] += r.bi(); if (r.p (.6f)) R[(size_t) i] += r.bi(); } break;
                case 58: for (int i = 0; i < 420; ++i) nz (r.f() * 4, r.f() * .5f, r.r (500, 2600), 2.5f, .007f, 1, r.bi() * .7f); break;
                case 59: breath (330, .5f, .2f); breath (3800, 4, .02f); for (int i = 0; i < 10; ++i) part (r.r (2600, 3400), .05f, r.bi(), .12f, 0, r.f() * 4, .03f); break;
                // phrases, two bars at 120
                case 60: { static const float q[8] = { 1, 1.4983f, 2, 2.9966f, 4, 2.9966f, 2, 1.4983f }; for (int i = 0; i < 32; ++i) fm (C * q[(i * 3) % 8], 2, 1.2f, .12f, .06f, .5f, i % 2 ? .5f : -.5f, (float) i * .125f); break; }
                case 61: { static const int t[9] = { 0, 3, 6, 10, 14, 16, 21, 24, 28 }; static const float q[9] = { 4, 5.9932f, 8, 4, 2.9966f, 5.9932f, 4, 8, 2 }; for (int i = 0; i < 9; ++i) { part (C * q[i], .6f, r.bi() * .7f, .5f, 0, (float) t[i] * .125f); part (C * q[i] * 2.76f, .15f, r.bi() * .7f, .12f, 0, (float) t[i] * .125f); } break; }
                case 62: { static const int t[10] = { 0, 3, 6, 8, 11, 14, 16, 19, 22, 27 }; static const float q[10] = { .5f, .5f, 1, .5f, .74915f, .5f, .5f, .5f, 1, .74915f }; for (int i = 0; i < 10; ++i) fm (C * q[i], 1, 2, .16f, .08f, .8f, 0, (float) t[i] * .125f); break; }
                default: { static const int t[8] = { 0, 4, 7, 12, 16, 22, 26, 29 }; static const float q[8] = { 2, 2.9966f, 4, 1.4983f, 2, 5.9932f, 4, 2.9966f }; for (int i = 0; i < 8; ++i) for (int k = 1; k < 8; ++k) part (C * q[i] * (float) k, .6f * std::pow (.5f, (float) k - 1), r.bi() * .5f, .7f / (float) k, 0, (float) t[i] * .125f, .005f); part (C * .5f, .15f, 0, 0, .25f); break; }
            }
        }
    };
};
}
