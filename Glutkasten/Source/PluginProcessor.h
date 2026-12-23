// GLUTKASTEN – Plugin-Hülle um den Klangkern
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class GlutProcessor : public juce::AudioProcessor
{
public:
    GlutProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GLUTKASTEN"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "GLUTKASTEN"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Nur vom Nachrichten-Thread aus
    void command (int op, int i, int j, int k, float v, juce::uint32 seed);
    void setAll (const float* p, const float* s);          // p darf kürzer nicht sein; für Undo
    std::unique_ptr<glut::State> snapshot() const;
    void setSample (int part, std::vector<float> d, float rate);
    bool hasSample (int part) const;
    float value (int i) const { return raw[(size_t) i]->load(); }
    juce::RangedAudioParameter* param (int i) const { return par[(size_t) i]; }

    std::atomic<int> playReq { -1 }, trigReq { -1 }, stateVersion { 0 };
    std::atomic<int> uiStep { -1 }, uiPlaying { 0 };
    std::atomic<float> uiLevel { 0 }, uiBpm { 0 };
    int kit = 0, seq = 0, editorW = 1200, editorH = 780;

private:
    void put (int i, float v);
    juce::AudioProcessorValueTreeState apvts;
    std::array<std::atomic<float>*, glut::NP> raw {};
    std::array<juce::RangedAudioParameter*, glut::NP> par {};
    std::unique_ptr<glut::Engine> engine;
    std::vector<float> steps;
    std::array<glut::Sample, glut::NPART> samples;
    mutable juce::SpinLock lock;
    std::atomic<bool> stepsDirty { true };
    std::atomic<juce::uint32> samplesDirty { 0xfff };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlutProcessor)
};
