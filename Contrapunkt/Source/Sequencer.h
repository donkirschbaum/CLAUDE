// Contrapunkt – multi-playhead sequencer engine (JUCE-independent, real-time safe)
#pragma once

#include <array>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace cp
{

constexpr int kNumPlayheads = 4;
constexpr int kMaxNotes     = 256;
constexpr int kMaxSteps     = 64;   // 16th-note steps (4 bars)
constexpr int kStepsPerBeat = 4;

struct Note
{
    int start    = 0;   // step
    int length   = 1;   // steps
    int pitch    = 60;  // MIDI note
    int velocity = 100; // 1..127
};

struct Pattern
{
    std::array<Note, kMaxNotes> notes {};
    int count       = 0;
    int lengthSteps = 32;

    bool add (const Note& n)
    {
        if (count >= kMaxNotes) return false;
        notes[(size_t) count++] = n;
        return true;
    }

    void remove (int index)
    {
        if (index < 0 || index >= count) return;
        for (int i = index; i < count - 1; ++i)
            notes[(size_t) i] = notes[(size_t) i + 1];
        --count;
    }
};

enum Direction { Forward = 0, Reverse, PingPong, ReversePingPong };

struct PlayheadSettings
{
    bool   on        = true;
    double rate      = 1.0;  // speed multiplier
    int    direction = Forward;
    int    transpose = 0;    // semitones or scale degrees (see Scale)
    float  velScale  = 1.0f;
    int    channel   = 1;    // 1..16
    double rateMod   = 1.0;  // live multiplier from the LFOs
    bool   rateModulated = false;
};

//==============================================================================
struct Scale
{
    static constexpr int kNumScales = 11;

    static const char* name (int i)
    {
        static const char* names[kNumScales] = { "Chromatic", "Major", "Natural Minor", "Harmonic Minor",
                                                 "Melodic Minor", "Dorian", "Phrygian", "Lydian",
                                                 "Mixolydian", "Pentatonic Major", "Pentatonic Minor" };
        return names[std::clamp (i, 0, kNumScales - 1)];
    }

    static uint16_t mask (int i)
    {
        // bit n = semitone n above root is in the scale
        static const uint16_t masks[kNumScales] = {
            0b111111111111,
            0b101010110101, // major         0 2 4 5 7 9 11
            0b010110101101, // nat. minor    0 2 3 5 7 8 10
            0b100110101101, // harm. minor   0 2 3 5 7 8 11
            0b101010101101, // mel. minor    0 2 3 5 7 9 11
            0b011010101101, // dorian        0 2 3 5 7 9 10
            0b010110101011, // phrygian      0 1 3 5 7 8 10
            0b101011010101, // lydian        0 2 4 6 7 9 11
            0b011010110101, // mixolydian    0 2 4 5 7 9 10
            0b001010010101, // penta major   0 2 4 7 9
            0b010010101001, // penta minor   0 3 5 7 10
        };
        return masks[std::clamp (i, 0, kNumScales - 1)];
    }

    int  root          = 0;     // 0 = C
    int  type          = 0;
    bool diatonicShift = false; // transpose in scale degrees instead of semitones

    bool contains (int pitch) const
    {
        const int pc = ((pitch - root) % 12 + 12) % 12;
        return (mask (type) >> pc) & 1;
    }

    int snap (int pitch) const
    {
        for (int d = 0; d < 12; ++d)
        {
            if (contains (pitch - d)) return pitch - d;
            if (contains (pitch + d)) return pitch + d;
        }
        return pitch;
    }

    int stepDegrees (int pitch, int degrees) const
    {
        int p = snap (pitch);
        const int dir = degrees >= 0 ? 1 : -1;
        for (int n = std::abs (degrees); n > 0; --n)
        {
            do { p += dir; } while (! contains (p) && p > -24 && p < 152);
        }
        return p;
    }

    int apply (int pitch, int transpose, int semitoneOffset) const
    {
        int p = diatonicShift ? stepDegrees (pitch, transpose) + semitoneOffset
                              : pitch + transpose + semitoneOffset;
        p = snap (p);
        while (p > 127) p -= 12;
        while (p < 0)   p += 12;
        return p;
    }
};

//==============================================================================
struct SeqEvent
{
    int   sampleOffset;
    int   playhead;
    int   channel;
    int   pitch;
    float velocity; // 0..1, 0 = note off
    float pan = 0.0f;
};

class SequencerEngine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        numPending = 0;
        sampleClock = 0;
        haveLastEnd = false;
        resetPhase();
    }

    // Emits note-offs for everything currently sounding (at sampleOffset 0).
    template <typename Emit>
    void allNotesOff (Emit&& emit)
    {
        for (int i = 0; i < numPending; ++i)
            emit (SeqEvent { 0, pending[i].playhead, pending[i].channel, pending[i].pitch, 0.0f });
        numPending = 0;
        haveLastEnd = false;
        resetPhase();
    }

    // drops the drift that rate modulation has accumulated
    void resetPhase() { phaseOffset.fill (0.0); }

    /** Render one block.
        ppqStart: musical position in quarter notes at sample 0 of the block. */
    template <typename Emit>
    void process (double ppqStart, double bpm, int numSamples,
                  const Pattern& pattern,
                  const std::array<PlayheadSettings, kNumPlayheads>& heads,
                  const Scale& scale, int semitoneOffset,
                  Emit&& emit)
    {
        bpm = std::max (1.0, bpm);
        const double samplesPerBeat = sr * 60.0 / bpm;

        // Smooth over tiny host jitter; flush on real jumps (loops, relocation).
        if (haveLastEnd)
        {
            const double tol = 2.0 / samplesPerBeat;
            if (std::abs (ppqStart - lastPpqEnd) <= tol)
                ppqStart = lastPpqEnd;
            else
            {
                flushAt (0, emit);
                resetPhase();
            }
        }

        const double ppqEnd = ppqStart + numSamples / samplesPerBeat;
        const int64_t blockStart = sampleClock;
        const double  L = (double) std::clamp (pattern.lengthSteps, 1, kMaxSteps);

        numOns = 0;

        for (int h = 0; h < kNumPlayheads; ++h)
        {
            const auto& ph = heads[(size_t) h];
            // position = absolute host position + what rate modulation has added so far,
            // so a changing rate bends the playhead instead of making it jump
            auto& drift = phaseOffset[(size_t) h];
            if (! ph.rateModulated) drift = 0.0;
            const double stepsPerBeat = kStepsPerBeat * ph.rate * ph.rateMod;
            const double t0 = ppqStart * kStepsPerBeat * ph.rate + drift;
            const double t1 = t0 + (ppqEnd - ppqStart) * stepsPerBeat;
            if (ph.rateModulated) drift += (ppqEnd - ppqStart) * kStepsPerBeat * ph.rate * (ph.rateMod - 1.0);
            const bool   pp = ph.direction == PingPong || ph.direction == ReversePingPong;
            const double cycle = pp ? 2.0 * L : L;

            positions[(size_t) h].store ((float) positionInPattern (t0, L, ph.direction), std::memory_order_relaxed);

            if (! ph.on)
                continue;

            for (int n = 0; n < pattern.count; ++n)
            {
                const Note& note = pattern.notes[(size_t) n];
                if (note.start >= L) continue;
                const double s   = note.start;
                const double len = std::min ((double) note.length, L - s);
                const double e   = s + len;
                const bool   touchesEdge = (s <= 0.0) || (e >= L);

                double offs[2]; int numOffs = 0;
                switch (ph.direction)
                {
                    case Forward:  offs[numOffs++] = s; break;
                    case Reverse:  offs[numOffs++] = L - e; break;
                    case PingPong:
                        offs[numOffs++] = s;
                        if (! touchesEdge) offs[numOffs++] = 2.0 * L - e;
                        break;
                    case ReversePingPong:
                        offs[numOffs++] = L - e;
                        if (! touchesEdge) offs[numOffs++] = L + s;
                        break;
                    default: break;
                }

                const int pitch = scale.apply (note.pitch, ph.transpose, semitoneOffset);
                const float vel = std::clamp ((float) note.velocity * ph.velScale, 1.0f, 127.0f) / 127.0f;
                const double durBeats = len / stepsPerBeat;
                const int64_t durSamples = std::max<int64_t> (1, (int64_t) std::llround (durBeats * samplesPerBeat * 0.97));

                for (int o = 0; o < numOffs; ++o)
                {
                    // Work in the sample domain with rounding so that block boundaries
                    // and floating-point drift never drop or double a trigger.
                    const double eps = stepsPerBeat / samplesPerBeat; // one sample in steps
                    double k = std::floor ((t0 - eps - offs[o]) / cycle);
                    for (double t = offs[o] + k * cycle; t < t1 + eps; t += cycle)
                    {
                        const int64_t off = std::llround ((t - t0) / stepsPerBeat * samplesPerBeat);
                        if (off < 0 || off >= numSamples) continue;
                        if (numOns < kMaxOns)
                            ons[numOns++] = { blockStart + off, h, ph.channel, pitch, vel, durSamples };
                    }
                }
            }
        }

        std::sort (ons.begin(), ons.begin() + (std::ptrdiff_t) numOns,
                   [] (const OnEvent& a, const OnEvent& b) { return a.time < b.time || (a.time == b.time && a.playhead < b.playhead); });

        for (int i = 0; i < numOns; ++i)
        {
            const auto& on = ons[(size_t) i];
            emitPendingBefore (on.time, blockStart, emit, true);

            // same channel+pitch still sounding -> close it first
            for (int p = 0; p < numPending; ++p)
            {
                if (pending[p].channel == on.channel && pending[p].pitch == on.pitch)
                {
                    emit (SeqEvent { (int) (on.time - blockStart), pending[p].playhead, pending[p].channel, pending[p].pitch, 0.0f });
                    removePending (p);
                    break;
                }
            }

            emit (SeqEvent { (int) (on.time - blockStart), on.playhead, on.channel, on.pitch, on.velocity });

            if (numPending < kMaxPending)
                pending[numPending++] = { on.time + on.duration, on.playhead, on.channel, on.pitch };
        }

        emitPendingBefore (blockStart + numSamples, blockStart, emit, false);

        sampleClock += numSamples;
        lastPpqEnd   = ppqEnd;
        haveLastEnd  = true;
    }

    float getPosition (int playhead) const { return positions[(size_t) playhead].load (std::memory_order_relaxed); }

    static double positionInPattern (double t, double L, int direction)
    {
        auto wrap = [] (double x, double m) { double r = std::fmod (x, m); return r < 0 ? r + m : r; };
        switch (direction)
        {
            case Reverse:  return L - wrap (t, L);
            case PingPong: { const double c = wrap (t, 2 * L); return c < L ? c : 2 * L - c; }
            case ReversePingPong: { const double c = wrap (t, 2 * L); return c < L ? L - c : c - L; }
            default: return wrap (t, L);
        }
    }

