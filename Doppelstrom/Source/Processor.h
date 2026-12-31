#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Engine.h"
#include "Bank.h"

class DoppelstromProcessor : public juce::AudioProcessor
{
public:
    DoppelstromProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Doppelstrom"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter ("bypass"); }

    // Presets 0..9 are the hand-made starters, the rest is the bank in category order.
    static int numPresets();
    static int numStarters();
    static juce::String presetName (int index);
    void applyPreset (int index);
    int currentPreset() const { return (int) state.state.getProperty ("preset", -1); }

    enum class Section { a, b, exchange, everything };
    void randomise (Section, juce::Random&);

    bool delayIsSynced() const;

    juce::AudioProcessorValueTreeState state;

    static constexpr int scopeSize = 256;
    std::array<std::array<std::atomic<float>, scopeSize>, 2> scope {};
    std::atomic<int> scopePos { 0 };
    std::atomic<float> modulation { 0.0f }, tempo { 120.0f };
    std::atomic<bool> hostTempo { false };

private:
    void render (float* l, float* r, int n, double beat);
    void set (const char* id, float value);
    float get (const char* id) const { return state.getRawParameterValue (id)->load(); }
    ds::Engine engine;
    std::unique_ptr<juce::dsp::Oversampling<float>> over;
    juce::AudioBuffer<float> wet;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 1024 };
    juce::SmoothedValue<float> mix, output, active;
    int maxBlock = 512, latency = 0, scopeCount = 0;
    std::array<float, 2> scopePeak {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DoppelstromProcessor)
};
