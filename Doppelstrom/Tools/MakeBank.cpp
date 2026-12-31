// Builds Source/Bank.h: draws candidates from one recipe per category, renders each one,
// rejects silent, runaway or near-duplicate sounds and matches the loudness.
//   g++ -std=c++17 -O3 -ffast-math -fno-finite-math-only Tools/MakeBank.cpp -o makebank && ./makebank > Source/Bank.h
#include "../Source/Engine.h"
#include <cstdio>
#include <random>
#include <set>
#include <string>
using namespace ds;
enum { gain, lfo, rate, cutA, cutB, resA, resB, envA, envB, dinA, dinB, dfbA, dfbB, crBA, crAB, fmBA, fmAB, prog, p1, p2, mix, out, lsync, noteDiv, dsync, N };
using Row = std::array<float, N>;
static std::mt19937 rng (20261231);
static float u (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); }
static float x (float a, float b) { return mapExp (u (0, 1), a, b); }
static int pick (std::initializer_list<int> l) { return *(l.begin() + std::uniform_int_distribution<int> (0, (int) l.size() - 1) (rng)); }
static bool chance (float p) { return u (0, 1) < p; }
static float sgn() { return chance (.5f) ? 1.f : -1.f; }
static float note (std::initializer_list<int> l) { return delayParaFor (pick (l)); }
static void synced (Row& r, std::initializer_list<int> l) { r[lsync] = 1; r[noteDiv] = (float) pick (l); }

static Row base()
{
    Row r {}; r[rate] = 1; r[cutA] = r[cutB] = 2000; r[resA] = r[resB] = .2f; r[dinA] = r[dinB] = .4f; r[dfbA] = r[dfbB] = .2f;
    r[prog] = 4; r[p1] = r[p2] = .6f; r[mix] = 1; r[noteDiv] = 8; return r;
}
static void pair (Row& r, int a, float lo, float hi, float spread) { r[a] = u (lo, hi); r[a + 1] = std::clamp (r[a] + u (-spread, spread), std::min (lo, hi), std::max (lo, hi)); }
static void cuts (Row& r, float lo, float hi, float ratio) { r[cutA] = x (lo, hi); r[cutB] = std::clamp (r[cutA] * x (1 / ratio, ratio), lo, hi); }