private:
    struct OnEvent  { int64_t time; int playhead, channel, pitch; float velocity; int64_t duration; };
    struct Pending  { int64_t offTime; int playhead, channel, pitch; };

    static constexpr int kMaxOns = 1024;
    static constexpr int kMaxPending = 512;

    template <typename Emit>
    void flushAt (int offset, Emit& emit)
    {
        for (int i = 0; i < numPending; ++i)
            emit (SeqEvent { offset, pending[i].playhead, pending[i].channel, pending[i].pitch, 0.0f });
        numPending = 0;
    }

    // Emit pending note-offs (in time order) whose time is <= limit (inclusive) or < limit (exclusive).
    template <typename Emit>
    void emitPendingBefore (int64_t limit, int64_t blockStart, Emit& emit, bool inclusive)
    {
        for (;;)
        {
            int best = -1;
            for (int p = 0; p < numPending; ++p)
            {
                const bool due = inclusive ? pending[p].offTime <= limit : pending[p].offTime < limit;
                if (due && (best < 0 || pending[p].offTime < pending[best].offTime))
                    best = p;
            }
            if (best < 0) return;
            const int off = (int) std::max<int64_t> (0, pending[best].offTime - blockStart);
            emit (SeqEvent { off, pending[best].playhead, pending[best].channel, pending[best].pitch, 0.0f });
            removePending (best);
        }
    }

    void removePending (int index)
    {
        pending[index] = pending[numPending - 1];
        --numPending;
    }

    double  sr = 44100.0;
    int64_t sampleClock = 0;
    double  lastPpqEnd = 0.0;
    bool    haveLastEnd = false;

    std::array<OnEvent, kMaxOns> ons {};
    int numOns = 0;
    Pending pending[kMaxPending] {};
    int numPending = 0;

    std::array<std::atomic<float>, kNumPlayheads> positions {};
    std::array<double, kNumPlayheads> phaseOffset {};
};

} // namespace cp
