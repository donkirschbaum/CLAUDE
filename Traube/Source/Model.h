#pragma once
// Traube - Akkord- und Rhythmusgenerator. Reines C++ ohne JUCE, ohne Speicheranforderung (echtzeitsicher).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace traube
{
constexpr int kBars = 4, kSteps = 16, kLoop = kBars * kSteps, kMaxNotes = 8;

inline const char* const kRoots[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
inline const char* const kScales[7] = { "Major", "Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Harmonic Minor" };
inline const char* const kVoicings[4] = { "Close", "Open", "Drop 2", "Fourths" };
inline constexpr int kScaleNotes[7][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 },
                                           { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 },
                                           { 0, 2, 3, 5, 7, 8, 11 } };
enum Voicing { Close, Open, Drop2, Fourths };
enum Lane { Hit, Accent, Hold };

struct Settings
{
    std::array<int, kBars> deg { 0, 5, 3, 4 };
    int seed = 7, density = 5, notes = 5, octave = 0, root = 9, scale = 1, voicing = Close;
    float sync = 65, length = 35, accent = 60, swing = 15;
    bool bass = true, anticipate = true;
    // pro Spur: obere 16 Bit = "von Hand gesetzt", untere 16 Bit = Wert
    std::array<uint32_t, 3> edits { 0, 0, 0 };

    bool operator== (const Settings& o) const
    {
        return deg == o.deg && seed == o.seed && density == o.density && notes == o.notes && octave == o.octave
            && root == o.root && scale == o.scale && voicing == o.voicing && sync == o.sync && length == o.length
            && accent == o.accent && swing == o.swing && bass == o.bass && anticipate == o.anticipate && edits == o.edits;
    }
    bool operator!= (const Settings& o) const { return ! (*this == o); }
};

struct Chord  { std::array<int, kMaxNotes> note {}; int count = 0; bool hasBass = false; };
struct Event  { int step = 0, chord = 0, velocity = 100; double at = 0, dur = 1; bool accent = false; };
struct Pattern
{
    std::array<Chord, kBars> chords;
    std::array<Event, kLoop> events;
    int count = 0;
    std::array<std::array<bool, kSteps>, 3> lanes {};
};

inline double rnd (int seed, int i)
{
    uint32_t t = (uint32_t) seed * 7919u + (uint32_t) i * 104729u + 0x6D2B79F5u;
    t = (t ^ (t >> 15)) * (t | 1u);
    t ^= t + (t ^ (t >> 7)) * (t | 61u);
    return (double) (t ^ (t >> 14)) / 4294967296.0;
}

inline int pitchOf (int scale, int degree) { return kScaleNotes[scale][degree % 7] + 12 * (degree / 7); }

inline std::string chordName (const Settings& s, int degree)
{
    const int r = pitchOf (s.scale, degree);
    auto iv = [&] (int k) { return pitchOf (s.scale, degree + k) - r; };
    const std::string root = kRoots[(r + s.root) % 12];
    if (s.voicing == Fourths) return root + " 4ths";
    const int third = iv (2), fifth = iv (4), seventh = iv (6);
    std::string q = third == 4 ? (fifth == 8 ? "+" : fifth == 6 ? "(b5)" : "")
                  : third == 3 ? (fifth == 6 ? "dim" : "m") : third == 2 ? "sus2" : "sus4";
    std::string x;
    if (s.notes > 3)
    {
        const bool nat9 = iv (8) == 14;
        const std::string c = s.notes == 4 ? "7" : ! nat9 ? "7b9" : s.notes == 5 ? "9" : "11";
        x = seventh == 11 ? "maj" + c : seventh == 9 ? "7" : c;
        if (q == "dim" && seventh == 10) { q = "m"; x += "b5"; }
    }
    return root + q + x;
}

// Stimmführung: Es gewinnt die Umkehrung mit der kleinsten Bewegung zum vorigen Akkord.
inline std::array<Chord, kBars> makeChords (const Settings& s)
{
    std::array<Chord, kBars> out;
    std::array<int, kMaxNotes> prev {};
    bool havePrev = false;
    const double mid = 62 + s.octave * 12;

    for (int b = 0; b < kBars; ++b)
    {
        const int d = s.deg[(size_t) b];
        const bool quart = s.voicing == Fourths;
        std::array<int, kMaxNotes> stack {};
        int n = 0;
        for (int i = 0; i < s.notes; ++i)
            if (! (i == 0 && ! quart && s.bass && s.notes >= 5))
                stack[(size_t) n++] = pitchOf (s.scale, d + i * (quart ? 3 : 2));

        const int rotations = quart || (! s.bass && s.notes >= 5) ? 1 : n;
        std::array<int, kMaxNotes> best {};
        double bestScore = 1e9;
        for (int k = 0; k < rotations; ++k)
        {
            auto a = stack;
            for (int j = 0; j < k; ++j)
            {
                int p = a[0];
                std::rotate (a.begin(), a.begin() + 1, a.begin() + n);
                while (p <= a[(size_t) n - 2]) p += 12;
                a[(size_t) n - 1] = p;
            }
            if (s.voicing == Open)  a[1] += 12;
            if (s.voicing == Drop2) a[(size_t) n - 2] -= 12;
            std::sort (a.begin(), a.begin() + n);
            for (int o = 0; o < 9; ++o)
            {
                double mean = 0, move = 0;
                for (int i = 0; i < n; ++i)
                {
                    const int p = a[(size_t) i] + s.root + o * 12;
                    mean += p;
                    if (havePrev) move += std::abs (p - prev[(size_t) i]);
                }
                const double score = std::abs (mean / n - mid) * (havePrev ? 0.6 : 1.0) + move / n;
                if (score < bestScore)
                {
                    bestScore = score;
                    for (int i = 0; i < n; ++i) best[(size_t) i] = a[(size_t) i] + s.root + o * 12;
                }
            }
        }
        prev = best;
        havePrev = true;

        auto& c = out[(size_t) b];
        if (s.bass)
        {
            int low = (pitchOf (s.scale, d) + s.root) % 12 + 36;
            if (low < 40) low += 12;
            while (low >= best[0]) low -= 12;
            c.note[(size_t) c.count++] = low;
            c.hasBass = true;
        }
        for (int i = 0; i < n; ++i) c.note[(size_t) c.count++] = best[(size_t) i];
    }
    return out;
}

inline Pattern build (const Settings& s)
{
    static constexpr int straight[kSteps] = { 9, 1, 3, 1, 6, 1, 3, 1, 8, 1, 3, 1, 6, 1, 3, 1 };
    static constexpr int offbeat[kSteps]  = { 8, 1, 2, 8, 1, 2, 8, 2, 1, 3, 7, 1, 2, 6, 3, 2 };
    Pattern p;
    const double t = s.sync / 100.0;
    std::array<std::pair<double, int>, kSteps> w;
    for (int i = 0; i < kSteps; ++i)
        w[(size_t) i] = { straight[i] * (1 - t) + offbeat[i] * t + rnd (s.seed, i) * 6, i };
    std::sort (w.begin(), w.end(), [] (auto& a, auto& b) { return a.first > b.first; });
    for (int i = 0; i < s.density; ++i) p.lanes[Hit][(size_t) w[(size_t) i].second] = true;
    for (int i = 0; i < kSteps; ++i)
    {
        p.lanes[Accent][(size_t) i] = rnd (s.seed, i + 40) < 0.32;
        p.lanes[Hold][(size_t) i]   = rnd (s.seed, i + 80) < 0.14;
        for (size_t l = 0; l < 3; ++l)
            if (s.edits[l] >> (16 + i) & 1u) p.lanes[l][(size_t) i] = (s.edits[l] >> i & 1u) != 0;
    }

    p.chords = makeChords (s);
    const double len = s.length / 100.0;
    for (int b = 0; b < kBars; ++b)
        for (int i = 0; i < kSteps; ++i)
        {
            if (! p.lanes[Hit][(size_t) i]) continue;
            int gap = 1;
            while (gap < kSteps && ! p.lanes[Hit][(size_t) ((i + gap) % kSteps)]) ++gap;
            auto& e = p.events[(size_t) p.count++];
            e.step   = b * kSteps + i;
            e.at     = e.step + (i % 2 ? s.swing / 200.0 : 0.0);
            e.chord  = s.anticipate && i >= 14 ? (b + 1) % kBars : b;
            e.accent = p.lanes[Accent][(size_t) i];
            e.dur    = p.lanes[Hold][(size_t) i] ? gap - 0.05 : 0.45 + (gap - 0.5) * len * len;
            e.dur    = std::max (0.2, std::min (e.dur, kLoop - e.at - 0.02));
            e.velocity = (int) std::lround (e.accent ? 88 + s.accent * 0.36 : 88 - s.accent * 0.42);
        }
    return p;
}

// Neue Akkordfolge; rand() liefert Werte in [0,1)
template <typename Rand>
std::array<int, kBars> rollHarmony (const Settings& s, Rand&& rand)
{
    static constexpr double weight[7] = { 1, 1, 0.7, 1.6, 1.3, 1.6, 0.9 };
    std::array<int, kBars> a;
    do
    {
        static constexpr int alt[3] = { 3, 5, 1 };
        a[0] = rand() < 0.7 ? 0 : alt[std::min (2, (int) (rand() * 3))];
        for (size_t n = 1; n < kBars; ++n)
        {
            double c[7], sum = 0;
            for (int d = 0; d < 7; ++d)
            {
                const bool perfect = pitchOf (s.scale, d + 4) - pitchOf (s.scale, d) == 7;
                c[d] = d == a[n - 1] ? 0 : (perfect ? 1 : 0.15) * weight[d] * ((a[n - 1] - d + 7) % 7 == 4 ? 1.6 : 1);
                sum += c[d];
            }
            double r = rand() * sum;
            int i = 0;
            while ((r -= c[i]) > 0 && i < 6) ++i;
            a[n] = i;
        }
    } while (a[3] == a[0] || a == s.deg);
    return a;
}

//==============================================================================
/** Spielt ein Pattern als 64-Step-Schleife. Positionen in Steps (16tel). */
class Player
{
public:
    void reset() { numActive = 0; running = false; }
    bool isRunning() const { return running; }

    /** emit (double stepPosition, int note, int velocity); velocity 0 = Note aus. Zeitlich sortiert. */
    template <typename Emit>
    void process (const Pattern& p, double from, double to, double strumSteps, int shift, Emit&& emit)
    {
        if (running && std::abs (from - last) < 0.05) from = last;   // Rundung des Hosts ausgleichen
        else { stop (from, emit); start = from; running = true; }
        if (to <= from) return;
        last = to;

        struct On { double t, off; int note, vel; };
        std::array<On, 256> ons;
        size_t n = 0;
        for (int i = 0; i < p.count; ++i)
        {
            const auto& e = p.events[(size_t) i];
            const auto& c = p.chords[(size_t) e.chord];
            for (int v = 0; v < c.count; ++v)
            {
                const double on = e.at + v * strumSteps;
                for (double loop = std::ceil ((from - on) / kLoop) * kLoop; on + loop < to; loop += kLoop)
                {
                    const int note = c.note[(size_t) v] + shift;
                    if (e.at + loop < start - 1e-6 || note < 0 || note > 127 || n >= ons.size()) continue;
                    ons[n++] = { on + loop, std::max (on + 0.1, e.at + e.dur) + loop, note, e.velocity };
                }
            }
        }
        std::sort (ons.begin(), ons.begin() + (std::ptrdiff_t) n, [] (const On& a, const On& b) { return a.t < b.t; });
        for (size_t i = 0; i < n; ++i)
        {
            const auto& o = ons[i];
            release (o.t + 1e-9, from, emit);
            for (size_t a = 0; a < numActive; ++a)
                if (active[a].note == o.note) { emit (o.t, o.note, 0); active[a] = active[--numActive]; break; }
            if (numActive == active.size()) continue;
            emit (o.t, o.note, o.vel);
            active[numActive++] = { o.off, o.note };
        }
        release (to, from, emit);
    }

    template <typename Emit> void stop (double at, Emit&& emit)
    {
        for (size_t i = 0; i < numActive; ++i) emit (at, active[i].note, 0);
        numActive = 0;
        running = false;
    }

private:
    struct Active { double off; int note; };
    template <typename Emit> void release (double until, double from, Emit& emit)
    {
        for (;;)   // früheste Note zuerst
        {
            size_t best = numActive;
            for (size_t i = 0; i < numActive; ++i)
                if (active[i].off < until && (best == numActive || active[i].off < active[best].off)) best = i;
            if (best == numActive) return;
            emit (std::max (from, active[best].off), active[best].note, 0);
            active[best] = active[--numActive];
        }
    }
    std::array<Active, 128> active {};
    size_t numActive = 0;
    double last = 0, start = 0;
    bool running = false;
};
}
