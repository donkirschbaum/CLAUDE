#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class DoppelrunglerProcessor : public juce::AudioProcessor
{
public:
    DoppelrunglerProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DOPPELRUNGLER"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Schnittstelle fuer die Oberflaeche
    float value (int i) const { return par[(size_t) i]->convertFrom0to1 (par[(size_t) i]->getValue()); }
    void setValue (int i, float v);
    void gesture (int i, bool on);
    void note (int n, float v); // kommt vom Oberflaechen-Thread

    dr::Engine engine;
    std::array<juce::RangedAudioParameter*, dr::NumPar> par {};
    juce::String patchName { "First light" };
    std::atomic<int> stateVersion { 0 };
    int editorW = 1240, editorH = 740;

private:
    std::array<float, dr::NumPar> seen {};
    struct Tap { int n; float v; };
    juce::AbstractFifo fifo { 64 };
    Tap taps[64] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DoppelrunglerProcessor)
};
