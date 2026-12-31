#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "gratwerk.h"
#include "presets.h"
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
juce::String gwFormat (const gw::ParamDef&, float);

struct GwParam : juce::AudioProcessorParameterWithID
{
    GwParam (const juce::String& pid, const juce::String& nm, const gw::ParamDef& d) : AudioProcessorParameterWithID (juce::ParameterID (pid, 1), nm), def (d), v (gw::valToNorm (d, d.def)) {}
    const gw::ParamDef& def; std::atomic<float> v; float sent = -1;
    float real() const { return gw::normToVal (def, v.load()); }
    float getValue() const override { return v; }
    void setValue (float n) override { v = juce::jlimit (0.0f, 1.0f, n); }
    float getDefaultValue() const override { return gw::valToNorm (def, def.def); }
    int getNumSteps() const override { return def.curve == gw::INT ? (int) (def.mx - def.mn) + 1 : AudioProcessorParameter::getNumSteps(); }
    bool isDiscrete() const override { return def.curve == gw::INT; }
    juce::String getText (float n, int max) const override { return gwFormat (def, gw::normToVal (def, n)).substring (0, max > 0 ? max : 64); }
    float getValueForText (const juce::String&) const override;
    void setReal (float r) { const float n = gw::valToNorm (def, r); if (std::abs (n - v.load()) > 1e-7f) setValueNotifyingHost (n); }
};

struct Sel { int type = 0, index = 0; };   // 0 Werk, 1 Kombi, 2 eigener Klang

class GwProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    GwProcessor(); ~GwProcessor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Gratwerk"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10; } int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return title; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    GwParam* par (int layer, int i) const { return lp[(size_t) (layer * gw::NP + i)]; } GwParam* glob (int i) const { return gp[(size_t) i]; }
    void loadFactory (int layer, int preset, bool all = false); void loadMulti (int); void loadOwn (int layer, const juce::File&); void saveOwn (int layer, const juce::String&);
    void randomise (int layer); void choose (int layer, Sel);
    juce::String projectText() const; bool loadProject (const juce::String&, int layer);
    bool loadTerrain (int slot, const juce::File&); void applyTerrain (int slot);
    void uiNote (int note, float vel) { push ({ 0, note, vel }); } void uiMod (float v) { push ({ 1, 0, v }); } void panic() { push ({ 2, 0, 0 }); }
    void remember(); void undo(); bool canUndo() const { return ! history.isEmpty(); }
    static juce::File ownFolder(); static juce::Array<juce::File> ownFiles();

    std::unique_ptr<gw::Tables> tables; std::unique_ptr<gw::Engine> engine; juce::String title { "Gratwerk" }, subtitle; Sel sel; int uiLayer = 0; std::atomic<int> version { 0 };
private:
    struct Ev { int t, n; float v; }; void push (Ev); void handleAsyncUpdate() override {} void set (int layer, int i, float real) { par (layer, i)->setReal (real); }
    std::vector<GwParam*> lp, gp; std::array<std::vector<uint8_t>, 4> user; juce::AbstractFifo fifo { 256 }; std::array<Ev, 256> evs; juce::StringArray history; juce::Random rnd; bool ready = false;
};
