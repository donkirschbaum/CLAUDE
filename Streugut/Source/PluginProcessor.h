#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Sources.h"

class StreugutProcessor : public juce::AudioProcessor
{
public:
    StreugutProcessor();
    static constexpr int kUser = sg::kNumSources;          // Nummer der eigenen Klangquelle

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "STREUGUT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "STREUGUT"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void selectSource (int index);
    void setUserSample (std::vector<int16_t> pcm, double rate, const juce::String& name);
    void play (int key, float velocity);                   // Tasten der Oberflaeche
    enum Control { Bend, Wheel, Panic };
    void control (Control, float);
    int packView (float* out);

    struct User { std::vector<int16_t> pcm; double rate = 44100; juce::String name; };
    juce::CriticalSection dataLock;                        // schuetzt user, ui
    User user; juce::String ui;
    std::array<juce::RangedAudioParameter*, sg::kNumParams> params {};
    std::atomic<int> source { 0 }, loads { 0 }, editorW { 1280 }, editorH { 800 };
    std::atomic<bool> hostSync { true }, haveHost { false }, hostPlaying { false };

private:
    void install (std::unique_ptr<sg::Sample>);
    sg::Engine engine; juce::SpinLock audioLock; std::array<float, sg::kNumParams> last;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StreugutProcessor)
};
