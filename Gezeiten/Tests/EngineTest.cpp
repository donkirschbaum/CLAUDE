// Klangtest ohne JUCE. "engine-test pegel" schreibt die Lautstaerketabelle Source/Levels.h neu.
#include "Presets.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <string>
using namespace gz;

struct Src // Saegezahn-Akkord plus einfacher Beat
{
    double t = 0; float sr; uint32_t r = 9; explicit Src (float s) : sr (s) {}
    void next (float& L, float& R)
    {
        float s = 0; for (double f : { 55.0, 110.3, 164.8, 220.6 }) s += (float) (2 * std::fmod (f * t, 1.0) - 1) * 0.09f;
        const float b = (float) std::fmod (t, 0.5); r = r * 1664525u + 1013904223u;
        s += 0.5f * std::sin (40 * std::exp (-b * 18)) * std::exp (-b * 9) + 0.2f * ((float) (r >> 8) / 8388608.0f - 1) * std::exp (-(float) std::fmod (t, 0.125) * 40);
        L = s; R = 0.9f * s; t += 1.0 / sr;
    }
};
struct Res { float rms = 0, peak = 0; bool ok = true; };
static Res render (Engine& e, float sr, float sec, bool midi)
{
    Src src (sr); Res r; double sum = 0; const int n = (int) (sec * sr); std::vector<float> L (512), R (512); int cnt = 0;
    for (int i = 0; i < n; i += 512)
    {
        for (int k = 0; k < 512; ++k) { src.next (L[(size_t) k], R[(size_t) k]); if (midi) L[(size_t) k] = R[(size_t) k] = 0; }
        if (midi && (i / 512) % 40 == 0) e.noteOn (60 + (i / 512 / 40) % 3 * 4);
        if (midi && (i / 512) % 40 == 30) e.allOff();
        e.process (L.data(), R.data(), 512, 124, i / sr * 124 / 60.0);
        for (int k = 0; k < 512; ++k) { const float a = std::abs (L[(size_t) k]), b = std::abs (R[(size_t) k]); if (! std::isfinite (a + b)) r.ok = false; r.peak = std::max (r.peak, std::max (a, b)); sum += a * a + b * b; cnt += 2; }
    }
    r.rms = (float) std::sqrt (sum / cnt); return r;
}
static float dB (float x) { return 20 * std::log10 (x + 1e-9f); }

