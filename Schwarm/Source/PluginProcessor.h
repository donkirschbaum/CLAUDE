#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Engine.h"

struct ParamDef { const char* id; const char* name; float lo, hi, def, skewMid; const char* choices; };
const std::vector<ParamDef>& layerParams();
const std::vector<ParamDef>& globalParams();
inline juce::String lid (int layer, const juce::String& id) { return "l" + juce::String (layer + 1) + "_" + id; }

struct Preset { const char* name; const char* values; }; // "id=wert id=wert", Layer als "1.id"
const std::vector<Preset>& presets();

class SchwarmProcessor : public juce::AudioProcessor
{
public:
    SchwarmProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Schwarm"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return (int) presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int i) override { loadPreset (i); }
    const juce::String getProgramName (int i) override { return presets()[(size_t) i].name; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadPreset (int);
    void randomize();
    void set (const juce::String& id, float value);
    float get (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    bool loadFile (int layer, const juce::File&);
    std::shared_ptr<const schwarm::Sample> sampleFor (int layer);
    juce::String sampleName (int layer);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;
    schwarm::Engine engine;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateParams();

    std::array<std::shared_ptr<const schwarm::Sample>, schwarm::kSources> factory;
    std::array<std::shared_ptr<const schwarm::Sample>, schwarm::kLayers> user;
    std::array<juce::String, schwarm::kLayers> userName;
    juce::CriticalSection sampleLock;

    std::array<std::array<std::atomic<float>*, 32>, schwarm::kLayers> layerRaw {};
    std::array<std::atomic<float>*, 24> globalRaw {};
    juce::Reverb reverb;
    juce::AudioBuffer<float> delay;
    int delayPos = 0, program = 0; float delaySmooth = 0; double sr = 48000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SchwarmProcessor)
};
