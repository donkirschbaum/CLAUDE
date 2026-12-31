#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"

namespace gz
{
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String U (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
}

class GezeitenProcessor : public juce::AudioProcessor
{
public:
    GezeitenProcessor();
    void prepareToPlay (double sampleRate, int) override { pull(); engine.prepare (sampleRate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GEZEITEN"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return gz::kPresets; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return gz::U (gz::presetName (juce::jlimit (0, gz::kPresets - 1, i))); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Bedienung
    void step (int delta);
    enum Section { All, FilterA, FilterB, Source, Envelopes, Effect, Sequence };
    void randomise (Section);
    void remember();              // Zustand fuer "Zurueck" merken
    void undo();
    bool canUndo() const { return ! history.empty(); }
    juce::String currentName() const { return userName.isNotEmpty() ? userName : gz::U (gz::presetName (program)); }
    float value (int id) const { return raw[(size_t) id]->load(); }
    void setValue (int id, float plain);

    static juce::File& folder();
    static juce::Array<juce::File> files();
    bool saveFile (const juce::File&);
    bool loadFile (const juce::File&);

    juce::AudioProcessorValueTreeState apvts;
    gz::Engine engine;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void pull() { for (size_t i = 0; i < gz::kNumParams; ++i) engine.p[i] = raw[i]->load(); }
    std::unique_ptr<juce::XmlElement> stateXml();
    bool applyXml (const juce::XmlElement&);
    std::array<std::atomic<float>*, gz::kNumParams> raw {};
    std::vector<std::unique_ptr<juce::XmlElement>> history;
    int program = 0;
    juce::String userName;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GezeitenProcessor)
};
