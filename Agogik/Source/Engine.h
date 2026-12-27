// Agogik – multi-playhead sequencer engine (no JUCE, real-time safe)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

namespace ag
{
constexpr int kHeads = 8, kMaxNotes = 512, kMaxSteps = 64, kLanes = 4, kLanePoints = 16;
constexpr double kTicksPerBeat = 1024.0;   // time-warp resolution (about 0.5 ms at 120 bpm)

struct Note { int start = 0, length = 1, pitch = 60, velocity = 100; };

struct Pattern
{
    std::array<Note, kMaxNotes> notes {};
    int count = 0;
    bool add (const Note& n) { if (count >= kMaxNotes) return false; notes[(size_t) count++] = n; return true; }
    void remove (int i)
    {
        if (i < 0 || i >= count) return;
        for (; i < count - 1; ++i) notes[(size_t) i] = notes[(size_t) i + 1];
        --count;
    }
};

enum Direction { Forward, Reverse, PingPong };
enum Curve { Linear, Swing, Strum, Accelerate, Brake, Bounce, Elastic, Wave, Stutter, kNumCurves };

struct Head
{
    bool   on = false;
    double rate = 1.0;
    int    direction = Forward;
    int    loopStart = 0, loopLength = 32;   // steps
    double offset = 0.0;                     // steps: where in the loop reading begins
    double delay = 0.0;                      // steps: the playhead waits this long before it enters
    int    transpose = 0;
    float  velScale = 1.0f, velComp = 0.0f;  // comp: -1 expand .. +1 squash
    float  gate = 0.95f;
    int    channel = 1;
    int    curve = Linear;
    float  amount = 0.5f;
    double cycle = 16.0;                     // steps
    int    echoes = 0;
    double echoTime = 3.0;                   // steps
    float  echoDecay = 0.65f;
    int    echoPitch = 0;
    int    route = 0;                        // MIDI destination index
};

enum LaneTarget { LaneOff, LaneTranspose, LaneVelocity, LaneGate, LaneBend };

struct Lane
{
    int    head = -1;                        // -1 = all
    int    target = LaneOff;
    double length = 32.0;                    // steps
    bool   smooth = false;
    std::array<float, kLanePoints> v {};     // -1..1

    float valueAt (double step) const
    {
        double x = std::fmod (step, length);
        if (x < 0) x += length;
        const double p = x / length * kLanePoints;
        const int i = std::min (kLanePoints - 1, (int) p);
        if (! smooth) return v[(size_t) i];
        const float f = (float) (p - i);
        return v[(size_t) i] * (1 - f) + v[(size_t) ((i + 1) % kLanePoints)] * f;
    }
};

//==============================================================================
struct Scale
{
    static constexpr int kNum = 11;
    static const char* name (int i)
    {
        static const char* n[kNum] = { "Chromatisch", "Dur", "Moll", "Harmonisch Moll", "Melodisch Moll", "Dorisch",
                                       "Phrygisch", "Lydisch", "Mixolydisch", "Pentatonik Dur", "Pentatonik Moll" };
        return n[std::clamp (i, 0, kNum - 1)];
    }
    int root = 0, type = 0;
    bool degrees = true;

