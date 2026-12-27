#include "Engine.h"
#include <cstdio>
#include <map>
#include <tuple>
#include <vector>
using namespace ag;

static int fails = 0;
#define CHECK(c) do { if (! (c)) { std::printf ("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)

struct Ev { long t; Event e; };

static std::vector<Ev> run (const Pattern& p, const Setup& s, int block, double beats)
{
    static Engine eng; eng.reset();
    std::vector<Ev> out;
    const double sr = 48000, bpm = 120, spb = sr * 60 / bpm;
    const long total = (long) (beats * spb);
    for (long done = 0; done < total; done += block)
    {
        const int n = (int) std::min<long> (block, total - done);
        eng.process (done / spb, bpm, sr, n, p, s, [&] (const Event& e) { CHECK (e.sample >= 0 && e.sample < n + 1); out.push_back ({ done + e.sample, e }); });
    }
    eng.flush ([&] (const Event& e) { out.push_back ({ total, e }); });
    return out;
}

static int ons (const std::vector<Ev>& v) { int n = 0; for (auto& x : v) n += x.e.velocity > 0; return n; }

static void balanced (const std::vector<Ev>& v)
{
    std::map<std::tuple<int,int,int>, int> open;
    for (auto& x : v)
    {
        int& o = open[{ x.e.route, x.e.channel, x.e.pitch }];
        o += x.e.velocity > 0 ? 1 : -1;
        CHECK (o >= 0 && o <= 1);
    }
    for (auto& kv : open) CHECK (kv.second == 0);
}

int main()
{
    Pattern p; p.add ({ 0, 2, 60, 100 }); p.add ({ 4, 2, 64, 100 }); p.add ({ 9, 3, 67, 100 });
    Setup s; s.scale.type = 0; s.scale.degrees = false;
    auto& h = s.heads[0]; h.on = true; h.loopLength = 16;

    auto base = run (p, s, 512, 8.0);             // two loops
    CHECK (ons (base) == 6);
    CHECK (base[0].t == 0 && base[0].e.pitch == 60);
    for (auto& x : base) if (x.e.velocity > 0 && x.e.pitch == 64) { CHECK (std::labs (x.t % 96000 - 24000) <= 1); }
    balanced (base);

    h.direction = Reverse;  auto rev = run (p, s, 512, 4.0); CHECK (ons (rev) == 3); CHECK (rev[0].e.pitch == 67); balanced (rev);
    h.direction = PingPong; CHECK (ons (run (p, s, 512, 8.0)) == 5);
    h.direction = Forward;

    h.rate = 2.0; CHECK (ons (run (p, s, 256, 4.0)) == 6); h.rate = 1.0;
    h.echoes = 2; CHECK (ons (run (p, s, 256, 4.0)) >= 7); balanced (run (p, s, 256, 4.0)); h.echoes = 0;

    // every time curve: same result for any block size, no hanging notes
    for (int c = 0; c < kNumCurves; ++c)
        for (int dir = 0; dir < 3; ++dir)
        {
            h.curve = c; h.amount = 1.0f; h.direction = dir; h.cycle = 16;
            auto a = run (p, s, 64, 8.0), b = run (p, s, 1024, 8.0);
            balanced (a); balanced (b);
            CHECK (ons (a) == ons (b));
            CHECK (ons (a) >= 2 && ons (a) < 60);
            for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) CHECK (std::labs (a[i].t - b[i].t) <= 2);
        }
    h.curve = Linear; h.direction = Forward;

    // offset timer: silent while waiting, then the same notes, shifted
    h.delay = 12;
    auto late = run (p, s, 512, 7.0);
    CHECK (ons (late) == 3 && late[0].t == 12 * 6000 && late[0].e.pitch == 60);
    h.delay = 0;

    // random generator keeps to its levels
    Scale minor; minor.type = 2;
    for (uint32_t seed = 1; seed < 2000; ++seed)
    {
        const int length = 1 + (int) (seed % 64), density = 1 + (int) (seed % 4), span = 1 + (int) (seed / 4 % 4), longMode = 1 + (int) (seed / 16 % 2);
        const Pattern r = randomPattern ({ density, span, longMode }, length, minor, seed);
        const auto b = noteBounds (density, length);
        CHECK (r.count >= b.first && r.count <= b.second);
        int lo = 127, hi = 0, longest = 0;
        for (int i = 0; i < r.count; ++i)
        {
            const Note& n = r.notes[(size_t) i];
            lo = std::min (lo, n.pitch); hi = std::max (hi, n.pitch); longest = std::max (longest, n.length);
            CHECK (minor.contains (n.pitch) && n.start >= 0 && n.start + n.length <= length);
        }
        CHECK (hi - lo <= spanBounds (span).second);
        if (longMode == 2) CHECK (longest <= 2);
        if (longMode == 1 && length >= 16 && density < 3) CHECK (longest >= 4);
        CHECK (randomPattern ({}, 32, minor, seed).count >= 4);
    }
    CHECK (noteBounds (1, 32).first == 4 && noteBounds (4, 32).second == 32);

    s.lanes[0].target = LaneTranspose; s.lanes[0].v.fill (1.0f);
    CHECK (run (p, s, 512, 4.0)[0].e.pitch == 72);
    s.lanes[0].target = LaneOff;

    for (int i = 0; i < kHeads; ++i) { s.heads[(size_t) i] = h; s.heads[(size_t) i].route = i % 3; s.heads[(size_t) i].rate = 0.5 + 0.25 * i; s.heads[(size_t) i].echoes = 3; }
    balanced (run (p, s, 333, 32.0));

    std::printf (fails ? "%d failures\n" : "engine tests ok\n", fails);
    return fails ? 1 : 0;
}