int main (int argc, char** argv)
{
    const bool level = argc > 1 && ! std::strcmp (argv[1], "pegel"); int fails = 0;
    auto check = [&] (bool ok, const std::string& s) { if (! ok) { ++fails; std::printf ("FEHLER: %s\n", s.c_str()); } };
    auto e = std::make_unique<Engine>();
    if (level)
    {
        std::vector<float> lv;
        for (int i = 0; i < kPresets; ++i)
        {
            auto d = generate (i / kPerCat, (uint32_t) (i % kPerCat)); float g = 0;
            for (int it = 0; it < 3; ++it) { e->p = d.p; e->p[pOut] = clampf (d.p[pOut] + g, -30, 12); applyPatterns (*e, d); e->prepare (48000); g += -15.5f - dB (render (*e, 48000, 5, i / kPerCat == 15).rms); g = clampf (g, -24, 14); }
            lv.push_back (g);
        }
        FILE* f = std::fopen ("Source/Levels.h", "w"); std::fprintf (f, "// erzeugt von Tests/EngineTest.cpp (pegel)\n#pragma once\nnamespace gz { inline constexpr float kLevels[256] = {");
        for (size_t i = 0; i < lv.size(); ++i) std::fprintf (f, "%s%.1ff,", i % 16 ? " " : "\n    ", lv[i]);
        std::fprintf (f, "\n}; }\n"); std::fclose (f); return 0;
    }
    std::set<std::string> names; float lo = 99, hi = -99; float used = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < kPresets; ++i)
    {
        names.insert (presetName (i));
        auto d = makePreset (i); e->p = d.p; applyPatterns (*e, d); e->prepare (48000);
        const auto r = render (*e, 48000, 4, i / kPerCat == 15); used += 4; const float l = dB (r.rms); lo = std::min (lo, l); hi = std::max (hi, l);
        check (r.ok && r.peak <= 1.0001f && l > -25 && l < -9, std::string ("Preset ") + presetName (i) + " " + std::to_string (l) + " dB, Spitze " + std::to_string (r.peak));
    }
    const float cpu = std::chrono::duration<float> (std::chrono::steady_clock::now() - t0).count() / used * 100;
    std::printf ("256 Presets: %.1f bis %.1f dB RMS, CPU-Last ca. %.1f %%\n", lo, hi, cpu);
    check ((int) names.size() == kPresets, "Presetnamen doppelt");

    for (float sr : { 44100.0f, 96000.0f, 192000.0f })
        for (int k = 0; k < 60; ++k) { auto d = generate (k % 16, 1000u + (uint32_t) k); d.p[pLoop] = 1; for (int f = 0; f < 2; ++f) d.p[(size_t) fp (f, fRes)] = 1; d.p[pFxFb] = 1; d.p[pFxMix] = 0.5f; d.p[pFxType] = (float) (k % kFx); d.p[pRoute] = (float) (k % 5); e->p = d.p; applyPatterns (*e, d); e->prepare (sr); const auto r = render (*e, sr, 1, false); check (r.ok && r.peak <= 1.0001f, "Extremwerte " + std::to_string (k)); }

    // jeder Effekt hoerbar und verschieden vom trockenen Signal
    for (int f = 0; f < kFx; ++f)
    {
        for (size_t i = 0; i < kNumParams; ++i) e->p[i] = params()[i].def;
        e->p[pRun] = 0; for (int k = 0; k < 2; ++k) { e->p[(size_t) fp (k, fCut)] = 18000; e->p[(size_t) fp (k, fRes)] = 0; } e->p[pFxType] = (float) f; e->p[pFxMix] = 1; e->prepare (48000);
        const float l = dB (render (*e, 48000, 3, false).rms); std::printf ("%-18s %.1f dB\n", fxInfo (f).name, l); check (l > -30, std::string ("Effekt stumm: ") + fxInfo (f).name);
    }
    // Eigenschwingung stimmt, Tonfolge 100 %
    for (int n : { 48, 60, 72, 84 })
    {
        for (size_t i = 0; i < kNumParams; ++i) e->p[i] = params()[i].def;
        for (int k = 0; k < 2; ++k) { e->p[(size_t) fp (k, fCut)] = 261.626f; e->p[(size_t) fp (k, fRes)] = 1; } e->p[pRun] = 0; e->p[pKeyTrack] = 1; e->prepare (48000); e->noteOn (n);
        int z = 0; double a = 0, b = 0; float pl = 0; for (int i = 0; i < 144000; ++i) { float l = 0, r = 0; e->process (&l, &r, 1, 120, -1); if (i > 48000 && pl <= 0 && l > 0) { const double t = i - l / (l - pl); if (! z++) a = t; b = t; } pl = l; }
        const double hz = (z - 1) * 48000 / (b - a), want = 440 * std::pow (2.0, (n - 69) / 12.0), cent = 1200 * std::log2 (hz / want);
        std::printf ("Note %d: %.2f Hz (%.1f Cent)\n", n, hz, cent); check (std::abs (cent) < 5, "Stimmung");
    }
    // Mix 0 % laesst den Pegel unveraendert
    {
        for (size_t i = 0; i < kNumParams; ++i) e->p[i] = params()[i].def;
        e->p[pMix] = 0; e->prepare (48000); double s = 0, d = 0; for (int i = 0; i < 48000; ++i) { float l = 0.3f * std::sin (2 * kPi * (float) (i % 48) / 48), r = l; s += l * l; e->process (&l, &r, 1, 120, -1); d += l * l; }
        check (std::abs (10 * std::log10 (d / s)) < 0.05, "Mix 0 %");
    }
    // Swing und Steplaenge: Steps laufen lueckenlos durch
    {
        e->p[pSteps] = 11; e->p[pSwing] = 0.7f; e->p[pRate] = 3; int last = -1; bool ok = true; float fr;
        for (double b = 0; b < 8; b += 0.001) { const int s = e->stepAt (b, fr); if (s != last && last >= 0 && s != (last + 1) % 12) ok = false; last = s; }
        check (ok, "Stepfolge");
    }
    std::printf (fails ? "%d Fehler\n" : "Alle Engine-Tests bestanden\n", fails); return fails ? 1 : 0;
}