    bool contains (int pitch) const
    {
        // bit n = n semitones above the root
        static const uint16_t m[kNum] = { 0xfff, 0xab5, 0x5ad, 0x9ad, 0xaad, 0x6ad, 0x5ab, 0xad5, 0x6b5, 0x295, 0x4a9 };
        return (m[std::clamp (type, 0, kNum - 1)] >> (((pitch - root) % 12 + 12) % 12)) & 1;
    }
    int snap (int p) const
    {
        for (int d = 0; d < 12; ++d) { if (contains (p - d)) return p - d; if (contains (p + d)) return p + d; }
        return p;
    }
    int apply (int pitch, int transpose) const
    {
        int p = snap (pitch);
        if (degrees)
            for (int n = std::abs (transpose); n > 0; --n)
                do p += transpose > 0 ? 1 : -1; while (! contains (p));
        else
            p = snap (pitch + transpose);
        while (p > 127) p -= 12;
        while (p < 0) p += 12;
        return p;
    }
};

//==============================================================================
/** Settings of the random generator: levels 1..4 (few .. very many / narrow .. very wide), 0 = chance. */
struct RandomOptions
{
    int density = 0;
    int span = 0;
    int longNotes = 0;   // 1 = yes, 2 = no
};

/** How many notes a density level means for a sequence of this length. */
inline std::pair<int, int> noteBounds (int level, int length)
{
    static const int sixteenths[4][2] = { { 2, 3 }, { 4, 6 }, { 8, 10 }, { 12, 16 } };
    const auto& f = sixteenths[std::clamp (level, 1, 4) - 1];
    const int lo = std::clamp ((length * f[0] + 8) / 16, 1, length);
    return { lo, std::clamp ((length * f[1] + 8) / 16, lo, length) };
}

/** Semitones between lowest and highest possible note for a span level. */
inline std::pair<int, int> spanBounds (int level)
{
    static const std::pair<int, int> b[4] = { { 5, 7 }, { 12, 14 }, { 19, 24 }, { 29, 36 } };
    return b[std::clamp (level, 1, 4) - 1];
}

inline Pattern randomPattern (const RandomOptions& o, int length, const Scale& scale, uint32_t seed)
{
    std::mt19937 rng (seed);
    auto pick = [&rng] (int lo, int hi) { return std::uniform_int_distribution<int> (lo, hi) (rng); };

    length = std::clamp (length, 1, kMaxSteps);
    const auto notes = noteBounds (o.density > 0 ? o.density : pick (1, 3), length);
    const int count = pick (notes.first, notes.second);
    const auto span = spanBounds (o.span > 0 ? o.span : pick (1, 3));
    const int range = pick (span.first, span.second);
    const bool longer = o.longNotes == 1 || (o.longNotes == 0 && pick (0, 1) == 1);

    // lay the notes out as consecutive slots, so they fill the loop without overlapping
    std::vector<int> gap ((size_t) count, 1), order ((size_t) count);
    std::vector<bool> isLong ((size_t) count, false);
    for (int i = 0; i < count; ++i) order[(size_t) i] = i;
    std::shuffle (order.begin(), order.end(), rng);
    int slack = length - count;
    if (longer)
        for (int i = 0; i < std::max (1, count / 4); ++i)
        {
            const size_t n = (size_t) order[(size_t) i];
            isLong[n] = true;
            const int extra = std::min (3, slack);
            gap[n] += extra;
            slack -= extra;
        }
    while (slack > 0) { ++gap[(size_t) pick (0, count - 1)]; --slack; }

    // scale notes inside the range, centred around middle C
    const int low = 60 + scale.root - (scale.root > 6 ? 12 : 0) - std::max (0, range - 12) / 2;
    std::vector<int> pitches;
    for (int p = low; p <= low + range; ++p)
        if (scale.contains (p)) pitches.push_back (p);

    Pattern out;
    int start = 0;
    for (int i = 0; i < count; ++i)
    {
        const int g = gap[(size_t) i];
        int len = std::min (g, pick (1, 2));
        if (longer && isLong[(size_t) i])   // overlaps the next note if the loop is too full
            len = std::min (std::max (4, std::min (g, 8)), length - start);
        out.add ({ start, std::max (1, len), pitches[(size_t) pick (0, (int) pitches.size() - 1)], pick (78, 112) });
        start += g;
    }
    return out;
}

//==============================================================================
/** Shape of one time cycle: x and the result are 0..1. */
inline double shape (int curve, double x)
{
    constexpr double pi = 3.14159265358979323846;
    switch (curve)
    {
        case Swing:      return x < 0.75 ? x * (2.0 / 3.0) : 0.5 + (x - 0.75) * 2.0;
        case Strum:      return 1.0 - std::pow (1.0 - x, 4.0);
        case Accelerate: return x * x;
        case Brake:      return 1.0 - (1.0 - x) * (1.0 - x);
        case Bounce:
        {
            constexpr double n = 7.5625, d = 2.75;
            if (x < 1 / d)   return n * x * x;
            if (x < 2 / d)   { x -= 1.5 / d;   return n * x * x + 0.75; }
            if (x < 2.5 / d) { x -= 2.25 / d;  return n * x * x + 0.9375; }
            x -= 2.625 / d;  return n * x * x + 0.984375;
        }
        case Elastic:    return x <= 0 ? 0.0 : x >= 1 ? 1.0 : std::pow (2.0, -10 * x) * std::sin ((x * 10 - 0.75) * (2 * pi / 3)) + 1.0;
        case Wave:       return x + std::sin (2 * pi * x) / (2 * pi) * 1.5;
        case Stutter:    return x < 0.75 ? std::fmod (x, 0.25) : x;
        default:         return x;
    }
}

/** Bends straight time u (in steps). Every cycle starts and ends on the straight grid. */
inline double warp (double u, int curve, double amount, double cycle)
{
    if (curve == Linear || amount <= 0.0 || cycle <= 0.0) return u;
    const double c = curve == Swing ? 2.0 : cycle;   // swing always works on 8th-note pairs
    const double k = std::floor (u / c), x = u / c - k;
    return (k + (1.0 - amount) * x + amount * shape (curve, x)) * c;
}

/** Pattern position (steps) of a playhead for an unwrapped, warped time w. */
inline double positionFor (double w, const Head& h)
{
    const double L = std::max (1, h.loopLength);
    auto wrap = [] (double x, double m) { const double r = std::fmod (x, m); return r < 0 ? r + m : r; };
    double p;
    if (h.direction == Reverse)       p = L - wrap (w, L);
    else if (h.direction == PingPong) { const double c = wrap (w, 2 * L); p = c < L ? c : 2 * L - c; }
    else                              p = wrap (w, L);
    return h.loopStart + p;
}

//==============================================================================
struct Event
{
    int sample = 0, playhead = 0, route = 0, channel = 1, pitch = 60;
    float velocity = 0.0f;   // 0 = note off
    float pan = 0.0f;
};

struct Setup
{
    std::array<Head, kHeads> heads {};
    std::array<Lane, kLanes> lanes {};
    Scale scale;
};

class Engine
{
public:
    void reset() { numQueued = 0; clock = 0; nextId = 1; active = {}; haveEnd = false; }

