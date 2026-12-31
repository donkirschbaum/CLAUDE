#include "../Source/Processor.h"
#include <iostream>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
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
        for (int pr = 0; pr < DoppelstromProcessor::presetNames().size(); ++pr)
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
