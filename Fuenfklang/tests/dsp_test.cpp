#include "../Source/Dsp.h"
#include <cstdio>
#include <cstdlib>

static int failures = 0;
static void check (bool ok, const char* what)
{
    std::printf ("%s %s\n", ok ? "OK  " : "FAIL", what);
    if (! ok) ++failures;
}

// Grundfrequenz per Autokorrelation mit parabolischer Interpolation
static double measure (const std::vector<float>& x, double fs, double expected)
{
    const int lo = int (fs / expected * 0.8), hi = int (fs / expected * 1.2) + 2;
    std::vector<double> r (size_t (hi + 2), 0.0);
    int best = lo;
    for (int lag = lo - 1; lag <= hi + 1; ++lag)
    {
        for (size_t i = 0; i + size_t (lag) < x.size(); ++i) r[size_t (lag)] += double (x[i]) * x[i + size_t (lag)];
        if (lag >= lo && lag <= hi && r[size_t (lag)] > r[size_t (best)]) best = lag;
    }
    const double a = r[size_t (best - 1)], b = r[size_t (best)], c = r[size_t (best + 1)];
    return fs / (best + 0.5 * (a - c) / (a - 2 * b + c));
}

int main()
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (double f : { 55.0, 220.0, 880.0 })
            for (float damp : { 0.0f, 0.5f, 1.0f })
            {
                fk::Resonator r;
                r.prepare (fs);
                r.setTarget (f, 3.0f, damp);
                std::vector<float> tail;
                for (int i = 0; i < int (fs); ++i)
                {
                    const float y = r.process (i == 0 ? 1.0f : 0.0f);
                    if (i > int (fs * 0.3) && i < int (fs * 0.6)) tail.push_back (y);
                }
                float mean = 0;
                for (float v : tail) mean += v / float (tail.size());
                for (float& v : tail) v -= mean;
                const double cents = 1200.0 * std::log2 (measure (tail, fs, f) / f);
                char msg[128];
                std::snprintf (msg, sizeof msg, "Stimmung fs=%.0f f=%.0f damp=%.1f: %+.2f Cent", fs, f, damp, cents);
                check (std::fabs (cents) < 5.0, msg);
            }

    // Extremwerte: keine NaN, kein Aufschaukeln
    for (double fs : { 44100.0, 192000.0 })
        for (float note : { 24.0f, 72.0f })
        {
            fk::Engine e;
            e.prepare (fs);
            fk::Params p;
            p.gainDb = 24; p.resonance = 1; p.decaySec = 10; p.damping = 0; p.note = note;
            p.offsets = { 24, 24, -24, -24 }; p.envSemis = 24; p.compAmount = 1; p.mix = 1;
            e.setParams (p);
            std::vector<float> l (512), r (512);
            float peak = 0, last = 0;
            bool finite = true;
            std::srand (1);
            const int blocks = int (fs * 20 / 512);
            for (int b = 0; b < blocks; ++b)
            {
                for (size_t i = 0; i < l.size(); ++i)
                    l[i] = r[i] = b < blocks / 4 ? float (std::rand()) / float (RAND_MAX) * 2 - 1 : 0.0f;
                e.process (l.data(), r.data(), 512);
                last = 0;
                for (float v : l) { finite = finite && std::isfinite (v); peak = std::max (peak, std::fabs (v)); last = std::max (last, std::fabs (v)); }
            }
            char msg[128];
            std::snprintf (msg, sizeof msg, "Stabilitaet fs=%.0f note=%.0f: peak=%.2f ende=%.5f", fs, note, peak, last);
            check (finite && peak <= 1.05f && last < 0.05f, msg);
        }

    // Mix = 0 laesst das Signal unveraendert
    fk::Engine e;
    e.prepare (48000);
    fk::Params p;
    p.mix = 0;
    e.setParams (p);
    std::vector<float> x (256), mono;
    for (size_t i = 0; i < x.size(); ++i) x[i] = 0.5f * float (std::sin (0.05 * double (i)));
    mono = x;
    e.process (mono.data(), nullptr, 256);
    float diff = 0;
    for (size_t i = 0; i < x.size(); ++i) diff = std::max (diff, std::fabs (x[i] - mono[i]));
    check (diff < 1.0e-4f, "Mix 0 = Original (Mono)");

    return failures == 0 ? 0 : 1;
}
