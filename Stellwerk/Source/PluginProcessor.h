#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Sets.h"

class StellwerkProcessor : public juce::AudioProcessor, private juce::Thread
{
public:
    StellwerkProcessor(); ~StellwerkProcessor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "STELLWERK"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    juce::RangedAudioParameter* param (int i) const { return pars[(size_t) i]; }
    float value (int i) const { return raw[(size_t) i] ? raw[(size_t) i]->load() : engine.pr->p[i]; }
    juce::MemoryBlock pack(); bool load (const void*, int size);              // ganzes Set im Format von Project::save
    void generate (int kind, int id, int track);
    void setSample (int slot, std::unique_ptr<sw::Smp>, const juce::String& name);
    void control (bool run, bool rec, bool fill, int want, int sel);
    void note (int track, int n, float v); void panic() { doPanic = true; }
    void ensureSamples();                                                     // rechnet fehlende Werks-Samples, nie im Audio-Thread

    std::unique_ptr<sw::Project> project; sw::Engine engine; std::array<juce::String, sw::NUSER> names; std::atomic<int> stateVersion { 0 }; int setNo = 64, editorW = 1280, editorH = 900;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout(); void adopt (std::unique_ptr<sw::Project>); void run() override;
    juce::AudioProcessorValueTreeState apvts; std::array<juce::RangedAudioParameter*, sw::NP> pars {}; std::array<std::atomic<float>*, sw::NP> raw {};
    juce::SpinLock lock; juce::CriticalSection projLock, renderLock; std::atomic<bool> doPanic { false }; double rate = 0; int renderTries = 0;
    struct Note { int k, n; float v; }; juce::AbstractFifo fifo { 256 }; std::array<Note, 256> notes {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StellwerkProcessor)
};
