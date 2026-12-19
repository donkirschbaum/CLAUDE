#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Model.h"
#include "Synth.h"

class TraubeProcessor : public juce::AudioProcessor
{
public:
    TraubeProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    /** Pattern und Klang, ohne Tempo und Lautstärke: für Zurück und Speicherplätze. */
    struct Snapshot
    {
        std::vector<float> values; std::array<uint32_t, 3> edits {}; bool valid = false;
        bool sameAs (const Snapshot& o) const       // Umrechnung auf 0..1 und zurück rundet in der letzten Stelle
        {
            return edits == o.edits && std::equal (values.begin(), values.end(), o.values.begin(), o.values.end(),
                                                   [] (float a, float b) { return std::abs (a - b) < 1e-4f; });
        }
    };
    Snapshot takeSnapshot() const;
    void applySnapshot (const Snapshot&);
    Snapshot getSlot (int) const;
    void storeSlot (int);

    traube::Settings getSettings() const;
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void set (const juce::String& id, float value);       // Message-Thread, mit Host-Benachrichtigung
    void toggleStep (int lane, int step);
    void rollHarmony();
    void rollRhythm();
    void randomAll();
    void preview (int chord) { previewRequest = chord; }

    int getPlayStep() const      { return playStep.load(); }      // -1 = steht
    bool hasHostTempo() const    { return hostBpm.load() > 0; }
    double getBpm() const        { return hasHostTempo() ? hostBpm.load() : (double) get ("bpm"); }

    enum class Part { All, Chords, Bass };
    juce::MidiFile makeMidiFile (Part) const;
    juce::File exportMidi (Part) const;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::array<std::atomic<uint32_t>, 3> edits {};
    mutable juce::CriticalSection slotLock;
    std::array<Snapshot, 8> slots;

    traube::Settings current;
    traube::Pattern pattern;
    traube::Player player;
    traube::Synth synth;
    juce::Reverb reverb;
    juce::AudioBuffer<float> scratch;
    juce::MidiBuffer out;
    double internalPos = 0;
    int keyShift = 0;
    std::atomic<int> playStep { -1 }, previewRequest { -1 };
    std::atomic<double> hostBpm { 0 };
    std::array<int, traube::kMaxNotes> previewNotes {};
    int previewCount = 0, previewLeft = 0;
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TraubeProcessor)
};
