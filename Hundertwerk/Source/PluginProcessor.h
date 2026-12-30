#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Export.h"

class HundertwerkProcessor : public juce::AudioProcessor
{
public:
    HundertwerkProcessor();
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HUNDERTWERK"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return true; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // For the interface. The rack is kept as text inside the engine (format: Engine::load)
    bool loadPatch (const juce::String&, bool keep); juce::String patch();
    void setKnob (int mid, int pid, float v); void gesture (int mid, int pid, bool on); int slotOf (int mid, int pid);
    void setTempo (float); void play (bool on) { inner = on; } bool running() const { return engine->c.run; } bool inDaw() const { return hasHost; } bool hostSync() const { return follow->get(); } void setHostSync (bool);
    float tempoNow() { return (float) engine->c.bpm; }
    void note (int n, float v);

    // Loop export: audio and MIDI come from the same take
    struct Job { juce::String patch, name; float bpm = 124; int bars = 8; bool operator== (const Job& o) const { return patch == o.patch && name == o.name && bars == o.bars && std::abs (bpm - o.bpm) < .01f; } };
    Job job(); static bool render (const Job&, const juce::File& wav, const juce::File& mid, const std::function<bool()>& stop);

    std::unique_ptr<hw::Engine> engine; std::array<juce::AudioParameterFloat*, hw::NumSlots> slots {}; juce::AudioParameterBool* follow = nullptr; juce::SpinLock lock;
    juce::String uiInfo; std::atomic<int> stateVersion { 0 }, bars { 8 }; int editorW = 1440, editorH = 960;
private:
    void matchSlots(); void midiOut (juce::MidiBuffer&, int from, int n);
    std::array<std::atomic<float>, hw::NumSlots> applied {}; std::atomic<bool> inner { false }, hasHost { false }; bool hostOn = false;
    struct Tap { int n; float v; }; juce::AbstractFifo fifo { 64 }; Tap taps[64] {};
    struct Off { int ch = 0, note = 0; double left = 0; }; Off offs[256]; int numOffs = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HundertwerkProcessor)
};