struct Category { const char* name; const char* nouns[8]; void (*make) (Row&); };
static const Category cats[] {
    { "Twin Echo", { "Echo", "Ripple", "Bounce", "Reply", "Mirror", "Steps", "Canon", "Return" }, [] (Row& r) {
        r[dsync] = 1; r[p1] = note ({ 3, 5, 6, 8, 9 }); do r[p2] = note ({ 4, 5, 6, 7, 8, 9, 12 }); while (r[p2] == r[p1]);
        cuts (r, 900, 8000, 2.5f); pair (r, dinA, .4f, .8f, .15f); pair (r, dfbA, .2f, .75f, .15f); pair (r, resA, 0, .45f, .2f); r[crBA] = u (0, .35f); r[crAB] = u (0, .35f); r[mix] = u (.45f, 1); } },
    { "Dub", { "Siren", "Chamber", "Smoke", "Skank", "Riddim", "Haze", "Pressure", "Delay" }, [] (Row& r) {
        r[prog] = (float) pick ({ 4, 5, 5 }); r[dsync] = 1; r[p1] = note ({ 6, 7, 8, 9, 11 }); r[p2] = r[prog] == 5 ? u (.2f, .9f) : note ({ 5, 6, 8 });
        cuts (r, 300, 2200, 2); pair (r, dinA, .5f, .9f, .2f); r[dfbA] = u (.6f, .95f); r[dfbB] = u (.2f, .8f); pair (r, resA, .3f, .7f, .2f); r[crAB] = u (0, .5f);
        synced (r, { 1, 2, 3, 5 }); r[lfo] = u (.2f, .7f); r[envA] = u (.1f, .5f); r[envB] = -u (.1f, .5f); r[gain] = u (0, 8); r[mix] = u (.6f, 1); } },
    { "Rhythm", { "Pulse", "Shuffle", "Gallop", "Motor", "Stutter", "Clockwork", "March", "Relay" }, [] (Row& r) {
        r[dsync] = 1; r[p1] = note ({ 2, 3, 4, 5, 6 }); r[p2] = note ({ 3, 4, 5, 6, 8 }); synced (r, { 8, 9, 10, 11, 12, 13, 14, 15 }); r[lfo] = u (.5f, 1);
        r[envA] = u (.3f, .9f); r[envB] = -r[envA] * u (.6f, 1); cuts (r, 300, 1500, 2.5f); pair (r, resA, .25f, .75f, .2f); pair (r, dinA, .3f, .8f, .2f); pair (r, dfbA, .2f, .7f, .2f); } },
    { "Sweep", { "Sweep", "Orbit", "Tide", "Drift", "Horizon", "Swing", "Arc", "Glider" }, [] (Row& r) {
        r[prog] = (float) pick ({ 0, 4, 6 }); r[dsync] = 1; r[p1] = r[prog] == 4 ? note ({ 6, 8, 9 }) : u (.1f, .5f); r[p2] = r[prog] == 4 ? note ({ 5, 6, 8 }) : u (.2f, .6f);
        synced (r, { 0, 1, 2, 3, 4, 5, 6 }); r[lfo] = u (.6f, 1); r[envA] = u (.35f, .9f); r[envB] = sgn() * r[envA]; cuts (r, 250, 1400, 1.6f); pair (r, resA, .3f, .85f, .1f); pair (r, dinA, .15f, .5f, .15f); } },
    { "Envelope", { "Quack", "Pluck", "Snap", "Voice", "Bite", "Touch", "Vowel", "Reflex" }, [] (Row& r) {
        r[lfo] = -u (.6f, 1); if (chance (.5f)) synced (r, { 8, 11, 14 }); else r[rate] = x (.15f, 6); r[envA] = u (.45f, 1) * (chance (.8f) ? 1.f : -.5f); r[envB] = u (.45f, 1);
        r[cutA] = r[envA] > 0 ? x (90, 400) : x (900, 3000); r[cutB] = x (90, 500); pair (r, resA, .4f, .88f, .2f); r[gain] = u (2, 14); pair (r, dinA, 0, .35f, .15f); r[dsync] = 1; r[p1] = note ({ 3, 6, 8 }); r[p2] = note ({ 4, 5, 6 }); } },
    { "Pipes", { "Pipe", "Girder", "Conduit", "Reed", "Flute", "Tin", "Valve", "Organ" }, [] (Row& r) {
        r[prog] = 2; r[p1] = u (.15f, .95f); r[p2] = u (.15f, .95f); cuts (r, 1500, 12000, 2); r[dinA] = u (.45f, .9f); r[dinB] = sgn() * u (.45f, .9f); pair (r, dfbA, .1f, .7f, .2f);
        pair (r, resA, 0, .4f, .2f); r[lfo] = u (0, .35f); r[rate] = x (.15f, 3); r[mix] = u (.5f, 1); } },
    { "Chords", { "Chord", "Choir", "Harp", "Bells", "Strings", "Hull", "Glass", "Resonance" }, [] (Row& r) {
        r[prog] = 3; r[p1] = u (.4f, 1); r[p2] = chance (.5f) ? r[p1] : u (.4f, 1); cuts (r, 1200, 9000, 2); pair (r, dinA, .5f, .95f, .15f); pair (r, dfbA, .2f, .8f, .2f); r[crBA] = u (-.35f, .35f); r[crAB] = u (-.35f, .35f);
        pair (r, resA, 0, .35f, .2f); r[lfo] = u (0, .5f); r[rate] = x (.15f, 5); r[mix] = u (.5f, 1); } },
    { "Rooms", { "Room", "Cabin", "Stairwell", "Cellar", "Studio", "Tunnel", "Hut", "Corridor" }, [] (Row& r) {
        r[prog] = 6; r[p1] = u (0, .55f); r[p2] = u (.05f, .5f); cuts (r, 1500, 12000, 1.6f); pair (r, dinA, .4f, .9f, .1f); pair (r, dfbA, 0, .45f, .15f); pair (r, resA, 0, .3f, .1f); r[lfo] = u (0, .3f); r[rate] = x (.15f, 2); r[mix] = u (.35f, .9f); } },
    { "Halls", { "Hall", "Cathedral", "Canyon", "Fog", "Aurora", "Harbour", "Glacier", "Sky" }, [] (Row& r) {
        r[prog] = 7; r[p1] = u (0, .6f); r[p2] = u (.35f, .95f); cuts (r, 700, 9000, 2); pair (r, dinA, .4f, .9f, .1f); pair (r, dfbA, 0, .5f, .2f); pair (r, resA, 0, .55f, .2f); synced (r, { 0, 1, 2, 3 }); r[lfo] = u (0, .5f); r[envA] = u (-.4f, .4f); r[envB] = -r[envA]; r[mix] = u (.4f, 1); } },
    { "Chorus", { "Chorus", "Ensemble", "Wash", "Shimmer", "Silk", "Lagoon", "Vapour", "Twins" }, [] (Row& r) {
        r[prog] = 0; r[lfo] = u (.25f, 1); r[p1] = u (.15f, .75f); r[p2] = u (0, .65f); r[rate] = x (.15f, 2); cuts (r, 2500, 14000, 1.5f); r[dinA] = u (.4f, .9f); r[dinB] = sgn() * r[dinA]; pair (r, dfbA, 0, .3f, .1f); pair (r, resA, 0, .25f, .1f); r[mix] = u (.5f, 1); } },
    { "Flanger", { "Jet", "Whirl", "Comb", "Turbine", "Vortex", "Zipper", "Rotor", "Foil" }, [] (Row& r) {
        r[prog] = 1; r[lfo] = u (.3f, 1); r[p1] = u (.02f, .6f); r[p2] = u (0, .5f); r[rate] = x (.15f, 2); cuts (r, 2000, 14000, 1.5f); r[dinA] = sgn() * u (.4f, .9f); r[dinB] = sgn() * u (.4f, .9f); pair (r, dfbA, 0, .6f, .2f); pair (r, resA, 0, .4f, .2f); r[mix] = u (.6f, 1); } },
    { "Crosstalk", { "Knot", "Braid", "Dialogue", "Junction", "Exchange", "Loop", "Weave", "Bridge" }, [] (Row& r) {
        r[prog] = (float) pick ({ 2, 4, 4, 5 }); r[dsync] = 1; r[p1] = r[prog] == 2 ? u (.3f, .9f) : note ({ 3, 5, 6, 8 }); r[p2] = r[prog] == 4 ? note ({ 2, 4, 6, 7 }) : u (.3f, .9f); r[crBA] = sgn() * u (.4f, .95f); r[crAB] = sgn() * u (.4f, .95f);
        cuts (r, 250, 3000, 4); pair (r, resA, .2f, .7f, .3f); pair (r, dinA, .2f, .7f, .2f); pair (r, dfbA, .2f, .7f, .2f); } },
    { "Grit", { "Grit", "Rust", "Gravel", "Buzz", "Static", "Furnace", "Rasp", "Sawdust" }, [] (Row& r) {
        r[fmBA] = u (.2f, .9f); r[fmAB] = u (.2f, .9f); r[gain] = u (4, 20); cuts (r, 250, 2500, 4); pair (r, resA, .2f, .8f, .3f); r[prog] = (float) pick ({ 2, 3, 4, 5 }); r[dsync] = 1; r[p1] = note ({ 3, 5, 6, 8 }); r[p2] = note ({ 3, 4, 6 });
        r[crBA] = u (-.5f, .5f); r[crAB] = u (-.5f, .5f); pair (r, dinA, .2f, .6f, .2f); pair (r, dfbA, .1f, .6f, .2f); r[mix] = u (.6f, 1); } },
    { "Undertow", { "Undertow", "Swell", "Whale", "Quake", "Trench", "Rumble", "Engine", "Boiler" }, [] (Row& r) {
        r[resA] = -u (.3f, .95f); r[resB] = chance (.6f) ? -u (.2f, .8f) : u (.2f, .7f); cuts (r, 90, 700, 2.5f); r[crAB] = u (0, .4f); r[dsync] = 1; r[p1] = note ({ 6, 8, 9 }); r[p2] = note ({ 5, 6, 8 }); pair (r, dinA, .2f, .6f, .2f); pair (r, dfbA, .1f, .6f, .2f);
        synced (r, { 3, 5, 8 }); r[lfo] = u (0, .5f); r[envA] = u (0, .4f); r[envB] = u (0, .4f); } },
    { "Drone", { "Drone", "Beacon", "Transformer", "Hum", "Monolith", "Satellite", "Signal", "Current" }, [] (Row& r) {
        pair (r, resA, .93f, 1, .04f); cuts (r, 60, 700, 3); r[prog] = (float) pick ({ 2, 3, 6, 7 }); r[p1] = u (.2f, .8f); r[p2] = u (.3f, .9f); r[fmBA] = u (0, .4f); r[fmAB] = u (0, .4f); r[crBA] = u (-.6f, .6f); r[crAB] = u (-.6f, .6f);
        pair (r, dinA, .2f, .7f, .2f); pair (r, dfbA, .3f, .9f, .2f); synced (r, { 0, 1, 2, 3, 5 }); r[lfo] = u (.1f, .7f); r[envA] = u (-.4f, .4f); r[envB] = u (-.4f, .4f); } },
    { "Chaos", { "Storm", "Riot", "Meltdown", "Swarm", "Short Circuit", "Avalanche", "Glitch", "Fever" }, [] (Row& r) {
        r[prog] = (float) pick ({ 0, 1, 2, 3, 4, 5, 6, 7 }); r[p1] = u (.1f, .95f); r[p2] = u (.1f, .95f); r[dsync] = 1; r[crBA] = sgn() * u (.5f, 1); r[crAB] = sgn() * u (.5f, 1); r[fmBA] = u (.2f, 1); r[fmAB] = u (.2f, 1);
        cuts (r, 150, 3000, 6); r[resA] = u (.4f, 1); r[resB] = u (-.6f, 1); r[dinA] = sgn() * u (.4f, .9f); r[dinB] = sgn() * u (.4f, .9f); pair (r, dfbA, .4f, 1, .3f); synced (r, { 5, 8, 11, 13, 14, 16 }); r[lfo] = sgn() * u (.4f, 1); r[envA] = u (-.9f, .9f); r[envB] = u (-.9f, .9f); r[gain] = u (0, 12); } },
};
static const char* adj[] { "Amber", "Ashen", "Blue", "Brass", "Broken", "Burnt", "Calm", "Chalk", "Clear", "Cobalt", "Cold", "Copper", "Crooked", "Dark", "Deep", "Distant", "Dry", "Dusty", "Early", "Electric", "Empty", "Faded", "Far", "Fast", "Frozen", "Gentle", "Gilded", "Golden", "Green", "Grey", "Heavy", "Hidden", "Hollow", "Hot", "Humid", "Iron", "Late", "Lazy", "Light", "Liquid", "Long", "Lost", "Low", "Lunar", "Magnetic", "Mild", "Narrow", "Nervous", "Night", "Northern", "Open", "Pale", "Quiet", "Raw", "Red", "Restless", "Rough", "Salt", "Sharp", "Silver", "Sleepy", "Slow", "Small", "Soft", "Solar", "Steel", "Strange", "Tall", "Velvet", "Violet", "Warm", "White", "Wide", "Wild", "Winter" };

