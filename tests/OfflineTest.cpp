// Offline DSP test: renders every preset with a simulated 120 BPM host transport,
// checks for NaN/Inf, clipping and that the "Trance Gate" pattern really gates.
#include "PluginProcessor.h"
#include <cstdio>

namespace
{
    struct FakePlayHead : juce::AudioPlayHead
    {
        double ppq = 0.0, bpm = 120.0;
        bool playing = true;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setPpqPosition (ppq);
            info.setIsPlaying (playing);
            return info;
        }
    };

    void setPlain (PulseForgeProcessor& p, const juce::String& id, float v)
    {
        auto* prm = p.apvts.getParameter (id);
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    }

    // process one block of noise, advancing the fake host
    void runBlock (PulseForgeProcessor& p, FakePlayHead& head, int n, double sr)
    {
        juce::AudioBuffer<float> b (2, n);
        juce::Random r;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
                b.setSample (c, i, r.nextFloat() * 0.2f - 0.1f);
        juce::MidiBuffer m;
        p.processBlock (b, m);
        if (head.playing)
            head.ppq += n * head.bpm / 60.0 / sr;
    }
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

    // ---- host sync: every lane follows the DAW song position with its own step length / count
    {
        PulseForgeProcessor p;
        FakePlayHead head;
        p.setPlayHead (&head);
        p.setPlayConfigDetails (2, 2, sr, bs);
        p.prepareToPlay (sr, bs);
        p.applyPreset (0);
        setPlain (p, "gateRate", 10);  setPlain (p, "gateSteps", 16);   // 1/16, 16 steps
        setPlain (p, "filtRate", 7);   setPlain (p, "filtSteps", 5);    // 1/8, 5 steps
        setPlain (p, "panRate", 12);   setPlain (p, "panSteps", 7);     // 1/32, 7 steps
        setPlain (p, "grainRate", 11); setPlain (p, "grainSteps", 12);  // 1/16T, 12 steps
        const double lens[] { 0.25, 0.5, 0.125, 1.0 / 6.0 };
        const int    cnt[]  { 16, 5, 7, 12 };

        int bad = 0;
        juce::Random r (7);
        for (int t = 0; t < 40; ++t)
        {
            // jump around like a DAW loop / locate, sometimes change tempo
            head.ppq = r.nextDouble() * 64.0;
            head.bpm = 70.0 + r.nextDouble() * 110.0;
            runBlock (p, head, bs, sr);
            const double lastPos = head.ppq - head.bpm / 60.0 / sr;    // position of the block's last sample
            for (int l = 0; l < 4; ++l)
            {
                const int expected = (int) std::floor (lastPos / lens[l] + 1.0e-9) % cnt[l];
                if (p.laneStep[(size_t) l].load() != expected) ++bad;
            }
            if (std::abs (p.uiBpm.load() - head.bpm) > 1.0e-6 || ! p.uiHasHost.load()) ++bad;
        }
        std::printf ("host sync (4 lanes, 40 random locates/tempi): %d mismatches\n", bad);
        failures += bad;

        // host stopped: the sequencer must NOT run, it waits on the step under the cursor
        head.playing = false;
        head.ppq = 8.0 + 0.25 * 5 + 0.01;                       // cursor in step 6 of the gate lane
        int moved = 0;
        for (int blk = 0; blk < 40; ++blk)                      // ~ 0.4 s at 48 kHz
        {
            runBlock (p, head, bs, sr);
            if (p.laneStep[0].load() != 5) ++moved;
        }
        if (moved != 0 || p.uiHostPlaying.load())
        {
            std::printf ("  stopped host: sequencer moved in %d blocks (should stand still)\n", moved);
            ++failures;
        }
        // ... and starts exactly at the host position when Play is pressed
        head.playing = true;
        head.ppq = 4.0;                                         // bar 2, beat 1
        runBlock (p, head, 64, sr);
        if (p.laneStep[0].load() != 0) { std::printf ("  play: gate lane should start on step 1\n"); ++failures; }

        // delay / reverb tails keep ringing after the DAW stops
        {
            PulseForgeProcessor q;
            FakePlayHead h2;
            q.setPlayHead (&h2);
            q.setPlayConfigDetails (2, 2, sr, bs);
            q.prepareToPlay (sr, bs);
            q.applyPreset (0);
            setPlain (q, "delayOn", 1); setPlain (q, "delayFb", 0.6f); setPlain (q, "delayMix", 0.5f);
            for (int blk = 0; blk < 40; ++blk) runBlock (q, h2, bs, sr);    // play with signal
            h2.playing = false;
            float tail = 0.0f;
            for (int blk = 0; blk < 40; ++blk)                              // stopped, silent input
            {
                juce::AudioBuffer<float> b (2, bs);
                b.clear();
                juce::MidiBuffer m;
                q.processBlock (b, m);
                tail = std::max (tail, b.getMagnitude (0, bs));
            }
            if (tail < 0.01f) { std::printf ("  delay tail cut off after stop\n"); ++failures; }
            std::printf ("stop behaviour: tail peak after stop %.3f\n", tail);
            q.setPlayHead (nullptr);
        }

        // Free mode ignores the host completely
        setPlain (p, "syncMode", 1);
        setPlain (p, "freeBpm", 90);
        head.playing = true;
        head.bpm = 150.0;
        runBlock (p, head, bs, sr);
        if (std::abs (p.uiBpm.load() - 90.0) > 0.01 || ! p.uiFreeMode.load())
        {
            std::printf ("  free mode: expected 90 BPM, got %.2f\n", p.uiBpm.load());
            ++failures;
        }
        p.setPlayHead (nullptr);
    }

    // ---- master random: 100 rolls must all be finite, audible and below 0 dBFS-ish
    {
        PulseForgeProcessor p;
        FakePlayHead head;
        p.setPlayHead (&head);
        p.setPlayConfigDetails (2, 2, sr, bs);
        p.prepareToPlay (sr, bs);
        int bad = 0;
        float worstPeak = 0.0f, quietest = 1.0f;
        for (int t = 0; t < 100; ++t)
        {
            p.randomiseAll (1000 + t);
            p.prepareToPlay (sr, bs);
            float peak = 0.0f; double sum = 0.0; long n = 0;
            for (int blk = 0; blk < 150; ++blk)
            {
                juce::AudioBuffer<float> b (2, bs);
                for (int i = 0; i < bs; ++i)
                {
                    const float ph = std::fmod ((float) (blk * bs + i) * (110.0f / (float) sr), 1.0f);   // 110 Hz saw
                    const float v = 0.3f * (ph * 2.0f - 1.0f) + 0.05f * (float) ((i * 7919) % 200 - 100) / 100.0f;
                    b.setSample (0, i, v); b.setSample (1, i, v);
                }
                juce::MidiBuffer m;
                p.processBlock (b, m);
                head.ppq += bs * head.bpm / 60.0 / sr;
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < bs; ++i)
                    {
                        const float x = b.getSample (c, i);
                        if (! std::isfinite (x)) ++bad;
                        peak = std::max (peak, std::abs (x));
                        sum += x * x; ++n;
                    }
            }
            const float rms = (float) std::sqrt (sum / (double) n);
            worstPeak = std::max (worstPeak, peak);
            quietest = std::min (quietest, rms);
            if (peak > 2.0f || rms < 0.01f) ++bad;
        }
        std::printf ("master random x100: worst peak %.2f, quietest rms %.3f, %d bad\n", worstPeak, quietest, bad);
        failures += bad;
        p.setPlayHead (nullptr);
    }

    // ---- Zurueck / Vor (undo / redo)
    {
        PulseForgeProcessor p;
        auto values = [&p] { std::vector<float> v; for (auto* prm : p.getParameters()) v.push_back (prm->getValue()); return v; };
        auto same = [] (const std::vector<float>& x, const std::vector<float>& y)
        {
            if (x.size() != y.size()) return false;
            for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i] - y[i]) > 1.0e-5f) return false;
            return true;
        };
        p.loadPresetUndoable (42);
        const auto a = values();
        p.randomiseAll();
        const auto b = values();
        p.randomiseLane (pf::Lane::Filter);
        const auto c = values();
        int bad = 0;
        if (! p.undo() || ! same (values(), b)) { std::printf ("  undo 1 failed\n"); ++bad; }
        if (! p.undo() || ! same (values(), a))
        {
            std::printf ("  undo 2 failed\n"); ++bad;
            const auto v = values();
            for (size_t i = 0; i < v.size(); ++i)
                if (v[i] != a[i]) std::printf ("    %s: %.7f vs %.7f\n", p.getParameters()[(int) i]->getName (40).toRawUTF8(), v[i], a[i]);
        }
        if (p.getPresetDisplayName() != p.getProgramName (42)) { std::printf ("  undo: preset name not restored\n"); ++bad; }
        if (! p.redo() || ! same (values(), b)) { std::printf ("  redo 1 failed\n"); ++bad; }
        if (! p.redo() || ! same (values(), c)) { std::printf ("  redo 2 failed\n"); ++bad; }
        if (p.redo()) { std::printf ("  redo beyond end should fail\n"); ++bad; }
        // a knob gesture in the editor creates an undo point automatically
        auto* prm = p.apvts.getParameter ("cutoff");
        const float before = prm->getValue();
        prm->beginChangeGesture(); prm->setValueNotifyingHost (0.9f); prm->endChangeGesture();
        if (! p.undo() || std::abs (prm->getValue() - before) > 1.0e-6f) { std::printf ("  gesture undo failed\n"); ++bad; }
        std::printf ("undo/redo: %d problems\n", bad);
        failures += bad;
    }

    // ---- old Live sets (global rate/length) are carried over to every lane
    {
        juce::ValueTree t ("PARAMS");
        auto addOld = [&t] (const char* id, float v) { juce::ValueTree c ("PARAM"); c.setProperty ("id", id, nullptr); c.setProperty ("value", v, nullptr); t.appendChild (c, nullptr); };
        addOld ("rate", 1.0f);     // old list: 1/8
        addOld ("length", 12.0f);
        addOld ("gateOn", 1.0f);
        juce::MemoryBlock mb;
        juce::AudioProcessor::copyXmlToBinary (*t.createXml(), mb);
        PulseForgeProcessor p;
        p.setStateInformation (mb.getData(), (int) mb.getSize());
        int bad = 0;
        for (auto lane : { "gate", "filt", "pan", "grain" })
        {
            if ((int) p.apvts.getRawParameterValue (juce::String (lane) + "Rate")->load() != 7) ++bad;
            if ((int) p.apvts.getRawParameterValue (juce::String (lane) + "Steps")->load() != 12) ++bad;
        }
        std::printf ("old session migration: %d problems\n", bad);
        failures += bad;
    }

    std::printf ("render time: %.1f s for %d presets x 4 s audio\n",
                 (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0, numPresets);
    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
