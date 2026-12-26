// Quick sanity test for the sequencer engine (no JUCE needed):
//   g++ -std=c++17 -O2 -I../Source EngineTest.cpp -o enginetest && ./enginetest
#include "Modulation.h"
#include <cstdio>
#include <vector>
#include <map>

using namespace cp;

struct Rec { int64_t t; int ph, pitch; bool on; };

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf ("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)

static std::vector<Rec> run (Pattern& pat, std::array<PlayheadSettings, kNumPlayheads> heads, double beats, int block, Scale sc = {})
{
    SequencerEngine e; e.prepare (48000.0);
    std::vector<Rec> out;
    const double bpm = 120, spb = 48000.0 * 60 / bpm;
    int64_t clock = 0;
    const int64_t total = (int64_t) (beats * spb);
    while (clock < total)
    {
        const double ppq = clock / spb + 1e-9 * ((clock / block) % 3); // add jitter
        e.process (ppq, bpm, block, pat, heads, sc, 0, [&] (const SeqEvent& ev)
                   { out.push_back ({ clock + ev.sampleOffset, ev.playhead, ev.pitch, ev.velocity > 0 }); });
        clock += block;
    }
    return out;
}

int main()
{
    Pattern pat; pat.lengthSteps = 16;
    pat.add ({ 0, 2, 60, 100 });
    pat.add ({ 4, 1, 62, 100 });
    pat.add ({ 8, 4, 64, 100 });
    pat.add ({ 15, 1, 67, 100 });

    std::array<PlayheadSettings, kNumPlayheads> heads;
    for (auto& h : heads) h.on = false;
    heads[0].on = true;

    // Forward, 2 loops (8 beats) -> 8 note-ons, all balanced
    for (int block : { 64, 512, 1000 })
    {
        auto ev = run (pat, heads, 8.0, block);
        int ons = 0, offs = 0; for (auto& r : ev) (r.on ? ons : offs)++;
        CHECK (ons == 8); if (ons != 8) { std::printf("block %d ons %d\n", block, ons); for (auto& r: ev) if (r.on) std::printf("  t=%lld p=%d\n", (long long) r.t, r.pitch);}
        CHECK (offs >= ons - 1);
        // first note at t=0, second at step 4 = 1 beat = 24000 samples
        CHECK (ev.size() > 2 && ev[0].on && ev[0].t == 0 && ev[0].pitch == 60);
    }

    // Reverse: first note heard is the one ending at the loop end (67)
    heads[0].direction = Reverse;
    { auto ev = run (pat, heads, 4.0, 256); CHECK (! ev.empty() && ev[0].pitch == 67 && ev[0].t == 0); }

    // Ping-pong over 2 cycles of 16 steps: edge notes once per turn, inner notes twice
    heads[0].direction = PingPong;
    { auto ev = run (pat, heads, 8.0, 256); int ons = 0; for (auto& r : ev) ons += r.on; CHECK (ons == 6); }

    // Half speed + scale-degree transpose in C major: +2 degrees of C = E
    heads[0].direction = Forward; heads[0].rate = 0.5; heads[0].transpose = 2;
    Scale sc; sc.type = 1; sc.diatonicShift = true;
    { auto ev = run (pat, heads, 8.0, 320, sc); int ons = 0; for (auto& r : ev) ons += r.on;
      CHECK (ons == 4); CHECK (ev[0].pitch == 64); }

    // Balanced on/off per pitch after allNotesOff
    heads[0].rate = 3.0; heads[1].on = true; heads[1].rate = 1.0; heads[1].channel = 1; heads[1].transpose = 0;
    {
        SequencerEngine e; e.prepare (44100);
        std::map<int,int> bal; const double spb = 44100 * 60 / 97.0;
        auto f = [&] (const SeqEvent& ev) { bal[ev.channel * 128 + ev.pitch] += ev.velocity > 0 ? 1 : -1; CHECK (bal[ev.channel*128+ev.pitch] >= 0 && bal[ev.channel*128+ev.pitch] <= 1); };
        for (int i = 0; i < 500; ++i) e.process (i * 441 / spb, 97, 441, pat, heads, Scale {}, 0, f);
        e.allNotesOff (f);
        for (auto& [k, v] : bal) CHECK (v == 0);
    }

    // LFO shapes and matrix
    {
        LfoSettings l; l.beats = 4; l.shape = Sine;
        CHECK (std::abs (lfoValue (l, 0, 1.0, 0) - 1.0) < 1e-9);
        l.offset = -0.5; CHECK (std::abs (lfoValue (l, 0, 1.0, 0) - 0.5) < 1e-9);
        ModSetup m; m.lfo[0].shape = Square; m.lfo[0].beats = 2;
        m.amount[0][0][ModTranspose] = 0.5f; m.amount[0][1][ModRate] = 0.5f;
        auto a = modulate (m, 0.0, 0.0), b = modulate (m, 1.0, 0.0);
        CHECK (a.heads[0].transpose == 6); CHECK (b.heads[0].transpose == -6);
        CHECK (std::abs (a.heads[1].rateMod - 2.0) < 1e-9); CHECK (std::abs (b.heads[1].rateMod - 0.5) < 1e-9);
        CHECK (a.heads[2].rateMod == 1.0 && ! a.heads[2].rateModulated);
    }

    // constant double rate through modulation = twice as many notes, no jumps or hanging notes
    {
        SequencerEngine e; e.prepare (48000);
        std::array<PlayheadSettings, kNumPlayheads> h2;
        for (auto& h : h2) h.on = false;
        h2[0].on = true; h2[0].rateMod = 2.0; h2[0].rateModulated = true;
        int ons = 0, offs = 0;
        auto f = [&] (const SeqEvent& ev) { (ev.velocity > 0 ? ons : offs)++; };
        const double spb = 24000;
        for (int i = 0; i < 1500; ++i) e.process (i * 128 / spb, 120, 128, pat, h2, Scale {}, 0, f); // 8 beats
        e.allNotesOff (f);
        CHECK (ons == 16); CHECK (offs == ons);
    }

    std::printf (fails ? "%d FAILURES\n" : "All engine tests passed\n", fails);
    return fails ? 1 : 0;
}
