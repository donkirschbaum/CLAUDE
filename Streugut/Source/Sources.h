#pragma once
// 72 Werksklaenge, alle berechnet (keine Aufnahmen). Grundton ist immer ein C, damit alles stimmt.
#include "Engine.h"

namespace sg {

static const char* const kSourceNames[] = {
    "Warm Strings", "Bright Strings", "Tremolo Strings", "Low Bow",
    "Choir Ah", "Choir Morph", "Deep Choir", "Breath Choir",
    "Glass Bell", "Tower Bell", "Tubular Chime", "Bronze Gong",
    "Felt Piano", "Upright Piano", "Prepared Piano", "Toy Piano",
    "Tine Keys", "Reed Keys", "Digital Keys", "Clavinet",
    "Nylon Pluck", "Harp", "Koto", "Steel String",
    "Marimba", "Vibraphone", "Kalimba", "Music Box",
    "Drawbars", "Pipe Organ", "Harmonium", "Accordion",
    "Flute", "Bamboo Flute", "Clarinet", "Bottle Blow",
    "Horn Swell", "Brass Section", "Muted Brass", "Bass Brass",
    "Syllables", "Overtone Singer", "Robot Vowels", "Babble",
    "Saw Sweep", "Pulse Width", "Acid Line", "Sync Sweep",
    "Metal Sheet", "Growl", "Data Rain", "Ring Tones",
    "Rain", "Ocean", "Wind", "Fire",
    "Birdsong", "Crickets", "Frog Pond", "Whale",
    "Motor", "Night Train", "Radio Dial", "Modem",
    "Drum Break", "Shakers", "Hand Drums", "Clockwork",
    "Tape Chord", "Vinyl Dust", "Broken Tape", "Granite" };
static constexpr int kNumSources = 72;

class SourceMaker
{
public:
    static constexpr int kRate = 44100, kLen = kRate * 6;
    static std::vector<float> make (int index)
    {
        SourceMaker m; m.r.s = 0x1234567u + (uint32_t) index * 7919u; for (int i = 0; i < 8; ++i) m.r.next();
        const int v = index & 3;
        switch (index >> 2)
        {
            case 0: m.strings (v); break;   case 1: m.choir (v); break;    case 2: m.bells (v); break;    case 3: m.piano (v); break;
            case 4: m.ekeys (v); break;     case 5: m.pluck (v); break;    case 6: m.mallet (v); break;   case 7: m.organ (v); break;
            case 8: m.wind (v); break;      case 9: m.brass (v); break;    case 10: m.speech (v); break;  case 11: m.analog (v); break;
            case 12: m.digital (v); break;  case 13: m.nature (v); break;  case 14: m.creature (v); break; case 15: m.machine (v); break;
            case 16: m.drums (v); break;    default: m.tape (v); break;
        }
        m.finish(); return std::move (m.o);
    }

private:
    std::vector<float> o = std::vector<float> ((size_t) kLen, 0.f); Rng r;
    static constexpr float C2 = 65.406f, C3 = 130.813f, C4 = 261.626f, C5 = 523.251f;
    static float semi (float s) { return std::exp2 (s / 12); }
    static float T (int i) { return (float) i / kRate; }
    static float tri (float x) { x -= std::floor (x); return x < .5f ? 4 * x - 1 : 3 - 4 * x; }

    struct Bp { float a = 0, b = 0, g = 0, k = 1, c = 0; void set (float f, float q) { g = std::tan (kPi * std::min (.45f, f / kRate)); k = 1 / q; c = 1 / (1 + g * (g + k)); }
        float lp = 0, bp = 0; float run (float x) { const float v3 = x - b; bp = c * a + g * c * v3; lp = b + g * bp; a = 2 * bp - a; b = 2 * lp - b; return bp * k; } };
    struct Lp { float z = 0; float run (float x, float f) { z += (x - z) * std::min (1.f, 6.283f * f / kRate); return z; } };
    // Saegezahn mit geglaetteter Kante
    struct Saw { float p = 0; float run (float f) { const float d = f / kRate; p += d; if (p >= 1) p -= 1; float y = 2 * p - 1; if (p < d) { const float t = p / d; y -= t + t - t * t - 1; } else if (p > 1 - d) { const float t = (p - 1) / d; y -= t * t + t + t + 1; } return y; } };