    /** Releases everything that sounds and forgets scheduled notes and echoes. */
    template <typename Emit>
    void flush (Emit&& emit)
    {
        for (auto& a : active)
            if (a.id != 0) { emit (Event { 0, a.playhead, a.route, a.channel, a.pitch, 0.0f }); a.id = 0; }
        numQueued = 0;
        haveEnd = false;
    }

    template <typename Emit>
    void process (double ppqStart, double bpm, double sampleRate, int numSamples,
                  const Pattern& pattern, const Setup& s, Emit&& emit)
    {
        const double spb = sampleRate * 60.0 / std::max (1.0, bpm);
        const double ppqEnd = ppqStart + numSamples / spb;

        if (haveEnd && std::abs (ppqStart - lastEnd) > 4.0 / spb) flush (emit);   // loop or relocation

        // ticks lie on an absolute grid, so the result does not depend on the block size
        const int64_t first = haveEnd && std::abs (ppqStart - lastEnd) <= 4.0 / spb
                                  ? nextTick : (int64_t) std::ceil (ppqStart * kTicksPerBeat - 1e-6);
        int64_t i = first;
        for (; (double) i / kTicksPerBeat < ppqEnd - 1e-9; ++i)
            for (int h = 0; h < kHeads; ++h)
                if (s.heads[(size_t) h].on)
                    tick (i, h, ppqStart, spb, pattern, s);
        nextTick = i;

        dispatch (clock + numSamples, emit);
        clock += numSamples;
        lastEnd = ppqEnd;
        haveEnd = true;
    }

private:
    struct Queued { int64_t time; uint32_t id; bool on; Event e; };
    struct Active { uint32_t id = 0; int playhead = 0, route = 0, channel = 1, pitch = 0; };

    void push (const Queued& q) { if (numQueued < (int) queue.size()) queue[(size_t) numQueued++] = q; }

