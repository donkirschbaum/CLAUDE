// WUCHT – Plugin-Hülle um den Klangkern
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Bank.h"

class WuchtProcessor : public juce::AudioProcessor
{
public:
    WuchtProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "WUCHT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "WUCHT"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    using Patterns = std::array<std::array<float, wucht::PATN>, wucht::NSLOT>;
    // Nur vom Nachrichten-Thread aus benutzen
    void setPattern (int slot, int offset, const float* data, int n);
    Patterns getPatterns() const;
    float value (int i) const { return raw[(size_t) i]->load(); }
    juce::RangedAudioParameter* param (int i) const { return par[(size_t) i]; }
    void trigger (bool bass, float note, float vel);
    std::atomic<int> playReq { -1 };                      // 1 Start, 0 Stopp, -1 nichts

    // Export: Kick, Bass und Summe als drei WAV-Dateien im Hintergrund rechnen. false = abgebrochen oder leer
    struct Job { std::array<float, wucht::NP> p {}; std::shared_ptr<Patterns> pat; double bpm = 120, rate = 48000; int bars = 4; bool loop = true; juce::String name; juce::String key() const; };
    Job exportJob (int bars, bool loop) const;            // bars 0 = Länge des Patterns
    static bool render (const Job&, const std::array<juce::File, 3>&, const std::function<bool()>& cancelled);

    juce::String uiInfo;                                  // Namen der geladenen Presets, von der Oberfläche gepflegt
    int editorW = 1240, editorH = 900; bool exportBar = true;
    std::atomic<int> stateVersion { 0 };
    std::array<std::atomic<float>, 16> meter {};

private:
    juce::AudioProcessorValueTreeState apvts;
    std::array<std::atomic<float>*, wucht::NP> raw {};
    std::array<juce::RangedAudioParameter*, wucht::NP> par {};
    wucht::Engine engine;
    Patterns pats {};
    mutable juce::SpinLock lock;
    std::atomic<juce::uint32> dirty { 0xff };
    std::array<std::array<float, 512>, 6> scratch {};
    std::atomic<float> kickTrig { 0 }, bassTrig { -1 }, bassNote { 0 };
    float peak[3] {}; int held = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WuchtProcessor)
};
