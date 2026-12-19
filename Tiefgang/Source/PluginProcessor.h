#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Engine.h"

class TiefgangProcessor : public juce::AudioProcessor
{
public:
    using Takes = std::array<std::array<float, tiefgang::PATN>, tiefgang::TAKES>;
    TiefgangProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TIEFGANG"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "TIEFGANG"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float value (int i) const { return raw[(size_t) i]->load(); }
    juce::RangedAudioParameter* param (int i) const { return par[(size_t) i]; }
    void setTake (int take, const float*, int n);
    Takes getTakes() const;
    void key (int note, float vel);                                  // Taste in der Oberfläche, vel 0 = loslassen

    // Export des aktuellen Takes in eine temporäre oder dauerhafte Datei
    struct Job { std::array<float, tiefgang::NP> p; std::array<float, tiefgang::PATN> pat; double rate; juce::String name; juce::String hash() const; };
    Job job() const;
    static bool writeMidi (const Job&, const juce::File&);
    static bool writeWav (const Job&, const juce::File&, const std::function<bool()>& cancelled);

    juce::AudioProcessorValueTreeState apvts;
    juce::String uiInfo; int editorW = 1180, editorH = 860;
    std::atomic<int> stateVersion { 0 }, playReq { -1 };
    std::array<std::atomic<float>, 8> meter {};
private:
    std::array<std::atomic<float>*, tiefgang::NP> raw {}; std::array<juce::RangedAudioParameter*, tiefgang::NP> par {};
    tiefgang::Engine engine; Takes takes {}; mutable juce::SpinLock lock; std::atomic<bool> dirty { true }; bool hostRan = false;
    std::atomic<int> uiNote { -1 }; std::atomic<float> uiVel { 0 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TiefgangProcessor)
};
