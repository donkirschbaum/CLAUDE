#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Engine/knurr.h"
#include "../Engine/midi.h"
#include "../Engine/init.h"

class KnurrProcessor : public juce::AudioProcessor
{
public:
    KnurrProcessor();
    const juce::String getName() const override { return "KNURR"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono(); }
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float value (int i) const { return par[i]->convertFrom0to1 (par[i]->getValue()); }
    void setValue (int i, float v) { par[i]->setValueNotifyingHost (par[i]->convertTo0to1 (v)); }
    void note (int n, float v);
    void snapshot (float* p, unsigned* s) const;
    bool renderWav (const juce::File&, int bars) const;
    bool writeMidi (const juce::File&) const;

    juce::RangedAudioParameter* par[knurr::NP] {};
    std::atomic<unsigned> steps[knurr::STEPS];
    std::atomic<float> meterStep { -1 }, meterLfo { 0 }, meterCut { 0 }, meterPeak { 0 }, tempoNow { 124 };
    std::atomic<bool> hostRuns { false };
    std::atomic<int> stateVersion { 0 };
    juce::String info { knurr::initName }; // name|category, message thread only
    int editorW = 1180, editorH = 860, bars = 4;
private:
    std::unique_ptr<knurr::Engine> engine;
    juce::MidiMessageCollector collector;
    juce::AudioBuffer<float> right;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnurrProcessor)
};
