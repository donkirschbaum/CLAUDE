#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "Engine.h"
#include "Synth.h"

#ifndef AGOGIK_MIDI_FX
 #define AGOGIK_MIDI_FX 0
#endif

namespace ag { struct Model { Pattern pattern; std::array<Lane, kLanes> lanes {}; }; }

class AgogikProcessor : public juce::AudioProcessor
{
public:
    AgogikProcessor();
    ~AgogikProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override { silencePorts(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return AGOGIK_MIDI_FX != 0; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // pattern + automation lanes (message thread)
    ag::Model getModel() const;
    void setModel (const ag::Model&);
    int getModelVersion() const { return version.load(); }

    float param (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    static juce::String headId (int head, const char* name) { return "h" + juce::String (head + 1) + "_" + name; }
    static juce::StringArray rateNames();
    static juce::StringArray curveNames();
    ag::Head readHead (int h) const;
    float getPosition (int h) const { return positions[(size_t) h].load(); }   // -1 = not running
    bool isRunning() const { return running.load(); }

    static constexpr int kSlots = 16;
    void saveSlot (int);
    bool loadSlot (int);
    bool isSlotUsed (int) const;
    int getCurrentSlot() const { return currentSlot; }

    // MIDI routing (message thread). Destination 0 = default, 1..8 = playhead override.
    // Id "" means: default -> host MIDI out + built-in synth; playhead -> same as default.
    static constexpr int kDests = ag::kHeads + 1;
    static constexpr const char* kVirtualId = "virtual";
    static constexpr const char* kVirtualName = "Agogik Out";
    bool setDestination (int dest, const juce::String& id, const juce::String& name);
    juce::String getDestinationId (int d) const   { return destId[(size_t) d]; }
    juce::String getDestinationName (int d) const { return destName[(size_t) d]; }
    bool isDestinationOpen (int d) const          { return destPort[(size_t) d].load() >= 0; }
    void sendTestNote (int dest);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::ValueTree modelToTree (const ag::Model&);
    static ag::Model modelFromTree (const juce::ValueTree&);
    static bool isSlotParameter (const juce::String&);
    void silencePorts();
    void release();

    struct Port { juce::String id; std::unique_ptr<juce::MidiOutput> out; juce::MidiBuffer pending; };

    ag::Engine engine;
    ag::SimpleSynth synth;

    mutable juce::SpinLock modelLock;
    ag::Model shared, audio;
    std::atomic<bool> dirty { true };
    std::atomic<int> version { 0 };

    juce::SpinLock portLock;                               // guards ports against the audio thread
    std::array<Port, kDests> ports;
    std::array<std::atomic<int>, kDests> destPort;         // destination -> port index, -1 = host
    std::array<juce::String, kDests> destId, destName;
    std::atomic<bool> routingChanged { false };

    std::array<std::atomic<float>, ag::kHeads> positions;
    std::atomic<bool> running { false };
    double internalPpq = 0.0;

    juce::CriticalSection slotLock;
    std::array<juce::ValueTree, kSlots> slots;
    int currentSlot = -1;

    std::vector<ag::Event> events;
    std::vector<float> mono;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AgogikProcessor)
};