static std::vector<float> srcL, srcR; static const float fs = 88200, bpm = 120;
static void source()   // four seconds: kick, noise hats and a chord stab, like a simple loop
{
    const size_t n = (size_t) (fs * 4); srcL.assign (n, 0); srcR.assign (n, 0); std::mt19937 q (1); std::uniform_real_distribution<float> w (-1, 1);
    for (size_t i = 0; i < n; ++i)
    {
        const float t = (float) i / fs, k = std::fmod (t, .5f), h = std::fmod (t + .25f, .5f), c = std::fmod (t, 1.5f);
        float v = .6f * std::exp (-k * 14) * std::sin (2 * kPi * (50 * k + 6 * (1 - std::exp (-k * 40)))), a = .12f * std::exp (-h * 45) * w (q), s = 0;
        for (float f : { 220.f, 261.6f, 329.6f, 440.f }) s += std::fmod (f * t, 1.f) - .5f;
        s *= .13f * std::exp (-c * 5); srcL[i] = v + a + s; srcR[i] = v - a + s * .8f;
    }
}
struct Result { float rms, peak, tail; };
static Result measure (const Row& r)
{
    Settings s; s.gain = std::pow (10.f, r[gain] / 20); s.lfoAmount = r[lfo]; s.lfoSync = r[lsync] > .5f; s.lfoRate = s.lfoSync ? syncedLfoHz ((int) r[noteDiv], bpm) : r[rate];
    s.cutoff = { r[cutA], r[cutB] }; s.resonance = { r[resA], r[resB] }; s.env = { r[envA], r[envB] }; s.delayIn = { r[dinA], r[dinB] }; s.delayFb = { r[dfbA], r[dfbB] };
    s.cross = { r[crBA], r[crAB] }; s.fm = { r[fmBA], r[fmAB] }; s.para = { r[p1], r[p2] }; s.program = (int) r[prog];
    if (r[dsync] > .5f && (s.program == 4 || s.program == 5)) { s.syncTime[0] = syncedDelay (r[p1], bpm); if (s.program == 4) s.syncTime[1] = syncedDelay (r[p2], bpm); }
    auto a = srcL, b = srcR; Engine e; e.prepare (fs); for (size_t i = 0; i < a.size(); i += 256) e.process (&a[i], &b[i], (int) std::min<size_t> (256, a.size() - i), s);
    double sum = 0; float pk = 0; for (size_t i = 0; i < a.size(); ++i) { const float m = r[mix], l = a[i] * m + srcL[i] * (1 - m), q = b[i] * m + srcR[i] * (1 - m); sum += l * l + q * q; pk = std::max ({ pk, std::abs (l), std::abs (q) }); }
    return { (float) std::sqrt (sum / double (2 * a.size())), pk, 0 };
}
int main()
{
    source(); double dry = 0; for (size_t i = 0; i < srcL.size(); ++i) dry += srcL[i] * srcL[i] + srcR[i] * srcR[i]; const float target = (float) std::sqrt (dry / double (2 * srcL.size())) * 1.1f;
    static const float span[N] { 24, 2, 2, 0, 0, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1, 0, 1, 18, 1 };
    std::puts ("// Generated by Tools/MakeBank.cpp - do not edit by hand.\n#pragma once\nnamespace bank\n{\nconstexpr int numValues = 25;\nconstexpr const char* ids[numValues] { \"gain\", \"lfo\", \"rate\", \"cutA\", \"cutB\", \"resA\", \"resB\", \"envA\", \"envB\", \"dinA\", \"dinB\", \"dfbA\", \"dfbB\", \"crossBA\", \"crossAB\", \"fmBA\", \"fmAB\", \"prog\", \"p1\", \"p2\", \"mix\", \"out\", \"lsync\", \"ldiv\", \"dsync\" };\nconstexpr int perCategory = 64;\nconstexpr const char* categories[] {");
    for (auto& c : cats) std::printf ("    \"%s\",\n", c.name);
    std::puts ("};\nstruct Preset { const char* name; float v[numValues]; };\nconstexpr Preset presets[] {");
    std::set<std::string> names; int tried = 0, silent = 0, hot = 0, twin = 0, quietest = 0;
    for (auto& c : cats)
    {
        std::vector<Row> kept; std::set<int> used;
        while (kept.size() < 64)
        {
            Row r = base(); c.make (r); ++tried;
            for (int i = 0; i < N; ++i) if (i != prog && i != noteDiv && i != p1 && i != p2) { const float q = (i == cutA || i == cutB) ? 1.f : i == gain ? .1f : .01f; r[(size_t) i] = std::round (r[(size_t) i] / q) * q; }
            bool dup = false;
            for (auto& k : kept) { float d = 0; for (size_t i = 0; i < N; ++i) if (span[i] > 0) d += std::pow ((k[i] - r[i]) / span[i], 2.f); d += std::pow (std::log2 (k[cutA] / r[cutA]) / 5, 2.f) + std::pow (std::log2 (k[cutB] / r[cutB]) / 5, 2.f); dup |= std::sqrt (d) < .3f; }
            if (dup) { ++twin; continue; }
            const auto m = measure (r); if (! std::isfinite (m.rms) || m.rms < target * .12f) { ++silent; continue; }
            float db = std::min (20 * std::log10 (target / m.rms), 20 * std::log10 (.95f / m.peak)); if (db < -30) { ++hot; continue; }
            db = std::clamp (db, -30.f, 12.f); quietest += 20 * std::log10 (m.rms / target) + db < -8; r[out] = std::round (db * 10) / 10;
            int a; std::string nm; do { a = (int) std::uniform_int_distribution<size_t> (0, std::size (adj) - 1) (rng); nm = std::string (adj[a]) + " " + c.nouns[kept.size() % 8]; } while (used.count (a) || names.count (nm)); used.insert (a); names.insert (nm);
            std::printf ("    { \"%s\", {", nm.c_str()); for (size_t i = 0; i < N; ++i) { char t[32]; std::snprintf (t, 32, "%.5g", r[i]); std::string v = t; if (v.find ('.') != std::string::npos && v.find ('e') == std::string::npos) v += "f"; else if (v.find ('e') != std::string::npos) v += "f"; std::printf ("%s%s", i ? ", " : " ", v.c_str()); } std::puts (" } },");
            kept.push_back (r);
        }
    }
    std::puts ("};\n} // namespace bank");
    std::fprintf (stderr, "%zu presets from %d candidates; rejected: %d too similar, %d silent, %d too loud; %d stay >8 dB under target (peak-limited)\n", names.size(), tried, twin, silent, hot, quietest);
}
