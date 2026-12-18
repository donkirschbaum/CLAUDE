#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Bounce.h"

class VierklangProcessor : public juce::AudioProcessor
{
public:
    VierklangProcessor();
    const juce::String getName() const override { return "VIERKLANG"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override { resetFlag = true; }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    int getNumPrograms() override { return 128; }
    int getCurrentProgram() override { return program.load(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return juce::isPositiveAndBelow(i, 128) ? bankNames[i] : juce::String(); }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // Presets
    struct User { juce::String name, group; juce::File file; };
    void loadPatch(const vk::Patch&, int factoryIndex, bool keepTransport = true);
    vk::Patch currentPatch() const;
    void loadUser(const juce::File&);
    void saveUser(const juce::String& name, const juce::String& group = "Eigene");
    juce::String importFiles(const juce::StringArray&);        // Rückgabe: Meldung
    juce::Array<User> listUser() const;
    static juce::File userDir();
    void step(int dir);

    // Sequenzen (nur Noten, Raster und Swing; der Klang bleibt)
    void usePattern(const vk::Pattern&);
    bool loadUserPattern(const juce::File&);
    void saveUserPattern(const juce::String&);
    juce::Array<juce::File> listPatterns() const;
    static juce::File patternDir() { return userDir().getSiblingFile("Sequenzen"); }
    void stepPattern(int dir);
    void edited() { if (!patternName.endsWith(" *")) { patternName << " *"; ++patchSerial; } }
    juce::String patternName;

    // Verlauf: Zurück / Vor durch alle Änderungen
    void commit(); void travel(int dir);
    bool canUndo() const { return hpos > 0; } bool canRedo() const { return hpos + 1 < (int)hist.size(); }

    juce::AudioProcessorValueTreeState apvts;
    vk::Engine engine;
    juce::MidiKeyboardState keys;
    juce::String patchName, patchGroup; std::atomic<int> patchSerial { 0 };
    std::atomic<bool> hostPlaying { false }; std::atomic<double> hostBpm { 0 };

    // Audio-Export der Sequenz
    int bounceRuns = 1; bool bounceLoop = true;
    double tempo() const { const double h = hostBpm.load(); return apvts.getRawParameterValue("smode")->load() < .5f && h > 0 ? h : (double)apvts.getRawParameterValue("bpm")->load(); }
    juce::File bounce();                                        // schreibt eine WAV in den Export-Ordner; leer bei Fehler
    static juce::File bounceDir() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("VIERKLANG Export"); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static std::unique_ptr<juce::XmlElement> toXml(const vk::Patch&);
    static bool fromXml(const juce::XmlElement&, vk::Patch&);
    std::atomic<float>* raw[vk::NUM_PARAMS] {};
    std::atomic<int> program { 0 }; std::atomic<bool> resetFlag { false };
    struct Snap { vk::Patch p; int program; juce::File file; }; std::vector<Snap> hist; int hpos = -1;
    static bool same(const vk::Patch&, const vk::Patch&);
    juce::String bankNames[128]; juce::File currentFile;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VierklangProcessor)
};
