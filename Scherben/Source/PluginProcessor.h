#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"

class ScherbenProcessor : public juce::AudioProcessor
{
public:
    ScherbenProcessor();
    void prepareToPlay (double sampleRate, int) override { engine.prepare (sampleRate); pull(); engine.reset(); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Scherben"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return (int) scherben::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return juce::String::fromUTF8 (scherben::presets()[(size_t) i].name); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void setValue (int id, float plain);
    void randomise();

    juce::AudioProcessorValueTreeState apvts;
    scherben::Engine engine;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void pull() { for (int i = 0; i < scherben::kNumParams; ++i) engine.p[(size_t) i] = raw[(size_t) i]->load(); }
    std::array<std::atomic<float>*, scherben::kNumParams> raw {};
    int program = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScherbenProcessor)
};
