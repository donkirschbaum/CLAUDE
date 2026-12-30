#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Trims.h"

class SchlagProcessor : public juce::AudioProcessor
{
public:
    SchlagProcessor();
    static constexpr int kHost = sf::NH;                   // Master, 4x12 Fader, 4x Stumm, 6x2 Effektregler, 12 Punch-ins, Kompressor
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SCHLAGFERTIG"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "SCHLAGFERTIG"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    std::string exec (const std::string& c) { const juce::ScopedLock l (bridgeLock); auto r = bridge.exec (c); pushHost(); return r; }
    std::string status() { const juce::ScopedLock l (bridgeLock); return bridge.status(); }
    float host (int i) const { return params[(size_t) i]->convertFrom0to1 (params[(size_t) i]->getValue()); }

    // Export: rechnet auf einer Kopie des Projekts, zweite Runde = nahtloser Loop. out[0] Mix, out[1..4] Gruppen
    struct Job { std::string project; std::array<float, kHost> host {}; int bars = 4; double bpm = 120; juce::String name, key; };
    Job job (int bars);
    static bool render (const Job&, const std::array<juce::File, 5>&, std::array<bool, 5>& used, const std::function<bool()>& stop);

    sf::Engine engine; sf::Bridge bridge { engine };
    std::array<juce::RangedAudioParameter*, kHost> params {};
    std::atomic<bool> hostSync { true }, playWanted { false }, haveHost { false }; std::atomic<int> loads { 0 };
    std::atomic<int> editorW { 1280 }, editorH { 840 };
private:
    static BusesProperties buses();
    void pushHost();                                        // Regler aus einem geladenen Projekt an die DAW melden
    std::array<std::atomic<float>, kHost> last {};
    juce::CriticalSection bridgeLock; juce::SpinLock audioLock; juce::AudioBuffer<float> inBuf, scratch;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SchlagProcessor)
};