    void tick (int64_t i, int h, double ppqStart, double spb, const Pattern& pattern, const Setup& s)
    {
        const Head& hd = s.heads[(size_t) h];
        const double t0 = (double) i / kTicksPerBeat * 4.0;           // master time in 16ths
        const double t1 = (double) (i + 1) / kTicksPerBeat * 4.0;

        if (t0 < hd.delay - 1e-9) return;
        float tr = 0, vel = 0, gate = 0, bend = 0;
        for (const auto& l : s.lanes)
            if (l.target != LaneOff && (l.head < 0 || l.head == h))
            {
                const float v = l.valueAt (t0);
                if (l.target == LaneTranspose) tr += v * 12.0f;
                else if (l.target == LaneVelocity) vel += v;
                else if (l.target == LaneGate) gate += v;
                else bend += v;
            }

        const double amount = std::clamp ((double) hd.amount + bend, 0.0, 1.0);
        const double a = warp ((t0 - hd.delay) * hd.rate + hd.offset, hd.curve, amount, hd.cycle);
        double b = warp ((t1 - hd.delay) * hd.rate + hd.offset, hd.curve, amount, hd.cycle);
        double from = a;
        // a stutter jumps: do not play everything in between, just continue at the target
        if (std::abs (b - a) > 0.4) b = a + hd.rate * (t1 - t0);
        const bool fwd = b >= from;
        const double lo = fwd ? from : b, hi = fwd ? b : from;
        if (hi - lo <= 0) return;

        const double L = std::max (1, hd.loopLength);
        const double cycle = hd.direction == PingPong ? 2 * L : L;

        for (int n = 0; n < pattern.count; ++n)
        {
            const Note& note = pattern.notes[(size_t) n];
            const double ns = note.start - hd.loopStart;
            if (ns < 0 || ns >= L) continue;
            const double ne = std::min (ns + note.length, L);

            double offs[2]; int numOffs = 1;
            offs[0] = hd.direction == Reverse ? L - ne : ns;
            if (hd.direction == PingPong && ns > 0 && ne < L) offs[numOffs++] = 2 * L - ne;

            for (int o = 0; o < numOffs; ++o)
            {
                // first occurrence in [lo, hi) going forwards, in (lo, hi] going backwards
                const double k = fwd ? std::ceil ((lo - offs[o] - 1e-9) / cycle)
                                     : std::floor ((lo - offs[o] + 1e-9) / cycle) + 1;
                const double at = offs[o] + k * cycle;
                if (fwd ? at >= hi - 1e-9 : at > hi + 1e-9) continue;

                const double frac = std::clamp ((at - from) / (b - from), 0.0, 1.0);
                const double ppq = ((double) i + frac) / kTicksPerBeat;
                const int64_t time = clock + std::max<int64_t> (0, std::llround ((ppq - ppqStart) * spb));

                float v = note.velocity / 127.0f;
                const float pivot = 0.75f;
                v = pivot + (v - pivot) * (1.0f - hd.velComp);
                v = std::clamp (v * hd.velScale * (1.0f + vel), 1.0f / 127.0f, 1.0f);

                const double g = std::clamp ((double) hd.gate + gate, 0.05, 2.0);
                const int64_t dur = std::max<int64_t> (1, std::llround ((ne - ns) / hd.rate / 4.0 * spb * g));
                const int shift = hd.transpose + (int) std::lround (tr);

                for (int e = 0; e <= hd.echoes; ++e)
                {
                    const float ev = v * std::pow (hd.echoDecay, (float) e);
                    if (ev < 1.0f / 127.0f) break;
                    const int64_t on = time + std::llround (e * hd.echoTime / 4.0 * spb);
                    Event ev0 { 0, h, hd.route, hd.channel, s.scale.apply (note.pitch, shift + e * hd.echoPitch), ev };
                    const uint32_t id = nextId++;
                    push ({ on, id, true, ev0 });
                    ev0.velocity = 0.0f;
                    push ({ on + dur, id, false, ev0 });
                }
            }
        }
    }

    template <typename Emit>
    void dispatch (int64_t end, Emit& emit)
    {
        for (;;)
        {
            int best = -1;
            for (int i = 0; i < numQueued; ++i)
            {
                const auto& q = queue[(size_t) i];
                if (q.time >= end) continue;
                if (best < 0 || q.time < queue[(size_t) best].time
                    || (q.time == queue[(size_t) best].time && ! q.on && queue[(size_t) best].on))
                    best = i;
            }
            if (best < 0) return;
            const Queued q = queue[(size_t) best];
            queue[(size_t) best] = queue[(size_t) --numQueued];

            Event e = q.e;
            e.sample = (int) std::max<int64_t> (0, q.time - clock);
            auto same = [&e] (const Active& a) { return a.id != 0 && a.route == e.route && a.channel == e.channel && a.pitch == e.pitch; };
            auto it = std::find_if (active.begin(), active.end(), same);

            if (q.on)
            {
                if (it != active.end())   // retrigger: close the older note first
                    emit (Event { e.sample, it->playhead, e.route, e.channel, e.pitch, 0.0f });
                else
                    it = std::find_if (active.begin(), active.end(), [] (const Active& a) { return a.id == 0; });
                if (it == active.end()) continue;
                *it = { q.id, e.playhead, e.route, e.channel, e.pitch };
                emit (e);
            }
            else if (it != active.end() && it->id == q.id)
            {
                e.playhead = it->playhead;
                it->id = 0;
                emit (e);
            }
        }
    }

    std::array<Queued, 4096> queue {};
    std::array<Active, 256> active {};
    int numQueued = 0;
    uint32_t nextId = 1;
    int64_t clock = 0, nextTick = 0;
    double lastEnd = 0.0;
    bool haveEnd = false;
};
} // namespace ag
