#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

// Spielt den in der Oberflaeche gerenderten Loop - frei oder taktgenau zum Host.
class HouseVoxProcessor : public juce::AudioProcessor
{
public:
    HouseVoxProcessor();

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HOUSE VOX"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Aufrufe aus der Oberflaeche (Message-Thread)
    void handleUiEvent (const juce::String& name, const juce::var& data);
    juce::File exportLoop (const juce::File& folder);
    juce::String getUiState() const;
    double getRate() const { return rate.load(); }
    double getBpm() const { return hostBpm.load(); }
    bool isRunning() const;
    double getPhase() const { return phase.load(); }

private:
    struct Clip { juce::AudioBuffer<float> audio; double sampleRate = 48000.0; };
    static Clip decode (const juce::var& data);

    mutable juce::SpinLock audioLock;   // Loop und Vorhoeren
    Clip loop, shot;
    int shotPos = 0;
    double freePos = 0.0, loopBpm = 124.0;
    int loopBars = 2;

    mutable juce::CriticalSection stateLock;
    juce::String uiState;

    std::atomic<double> rate { 48000.0 }, hostBpm { 0.0 }, phase { 0.0 };
    std::atomic<bool> manualPlay { false }, sync { false }, hostPlaying { false }, hostMuted { false }, restart { false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HouseVoxProcessor)
};
