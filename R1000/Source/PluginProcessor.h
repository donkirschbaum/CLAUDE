#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Engine.h"

// Own samples: WAV files plus library.json in the user's application data folder, shared by all instances
class Library
{
public:
    static juce::File folder(); static juce::File userPresets() { return folder().getChildFile ("User Presets.json"); }
    static juce::var list(); static bool save (const juce::var&);
    static juce::String import (std::unique_ptr<juce::InputStream>, const juce::String& name, const juce::String& sub, juce::String* sameId = nullptr); // returns the new id or an empty string
    static void remove (const juce::String& id); static void edit (const juce::String& id, const juce::String& name, const juce::String& sub);
    static std::shared_ptr<r1::Smp> load (const juce::String& ref); static juce::File file (const juce::String& id) { return folder().getChildFile ("Samples").getChildFile (juce::File::createLegalFileName (id) + ".wav"); }
};
class R1000Processor : public juce::AudioProcessor
{
public:
    R1000Processor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return "R1000"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 6; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    float value (int i) const { return par[(size_t) i]->convertFrom0to1 (par[(size_t) i]->getValue()); } void setValue (int i, float v); void gesture (int i, bool on);
    void play (bool on) { inner = on; } bool playing() const { return engine->playing; } void trig (int t, float v, float semi); bool synced() const { return value (r1::follow) > .5f; }
    void setSample (int t, const juce::String& ref); void preview (const juce::String& ref); void setTarget (const std::vector<float>&);

    struct Opt { int bars = 4; bool tail = false, fx = true; double sr = 44100; int bits = 24; juce::String name; };
    struct Job { std::array<float, r1::NumPar> p {}; std::vector<uint8_t> mem; std::vector<float> target; std::array<std::shared_ptr<r1::Smp>, r1::NT> smp; std::array<juce::String, r1::NT> label; Opt o; juce::uint64 key = 0; };
    Job job (const Opt&) const; Opt opt; static bool audible (const Job&, int t);
    // tracks: -1 = mix, 0..9 = stems, -2 = MIDI. Returns the written files
    static juce::Array<juce::File> render (const Job&, const juce::Array<int>& tracks);

    std::unique_ptr<r1::Engine> engine; std::array<juce::RangedAudioParameter*, r1::NumPar> par {}; std::array<juce::String, r1::NT> refs; std::array<std::shared_ptr<r1::Smp>, r1::NT> smp;
    juce::String uiInfo; std::vector<float> target; std::atomic<int> stateVersion { 0 }, selected { 0 }; std::atomic<float> tempo { 124 }; int editorW = 1400, editorH = 960;
private:
    static BusesProperties buses(); std::array<float, r1::NumPar> seen {}; std::atomic<bool> inner { false }; bool hostOn = false; std::array<std::atomic<bool>, r1::NT> swapped {}; struct Old { std::shared_ptr<r1::Smp> s; juce::uint32 at; }; std::vector<Old> old; void retire (std::shared_ptr<r1::Smp>);
    struct Tap { int t; float v, s; }; juce::AbstractFifo fifo { 64 }; Tap taps[64] {}; juce::SpinLock prevLock, tgtLock; std::shared_ptr<r1::Smp> prev; double prevPos = 0; std::vector<float> spare;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (R1000Processor)
};
