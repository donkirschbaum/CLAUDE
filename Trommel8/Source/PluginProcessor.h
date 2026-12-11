// TROMMEL-8 – Plugin-Prozessor: Parameter, Sequencer-Clock (Host oder intern), Mute/Solo, Export.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "DrumEngine.h"
#include "Presets.h"
#include <atomic>

class Trommel8Processor : public juce::AudioProcessor
{
public:
    Trommel8Processor();
    ~Trommel8Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TROMMEL-8"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "TROMMEL-8"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::String knobId (int v, int k)  { return juce::String (t8::voiceId (v)) + "_" + t8::knobId (v, k); }
    static juce::String levelId (int v)        { return juce::String (t8::voiceId (v)) + "_volume"; }
    static juce::String panId (int v)          { return juce::String (t8::voiceId (v)) + "_pan"; }
    static juce::String openId (int v)         { return juce::String (t8::voiceId (v)) + "_open"; }
    static juce::String muteId (int v)         { return juce::String (t8::voiceId (v)) + "_mute"; }
    static juce::String soloId (int v)         { return juce::String (t8::voiceId (v)) + "_solo"; }
    static juce::String lenId (int v)          { return juce::String (t8::voiceId (v)) + "_len"; }

    juce::AudioProcessorValueTreeState apvts;

    // --- Pattern (Nachrichten-Thread schreibt, Audio-Thread liest) ---
    uint32_t getBits (int v) const { return bits[(size_t) v].load(); }
    void setBits (int v, uint32_t b) { bits[(size_t) v].store (b); }
    void randomize (int v);                 // Muster der Spur
    void randomizeSound (int v);            // 7 Klangregler des Kanals (Nachrichten-Thread)
    void randomizeAll();                    // alle Muster und alle Klänge
    void clear (int v) { setBits (v, 0); }
    int trackLength (int v) const;
    t8::Pattern currentPattern() const;

    // --- Presets (Nachrichten-Thread) ---
    void applyPreset (const t8::PresetData& p);
    t8::PresetData capturePreset (const juce::String& name) const;
    static juce::File userPresetDir();
    juce::Array<juce::File> userPresetFiles() const;
    static bool readPresetFile (const juce::File& f, t8::PresetData& out);
    juce::File saveUserPreset (const juce::String& name);   // leere Datei = Fehler
    juce::String presetName { "Init" }, presetGenre { "Init" };

    // --- Transport ---
    std::atomic<bool> playInternal { false };
    std::atomic<bool> transportRunning { false };
    std::atomic<long long> lastTick { -1 };
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<uint32_t> hitFlags { 0 };   // für die LEDs der Kanäle
    void audition (int v) { pendingAudition.fetch_or (1u << v); }
    bool isStandalone() const { return wrapperType == wrapperType_Standalone; }

    // --- Audio-Export (Nachrichten-Thread) ---
    struct ExportOptions { int bars = 4; bool respectMuteSolo = false; bool includeMix = true; };
    juce::Array<juce::File> renderExport (const ExportOptions& o, juce::String& info);
    juce::String exportKey (const ExportOptions& o) const;
    double exportBpm() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    bool voiceAudible (int v, bool anySolo) const;
    void triggerTick (long long tick);
    void setParam (const juce::String& id, float value);

    t8::Engine engine;
    std::array<std::atomic<uint32_t>, t8::kVoices> bits;
    std::atomic<uint32_t> pendingAudition { 0 };
    juce::Random random;

    std::array<std::atomic<float>*, t8::kVoices * t8::kKnobs> knobParams {};
    std::array<std::atomic<float>*, t8::kVoices> levelParams {}, panParams {}, muteParams {}, soloParams {}, lenParams {}, openParams {};
    std::atomic<float>* chokeParam = nullptr;
    std::atomic<float>* masterParam = nullptr;
    std::atomic<float>* swingParam = nullptr;
    std::atomic<float>* accentParam = nullptr;
    std::atomic<float>* bpmParam = nullptr;
    std::atomic<float>* syncParam = nullptr;

    double sr = 48000.0;
    double internalPpq = 0.0;
    bool wasInternal = false;
    std::array<float, t8::kVoices> gains {}, panL {}, panR {};
    juce::AudioBuffer<float> voiceBuf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Trommel8Processor)
};
