#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "Engine.h"

class KabelbaumProcessor : public juce::AudioProcessor
{
public:
    KabelbaumProcessor();
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "KABELBAUM"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // Schnittstelle fuer die Oberflaeche. Das Rack liegt als Text im Klangkern (Format: Engine::load).
    bool loadPatch (const juce::String&, bool keep); juce::String patch();
    void setKnob (int mid, int pid, float v); void gesture (int mid, int pid, bool on); int slotOf (int mid, int pid);
    void setTempo (float); void play (bool on) { inner = on; } bool running() const { return engine->c.run; } bool hostTempo() const { return hasHost; }
    void note (int n, float v);
    static bool exportWav (const juce::String& patch, float bpm, const juce::File&);

    std::unique_ptr<kb::Engine> engine; std::array<juce::AudioParameterFloat*, kb::NumSlots> slots {}; juce::SpinLock lock;
    juce::String uiInfo; std::atomic<int> stateVersion { 0 }; int editorW = 1440, editorH = 920;
private:
    void matchSlots(); // DAW-Regler auf die Werte des Racks stellen
    std::array<std::atomic<float>, kb::NumSlots> applied {}; std::atomic<bool> inner { false }, hasHost { false }; bool hostOn = false;
    struct Tap { int n; float v; }; juce::AbstractFifo fifo { 64 }; Tap taps[64] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KabelbaumProcessor)
};
