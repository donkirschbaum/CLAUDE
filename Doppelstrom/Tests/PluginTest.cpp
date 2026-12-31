#include "../Source/Processor.h"
#include <iostream>
#include <map>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
struct Transport : juce::AudioPlayHead
{
    double bpm = 120, ppq = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setPpqPosition (ppq); i.setIsPlaying (playing); return i; }
};
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    int fails = 0; auto check = [&] (bool ok, const juce::String& n) { std::cout << (ok ? "ok    " : "FAIL  ") << n << "\n"; fails += ! ok; };
    DoppelstromProcessor p; juce::MidiBuffer midi; juce::Random rnd (3);
    auto set = [&] (const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    for (double rate : { 44100.0, 48000.0, 96000.0 }) for (int block : { 1, 33, 512 })
    {
        p.setRateAndBufferSizeDetails (rate, block); p.prepareToPlay (rate, block);
        float peak = 0; bool finite = true;
        for (int pr = 0; pr < DoppelstromProcessor::numPresets(); pr += 37)
        {
            p.applyPreset (pr);
            for (int n = 0; n < 6000; n += block)
            {
                juce::AudioBuffer<float> b (2, block);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) b.setSample (c, i, rnd.nextFloat() - 0.5f);
                if (n == 0) b.setSample (0, 0, std::numeric_limits<float>::quiet_NaN());
                p.processBlock (b, midi);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) { const float x = b.getSample (c, i); finite &= std::isfinite (x); peak = juce::jmax (peak, std::abs (x)); }
            }
        }
        check (finite && peak <= 0.96f, "presets " + juce::String (rate) + " Hz, block " + juce::String (block) + ", peak " + juce::String (peak, 3));
    }
    { // bypass returns the input, delayed by exactly the reported latency
        set ("bypass", 1); p.prepareToPlay (48000, 256);
        juce::AudioBuffer<float> b (2, 256); b.clear(); b.setSample (0, 10, 1.5f); b.setSample (1, 20, -0.25f); p.processBlock (b, midi);
        const int L = p.getLatencySamples(); check (b.getSample (0, 10 + L) == 1.5f && b.getSample (1, 20 + L) == -0.25f, "bypass is bit exact, latency " + juce::String (L)); set ("bypass", 0);
    }
    { set ("cutA", 777); juce::MemoryBlock m; p.getStateInformation (m); set ("cutA", 100); p.setStateInformation (m.getData(), (int) m.getSize());
      check (std::abs (p.state.getRawParameterValue ("cutA")->load() - 777) < 1, "state recall"); }
    { // a synced delay follows the host tempo through the whole plugin
        Transport host; p.setPlayHead (&host); p.applyPreset (0); p.setRateAndBufferSizeDetails (48000, 480);
        for (auto* id : { "crossAB", "crossBA", "dfbA", "dfbB", "resA", "resB" }) set (id, 0);
        set ("cutA", 18000); set ("cutB", 18000); set ("dsync", 1); set ("p1", ds::delayParaFor (6)); set ("p2", ds::delayParaFor (8));
        for (double bpm : { 90.0, 140.0 })
        {
            host.bpm = bpm; p.prepareToPlay (48000, 480); std::vector<float> l, r;
            for (int k = 0; k < 100; ++k) { juce::AudioBuffer<float> b (2, 480); b.clear(); if (k == 10) { b.setSample (0, 0, 0.9f); b.setSample (1, 0, 0.9f); } p.processBlock (b, midi); l.insert (l.end(), b.getReadPointer (0), b.getReadPointer (0) + 480); r.insert (r.end(), b.getReadPointer (1), b.getReadPointer (1) + 480); }
            auto peak = [] (const std::vector<float>& v) { size_t m = 5800; for (size_t i = m; i < v.size(); ++i) if (std::abs (v[i]) > std::abs (v[m])) m = i; return (double) (m - 4800) / 48.0; };
            check (std::abs (peak (l) - 30000 / bpm) < 1 && std::abs (peak (r) - 45000 / bpm) < 1, "host sync " + juce::String (bpm) + " BPM: 1/8 = " + juce::String (peak (l), 1) + " ms, 1/8D = " + juce::String (peak (r), 1) + " ms");
        }
        // LFO: same song position gives the same modulation, whatever came before
        set ("lfo", 1); set ("lsync", 1); set ("ldiv", 8); float seen[2];
        for (int pass = 0; pass < 2; ++pass) { p.prepareToPlay (48000, 480); host.ppq = pass * 7.0 + 4.0; for (int k = 0; k < 60; ++k) { juce::AudioBuffer<float> b (2, 480); b.clear(); p.processBlock (b, midi); host.ppq += host.bpm / 60.0 * 0.01; } seen[pass] = p.modulation; }
        check (std::abs (seen[0] - seen[1]) < 0.01f && std::abs (seen[0]) > 0.001f, "LFO locked to song position");
        p.setPlayHead (nullptr);
    }
    { // random rolls: stay in their section, keep level controls, are audible and bounded
        using S = DoppelstromProcessor::Section; juce::Random dice (11);
        auto snapshot = [&] { std::map<juce::String, float> m; for (auto* q : p.getParameters()) m[dynamic_cast<juce::RangedAudioParameter*> (q)->paramID] = q->getValue(); return m; };
        auto changed = [&] (S s) { p.applyPreset (0); const auto before = snapshot(); juce::StringArray c; for (int i = 0; i < 8; ++i) { p.randomise (s, dice); for (auto& [id, v] : snapshot()) if (! juce::approximatelyEqual (v, before.at (id))) c.addIfNotAlreadyThere (id); } c.sort (false); return c.joinIntoString (" "); };
        check (changed (S::a) == "cutA dfbA dinA envA p1 resA", "dice A: " + changed (S::a));
        check (changed (S::b) == "cutB dfbB dinB envB p2 resB", "dice B: " + changed (S::b));
        check (changed (S::exchange) == "crossAB crossBA dsync fmAB fmBA prog", "dice middle: " + changed (S::exchange));
        const auto all = juce::StringArray::fromTokens (changed (S::everything), false); check (all.size() == 23 && ! all.contains ("mix") && ! all.contains ("out") && ! all.contains ("safe") && ! all.contains ("bypass"), "dice all: " + juce::String (all.size()) + " parameters");
        int quiet = 0; float peak = 0; bool finite = true; p.applyPreset (0); p.prepareToPlay (48000, 480);
        for (int k = 0; k < 400; ++k)
        {
            p.randomise (S::everything, dice); double sum = 0;
            for (int n = 0; n < 60; ++n) { juce::AudioBuffer<float> b (2, 480); for (int i = 0; i < 480; ++i) { const int t = (n * 480 + i) % 12000; const float v = 0.5f * std::exp ((float) -t / 4000.0f) * (std::sin ((float) t * 0.02f) + 0.3f * dice.nextFloat()); b.setSample (0, i, v); b.setSample (1, i, v); }
                p.processBlock (b, midi); for (int c = 0; c < 2; ++c) for (int i = 0; i < 480; ++i) { const float v = b.getSample (c, i); finite &= std::isfinite (v); peak = juce::jmax (peak, std::abs (v)); sum += v * v; } }
            quiet += std::sqrt (sum / 57600) < 0.01;
        }
        check (finite && peak <= 0.96f && quiet == 0, "400 random sounds: " + juce::String (quiet) + " silent, peak " + juce::String (peak, 3));
    }
    { p.applyPreset (500); juce::MemoryBlock m; p.getStateInformation (m); p.applyPreset (3); p.setStateInformation (m.getData(), (int) m.getSize()); check (p.currentPreset() == 500, "preset name recall: " + DoppelstromProcessor::presetName (500)); }
    if (argc > 1)
    {
        p.applyPreset (juce::String (argc > 2 ? argv[2] : "1").getIntValue()); p.prepareToPlay (48000, 512);
        for (int k = 0; k < 110; ++k) { juce::AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { const float e = std::exp (-(float) ((k * 512 + i) % 12000) / 2500.0f); b.setSample (0, i, e * std::sin ((float) (k * 512 + i) * 0.013f)); b.setSample (1, i, 0.6f * e * std::sin ((float) (k * 512 + i) * 0.019f)); } p.processBlock (b, midi); }
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        const auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    return fails;
}
