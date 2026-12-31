#include "../Source/Engine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace ds;
static int fails = 0;
static void check (bool ok, const char* name, double v) { std::printf ("%s  %-46s %.4f\n", ok ? "ok  " : "FAIL", name, v); if (! ok) ++fails; }
using Buf = std::vector<float>;
static double rms (const Buf& b, size_t from, size_t to) { double s = 0; for (size_t i = from; i < to; ++i) s += b[i] * b[i]; return std::sqrt (s / double (to - from)); }
static void run (const Settings& s, Buf& l, Buf& r, double fs) { Engine e; e.prepare (fs); for (size_t i = 0; i < l.size(); i += 64) e.process (&l[i], &r[i], (int) std::min<size_t> (64, l.size() - i), s); }
static Buf sine (double f, double a, double fs, double sec) { Buf b ((size_t) (fs * sec)); for (size_t i = 0; i < b.size(); ++i) b[i] = (float) (a * std::sin (2 * M_PI * f * (double) i / fs)); return b; }
static double freq (const Buf& b, double fs, size_t from) { int z = 0; size_t first = 0, last = 0; for (size_t i = from + 1; i < b.size(); ++i) if (b[i-1] <= 0 && b[i] > 0) { if (! z) first = i; last = i; ++z; } return z > 1 ? (z - 1) * fs / double (last - first) : 0; }
int main()
{
    const double fs = 96000; const size_t N = 96000;
    { // 24 dB/oct slope two and three octaves above cutoff
        Settings s; s.cutoff = { 500, 500 };
        Buf a = sine (2000, .05, fs, 1), b = a; run (s, a, b, fs); double x = rms (a, N/2, N);
        a = sine (4000, .05, fs, 1); b = a; run (s, a, b, fs); double y = rms (a, N/2, N);
        double slope = 20 * std::log10 (x / y); check (slope > 21 && slope < 25, "slope dB/oct", slope);
    }
    { // self oscillation tracks cutoff
        Settings s; s.cutoff = { 1000, 400 }; s.resonance = { 1, 1 };
        Buf a (N * 2), b (N * 2); a[10] = b[10] = .5f; run (s, a, b, fs);
        check (std::abs (freq (a, fs, N) - 1000) < 60, "self-oscillation A Hz", freq (a, fs, N));
        check (std::abs (freq (b, fs, N) - 400) < 25, "self-oscillation B Hz", freq (b, fs, N));
    }
    { // negative side howls in the bass
        Settings s; s.cutoff = { 90, 90 }; s.resonance = { -1, -1 };
        Buf a (N * 3), b (N * 3); a[10] = b[10] = .5f; run (s, a, b, fs);
        double f = freq (a, fs, N); check (f > 8 && f < 90 && rms (a, N*2, N*3) > .1, "bass howl Hz", f);
    }
    { // echo arrives on time: 100 ms on A, 200 ms on B
        Settings s; s.cutoff = { 15000, 15000 }; s.delayIn = { .6f, .6f }; s.program = 4;
        s.para = { (float) (std::log (.1/.003) / std::log (.5/.003)), (float) (std::log (.2/.003) / std::log (.5/.003)) };
        Buf a (N), b (N); a[N/4] = b[N/4] = .9f; run (s, a, b, fs);
        auto peak = [&] (const Buf& q) { size_t m = N/4 + 2000; for (size_t i = m; i < N; ++i) if (std::abs (q[i]) > std::abs (q[m])) m = i; return double (m - N/4) / fs * 1000; };
        check (std::abs (peak (a) - 100) < 1, "delay A ms", peak (a)); check (std::abs (peak (b) - 200) < 1, "delay B ms", peak (b));
    }
    { // cross feedback carries A into silent B
        Settings s; s.cross = { 0, .8f }; Buf a = sine (200, .3, fs, 1), b (N); run (s, a, b, fs);
        check (rms (b, N/2, N) > .05, "cross A>B rms", rms (b, N/2, N));
    }
    { // synced delay: dotted eighth and quarter at 100 BPM
        Settings s; s.cutoff = { 15000, 15000 }; s.delayIn = { .6f, .6f }; s.program = 4; s.syncTime = { syncedDelay (delayParaFor (8), 100), syncedDelay (delayParaFor (9), 100) };
        Buf a (N), b (N); a[1000] = b[1000] = .9f; run (s, a, b, fs);
        auto peak = [&] (const Buf& q) { size_t m = 3000; for (size_t i = m; i < N; ++i) if (std::abs (q[i]) > std::abs (q[m])) m = i; return double (m - 1000) / fs * 1000; };
        check (std::abs (peak (a) - 450) < 1, "synced 1/8D ms @100", peak (a)); check (std::abs (peak (b) - 600) < 1, "synced 1/4 ms @100", peak (b));
        bool fits = true; for (int i = 0; i < numDelayDivisions; ++i) fits &= syncedDelay (delayParaFor (i), 20) <= maxSyncedDelay && delayDivisionIndex (delayParaFor (i)) == i;
        check (fits, "all divisions fit at 20 BPM", fits);
    }
    { // LFO follows the song position: crest on every 1/8 at 120 BPM (4 Hz), from any starting point
        Engine e; e.prepare (fs); Settings s; s.lfoAmount = 1; s.lfoSync = true; s.lfoRate = syncedLfoHz (11, 120); float worst = 0;
        for (int blk = 0; blk < 1500; ++blk)
        {
            const double beats = 37.3 + blk * 64 / fs * 2; const double cyc = beats / lfoDivisions[11].beats; s.lfoPhase = (float) (cyc - std::floor (cyc));
            float l[64] {}, r[64] {}; e.process (l, r, 64, s);
            if (blk > 150) worst = std::max (worst, std::abs (e.modulation() - (float) std::cos (2 * M_PI * (beats + 64 / fs * 2) / .5)));
        }
        check (std::abs (s.lfoRate - 4) < 1e-4, "synced 1/8 Hz @120", s.lfoRate); check (worst < .05, "LFO phase error", worst);
    }
    for (int p = 0; p < 8; ++p) // each program makes sound through the delay path only after the hit
    {
        Settings s; s.cutoff = { 9000, 9000 }; s.delayIn = { .8f, .8f }; s.program = p; s.lfoAmount = .3f; s.para = { .6f, .6f };
        Buf a (N), b (N); for (int i = 0; i < 960; ++i) a[N/4 + (size_t) i] = b[N/4 + (size_t) i] = (float) (.7 * std::sin (i * .05)); run (s, a, b, fs);
        char n[64]; std::snprintf (n, 64, "program %d tail rms", p + 1); check (rms (a, N/4 + 1100, N/2) > 1e-4, n, rms (a, N/4 + 1100, N/2));
    }
    { // torture: random extreme settings, switching every block
        std::mt19937 g (7); std::uniform_real_distribution<float> u (-1, 1); float peak = 0; bool fin = true;
        for (double rate : { 44100., 88200., 96000., 192000., 384000. })
        {
            Engine e; e.prepare (rate); Settings s;
            for (int blk = 0; blk < 1500; ++blk)
            {
                if (blk % 40 == 0) { auto up = [&] { return .5f + .5f * u (g); };
                    s.gain = 60 * up(); s.lfoAmount = u (g); s.lfoRate = 22 * up() + .1f; s.program = (int) (up() * 7.99f);
                    for (size_t c = 0; c < 2; ++c) { s.cutoff[c] = 20 * std::pow (900.f, up()); s.resonance[c] = u (g); s.env[c] = u (g); s.cross[c] = u (g); s.fm[c] = up(); s.delayIn[c] = u (g); s.delayFb[c] = up(); s.para[c] = up(); } }
                float l[256], r[256]; for (int i = 0; i < 256; ++i) { l[i] = u (g); r[i] = u (g); }
                e.process (l, r, 256, s);
                for (float x : l) { fin &= std::isfinite (x); peak = std::max (peak, std::abs (x)); }
            }
        }
        check (fin, "torture finite", fin); check (peak < 3, "torture peak", peak);
    }
    for (int p = 0; p < 8; ++p)
    { Settings s; s.program = p; s.delayIn = { .5f, .5f }; Buf a = sine (100, .5, fs, 5), b = a; auto t = std::chrono::steady_clock::now(); run (s, a, b, fs);
      double d = std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / 5 * 100; char n[64]; std::snprintf (n, 64, "program %d cpu %%", p + 1); check (d < 50, n, d); }
    std::printf ("%d failures\n", fails); return fails;
}
