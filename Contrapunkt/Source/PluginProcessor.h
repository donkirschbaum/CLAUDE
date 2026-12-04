#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Sequencer.h"
#include "Synth.h"

#ifndef CONTRAPUNKT_MIDI_FX
 #define CONTRAPUNKT_MIDI_FX 0
#endif

class ContrapunktProcessor : public juce::AudioProcessor
{
public:
    ContrapunktProcessor();
    ~ContrapunktProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return CONTRAPUNKT_MIDI_FX != 0; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==============================================================================
    // Pattern access (message thread)
    cp::Pattern getPattern() const;
    void setPattern (const cp::Pattern&, bool syncLengthParam = false);
    int  getPatternVersion() const { return patternVersion.load(); }
    void loadDefaultPattern();

    float getPlayheadPosition (int i) const { return engine.getPosition (i); }
    bool  isRunning() const               { return running.load(); }

    juce::AudioProcessorValueTreeState apvts;

    static juce::StringArray rateNames();
    static double rateValue (int index);
    static std::pair<int,int> rateFraction (int index);

    /** Renders the sequence offline into a Standard MIDI File (type 1) in ~/Music/Contrapunkt.
        playhead = -1: one track per active playhead; otherwise only that playhead. */
    juce::File exportMidi (int playhead);
    double getCurrentBpm() const;
    bool   isHostTempoActive() const { return hostTempoActive.load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static BusesProperties makeBuses();

    template <typename Emit>
    void emitEvent (const cp::SeqEvent& e, juce::MidiBuffer& out, Emit&&);

    cp::SequencerEngine engine;
    cp::SimpleSynth synth;

    mutable juce::SpinLock patternLock;
    cp::Pattern sharedPattern;     // written by UI, guarded by lock
    cp::Pattern audioPattern;      // owned by audio thread
    std::atomic<bool> patternDirty { true };
    std::atomic<int>  patternVersion { 0 };

    std::atomic<bool> running { false };
    double internalPpq = 0.0;
    std::atomic<int> keyTranspose { 0 };
    std::atomic<double> lastHostBpm { 0.0 };
    std::atomic<bool> hostTempoActive { false };

    std::vector<float> monoScratch;
    std::array<cp::SeqEvent, 2048> synthEvents {};
    int numSynthEvents = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContrapunktProcessor)
};
