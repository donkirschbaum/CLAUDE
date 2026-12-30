#pragma once
// Eingebaute Samples: komplett berechnet, es liegen keine fremden Aufnahmen bei.
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>
namespace hw {
struct Sample { std::vector<float> d; double sr = 44100; };
using SampleRef = std::shared_ptr<const Sample>;
constexpr int NumSamples = 46;      // Index 0 = Aus, 1 = eigenes Sample der Spur

struct Bank
{
    std::vector<SampleRef> s; uint32_t r = 1;
    float n() { r = r * 1664525u + 1013904223u; return (float) (int32_t) r * (1.f / 2147483648.f); }
    static constexpr double SR = 44100, TAU = 6.283185307179586;
    using Buf = std::vector<float>;
    struct Band { double l = 0, b = 0; double operator() (double x, double f, double q) { const double g = std::tan (3.14159265 * std::min (f, 20000.) / SR), k = 1 / q, a = 1 / (1 + g * (g + k)); const double v3 = x - l, v1 = a * b + g * a * v3, v2 = l + g * v1; b = 2 * v1 - b; l = 2 * v2 - l; return v1 * k; } };
    static double saw (double p) { return 2 * (p - std::floor (p)) - 1; }
    static double sn (double p) { return std::sin (TAU * p); }
    void add (double sec, const std::function<double (double, int)>& f, double fadeOut = .01)
    {
        auto o = std::make_shared<Sample>(); const int N = (int) (sec * SR); o->d.resize ((size_t) N); float pk = 1e-6f;
        for (int i = 0; i < N; ++i) { o->d[(size_t) i] = (float) f (i / SR, i); pk = std::max (pk, std::abs (o->d[(size_t) i])); }
        const int fo = (int) (fadeOut * SR); for (int i = 0; i < N; ++i) { float g = .9f / pk; if (N - i < fo) g *= (float) (N - i) / fo; o->d[(size_t) i] *= g; }
        s.push_back (o);
    }
    void chord (std::vector<int> st, double sec, double dec, double bright, double root = 130.81)
    {
        std::vector<double> ph (st.size() * 2); for (auto& p : ph) p = (n() + 1) * .5; double lp = 0, lp2 = 0;
        add (sec, [&, dec, bright, root] (double t, int) { double x = 0; for (size_t i = 0; i < ph.size(); ++i) { ph[i] += root * std::pow (2., (st[i / 2] + (i & 1 ? .08 : -.06)) / 12) / SR; x += saw (ph[i]); }
            const double c = std::min (.9, .03 + bright * std::exp (-t * 6)); lp += c * (x - lp); lp2 += c * (lp - lp2); return lp2 * std::exp (-t / dec) * std::min (1., t * 400); });
    }
    void vowel (double f1, double f2, double f3, double root, double sec)
    {
        Band a, b, c; double p = 0; add (sec, [&, f1, f2, f3, root, sec] (double t, int) { p += root * (1 + .012 * sn (5.3 * t) - .05 * std::exp (-t * 30)) / SR; const double x = saw (p) + n() * .06; return (a (x, f1, 9) + .6 * b (x, f2, 11) + .3 * c (x, f3, 12)) * std::min (1., t * 60) * std::min (1., (sec - t) * 6); }, .05);
    }
    void metal (std::vector<double> f, double sec, double dec, double noise, double strike)
    {
        std::vector<double> ph (f.size()); add (sec, [&, dec, noise, strike] (double t, int) { double x = 0; for (size_t i = 0; i < f.size(); ++i) { ph[i] += f[i] / SR; x += sn (ph[i]) * std::exp (-t * (1 + (double) i * .7) / dec) / (1 + (double) i * .25); } return x + n() * (noise * std::exp (-t * 3 / dec) + strike * std::exp (-t * 400)); });
    }
    struct Hit { double at; int which; double vel; };
    void loop (std::vector<Hit> h, double steps, double swing)         // steps Sechzehntel bei 125 BPM
    {
        const double st = 60. / 125 / 4; std::vector<SampleRef> src = s; Buf b ((size_t) (steps * st * SR)); for (auto& k : h) { const bool odd = ((int) k.at) & 1; const size_t at = (size_t) ((k.at + (odd ? swing : 0)) * st * SR); const auto& d = src[(size_t) k.which]->d; for (size_t i = 0; i < d.size() && at + i < b.size(); ++i) b[at + i] += d[i] * (float) k.vel; }
        double lp = 0; add (steps * st, [&] (double, int i) { const double x = std::tanh (b[(size_t) i] * 1.6); lp += .75 * (x - lp); return lp; }, .004);
    }
    Bank()
    {
        s.push_back (nullptr); s.push_back (nullptr);
        { add (.02, [&] (double t, int i) { return (i < 3 ? 1. : 0.) + sn (3200 * t) * std::exp (-t * 900); }); }                                               // Klick
        { Band b; add (.05, [&] (double t, int) { return b (n() * std::exp (-t * 300), 1800, 1.2) + .4 * sn (900 * t) * std::exp (-t * 350); }); }                // Knack
        { Band b; add (.12, [&] (double t, int) { return sn (1750 * t) * std::exp (-t * 90) + .6 * sn (2630 * t) * std::exp (-t * 140) + b (n(), 4000, 1) * std::exp (-t * 500); }); } // Stock
        { double p = 0; add (.3, [&] (double t, int) { p += (60 + 240 * std::exp (-t * 60)) / SR; return sn (p) * std::exp (-t * 18) + n() * .3 * std::exp (-t * 300); }); }  // Stoss
        { double c = 0, lp = 0; Band b; add (2, [&] (double, int) { if (n() > .9994) c = n(); c *= .9; lp += .1 * (n() - lp); return b (c * 6, 2500, .7) + lp * .06; }); }  // Vinyl
        { double lp = 0, hp = 0; add (2, [&] (double t, int) { const double x = n(); lp += .35 * (x - lp); hp += .02 * (lp - hp); return (lp - hp) * (1 + .1 * sn (.5 * t)); }); } // Bandrauschen
        { Band a, b; double c = 0; add (2, [&] (double, int) { if (n() > .985) c = n(); c *= .82; return a (c, 5200, .8) + .35 * b (n(), 1100, .5); }); }               // Regen
        { Band a, b; double e = 0; add (.9, [&] (double t, int) { if (n() > .996) e = 1; e *= .994; return (a (n(), 5300, 14) + b (n(), 7900, 16)) * e * std::exp (-t * 3.5); }); } // Kette
        { Band a, b, c; add (.45, [&] (double t, int) { const double e = std::exp (-t * 11) + .8 * std::exp (-std::max (0., t - .035) * 60) * (t > .035); return (a (n(), 6400, 9) + b (n(), 8700, 9) + c (n(), 11200, 7)) * e; }); } // Tamburin
        { Band a, b; add (1.2, [&] (double t, int) { double e = 0; for (int k = 0; k < 4; ++k) { const double q = t - k * .09; if (q > 0) e += std::exp (-q * 14) * (1 - k * .18); } return (a (n(), 7200, 22) + b (n(), 9900, 24)) * e; }); } // Schellen
        metal ({ 2093, 4730, 7340, 9120, 11800 }, 1, .22, .01, .15);                                                                                             // Glas
        metal ({ 311, 857, 1680, 2777, 4148, 5794 }, 1.6, .5, .01, .2);                                                                                          // Stahlrohr
        metal ({ 183, 271, 407, 533, 771, 1013, 1391, 1777, 2311 }, .9, .16, .3, .5);                                                                            // Blech
        { double p = 0; add (.18, [&] (double t, int) { p += (600 + 1500 * t * 6) / SR; return sn (p) * std::exp (-t * 30) * std::min (1., t * 800); }); }       // Tropfen
        { Band a, b; add (.8, [&] (double t, int) { return (a (n(), 1400 + 900 * t, 2) + .5 * b (n(), 4200, 2)) * std::sin (3.14159 * std::min (1., t / .8)); }); } // Atem
        vowel (740, 1180, 2600, 130.81, .9); vowel (430, 820, 2500, 130.81, .9); vowel (310, 700, 2300, 196., .7);                                               // Ah Oh Hu
        chord ({ 0, 3, 7, 12 }, 1.2, .25, .5); chord ({ 0, 4, 7, 12 }, 1.2, .25, .5); chord ({ 0, 3, 7, 10 }, 2, .5, .35); chord ({ 0, 3, 7, 10, 14 }, 2.4, .6, .3); // Stabs
        { double p = 0; add (1.4, [&] (double t, int) { p += 130.81 / SR; return (sn (p) + .7 * sn (2 * p) + .5 * sn (3 * p) + .3 * sn (4 * p) + .25 * sn (6 * p)) * std::min (1., t * 200) * std::min (1., (1.4 - t) * 8); }); } // Orgel
        { std::vector<double> p (8); double lp = 0; add (2.5, [&] (double t, int) { double x = 0; const double iv[4] = { 0, 7, 12, 15 }; for (size_t i = 0; i < 8; ++i) { p[i] += 130.81 * std::pow (2., (iv[i / 2] + ((double) i - 3.5) * .03) / 12) / SR; x += saw (p[i]); } lp += .18 * (x - lp); return lp * std::min (1., t * 5) * std::min (1., (2.5 - t) * 3); }); } // Streicher
        { double p = 0, lp = 0; add (.9, [&] (double t, int) { p += 65.41 / SR; const double x = saw (p); lp += (.02 + .5 * std::exp (-t * 14)) * (x - lp); return lp * std::exp (-t * 4.5); }); } // Zupfbass
        { double p = 0; add (1.4, [&] (double t, int) { p += 65.41 / SR; return std::tanh (1.6 * sn (p)) * std::min (1., t * 300) * std::min (1., (1.4 - t) * 6); }); }  // Subbass
        { double a = 0, b = 0, c = 0, lp = 0; add (2, [&] (double t, int) { a += 65.41 / SR; b += 65.95 / SR; c += 64.8 / SR; lp += .1 * (saw (a) + saw (b) + saw (c) - lp); return lp * std::min (1., t * 100); }); } // Reese
        { double p = 0; add (2, [&] (double t, int) { p += (28 + 140 * std::exp (-t * 2.4)) / SR; return std::tanh (2 * sn (p)) * std::exp (-t * 1.1); }); }      // Subfall
        { Band b; double p = 0; add (3, [&] (double t, int) { p += (110 * std::pow (2., t)) / SR; return (b (n(), 300 * std::pow (2., t * 1.7), 3) + .25 * saw (p)) * t / 3; }, .02); } // Anstieg
        { Band a, b; add (1.5, [&] (double t, int) { return (a (n(), 7000, 1) + b (n(), 3500, 2)) * std::exp ((t - 1.5) * 4); }, .003); }                        // Rueckwaerts
        { Band a, b, c; add (2.4, [&] (double t, int) { return (a (n(), 8800, 1.4) + .7 * b (n(), 5100, 4) + .5 * c (n(), 3170, 9)) * (std::exp (-t * 2.2) + .5 * std::exp (-t * 14)); }); } // Crash
        metal ({ 98, 143, 217, 291, 377, 463, 611, 787, 1021 }, 3, 1.1, .02, .1);                                                                                // Gong
        { double p = 0; add (.35, [&] (double t, int) { p += (150 + 5000 * std::exp (-t * 22)) / SR; return saw (p) * std::exp (-t * 9); }); }                    // Laser
        { double p = 0; add (1, [&] (double t, int) { p += (sn (4 * t) > 0 ? 880 : 659.3) / SR; return std::tanh (3 * sn (p)) * std::min (1., t * 200); }); }     // Alarm
        { Band a; double h = 0; add (1, [&] (double t, int i) { if (i % 14 == 0) h = n() + .7 * sn (440 * t) * (sn (7 * t) > 0); return a (h, 1500, 1.3) * (t < .04 || t > .93 ? 1.6 : .8); }); } // Funkgeraet
        { double p = 0; Band b; add (.5, [&] (double t, int) { p += (52 + 70 * std::exp (-t * 45)) / SR; return sn (p) * std::exp (-t * 11) + .5 * b (n(), 2800, 1.5) * std::exp (-t * 160) + .12 * sn (p * 1.6) * std::exp (-t * 22); }); } // Echte Kick
        { double p = 0; Band a, b; add (.4, [&] (double t, int) { p += (188 + 60 * std::exp (-t * 80)) / SR; return .7 * sn (p) * std::exp (-t * 20) + .35 * sn (p * 1.58) * std::exp (-t * 28) + (a (n(), 4800, .7) + .5 * b (n(), 2100, 1)) * std::exp (-t * 15); }); } // Echte Snare
        { Band a, b; add (.6, [&] (double t, int) { double e = 0; for (int k = 0; k < 4; ++k) { const double q = t - k * .011; if (q > 0) e += std::exp (-q * (k == 3 ? 16 : 170)); } return a (n(), 1250, 1.8) * e + .3 * b (n(), 2700, 1.2) * e; }); } // Raumklatschen
        const int K = 37, S = 38, H = 10, X = 4;
        loop ({ {0,K,1},{2,K,.8},{4,S,1},{7,S,.3},{9,S,.3},{10,K,.9},{11,K,.7},{12,S,1},{15,S,.35},{0,H,.3},{2,H,.25},{4,H,.3},{6,H,.25},{8,H,.3},{10,H,.25},{12,H,.3},{14,H,.4} }, 16, .1);
        loop ({ {0,K,1},{3,K,.6},{4,S,1},{6,K,.8},{8,K,.6},{9,S,.35},{12,S,1},{14,K,.7},{15,S,.3},{0,H,.35},{2,H,.3},{3,H,.15},{4,H,.35},{6,H,.3},{8,H,.35},{10,H,.4},{11,H,.15},{12,H,.35},{14,H,.3} }, 16, .22);
        loop ({ {0,K,1},{4,S,.9},{5,S,.25},{7,K,.7},{8,K,.8},{10,S,.8},{13,S,.4},{14,S,.8},{0,H,.35},{1,X,.2},{2,H,.3},{4,H,.35},{6,H,.3},{8,H,.35},{10,H,.3},{11,X,.25},{12,H,.35},{14,H,.3} }, 16, .06);
        { std::vector<double> ph (3); double at[7] = { 0, .36, .48, .96, 1.2, 1.44, 1.68 }, f[7] = { 210, 330, 325, 208, 333, 212, 210 }; double p = 0; add (1.92, [&] (double t, int) { int k = 0; while (k < 6 && t >= at[k + 1]) ++k; const double q = t - at[k]; p += f[k] * (1 + .15 * std::exp (-q * 60)) / SR; return sn (p) * std::exp (-q * (k == 2 ? 30 : 12)) + n() * .3 * std::exp (-q * 350); }); } // Conga-Loop
        { Band b; add (.96, [&] (double t, int) { const int k = (int) (t / .12); const double q = t - k * .12; return b (n(), 6800, 1.3) * (k & 1 ? .55 : 1.) * std::min (1., q * 60) * std::exp (-std::max (0., q - .017) * 45); }); }  // Shaker-Loop
        { double p = 0; Band a; add (.3, [&] (double t, int) { p += (86 + 40 * std::exp (-t * 70)) / SR; return sn (p) * std::exp (-t * 22) + .6 * a (n(), 640, 3) * std::exp (-t * 45) + .3 * n() * std::exp (-t * 500); }); }          // Kistenschlag
    }
};
inline const Bank& bank() { static const Bank b; return b; }
} // namespace hw
