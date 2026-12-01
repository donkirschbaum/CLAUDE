#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Granular.h"
#include <array>
#include <atomic>

namespace pf
{
    constexpr int kNumSteps = 16;

    enum class Lane { Gate = 0, Filter, Pan, Grain, Count };
    constexpr int kNumLanes = (int) Lane::Count;

    inline juce::String laneName (Lane l)
    {
        switch (l)
        {
            case Lane::Gate:   return "gate";
            case Lane::Filter: return "filt";
            case Lane::Pan:    return "pan";
            case Lane::Grain:  return "grain";
            case Lane::Count:
            default:           return {};
        }
    }

    inline juce::String stepId (Lane l, int step) { return laneName (l) + "Step" + juce::String (step + 1); }

    // Simple TPT state-variable filter (Zavalishin), cheap to modulate per sample.
    struct SVF
    {
        float ic1 = 0.0f, ic2 = 0.0f;
        void reset() { ic1 = ic2 = 0.0f; }

        // mode: 0 = LP, 1 = BP, 2 = HP
        inline float process (float x, float g, float k, int mode)
        {
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            if (mode == 0) return v2;
            if (mode == 1) return v1;
            return x - k * v1 - v2;
        }
    };
}

class PulseForgeProcessor : public juce::AudioProcessor,
                            private juce::AudioProcessorParameter::Listener
{
public:
    PulseForgeProcessor();
    ~PulseForgeProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PulseForge"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    static juce::String getProgramCategory (int index);
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // For the GUI: playhead per lane and sync status
    std::array<std::atomic<int>, pf::kNumLanes> laneStep {};
    std::atomic<double> uiBpm { 120.0 }, uiPpq { 0.0 };
    std::atomic<bool>   uiHostPlaying { false }, uiHasHost { false }, uiFreeMode { false };
    std::atomic<int>    uiTimeSigNum { 4 };

    void randomiseLane (pf::Lane lane);          // pattern of one lane (undoable)
    void randomiseAll (juce::int64 seed = 0);     // musical randomisation of everything (undoable); 0 = time-based
    void applyPreset (int index);                 // used by host + internally
    void loadPresetUndoable (int index);          // used by the editor

    // Undo / redo history ("Zurück" / "Vor")
    void pushUndo();
    bool undo();
    bool redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }

    juce::String getPresetDisplayName() const { return presetDisplayName; }
    bool isPresetModified() const;

    static const juce::StringArray& rateChoices();

private:
    double sr = 44100.0;
    double ppqFree = 0.0;      // free-running position when host is stopped
    double lastBpm = 120.0;
    juce::String presetDisplayName;

    // smoothed per-sample states
    float gateEnv = 1.0f;
    float filtMod = 0.0f;
    float panMod  = 0.0f;
    float grainMod = 1.0f;

    pf::GranularEngine granular;
    bool granularWasOn = false;

    std::array<pf::SVF, 2> filters;

    // crusher
    std::array<float, 2> crushHold { 0.0f, 0.0f };
    float crushCounter = 0.0f;

    // delay
    juce::AudioBuffer<float> delayBuf;
    int delayWrite = 0;
    juce::SmoothedValue<float> delayTimeSmoothed;
    std::array<float, 2> delayLP { 0.0f, 0.0f };

    juce::Reverb reverb;
    juce::AudioBuffer<float> dryBuf, wetTmp;

    int currentPreset = 0;

    // cached parameter pointers
    std::array<std::array<std::atomic<float>*, pf::kNumSteps>, pf::kNumLanes> steps {};
    std::array<std::atomic<float>*, pf::kNumLanes> pLaneRate {}, pLaneSteps {};
    std::atomic<float>* pSwing = nullptr;
    std::atomic<float>* pSyncMode = nullptr;
    std::atomic<float>* pFreeBpm = nullptr;

    // history
    struct Snapshot
    {
        std::vector<float> values;
        int preset = 0;
        juce::String name;
    };
    Snapshot makeSnapshot() const;
    void restoreSnapshot (const Snapshot&);
    bool sameAsCurrent (const Snapshot&) const;
    std::vector<Snapshot> undoStack, redoStack;
    bool restoring = false;
    int openGestures = 0;

    void parameterValueChanged (int, float) override {}
    void parameterGestureChanged (int, bool gestureIsStarting) override;
    void setPlain (const juce::String& id, float plainValue);

    std::atomic<float>* pGateOn = nullptr;
    std::atomic<float>* pGateDepth = nullptr;
    std::atomic<float>* pGateLen = nullptr;
    std::atomic<float>* pGateSmooth = nullptr;

    std::atomic<float>* pFiltOn = nullptr;
    std::atomic<float>* pFiltType = nullptr;
    std::atomic<float>* pCutoff = nullptr;
    std::atomic<float>* pReso = nullptr;
    std::atomic<float>* pFiltDepth = nullptr;
    std::atomic<float>* pFiltGlide = nullptr;

    std::atomic<float>* pPanOn = nullptr;
    std::atomic<float>* pPanDepth = nullptr;

    std::atomic<float>* pGrainOn = nullptr;
    std::atomic<float>* pGrainSize = nullptr;
    std::atomic<float>* pGrainDensity = nullptr;
    std::atomic<float>* pGrainPitch = nullptr;
    std::atomic<float>* pGrainJitter = nullptr;
    std::atomic<float>* pGrainSpray = nullptr;
    std::atomic<float>* pGrainPos = nullptr;
    std::atomic<float>* pGrainReverse = nullptr;
    std::atomic<float>* pGrainSpread = nullptr;
    std::atomic<float>* pGrainFreeze = nullptr;
    std::atomic<float>* pGrainMix = nullptr;

    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pBits = nullptr;
    std::atomic<float>* pDownsample = nullptr;

    std::atomic<float>* pDelayOn = nullptr;
    std::atomic<float>* pDelayTime = nullptr;
    std::atomic<float>* pDelayFb = nullptr;
    std::atomic<float>* pDelayPing = nullptr;
    std::atomic<float>* pDelayMix = nullptr;

    std::atomic<float>* pRevOn = nullptr;
    std::atomic<float>* pRevSize = nullptr;
    std::atomic<float>* pRevDamp = nullptr;
    std::atomic<float>* pRevMix = nullptr;

    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pOut = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PulseForgeProcessor)
};