    // Teilton, der ab "at" ausklingt; Rekursion statt sin()
    void partial (float f, float amp, float decay, float at, float ph = 0, float att = .002f)
    {
        if (f > 17000 || f < 15) return; const float w = 2 * kPi * f / kRate, c = std::cos (w), s = std::sin (w), k = std::exp (-1 / (decay * kRate)); float x = std::cos (ph), y = std::sin (ph), e = amp; const int a = (int) (at * kRate), an = std::max (1, (int) (att * kRate));
        for (int i = std::max (0, a), j = 0; i < kLen && e > amp * 3e-4f; ++i, ++j) { const float nx = x * c - y * s; y = x * s + y * c; x = nx; e *= k; o[(size_t) i] += y * e * (j < an ? (float) j / (float) an : 1); }
    }
    void hit (float at, float len, float hz, float q, float amp)            // gefiltertes Rauschen
    {
        Bp b; b.set (hz, q); const float k = std::exp (-1 / (len * kRate)); float e = amp; for (int i = (int) (at * kRate); i < kLen && e > amp * 1e-3f; ++i) { o[(size_t) i] += b.run (r.bi()) * e * 2; e *= k; }
    }
    void finish()
    {
        const int f = kRate / 12; for (int i = 0; i < f; ++i) { const float w = (float) i / f; const size_t e = (size_t) (kLen - f + i); o[e] = o[e] * (1 - w) + o[0] * w * w; }    // Ende laeuft in den Anfang
        double dc = 0; for (float x : o) dc += x; dc /= kLen; float pk = 1e-6f; double sq = 0; for (float& x : o) { x -= (float) dc; pk = std::max (pk, std::abs (x)); sq += x * x; }
        const float rms = (float) std::sqrt (sq / kLen), g = std::min (.2f / std::max (rms, 1e-5f), 1.6f / pk); for (float& x : o) { x *= g; x = x / std::sqrt (1 + x * x * .35f); }
    }

