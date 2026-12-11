// BANDECHO – Audio-Prozessor: Parameter, Host-Tempo, Zustand.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "BandechoEngine.h"

class BandechoProcessor : public juce::AudioProcessor
{
public:
    BandechoProcessor();
    ~BandechoProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BANDECHO"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    static const juce::StringArray syncDivNames;
    static float syncDivBeats (int index); // Länge in Vierteln

    // für die Oberfläche
    std::atomic<float> vu { 0.0f }, delayMs { 175.0f };
    std::atomic<int> activeMode { 11 };

private:
    be::Engine engine;
    juce::AudioBuffer<float> monoScratch;
    int currentProgram = 0;
    double hostBpm = 120.0;

    struct Raw
    {
        std::atomic<float>* input; std::atomic<float>* mode; std::atomic<float>* rate;
        std::atomic<float>* intensity; std::atomic<float>* echo; std::atomic<float>* reverb;
        std::atomic<float>* bass; std::atomic<float>* treble; std::atomic<float>* wow;
        std::atomic<float>* age; std::atomic<float>* spread; std::atomic<float>* dry;
        std::atomic<float>* output; std::atomic<float>* sync; std::atomic<float>* syncDiv;
    } raw {};

    be::Params readParams() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandechoProcessor)
};
