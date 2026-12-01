// Ritmo – Plugin-Prozessor: Host-Sync, Zustand, Brücke zur Oberfläche.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "RitmoEngine.h"
#include <atomic>

class RitmoProcessor : public juce::AudioProcessor
{
public:
    RitmoProcessor();
    ~RitmoProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Ritmo"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Ritmo"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- Nachrichten-Thread (Editor) ---
    void handleUI (const juce::var& m);
    juce::var restoreState();               // Zustand für die Oberfläche
    bool isStandalone() const { return wrapperType == wrapperType_Standalone; }

    // Anzeige
    int currentStep() const { return engine.curStep.load(); }
    uint32_t takeLit() { return engine.litMask.exchange (0); }
    int swapCount() const { return engine.swapCount.load(); }
    bool fillPending() const { return engine.fillFlag.load(); }
    std::atomic<bool> transportPlaying { false };
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> host { true };

    // Audio-Export (Nachrichten-Thread)
    struct ExportOptions { int bars = 4; bool fill = false; bool stems = false; };
    juce::Array<juce::File> renderExport (const ExportOptions& o, juce::String& info);
    juce::String exportKey (const ExportOptions& o);
    double exportBpm() const;

private:
    void applyUi (const juce::var& u);
    static ritmo::Settings makeSettings (const juce::var& u);
    static ritmo::Pattern parsePattern (const juce::var& p);
    void effectivePattern();

    ritmo::Engine engine;

    // Oberfläche -> Audio
    juce::SpinLock lock;
    struct Inbox
    {
        bool hasSettings = false; ritmo::Settings settings;
        bool hasPat = false; ritmo::Pattern pat;
        bool hasQueue = false; ritmo::Pattern qpat; bool qFill = false;
        int fills = 0;
        int nHits = 0; std::array<std::pair<int, char>, 64> hits {};
    } inbox;

    std::atomic<bool> playInt { false };
    std::atomic<float> bpmInt { 96.f };

    // Gespeicherter Zustand (Nachrichten-Thread)
    juce::var ui;                 // komplettes Oberflächen-Objekt
    juce::var queuedPat;          // vorgemerkter Rhythmus (noch nicht übernommen)
    int queueSwapBase = 0;

    // Transport
    double sr = 44100, internalPpq = 0, lastPpqEnd = 0;
    int64_t nextStep = 0;
    bool wasPlaying = false;
    struct Ev { int off; int type; int pos; bool swap; uint8_t d[3]; int len; };
    std::vector<Ev> events;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RitmoProcessor)
};
