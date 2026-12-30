#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Bridge.h"

// All 64 sounds are made once per process, in the background
struct SoundLoader : private juce::Thread
{
    SoundLoader() : Thread ("KNETWERK sounds") { startThread (juce::Thread::Priority::low); }
    ~SoundLoader() override { stopThread (8000); }
    void make (int i) { const juce::ScopedLock l (lock); kw::Library::get().make (i); }
private:
    void run() override { for (int i = 0; i < kw::kLib && ! threadShouldExit(); ++i) make (i); }
    juce::CriticalSection lock;
};

// A host parameter that reads and writes the engine value directly
class Param : public juce::AudioProcessorParameterWithID
{
public:
    Param (std::atomic<float>& v, int i) : AudioProcessorParameterWithID (juce::ParameterID (kw::idOf (i), 1), kw::nameOf (i)), value (v), def (kw::def (i)) {}
    float getValue() const override { return value.load (std::memory_order_relaxed); }
    void setValue (float v) override { value.store (juce::jlimit (0.f, 1.f, v), std::memory_order_relaxed); }
    float getDefaultValue() const override { return kw::toNorm (def, def.def); }
    int getNumSteps() const override { return kw::isInt (def) ? (int) (def.hi - def.lo) + 1 : AudioProcessorParameter::getNumSteps(); }
    bool isDiscrete() const override { return kw::isInt (def); }
    juce::String getText (float n, int) const override { const float v = kw::toVal (def, n); if (def.opts[0] == '#') return (int) v < kw::kLib ? kw::kInfo[(int) v].name : "Own sound"; if (kw::isOpt (def)) return juce::StringArray::fromTokens (def.opts, "|", "")[(int) v]; return def.unit[0] == '%' ? juce::String (juce::roundToInt (v * 100)) : kw::isInt (def) ? juce::String ((int) v) : juce::String (v, 3); }
    float getValueForText (const juce::String& t) const override { if (def.opts[0] == '#') { for (int i = 0; i < kw::kLib; ++i) if (t.equalsIgnoreCase (kw::kInfo[i].name)) return kw::toNorm (def, (float) i); return t.startsWithIgnoreCase ("Own") ? 1.f : 0.f; } if (kw::isOpt (def)) { const int i = juce::StringArray::fromTokens (def.opts, "|", "").indexOf (t, true); return i < 0 ? getDefaultValue() : kw::toNorm (def, (float) i); } return kw::toNorm (def, t.getFloatValue() / (def.unit[0] == '%' ? 100.f : 1.f)); }
    std::atomic<float>& value; const kw::Def& def;
};

class KnetProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    KnetProcessor();
    ~KnetProcessor() override { stopTimer(); }
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "KNETWERK"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "KNETWERK"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    std::string exec (const std::string& c) { const juce::ScopedLock l (bridgeLock); return bridge.exec (c); }
    std::string status() { const juce::ScopedLock l (bridgeLock); return bridge.status(); }

    juce::SharedResourcePointer<SoundLoader> loader; kw::Engine engine; kw::Bridge bridge { engine };
    std::array<Param*, (size_t) kw::kParams> params {};
    std::atomic<bool> hostSync { true }, playWanted { false }, haveHost { false }; std::atomic<int> loads { 0 }, editorW { 1120 };
private:
    static BusesProperties buses();
    void timerCallback() override;                          // makes sounds that automation asks for
    juce::CriticalSection bridgeLock; juce::SpinLock audioLock; juce::AudioBuffer<float> inBuf;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnetProcessor)
};
