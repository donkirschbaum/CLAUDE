#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"
#include "Library.h"

class PulswerkProcessor : public juce::AudioProcessor
{
public:
    PulswerkProcessor();
    void prepareToPlay (double sampleRate, int) override { engine.prepare (sampleRate); pull(); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Pulswerk"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return pw::kPresets; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return pw::U (pw::presetName (juce::jlimit (0, pw::kPresets - 1, i))); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Bibliothek
    bool loadFile (const juce::File&);
    bool saveFile (const juce::File&);
    juce::String currentName() const { return userName.isNotEmpty() ? userName : pw::U (pw::presetName (program)); }
    bool isUserPreset() const { return userName.isNotEmpty(); }
    void step (int delta);
    void randomise();

    void setValue (int id, float plain);
    float value (int id) const { return raw[(size_t) id]->load(); }
    void moveLane (int lane, int delta);
    void resetToInit();

    juce::AudioProcessorValueTreeState apvts;
    pw::Engine engine;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void pull() { for (int i = 0; i < pw::kNumParams; ++i) engine.p[(size_t) i] = raw[(size_t) i]->load(); }
    std::unique_ptr<juce::XmlElement> stateXml();
    bool applyXml (const juce::XmlElement&);
    std::array<std::atomic<float>*, pw::kNumParams> raw {};
    int program = 0;
    juce::String userName;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PulswerkProcessor)
};
