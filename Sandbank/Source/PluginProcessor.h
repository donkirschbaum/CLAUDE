#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Engine.h"

class SandbankProcessor : public juce::AudioProcessor
{
public:
    SandbankProcessor();
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SANDBANK"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // Schnittstelle fuer die Oberflaeche
    float value (int i) const { return par[(size_t) i]->convertFrom0to1 (par[(size_t) i]->getValue()); }
    void setValue (int i, float v); void gesture (int i, bool on);
    void play (bool on) { inner = on; } bool playing() const { return engine->run; }
    void note (int n, float v);
    juce::String patternHex() const { return juce::String::toHexString (engine->pat.d, sb::PatLen, 0); }
    void setPattern (const juce::String& hex); void setStep (int i, int v) { engine->pat.put (i, v); ++patVersion; }
    bool synced() const { return value (sb::follow) > .5f; }

    // Audio-Export
    struct Job { std::array<float, sb::NumPar> v {}; std::array<uint8_t, sb::PatLen> pat {}; juce::String name; float tempo = 0; int bars = 0; bool operator== (const Job& o) const { return v == o.v && pat == o.pat && name == o.name && bars == o.bars && std::abs (tempo - o.tempo) < .01f; } };
    Job job() const; static bool render (const Job&, const juce::File&, const std::function<bool()>& stop);
    std::atomic<float> tempo { 110 }; std::atomic<int> bars { 4 };

    std::unique_ptr<sb::Engine> engine; std::array<juce::RangedAudioParameter*, sb::NumPar> par {};
    juce::String uiInfo; std::atomic<int> stateVersion { 0 }, patVersion { 0 }; int editorW = 1320, editorH = 900;
private:
    std::array<float, sb::NumPar> seen {}; std::atomic<bool> inner { false }; bool hostOn = false; juce::AudioBuffer<float> in;
    struct Tap { int n; float v; }; juce::AbstractFifo fifo { 64 }; Tap taps[64] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SandbankProcessor)
};
