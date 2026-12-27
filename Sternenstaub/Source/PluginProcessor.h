#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"

class SternProcessor : public juce::AudioProcessor
{
public:
    SternProcessor();

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Sternenstaub"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return stern::kNumPresets; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void setValue (int id, float plain);
    float value (int id) const { return raw[(size_t) id]->load(); }
    void copySparks (std::array<stern::Spark, stern::kMaxVoices>&);

    // Eigene Presets
    static juce::File userPresetFolder();
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File&);
    juce::String userPreset;   // leer = Werks-Preset aktiv

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void releasePad();

    stern::Engine engine;
    std::array<std::atomic<float>*, stern::kNumParams> raw {};
    std::array<stern::Spark, stern::kMaxVoices> sparkCopy {};
    juce::SpinLock sparkLock;
    int program = 0;
};
