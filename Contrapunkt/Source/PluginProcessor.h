#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "Sequencer.h"
#include "Synth.h"
#include "Modulation.h"

#ifndef CONTRAPUNKT_MIDI_FX
 #define CONTRAPUNKT_MIDI_FX 0
#endif

class ContrapunktProcessor : public juce::AudioProcessor
{
public:
    ContrapunktProcessor();
    ~ContrapunktProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { silenceExternal(); }
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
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

    //==============================================================================
    // Live modulation values for the UI
    float getLfoValue (int l) const      { return liveLfo[(size_t) l].load(); }
    int   getModTranspose (int h) const;
    float getModVelocity (int h) const;
    float getModPan (int h) const;
    float getModRate (int h) const       { return isRunning() ? liveRate[(size_t) h].load() : 1.0f; }
    int   getSemitoneOffset() const;

    static juce::StringArray lfoDivisionNames();
    static juce::StringArray lfoShapeNames();
    static juce::String matrixId (int lfo, int head, int target);

    void randomizePlayhead (int h);

    //==============================================================================
    // 8 banks x 8 slots holding pattern + sequencer settings (message thread)
    static constexpr int kBanks = 8, kSlots = 8;
    void saveSlot (int index);
    bool loadSlot (int index);
    void clearSlot (int index);
    bool isSlotUsed (int index) const;
    int  getCurrentSlot() const { return currentSlot; }
    int  getBank() const        { return currentBank; }
    void setBank (int b)        { currentBank = juce::jlimit (0, kBanks - 1, b); }

    //==============================================================================
    // MIDI output routing (message thread). Empty id = internal (host MIDI out + synth).
    static constexpr const char* kVirtualPortId = "virtual";
    bool setMidiOutput (const juce::String& id, const juce::String& name);
    juce::String getMidiOutputId() const   { return midiOutId; }
    juce::String getMidiOutputName() const { return midiOutName; }
    bool isExternalOutputActive() const    { return externalActive.load(); }
    void sendTestNote();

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

    void silenceExternal();
    cp::ModSetup readModSetup() const;
    static bool isSlotParameter (const juce::String& id);
    static juce::ValueTree patternToTree (const cp::Pattern&);
    static cp::Pattern patternFromTree (const juce::ValueTree&);

    std::array<std::atomic<float>, cp::kNumLfos> liveLfo {};
    std::array<std::atomic<float>, cp::kNumPlayheads> liveRate {}, liveVel {}, livePan {};
    std::array<std::atomic<int>, cp::kNumPlayheads> liveTr {};
    double freeSeconds = 0.0;
    std::atomic<bool> phaseReset { false };

    juce::CriticalSection slotLock;
    std::array<juce::ValueTree, kBanks * kSlots> slots;
    int currentSlot = -1, currentBank = 0;

    juce::SpinLock midiOutLock;                      // guards midiOut against the audio thread
    std::unique_ptr<juce::MidiOutput> midiOut;
    std::atomic<bool> externalActive { false };
    std::atomic<bool> externalPanic { false };
    juce::String midiOutId, midiOutName;

    std::vector<float> monoScratch;
    std::array<cp::SeqEvent, 2048> synthEvents {};
    int numSynthEvents = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContrapunktProcessor)
};
