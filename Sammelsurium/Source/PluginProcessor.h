#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "SamApi.h"
struct SamProcessor : juce::AudioProcessor
{
    static constexpr int NumMacros = 16, NumCh = 16;
    SamProcessor(); ~SamProcessor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SAMMELSURIUM"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return "Rack"; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    bool load (const juce::String& patch);            // baut das Rack neben dem laufenden auf und tauscht dann
    void ops (const juce::var& list); juce::String patchNow(); void keep (const juce::String& s) { const juce::ScopedLock l (textLock); patch = s; }
    void setParam (int module, int p, float v); bool assign (int module, int p, float lo, float hi);
    struct Tick { juce::String json; }; juce::String tick (const juce::Array<int>& watch, const juce::Array<int>& all, bool params);
    struct Job { juce::String patch, base; int steps = 64; juce::StringArray names; juce::Array<int> ch; }; static juce::Array<juce::File> render (const Job&, double sr, juce::String& error);
    std::atomic<bool> inner { false }, playing { false }, hasHost { false }; std::atomic<double> bpm { 122 }, ownBpm { 122 }; int editorW = 1280, editorH = 860; std::atomic<int> version { 0 }; SamApi& api = SamApi::get(); juce::Array<juce::File> lastExport;
private:
    static BusesProperties buses(); void* h = nullptr; juce::CriticalSection lock, textLock; double sr = 48000; juce::String patch; int mixId = -1; bool hostWas = false;
    struct Macro { std::atomic<int> m { -1 }, p { 0 }; std::atomic<float> lo { 0 }, hi { 1 }; }; std::array<Macro, NumMacros> macros;
    std::array<juce::AudioParameterFloat*, NumMacros> macro {}; std::array<juce::AudioParameterFloat*, NumCh> level {}; std::array<juce::AudioParameterBool*, NumCh> mute {}; std::array<std::atomic<float>, NumMacros + 2 * NumCh> seen {};
    std::map<int, std::vector<float>> last; juce::AudioBuffer<float> tmp; void findMixer (const juce::var&); void sync();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamProcessor)
};