    void strings (int v)
    {
        const float base = v == 3 ? C2 : C3; const int N = 6; Saw s[12]; float det[12], rate[12]; for (int i = 0; i < 12; ++i) { det[i] = r.bi() * .09f; rate[i] = 4.6f + r.uni() * 1.3f; s[i].p = r.uni(); }
        Bp f1, f2, b1, b2; f1.k = 1; b1.set (520, 2); b2.set (2600, 3);
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i), sw = .5f - .5f * std::cos (2 * kPi * t / 6); float x = 0; if ((i & 31) == 0) { f1.set ((v == 1 ? 2600 : v == 3 ? 500 : 900) + sw * (v == 1 ? 6500 : 2600), .8f); f2.set ((v == 1 ? 5000 : 1600) + sw * 4000, .6f); }
            for (int k = 0; k < N * 2; ++k) x += s[k].run (base * (k & 1 ? 2 : 1) * semi (det[k] + .07f * std::sin (2 * kPi * rate[k] * t + (float) k))) * (k & 1 ? .6f : 1);
            f1.run (x + r.bi() * .25f); f2.run (f1.lp); float y = f2.lp + b1.run (x) * .4f + b2.run (x) * .25f;
            if (v == 2) y *= .35f + .65f * std::pow (.5f + .5f * std::sin (2 * kPi * (6.5f + 3 * sw) * t), 2.f); if (v == 3) y = std::tanh (y * .6f) * (1 + .25f * r.bi()); o[(size_t) i] = y;
        }
    }
    void formants (float x, Bp* f, float& y) { y = 0; static constexpr float g[] = { 1, .7f, .4f, .2f }; for (int k = 0; k < 4; ++k) y += f[k].run (x) * g[k]; }
    static void vowel (Bp* f, float pos, float scale)                       // A E I O U im Kreis
    {
        static constexpr float V[6][4] = { { 730, 1150, 2500, 3300 }, { 480, 1850, 2500, 3400 }, { 300, 2250, 3000, 3600 }, { 470, 820, 2450, 3300 }, { 320, 700, 2300, 3200 }, { 730, 1150, 2500, 3300 } };
        pos = std::fmod (pos, 5.f); const int k = (int) pos; const float w = pos - (float) k; for (int i = 0; i < 4; ++i) f[i].set (scale * (V[k][i] + (V[k + 1][i] - V[k][i]) * w), 7.f + 3 * (float) i);
    }
    void choir (int v)
    {
        Saw s[10]; float d[10]; for (int i = 0; i < 10; ++i) { s[i].p = r.uni(); d[i] = r.bi() * .13f; } Bp f[4]; Lp l; const float base = v == 2 ? C2 : C4, sc = v == 2 ? .85f : 1.1f;
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i); if ((i & 63) == 0) vowel (f, v == 0 ? .15f + .15f * std::sin (t) : v == 1 ? t * 5 / 6 : v == 2 ? 3 + .8f * std::sin (2 * kPi * t / 6) : t * 5 / 6 + 2, sc);
            float x = 0; if (v != 3) for (int k = 0; k < 10; ++k) x += s[k].run (base * (v == 2 && k > 6 ? 2 : 1) * semi (d[k] + .16f * std::sin (2 * kPi * (4.8f + .12f * (float) k) * t + (float) k * 2))); else for (int k = 0; k < 3; ++k) x += s[k].run (base * semi (d[k])) * .5f;
            x += r.bi() * (v == 3 ? 5.f : .5f); float y; formants (x, f, y); o[(size_t) i] = l.run (y, 7000);
        }
    }
    void bells (int v)
    {
        static constexpr float R[4][9] = { { 1, 2.01f, 3.02f, 4.98f, 6.8f, 8.21f, 10.9f, 13.3f, 16.1f }, { .5f, 1, 1.189f, 1.5f, 2, 2.51f, 2.66f, 4.05f, 5.4f }, { 1, 2.756f, 5.404f, 8.93f, 13.34f, .5f, 2.01f, 5.43f, 7.1f }, { 1, 1.47f, 1.93f, 2.41f, 2.83f, 3.37f, 4.11f, 5.23f, 6.71f } };
        const float base = v == 0 ? C5 : v == 3 ? C2 : C4, dec = v == 3 ? 3.2f : v == 1 ? 2.4f : 1.5f; const float at[] = { 0, v == 1 ? 3.f : 2.f, v == 1 ? 9.f : 4.f, 9 };
        for (int h = 0; h < 4; ++h) for (int k = 0; k < 9; ++k) { const float f = base * R[v][k] * (h == 1 && v == 0 ? 2 : h == 2 && v == 0 ? 1.5f : 1); if (at[h] < 6) { partial (f, 1.f / (1 + .55f * (float) k), dec / (1 + .35f * (float) k), at[h], r.uni() * 6, v == 3 ? .02f + .05f * (float) k : .001f); partial (f * (1.0008f + .001f * r.uni()), .5f / (1 + .6f * (float) k), dec / (1 + .3f * (float) k), at[h], r.uni() * 6, v == 3 ? .05f : .001f); } }
        if (v == 3) hit (0, .8f, 900, .8f, .5f);
    }
    void piano (int v)
    {
        const float base = v == 3 ? C5 : C3, B = v == 2 ? .0016f : v == 3 ? .02f : .00035f; const float at[] = { 0, 1.5f, 3, 4.5f }, tr[] = { 1, 2, 1.5f, 4 };
        for (int h = 0; h < 4; ++h) { const float f0 = base * (v == 3 && h == 3 ? 2 : tr[h]); for (int k = 1; k < (v == 0 ? 12 : 26); ++k) { const float f = f0 * (float) k * std::sqrt (1 + B * (float) (k * k)), a = std::exp (-(float) k * (v == 0 ? .5f : v == 1 ? .2f : .16f)) * (.6f + .4f * std::abs (std::sin ((float) k * .39f))); for (int s = 0; s < 2; ++s) partial (f * (1 + (s ? .0009f : -.0003f)), a, (v == 3 ? .45f : 1.7f) / (1 + .13f * (float) k), at[h], (float) k + (float) s, .002f); }
            hit (at[h], .02f, v == 0 ? 500 : 1800, 1, v == 0 ? .5f : .7f); if (v == 2) { hit (at[h], .12f, 3100, 14, 1.2f); partial (f0 * 5.43f, .4f, .3f, at[h]); partial (f0 * 7.9f, .3f, .2f, at[h]); } }
    }
    void ekeys (int v)
    {
        const float at[] = { 0, 1.5f, 3, 4.5f }, tr[] = { 1, 2, 1.5f, 1 }; float p1 = 0, p2 = 0; int h = -1; Lp l;
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i); if (h < 3 && t >= at[h + 1]) { ++h; p1 = p2 = 0; } const float a = t - at[h], f = (v == 3 ? C3 : C4) * tr[h]; p1 += f / kRate; p1 -= std::floor (p1); p2 += f * (v == 0 ? 14 : v == 1 ? 1 : v == 2 ? 3.5f : 2) / kRate; p2 -= std::floor (p2); float y; const float s1 = std::sin (2 * kPi * p1), s2 = std::sin (2 * kPi * p2);
            if (v == 0) y = std::sin (2 * kPi * p1 + .5f * s1 * std::exp (-a * 1.5f)) * std::exp (-a * 1.3f) + s2 * .18f * std::exp (-a * 7);
            else if (v == 1) y = std::tanh ((s1 + .35f + .3f * std::sin (4 * kPi * p1)) * (.4f + 2.8f * std::exp (-a * 2))) * std::exp (-a * 1.1f);
            else if (v == 2) y = std::sin (2 * kPi * p1 + s2 * 3.2f * std::exp (-a * 2.4f)) * std::exp (-a * 1.1f);
            else y = l.run ((p1 < .22f ? 1.f : -.28f) + (p2 < .4f ? .4f : -.3f), 700 + 6500 * std::exp (-a * 6)) * std::exp (-a * 2.2f);
            o[(size_t) i] = y * std::min (1.f, a * 700);
        }
    }
    void pluck (int v)
    {
        const float seq[4][8] = { { 0, 7, 12, 16, 19, 16, 12, 7 }, { 0, 4, 7, 12, 16, 19, 24, 28 }, { 0, 1, 7, 8, 12, 8, 7, 1 }, { 0, 0, 12, 7, 0, 12, 19, 12 } }; const float base = v == 1 ? C4 : C3;
        for (int h = 0; h < 8; ++h)
        {
            const float f = base * semi (seq[v][h]); const float P = kRate / f - .5f; const int N = (int) P; const float fr = P - (float) N; std::vector<float> d ((size_t) N + 2); Lp l; for (auto& x : d) x = l.run (r.bi(), v == 0 ? 2200 : v == 1 ? 3500 : 9000) * 1.5f;
            const float loss = std::pow (.001f, 1 / (f * (v == 0 ? 2.2f : v == 1 ? 3.5f : v == 2 ? 2.6f : 5))); float z = 0; int w = 0; const int a = (int) (h * .75f * kRate); const float bright = v == 3 ? .3f : v == 2 ? .36f : .5f;
            for (int i = a; i < std::min (kLen, a + kRate * 3); ++i) { const int M = N + 2; const float x0 = d[(size_t) ((w + 1) % M)], x1 = d[(size_t) w]; const float x = x1 + (x0 - x1) * (1 - fr); const float y = (x * (1 - bright) + z * bright) * loss; z = x; d[(size_t) w] = y; w = (w + 1) % M; o[(size_t) i] += x * .7f; }
            if (v == 2) hit (h * .75f, .015f, 2800, 2, .8f);
        }
    }
    void mallet (int v)
    {
        static constexpr float R[4][4] = { { 1, 3.93f, 9.2f, 16 }, { 1, 4, 10, 17 }, { 1, 5.4f, 6.3f, 11 }, { 1, 2, 3.01f, 5.9f } }; static constexpr float D[] = { .35f, 1.6f, .8f, .9f }; const float seq[] = { 0, 7, 12, 4, 7, 16, 12, 19, 24, 16, 12, 7 }; const float base = v == 0 ? C3 : v == 3 ? C5 : C4;
        for (int h = 0; h < 12; ++h) { const float at = (float) h * .5f, f = base * semi (seq[h]); for (int k = 0; k < 4; ++k) partial (f * R[v][k], 1.f / (1 + 1.6f * (float) k), D[v] / (1 + 1.4f * (float) k), at, 0, .001f); hit (at, .008f, v == 0 ? 900 : 3000, 1, .5f); }
        if (v == 1) for (int i = 0; i < kLen; ++i) o[(size_t) i] *= .7f + .3f * std::sin (2 * kPi * 5.5f * T (i));
    }
    void organ (int v)
    {
        static constexpr float H[4][9] = { { 1, .8f, .9f, .5f, 0, .3f, 0, .3f, 0 }, { 1, .9f, .35f, .7f, .1f, .25f, .05f, .5f, .2f }, { 1, .7f, .6f, .5f, .45f, .35f, .3f, .22f, .18f }, { .8f, 1, .7f, .8f, .5f, .6f, .35f, .4f, .25f } }; const float base = v == 1 ? C3 : C3; float ph[27]; for (auto& x : ph) x = r.uni(); Lp l;
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i), sp = std::sin (2 * kPi * (v == 0 ? 3 + 2.2f * std::sin (2 * kPi * t / 6) : 5) * t), br = .6f + .4f * std::sin (2 * kPi * t / 3); float y = 0; const int V = v >= 2 ? 3 : 1;
            for (int d = 0; d < V; ++d) for (int k = 0; k < 9; ++k) { float& p = ph[d * 9 + k]; p += base * (float) (k + 1) * (1 + (float) (d - 1) * (V > 1 ? .0045f : 0) + (v == 0 ? .003f * sp : 0)) / kRate; if (p >= 1) p -= 1; y += tri (p + .25f) * H[v][k] * (k > 3 ? br : 1); }
            y *= v == 0 ? 1 + .25f * sp : v == 2 ? .6f + .5f * br : 1; if (v == 1) y += l.run (r.bi(), 1500) * .8f; if (v == 0) y = std::tanh (y * .5f) * 2; o[(size_t) i] = y;
        }
    }
    void wind (int v)
    {
        float p = 0; Bp n, n2; Lp l; const float base = v == 2 ? C3 : v == 3 ? C3 : C4;
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i), ph = std::fmod (t, 2.f), sw = std::min (1.f, ph * 6) * std::min (1.f, (2 - ph) * 5), k = t < 2 ? 1.f : t < 4 ? 1.5f : 2.f, vib = std::sin (2 * kPi * 5.2f * t) * std::min (1.f, ph) * (v == 1 ? .35f : .12f), bend = v == 1 ? -1.2f * std::exp (-ph * 9) : 0;
            const float f = base * k * semi (vib + bend); p += f / kRate; if (p >= 1) p -= 1; if ((i & 31) == 0) { n.set (f, v == 3 ? 18 : 9); n2.set (f * 2, 5); } const float w = 2 * kPi * p, no = r.bi(); float y;
            if (v == 0) y = std::sin (w) + .35f * std::sin (2 * w) + .12f * std::sin (3 * w) + n2.run (no) * .9f; else if (v == 1) y = std::sin (w) * .8f + .4f * std::sin (2 * w + .4f) + n.run (no) * 2 + n2.run (no) * (.7f + 4 * std::exp (-ph * 14)); else if (v == 2) y = std::tanh (2.4f * std::sin (w)) + .15f * std::sin (5 * w) + no * .03f; else y = std::sin (w) * .45f + n.run (no) * 3.5f + l.run (no, 900) * .5f;
            o[(size_t) i] = y * sw;
        }
    }
    void brass (int v)
    {
        Saw s[6]; float d[6]; for (int i = 0; i < 6; ++i) { d[i] = r.bi() * (v == 1 ? .12f : .05f); s[i].p = r.uni(); } Bp f, m; m.set (1400, 4); const float base = v == 3 ? C2 : C3; const int N = v == 1 ? 6 : 3;
        for (int i = 0; i < kLen; ++i) { const float t = T (i), ph = std::fmod (t, 3.f), e = std::min (1.f, ph * (v == 0 ? 1.2f : 7)) * std::min (1.f, (3 - ph) * 4) * (.75f + .25f * std::sin (kPi * ph / 3)); if ((i & 31) == 0) f.set (180 + 3800 * e * e * (v == 0 ? .5f : 1), 1.1f); float x = 0; for (int k = 0; k < N; ++k) x += s[k].run (base * (t >= 3 ? 1.5f : 1) * (v == 1 && k > 3 ? 2 : 1) * semi (d[k] - .7f * std::exp (-ph * 22) + .09f * std::sin (2 * kPi * 5 * t) * std::min (1.f, ph))); f.run (x); float y = f.lp; if (v == 2) y = m.run (y) * 2.5f; if (v == 3) y = std::tanh (y * 1.8f); o[(size_t) i] = y * e; }
    }
    void speech (int v)
    {
        Saw s; Bp f[4]; float y = 0, tgt = 0, pos = 0, f0 = C3, ft = C3, e = 0, et = 1, no = 0; int next = 0;
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i); if (i >= next) { next = i + (int) ((v == 3 ? .07f + .14f * r.uni() : v == 1 ? .8f : .24f + .2f * r.uni()) * kRate); tgt = r.uni() * 5; static constexpr float n[] = { 0, 3, 5, 7, 0, 10, 12, -5 }; ft = (v == 1 ? C2 : C3) * (v == 1 ? 1.f : semi (n[(int) (r.uni() * 7.99f)])); et = r.uni() < .16f ? 0.f : 1.f; no = r.uni() < .4f ? 1.5f : .1f; }
            const float g = v == 2 ? .02f : .0006f; pos += (tgt - pos) * g; f0 += (ft - f0) * (v == 2 ? .05f : .0012f); e += ((v == 1 ? 1.f : et) - e) * .002f; no *= .99985f; if ((i & 31) == 0) vowel (f, v == 1 ? 2.2f + 1.7f * std::sin (2 * kPi * t / 3) : pos, v == 3 ? 1.35f : 1);
            if (v == 1) for (auto& q : f) q.k = .05f; const float x = s.run (f0 * (v == 2 ? 1 : semi (.15f * std::sin (33 * t)))) * 1.4f + r.bi() * no; formants (x, f, y); if (v == 2) y *= .6f + .4f * std::sin (2 * kPi * 70 * t); o[(size_t) i] = y * e;
        }
    }
    void analog (int v)
    {
        Saw a, b, c; Bp f, f2; float cut = 500, e = 0, p = 0, fr = C2, sy = 0; static constexpr float seq[] = { 0, 0, 12, 0, 3, 0, 10, 12, 0, 7, 0, 15, 0, 12, 3, 5 };
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i), sw = .5f - .5f * std::cos (2 * kPi * t / 6); float x;
            if (v == 0) { x = a.run (C3) + b.run (C3 * 1.006f) + c.run (C2 * .997f); if ((i & 31) == 0) f.set (150 * std::exp2 (sw * 6), 4); f.run (x); x = f.lp; }
            else if (v == 1) { p += C3 / kRate; if (p >= 1) p -= 1; const float w = .5f + .42f * std::sin (2 * kPi * t / 3); x = (p < w ? 1.f : -1.f) + b.run (C4 * 1.003f) * .3f; f.set (6000, .7f); f.run (x); x = f.lp; }
            else if (v == 2) { const int n = (int) (t * 8), q = i % (kRate / 8); if (q == 0) { e = 1; } const float tg = C2 * semi (seq[n & 15]); fr += (tg - fr) * ((n & 3) == 3 ? .0008f : .05f); e *= .99988f; if ((i & 15) == 0) { cut = 180 * std::exp2 (e * (2.5f + 2.5f * sw)); f.set (cut, 7); f2.set (cut * 1.1f, 1); } f.run (a.run (fr)); f2.run (f.lp); x = std::tanh (f2.lp * 2) * std::min (1.f, e * 1.4f); }
            else { p += C3 / kRate; if (p >= 1) { p -= 1; sy = 0; } sy += C3 * (1 + 5 * sw) / kRate; if (sy >= 1) sy -= 1; x = (2 * sy - 1) * (1 - p * .4f); f.set (7000, .7f); f.run (x); x = f.lp; }
            o[(size_t) i] = x;
        }
    }
    void digital (int v)
    {
        float p1 = 0, p2 = 0, p3 = 0, h = 0, fr = C5; int nx = 0; float e = 0;
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i), sw = .5f - .5f * std::cos (2 * kPi * t / 6); float x;
            if (v == 0) { p1 += C3 / kRate; p2 += C3 * 3.414f / kRate; p3 += C3 * 7.07f / kRate; x = std::sin (2 * kPi * p1 + (1 + 5 * sw) * std::sin (2 * kPi * p2 + 2 * std::sin (2 * kPi * p3))); x *= .6f + .4f * std::sin (2 * kPi * 1.5f * t); }
            else if (v == 1) { p1 += C2 / kRate; p2 += C2 * .5f / kRate; x = std::tanh (3 * std::sin (2 * kPi * p1 + (1 + 4 * (.5f + .5f * std::sin (2 * kPi * 1.333f * t))) * std::sin (2 * kPi * p2 * 3) + 2 * std::sin (2 * kPi * p2))); }
            else if (v == 2) { if (i >= nx) { nx = i + (int) ((.02f + .11f * r.uni()) * kRate); static constexpr float n[] = { 0, 2, 4, 7, 9, 12, 14, 16, 19, 24 }; fr = C5 * semi (n[(int) (r.uni() * 9.99f)]); e = .4f + .6f * r.uni(); } e *= .9996f; p1 += fr / kRate; x = std::sin (2 * kPi * p1 + 1.5f * e * std::sin (4 * kPi * p1)) * e; h = h * .9999f + x * .3f; }
            else { p1 += C4 / kRate; p2 += C4 * (1 + 1.5f * std::floor (sw * 6) / 4) / kRate; x = std::sin (2 * kPi * p1) * std::sin (2 * kPi * p2) + .4f * std::sin (2 * kPi * p1); }
            if (p1 > 1000) p1 -= std::floor (p1); o[(size_t) i] = x;
        }
    }
    void nature (int v)
    {
        Lp a, b, c; Bp f, f2; float w = 0, wt = 0;
        for (int i = 0; i < kLen; ++i)
        {
            const float t = T (i), n = r.bi(); float x = 0; if (i % 8000 == 0) wt = r.uni(); w += (wt - w) * .00009f;
            if (v == 0) x = (n - a.run (n, 1800)) * .25f; else if (v == 1) { const float s = std::pow (.5f + .5f * std::sin (2 * kPi * t / 6 - 1.2f), 2.f); x = a.run (n, 300 + 5200 * s) * (.25f + s) * 2 + b.run (n, 90) * 3; } else if (v == 2) { if ((i & 31) == 0) { f.set (220 * std::exp2 (w * 3), 7); f2.set (C4 * std::exp2 (w * 2.f), 14); } x = f.run (n) * (.5f + 2 * w) * 2 + f2.run (n) * 2 * w; } else x = a.run (n, 260) * 1.4f * (.5f + w) + c.run (n, 60);
            o[(size_t) i] = x;
        }
        if (v == 0) for (int k = 0; k < 520; ++k) { const float at = r.uni() * 5.9f, f0 = 900 + 3800 * r.uni() * r.uni(); partial (f0, .5f * r.uni(), .006f + .02f * r.uni(), at, 0, .0006f); }
        if (v == 3) for (int k = 0; k < 420; ++k) { const float q = r.uni(); hit (r.uni() * 5.9f, .0008f + .012f * q * q, 900 + 5000 * r.uni(), 1.5f, .4f + 2.2f * r.uni() * r.uni()); }
    }
    void chirp (float at, float len, float f0, float f1, float amp, float trill = 0)
    {
        float p = 0; const int n = (int) (len * kRate), a = (int) (at * kRate); for (int i = 0; i < n && a + i < kLen; ++i) { const float x = (float) i / (float) n; p += f0 * std::pow (f1 / f0, x) * (1 + trill * std::sin (2 * kPi * 38 * T (i))) / kRate; if (p > 1) p -= 1; o[(size_t) (a + i)] += std::sin (2 * kPi * p) * amp * std::sin (kPi * x); }
    }
    void creature (int v)
    {
        if (v == 0) { float t = .05f; while (t < 5.7f) { const int k = 1 + (int) (r.uni() * 5); const float f = 1800 + 2800 * r.uni(), g = f * (.6f + .9f * r.uni()), l = .04f + .11f * r.uni(); for (int i = 0; i < k; ++i) { chirp (t, l, f, g, .6f + .4f * r.uni(), r.uni() < .4f ? .07f : 0); t += l * 1.25f; } t += .05f + .3f * r.uni(); } }
        if (v == 1) for (int c = 0; c < 5; ++c) { const float f = C5 * 8 * (.92f + .06f * (float) c), rate = .31f + .06f * (float) c; for (float t = .06f * (float) c; t < 5.8f; t += rate) for (int k = 0; k < 4; ++k) chirp (t + (float) k * .034f, .025f, f, f * .985f, .5f - .07f * (float) c); }
        if (v == 2) for (int c = 0; c < 26; ++c) { const float at = r.uni() * 5.5f, f = 140 + 300 * r.uni(); for (int k = 0; k < 9; ++k) { const float a = at + (float) k * .017f; partial (f, .5f, .008f, a); partial (f * 2.7f, .35f, .005f, a); } }
        if (v == 3) { chirp (.0f, 2.2f, C3, C4 * 1.2f, 1); chirp (.05f, 2.2f, C4, C5 * 1.2f, .3f); chirp (2.1f, 1.6f, C4 * 1.4f, C3 * 1.1f, .9f, .015f); chirp (3.6f, 2.3f, C3 * .8f, C3 * 1.7f, 1, .02f); chirp (3.7f, 2.2f, C4 * 1.6f, C4 * .9f, .35f); Lp l; for (auto& x : o) x += l.run (r.bi(), 200) * .25f; }
    }
    void machine (int v)
    {
        Saw a, b; Lp l, m; Bp f, g; float p = 0, h = 0;
        if (v == 0) for (int i = 0; i < kLen; ++i) { const float t = T (i), rv = 1 + .5f * std::sin (2 * kPi * t / 6); if ((i & 31) == 0) f.set (900 * rv, 3); const float x = std::tanh (a.run (C2 * .5f * rv) * 1.6f + b.run (C2 * rv * 1.01f) * .7f + l.run (r.bi(), 900) * .8f); o[(size_t) i] = x + f.run (x) * 1.3f; }
        if (v == 1) { for (int i = 0; i < kLen; ++i) { const float n = r.bi(); o[(size_t) i] = l.run (n, 160) * 2.4f + m.run (n, 1200) * .12f; } for (int k = 0; k < 8; ++k) for (float d : { 0.f, .14f }) { const float at = .75f * (float) k + d; hit (at, .05f, 190, 3, 3); hit (at, .02f, 1500, 5, .8f); partial (C4 * 3, .05f, .25f, at); } for (float q : { 1.f, 1.26f, 1.5f }) chirp (3.6f, 1.9f, C4 * q * 1.01f, C4 * q * .99f, .25f); }
        if (v == 2) { f.set (2100, .8f); for (int i = 0; i < kLen; ++i) { const float t = T (i), n = r.bi(), tn = std::sin (2 * kPi * t / 1.5f + 2 * std::sin (t)); p += (C5 + 1700 * tn * tn) / kRate; if (p > 1) p -= 1; if (i % 6000 == 0) h = r.uni(); const float vce = a.run (C3 * (1 + .2f * h)) * (.5f + .5f * std::sin (21 * t)); o[(size_t) i] = f.run (n * (.4f + .8f * std::abs (tn)) + std::sin (2 * kPi * p) * .5f + vce * (1 - std::abs (tn)) * 1.4f); } }
        if (v == 3) { float fr = 1200; for (int i = 0; i < kLen; ++i) { const float t = T (i); if (i % 147 == 0) fr = t < 1.4f ? (r.uni() < .5f ? 1300.f : 2100.f) : t < 2.6f ? 2100.f + 15 * std::sin (90 * t) : r.uni() < .5f ? 1650.f : 1850.f; p += fr / kRate; if (p > 1) p -= 1; h = std::sin (2 * kPi * p); if (t > 3.6f) h = h * .5f + l.run (r.bi(), 3000) * .9f; o[(size_t) i] = h; } }
    }
    void kick (float at, float a) { float p = 0; for (int i = (int) (at * kRate), j = 0; i < kLen && j < 15000; ++i, ++j) { const float t = T (j); p += (48 + 180 * std::exp (-t * 38)) / kRate; o[(size_t) i] += std::sin (2 * kPi * p) * std::exp (-t * 11) * a; } hit (at, .003f, 3000, 1, a * .6f); }
    void drums (int v)
    {
        if (v == 0) for (int b = 0; b < 3; ++b) { const float s = .125f, z = (float) b * 2; for (int k = 0; k < 16; ++k) { const float at = z + (float) k * s + (k & 1 ? .018f : 0); hit (at, k == 14 ? .12f : .025f, 8500, 1, .5f + .4f * (k % 4 == 0)); } for (int k : { 0, 7, 10 }) kick (z + (float) k * s, 1.6f); if (b == 2) kick (z + 14 * s, 1.2f); for (int k : { 4, 12 }) { hit (z + (float) k * s, .09f, 1900, .7f, 1.8f); partial (190, 1, .06f, z + (float) k * s); } hit (z + 9 * s, .03f, 1900, .7f, .5f); }
        if (v == 1) for (int k = 0; k < 48; ++k) { const float at = (float) k * .125f + (k & 1 ? .02f : 0); const float a = k % 4 == 2 ? 1.f : .45f; hit (at, .03f + .02f * (k % 4 == 2), 6200, 1.2f, a); if (k % 3 == 0) hit (at, .05f, 3400, 9, a * .8f); }
        if (v == 2) { const int pat[] = { 1, 0, 3, 2, 0, 2, 1, 3, 1, 3, 0, 2, 1, 2, 3, 3 }; for (int k = 0; k < 48; ++k) { const int h = pat[k % 16]; const float at = (float) k * .125f + r.uni() * .008f, a = .6f + .4f * r.uni(); if (h == 0) continue; const float f = h == 1 ? C2 * 1.5f : h == 2 ? C3 * 1.5f : C4; partial (f, a, h == 1 ? .22f : .09f, at); partial (f * 1.59f, a * .5f, .06f, at); partial (f * 2.14f, a * .35f, .05f, at); hit (at, .012f, h == 3 ? 3200 : 900, 1, a); } }
        if (v == 3) for (int k = 0; k < 48; ++k) { const float at = (float) k * .125f; hit (at, .003f, k & 1 ? 4200 : 3300, 6, 2.4f); partial (k & 1 ? 2960.f : 2350.f, .3f, .012f, at); if (k % 8 == 0) { hit (at, .02f, 900, 8, 2); partial (C5 * 4, .3f, .3f, at); } if (k % 16 == 13) for (int j = 0; j < 5; ++j) hit (at + (float) j * .02f, .004f, 5000, 5, 1.4f); }
    }
    void tape (int v)
    {
        if (v == 0 || v == 2)
        {
            Saw s[5]; static constexpr float ch[] = { 0, 7, 12, 15, 22 }; Lp l, h; float wow = 0, dr = 1; int cut = 0;
            for (int i = 0; i < kLen; ++i) { const float t = T (i); wow = .25f * std::sin (2 * kPi * .7f * t) + .06f * std::sin (2 * kPi * 9 * t); if (v == 2 && i >= cut) { cut = i + (int) ((.05f + .3f * r.uni()) * kRate); dr = r.uni() < .3f ? .1f : 1.f; } if (v == 2) wow += 5 * std::pow (std::max (0.f, std::sin (2 * kPi * t / 3)), 8.f) * -1; float x = 0; for (int k = 0; k < 5; ++k) x += s[k].run (C3 * semi (ch[k] + wow + .04f * (float) k)); o[(size_t) i] = std::tanh (l.run (x, v ? 1500.f : 2300.f) * .8f) * h.run (dr, 60) + r.bi() * .05f; }
        }
        if (v == 1) { Lp l; for (int i = 0; i < kLen; ++i) o[(size_t) i] = l.run (r.bi(), 2500) * .15f + .1f * std::sin (2 * kPi * C2 * T (i)); for (int k = 0; k < 340; ++k) { const float q = r.uni(); hit (r.uni() * 5.95f, .0004f + .002f * q, 1500 + 5000 * r.uni(), 1.5f, .5f + 3.5f * q * q * q); } }
        if (v == 3) for (int k = 0; k < 170; ++k) { const float at = 5.8f * r.uni(), f = C4 * (1 + std::floor (r.uni() * 7)) * (1 + .02f * r.bi()); partial (f, .7f * r.uni(), .02f + .1f * r.uni(), at, 0, .0005f); hit (at, .006f + .03f * r.uni(), 600 + 4500 * r.uni(), 2.5f, 1.1f * r.uni()); }
    }
};
} // namespace sg
