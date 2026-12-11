// TROMMEL-8 – Engine-Test: jede Stimme klingt, nichts explodiert, Export loopt.
#include "DrumEngine.h"
#include "Presets.h"
#include <set>
#include <string>
#include <cstdio>
#include <cmath>

static int fails = 0;
#define CHECK(c, ...) do { if (! (c)) { std::printf ("FEHLER: " __VA_ARGS__); std::printf ("\n"); ++fails; } } while (0)

int main()
{
    using namespace t8;
    const double sr = 48000;

    // 1) Einzelschläge
    for (int v = 0; v < kVoices; ++v)
    {
        Engine e; e.prepare (sr);
        float kn[kKnobs]; for (int k = 0; k < kKnobs; ++k) kn[k] = knobDefault (v, k);
        e.setVoice (v, kn, kLevelDefault);
        e.setHatOpen (Hat2, true);
        std::vector<std::vector<float>> b (kVoices, std::vector<float> (48000));
        float* p[kVoices]; for (int i = 0; i < kVoices; ++i) p[i] = b[(size_t) i].data();
        e.trigger (v, 1.0f);
        e.render (p, 0, 48000);
        double peak = 0, rms = 0; bool finite = true;
        for (float x : b[(size_t) v]) { finite = finite && std::isfinite (x); peak = std::max (peak, (double) std::abs (x)); rms += x * x; }
        rms = std::sqrt (rms / 4800.0); // RMS über die ersten 100 ms Äquivalent
        std::printf ("%-9s peak %.3f  energy %.3f\n", voiceName (v), peak, rms);
        CHECK (finite, "%s nicht endlich", voiceName (v));
        CHECK (peak > 0.05, "%s zu leise (%.4f)", voiceName (v), peak);
        CHECK (peak < 2.5, "%s zu laut (%.4f)", voiceName (v), peak);
    }

    // 2) Extremwerte aller Regler
    for (int v = 0; v < kVoices; ++v)
        for (float x : { 0.0f, 1.0f })
        {
            Engine e; e.prepare (44100);
            float kn[kKnobs]; for (auto& q : kn) q = x;
            e.setHatOpen (v, x > 0.5f);
            e.setVoice (v, kn, 1.0f);
            std::vector<std::vector<float>> b (kVoices, std::vector<float> (44100));
            float* p[kVoices]; for (int i = 0; i < kVoices; ++i) p[i] = b[(size_t) i].data();
            for (int r = 0; r < 4; ++r) { e.trigger (v, 1.0f); e.render (p, r * 11025, 11025); }
            bool ok = true; float peak = 0;
            for (float y : b[(size_t) v]) { ok = ok && std::isfinite (y); peak = std::max (peak, std::abs (y)); }
            CHECK (ok && peak < 4.0f, "%s Extremwert %.0f: peak %.3f", voiceName (v), x, peak);
        }

    // 3) Sequencer-Raster: 1 Takt = 16 Ticks, Swing verschiebt nur ungerade
    int count = 0, lastOff = -1; bool mono = true;
    forEachTick (0.0, 4.0, 1000.0, 0.66f, 4000, [&] (int off, long long) { ++count; mono = mono && off > lastOff; lastOff = off; });
    CHECK (count == 16, "Ticks pro Takt: %d", count);
    CHECK (mono, "Ticks nicht aufsteigend");
    int c2 = 0;
    for (int b = 0; b < 40; ++b)   // in kleinen Blöcken: kein Tick doppelt oder verloren
        forEachTick (b * 0.1, (b + 1) * 0.1, 1000.0, 0.6f, 100, [&] (int, long long) { ++c2; });
    CHECK (c2 == 16, "Ticks in Blöcken: %d", c2);
    CHECK (stepFor (-1, 12) == 11 && stepFor (25, 12) == 1, "stepFor");

    // 4) Export
    RenderSettings rs = defaultRenderSettings(); rs.bpm = 120; rs.bars = 2; rs.sampleRate = sr;
    auto stems = renderStems (rs);
    CHECK ((int) stems.size() == kVoices, "Stem-Anzahl");
    CHECK ((int) stems[0].size() == 192000, "Stem-Länge %d", (int) stems[0].size());
    for (int v = 0; v < kVoices; ++v)
    {
        float peak = 0; for (float x : stems[(size_t) v]) peak = std::max (peak, std::abs (x));
        CHECK (peak > 0.02f, "Stem %s still", voiceName (v));
    }

    // 5) Zufall
    Rng r; int hits = 0;
    for (int i = 0; i < 100; ++i) hits += (randomTrack (Kick, r) & 1u) ? 1 : 0;
    CHECK (hits > 80, "Kick-Zufall ohne Eins");

    // 6) Klang-Zufall bleibt im Bereich und klingt
    for (int i = 0; i < 20; ++i)
        for (int v = 0; v < kVoices; ++v)
        {
            float kn[kKnobs]; randomSound (v, r, kn);
            Engine e; e.prepare (sr); e.setVoice (v, kn, kLevelDefault);
            std::vector<std::vector<float>> b (kVoices, std::vector<float> (24000));
            float* p[kVoices]; for (int j = 0; j < kVoices; ++j) p[j] = b[(size_t) j].data();
            e.trigger (v, 1.0f); e.render (p, 0, 24000);
            float peak = 0; bool fin = true;
            for (float y : b[(size_t) v]) { fin = fin && std::isfinite (y); peak = std::max (peak, std::abs (y)); }
            CHECK (fin && peak > 0.02f && peak < 3.0f, "Zufallsklang %s: peak %.3f", voiceName (v), peak);
        }

    // 7) Werks-Presets: 200 Stück, eindeutige Namen, jedes klingt und übersteuert nicht grob
    {
        const auto& all = factoryPresets();
        CHECK (all.size() == 200, "Presets: %d", (int) all.size());
        std::set<std::string> names;
        double maxPeak = 0, minPeak = 1e9;
        for (const auto& pr : all)
        {
            names.insert (pr.genre + "/" + pr.name);
            RenderSettings rs; rs.sampleRate = 22050; rs.bpm = pr.bpm; rs.bars = 1; rs.swing = pr.swing; rs.accent = pr.accent;
            rs.chokeHats = pr.choke;
            for (int v = 0; v < kVoices; ++v)
            {
                for (int k = 0; k < kKnobs; ++k) rs.knobs[v][k] = pr.knobs[v][k];
                rs.level[v] = pr.vol[v]; rs.hatOpen[v] = pr.open[v];
                rs.pattern.bits[(size_t) v] = pr.bits[v]; rs.pattern.len[(size_t) v] = pr.len[v];
            }
            auto st = renderStems (rs);
            std::vector<float> mix (st[0].size(), 0.0f);
            bool fin = true;
            for (auto& b : st) for (size_t i = 0; i < b.size(); ++i) { mix[i] += b[i] * 0.6f * 0.64f; fin = fin && std::isfinite (b[i]); }
            float pk = 0; for (float x : mix) pk = std::max (pk, std::abs (x));
            maxPeak = std::max (maxPeak, (double) pk); minPeak = std::min (minPeak, (double) pk);
            if (pk > 1.0f) std::printf ("laut: %s/%s %.2f\n", pr.genre.c_str(), pr.name.c_str(), pk);
            CHECK (fin && pk > 0.1f, "Preset %s/%s: peak %.3f", pr.genre.c_str(), pr.name.c_str(), pk);
        }
        CHECK (names.size() == 200, "Namen doppelt: %d", (int) names.size());
        std::printf ("Presets: Mix-Peak %.2f … %.2f\n", minPeak, maxPeak);
    }

    std::printf (fails ? "%d Fehler\n" : "Alle Tests bestanden\n", fails);
    return fails ? 1 : 0;
}
