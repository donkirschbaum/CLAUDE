// OBERTON – Plugin-Hülle um den Klangkern
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

// Ein Regler für die DAW. Der Wert liegt direkt im gemeinsamen Speicher von Oberfläche und Klangkern.
class ObParam : public juce::AudioProcessorParameterWithID
{
public:
    ObParam (const juce::String& id, const juce::String& name, const ob::Param& p, std::atomic<float>& s, float def) : AudioProcessorParameterWithID (juce::ParameterID (id, 1), name), info (p), store (s), defv (def) {}
    static float to01 (const ob::Param& p, float v) { return juce::jlimit (0.f, 1.f, p.kind == 'e' ? std::log (v / p.min) / std::log (p.max / p.min) : (v - p.min) / (p.max - p.min)); }
    static float from01 (const ob::Param& p, float n) { n = juce::jlimit (0.f, 1.f, n); const float v = p.kind == 'e' ? p.min * std::pow (p.max / p.min, n) : p.min + (p.max - p.min) * n; return p.kind == 'c' || p.kind == 'b' || p.kind == 'i' ? std::round (v) : v; }
    float getValue() const override { return to01 (info, store.load()); }
    void setValue (float n) override { store = from01 (info, n); }
    float getDefaultValue() const override { return to01 (info, defv); }
    int getNumSteps() const override { return info.kind == 'c' || info.kind == 'b' || info.kind == 'i' ? (int) (info.max - info.min) + 1 : AudioProcessorParameter::getNumSteps(); }
    bool isDiscrete() const override { return info.kind == 'c' || info.kind == 'b' || info.kind == 'i'; }
    bool isBoolean() const override { return info.kind == 'b'; }
    juce::String getText (float n, int) const override
    {
        const float v = from01 (info, n); const juce::String u (info.info); if (info.kind == 'c') return juce::StringArray::fromTokens (u, "|", "")[(int) v]; if (info.kind == 'b') return v > .5f ? "On" : "Off"; if (info.kind == 'i') return juce::String ((int) v);
        return u == "%" ? juce::String (juce::roundToInt (v * 100)) + " %" : juce::String (v, v < 10 ? 2 : 0) + " " + u;
    }
    float getValueForText (const juce::String& t) const override
    {
        const juce::String u (info.info); if (info.kind == 'c') return to01 (info, (float) juce::jmax (0, juce::StringArray::fromTokens (u, "|", "").indexOf (t.trim(), true))); if (info.kind == 'b') return t.trim().equalsIgnoreCase ("on") || t.getFloatValue() > .5f ? 1.f : 0.f;
        const float v = t.getFloatValue() * (u == "%" ? .01f : 1.f); return to01 (info, juce::jlimit (info.min, info.max, v));
    }
private:
    const ob::Param& info; std::atomic<float>& store; const float defv;
};

class ObertonProcessor : public juce::AudioProcessor
{
public:
    ObertonProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "OBERTON"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "OBERTON"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Nachrichten-Thread. Werte: g[Regler], t[Spur][Regler]
    std::array<std::atomic<float>, ob::NGP> g; std::array<std::array<std::atomic<float>, ob::NTP>, ob::NT> t;
    std::array<ObParam*, ob::NGP> gp {}; std::array<std::array<ObParam*, ob::NTP>, ob::NT> tp {};
    void put (int track, int i, float v, bool gesture);                // track -1 = global
    void setStep (int p, int k, int s, const float* a);
    void setLen (int p, int k, float len, float spd);
    void setChain (const std::vector<int>&);
    juce::String project() const;                                       // alles als JSON
    bool load (const juce::var&, bool notify);
    juce::String meta;                                                  // Namen, von der Oberfläche gepflegt
    std::atomic<int> sel { 0 }, version { 0 }; std::atomic<bool> rec { false }, go { false };
    int editorW = 1240, editorH = 900;
    std::array<std::atomic<float>, ob::NMET> meter {}; std::array<std::atomic<float>, ob::NSCOPE> scope {};
    void uiNote (int track, int n, float v);
    std::vector<ob::Rec> takeRec();
    bool hasSteps (int track) const;                                    // im gewählten Pattern oder in der Kette
    bool renderTrack (int track, juce::AudioBuffer<float>&, double& rate, double& bpm) const;
    juce::File exportTrack (int track) const;                           // nahtloser Loop als WAV in Musik/OBERTON

private:
    ob::Engine engine; ob::PTrack pat[ob::NPAT][ob::NT]; std::vector<int> chain; bool dirty[ob::NPAT][ob::NT] {}, chainDirty = true; std::atomic<bool> any { true }; mutable juce::SpinLock lock;
    struct N { int t, n; float v; }; juce::AbstractFifo nf { 512 }, rf { 256 }; std::array<N, 512> nb {}; std::array<ob::Rec, 256> rb {};
    void sync();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ObertonProcessor)
};
