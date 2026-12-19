// SCHWINGWERK – Plugin-Hülle um den Klangkern
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Bank.h"

class SchwingwerkProcessor : public juce::AudioProcessor
{
public:
    SchwingwerkProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SCHWINGWERK"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    // Werksklänge auch über die Programmliste der DAW
    int getNumPrograms() override { return sw::NSOUND; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return i >= 0 && i < sw::NSOUND ? juce::String::fromUTF8 (sw::kSounds[i].name) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Nur vom Nachrichten-Thread aus benutzen
    float value (int i) const { return raw[(size_t) i]->load(); }
    juce::RangedAudioParameter* param (int i) const { return par[(size_t) i]; }
    juce::MidiKeyboardState keys;
    juce::String uiInfo;                                  // Name des geladenen Klangs, von der Oberfläche gepflegt
    int editorW = 1180, editorH = 870;
    std::atomic<int> stateVersion { 0 };
    std::array<std::atomic<float>, 40> meter {};

private:
    juce::AudioProcessorValueTreeState apvts;
    std::array<std::atomic<float>*, sw::NP> raw {};
    std::array<juce::RangedAudioParameter*, sw::NP> par {};
    sw::Engine engine;
    int program = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SchwingwerkProcessor)
};
