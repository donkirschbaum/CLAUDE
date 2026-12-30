#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Engine.h"

class FernwehProcessor : public juce::AudioProcessor
{
public:
    FernwehProcessor();
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "FERNWEH"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 6; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    juce::RangedAudioParameter* param (int i) const { return pars[(size_t) i]; }
    float value (int i) const { return raw[(size_t) i]->load(); }
    void setPattern (int i, const std::vector<juce::uint32>& d) { engine.pats[(size_t) (i & 7)].set (d.data(), (int) d.size()); }
    std::vector<juce::uint32> getPattern (int i) const { const auto& q = engine.pats[(size_t) (i & 7)]; std::vector<juce::uint32> d ((size_t) (int) q.c); for (size_t k = 0; k < d.size(); ++k) d[k] = q.n[k]; return d; }
    void control (bool run, bool rec, int sel, int chain) { if (run && ! engine.run) engine.restart = true; engine.run = run; engine.rec = rec; engine.want = sel & 7; engine.chain = chain & 255; }
    void note (int n, float v) { auto m = v > 0 ? juce::MidiMessage::noteOn (1, n, v) : juce::MidiMessage::noteOff (1, n); m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * .001); keys.addMessageToQueue (m); }
    void setSample (std::vector<float>, double rate, const juce::String& name);
    void tape (bool play, bool rec, int arm);
    bool exportTape (const juce::File&);                 // Mischung der Spuren als WAV
    void panic() { engine.run = false; engine.rec = false; doPanic = true; }

    fw::Engine engine; juce::String uiInfo; std::atomic<int> stateVersion { 0 }; std::array<std::atomic<float>, 64> scope {}; std::atomic<float> bpm { 120 }, beat { 0 }; int editorW = 1240, editorH = 900;
private:
    juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void needTape();
    juce::MemoryBlock packAudio (const float*, int frames, int ch) const; static bool unpackAudio (const juce::MemoryBlock&, std::vector<float>&, int ch);
    juce::AudioProcessorValueTreeState apvts; std::array<juce::RangedAudioParameter*, fw::NP> pars {}; std::array<std::atomic<float>*, fw::NP> raw {};
    juce::MidiMessageCollector keys; juce::SpinLock lock; std::atomic<bool> doPanic { false }; int scopeAt = 0, scopeSkip = 0; double rate = 0;
    juce::CriticalSection cacheLock; juce::MemoryBlock tapeCache[4]; int cacheVersion = -1, cacheLen = 0; juce::String sampleName;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FernwehProcessor)
};
