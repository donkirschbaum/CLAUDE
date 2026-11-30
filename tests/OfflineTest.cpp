// Offline DSP test: renders every preset with a simulated 120 BPM host transport,
// checks for NaN/Inf, clipping and that the "Trance Gate" pattern really gates.
#include "PluginProcessor.h"
#include <cstdio>

namespace
{
    struct FakePlayHead : juce::AudioPlayHead
    {
        double ppq = 0.0, bpm = 120.0;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setPpqPosition (ppq);
            info.setIsPlaying (true);
            return info;
        }
    };
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    const double sr = 48000.0;
    const int bs = 512;
    int failures = 0;

    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    const int numPresets = PulseForgeProcessor().getNumPrograms();
    if (numPresets != 200) { std::printf ("expected 200 presets, got %d\n", numPresets); ++failures; }
    int trancePreset = -1;

    for (int preset = 0; preset < numPresets; ++preset)
    {
        PulseForgeProcessor p;
        FakePlayHead head;
        p.setPlayHead (&head);
        p.setPlayConfigDetails (2, 2, sr, bs);
        p.prepareToPlay (sr, bs);
        p.applyPreset (preset);

        if (p.getProgramName (preset) == "Trance Gate") trancePreset = preset;
        const int total = (int) sr * 4;
        juce::AudioBuffer<float> rendered (2, total);
        juce::MidiBuffer midi;
        juce::Random rnd (1);
        double phase = 0.0;
        float peak = 0.0f;
        bool bad = false;

        for (int pos = 0; pos < total; pos += bs)
        {
            const int n = juce::jmin (bs, total - pos);
            juce::AudioBuffer<float> b (2, n);
            for (int i = 0; i < n; ++i)
            {
                phase += 110.0 / sr;
                if (phase > 1.0) phase -= 1.0;
                const float v = (float) (phase * 2.0 - 1.0) * 0.3f + (rnd.nextFloat() * 2.0f - 1.0f) * 0.05f;
                b.setSample (0, i, v);
                b.setSample (1, i, v);
            }
            p.processBlock (b, midi);
            head.ppq += n * head.bpm / 60.0 / sr;

            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float s = b.getSample (c, i);
                    if (! std::isfinite (s)) bad = true;
                    peak = std::max (peak, std::abs (s));
                    rendered.setSample (c, pos + i, s);
                }
        }

        juce::String rms;
        for (int st = 0; st < 8; ++st)
            rms << juce::String (rendered.getRMSLevel (0, st * 6000 + 500, 5000), 2) << " ";

        const float totalRms = rendered.getRMSLevel (0, 0, total);
        const bool fail = bad || peak > 4.0f || totalRms < 0.005f;
        std::printf ("%3d %-18s %-22s peak=%.3f rms=%.3f %s\n", preset + 1,
                     PulseForgeProcessor::getProgramCategory (preset).toRawUTF8(),
                     p.getProgramName (preset).toRawUTF8(), peak, totalRms, fail ? "  <-- FAIL" : "");
        juce::ignoreUnused (rms);

        if (fail) ++failures;

        if (p.getProgramName (preset) == "Trance Gate") // steps 1,0,1,1,0,1,1,0
        {
            const int pattern[] { 1, 0, 1, 1, 0, 1, 1, 0 };
            for (int st = 0; st < 8; ++st)
            {
                const float r = rendered.getRMSLevel (0, st * 6000 + 1500, 3000);
                if (pattern[st] == 1 && r < 0.08f) { std::printf ("  gate step %d should be open\n", st + 1); ++failures; }
                if (pattern[st] == 0 && r > 0.08f) { std::printf ("  gate step %d should be closed\n", st + 1); ++failures; }
            }
        }
        p.setPlayHead (nullptr);
    }

    if (trancePreset < 0) { std::printf ("Trance Gate preset missing\n"); ++failures; }

    // ---- granular engine: octave-up grains of a 220 Hz sine should put energy at 440 Hz
    {
        pf::GranularEngine g;
        g.prepare (sr);
        pf::GranularEngine::Params gp;
        gp.sizeMs = 120.0f; gp.density = 20.0f; gp.pitch = 12.0f; gp.spray = 0.1f; gp.positionMs = 30.0f;
        gp.spread = 0.0f;
        g.setParams (gp);
        const int total = (int) sr * 2;
        std::vector<float> outBuf ((size_t) total);
        bool bad = false;
        for (int i = 0; i < total; ++i)
        {
            const float x = 0.5f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) i / (float) sr);
            float l, r;
            g.process (x, x, l, r);
            if (! std::isfinite (l) || ! std::isfinite (r)) bad = true;
            outBuf[(size_t) i] = l;
        }
        auto goertzel = [&] (float freq)
        {
            const int start = (int) sr / 2, len = (int) sr;
            const double w = juce::MathConstants<double>::twoPi * freq / sr, c = 2.0 * std::cos (w);
            double s1 = 0, s2 = 0;
            for (int i = 0; i < len; ++i) { const double s0 = outBuf[(size_t) (start + i)] + c * s1 - s2; s2 = s1; s1 = s0; }
            return std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) / len;
        };
        const double e440 = goertzel (440.0f), e220 = goertzel (220.0f);
        std::printf ("granular +12st: energy@440=%.4f energy@220=%.4f\n", e440, e220);
        if (bad || e440 < 4.0 * e220 || e440 < 0.02) { std::printf ("  granular pitch test FAILED\n"); ++failures; }
    }

    // ---- state restoration (same procedure as pluginval): random values -> save -> scramble -> load
    {
        PulseForgeProcessor p;
        p.prepareToPlay (sr, bs);
        juce::Random r (42);
        auto params = p.getParameters();
        for (auto* prm : params) prm->setValueNotifyingHost (r.nextFloat());
        std::vector<float> expected;
        for (auto* prm : params) expected.push_back (prm->getValue());
        juce::MemoryBlock state;
        p.getStateInformation (state);
        for (auto* prm : params) prm->setValueNotifyingHost (r.nextFloat());
        p.setStateInformation (state.getData(), (int) state.getSize());
        int bad = 0;
        for (size_t i = 0; i < params.size(); ++i)
            if (std::abs (params[i]->getValue() - expected[i]) > 0.1f)
            {
                std::printf ("  %s not restored: expected %.3f got %.3f\n", params[i]->getName (64).toRawUTF8(),
                             expected[i], params[i]->getValue());
                ++bad;
            }
        std::printf ("state restoration: %d of %d parameters wrong\n", bad, (int) params.size());
        failures += bad;
    }

    std::printf ("render time: %.1f s for %d presets x 4 s audio\n",
                 (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0, numPresets);
    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
