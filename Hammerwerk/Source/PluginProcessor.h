#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Engine.h"

class HammerwerkProcessor : public juce::AudioProcessor
{
public:
    HammerwerkProcessor();
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HAMMERWERK"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 6; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // Schnittstelle fuer die Oberflaeche. Pattern, Szenen und Makros liegen als JSON vor und werden in den Klangkern uebertragen.
    struct UserSample { juce::String name; hw::SampleRef data; juce::MemoryBlock flac; };
    juce::RangedAudioParameter* param (int i) const { return pars[(size_t) i]; }
    float value (int i) const { return raw[(size_t) i]->load(); }
    void setPattern (int, const juce::var&); void setMacros (const juce::var& scene, const juce::var& perf); void setChain (const juce::var&);
    void control (bool run, bool rec, int sel, int solo); void play (int track, float vel, float note); void panic() { doPanic = true; }
    void setSample (int track, std::vector<float>, double rate, const juce::String&);
    int exportAudio (const juce::File& dir, const juce::String& name, bool stems);   // Anzahl geschriebener Dateien
    static juce::String paramId (int);

    std::unique_ptr<hw::Engine> engine; juce::var pats[hw::NumPat], scene, perf, chain; juce::String uiInfo; UserSample samples[12];
    std::atomic<int> stateVersion { 0 }; int editorW = 1280, editorH = 940;
private:
    static BusesProperties busses(); static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    juce::AudioProcessorValueTreeState apvts; std::array<juce::RangedAudioParameter*, hw::NP> pars {}; std::array<std::atomic<float>*, hw::NP> raw {};
    struct Tap { int track; float vel, note; }; juce::AbstractFifo tapFifo { 64 }; Tap taps[64];
    juce::SpinLock lock; std::atomic<bool> doPanic { false }; double rate = 48000; std::vector<float> auxBuf[12]; int block = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HammerwerkProcessor)
};
