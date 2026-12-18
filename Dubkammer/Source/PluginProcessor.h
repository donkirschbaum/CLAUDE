// DUBKAMMER – Plugin-Hülle um den Klangkern
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Bank.h"

class DubkammerProcessor : public juce::AudioProcessor
{
public:
    DubkammerProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DUBKAMMER"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "DUBKAMMER"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Nur vom Nachrichten-Thread aus benutzen
    void setStep (int step, int field, float v);
    void setSteps (const float (&)[dub::MAXSTEP][dub::STEPF]);
    void getSteps (float (&)[dub::MAXSTEP][dub::STEPF]) const;
    float value (int i) const { return raw[(size_t) i]->load(); }
    juce::RangedAudioParameter* param (int i) const { return par[(size_t) i]; }

    juce::MidiKeyboardState keys;
    juce::String uiInfo;                                  // Namen der geladenen Presets, von der Oberfläche gepflegt
    int editorW = 1180, editorH = 870;
    std::atomic<int> stateVersion { 0 };
    std::array<std::atomic<float>, 12> meter {};
    std::array<std::atomic<juce::uint32>, 4> lit {};

private:
    juce::AudioProcessorValueTreeState apvts;
    std::array<std::atomic<float>*, dub::NP> raw {};
    std::array<juce::RangedAudioParameter*, dub::NP> par {};
    dub::Engine engine;
    float steps[dub::MAXSTEP][dub::STEPF] {};
    mutable juce::SpinLock lock;
    std::atomic<bool> dirty { true };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DubkammerProcessor)
};
