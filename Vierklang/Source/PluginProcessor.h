#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Bounce.h"
#include "Random.h"

class VierklangProcessor : public juce::AudioProcessor
{
public:
    VierklangProcessor();
    ~VierklangProcessor() override { if (take) take->cancel = true; }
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
    int getNumPrograms() override { return vk::NBANK; }
    int getCurrentProgram() override { return program.load(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return juce::isPositiveAndBelow(i, vk::NBANK) ? bankNames[i] : juce::String(); }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // Presets
    struct User { juce::String name, group; juce::File file; };
    void loadPatch(const vk::Patch&, int factoryIndex, bool keepTransport = true);
    vk::Patch currentPatch() const;
    void loadUser(const juce::File&);
    void saveUser(const juce::String& name, const juce::String& group = "User");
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
    void random(int module);                                    // siehe RndModule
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
    double exportTempo() const { const double h = hostBpm.load(); return h > 0 ? h : (double)apvts.getRawParameterValue("bpm")->load(); }   // in der DAW immer deren Tempo
    enum class Take { empty, rendering, ready, failed };
    Take prepareBounce();                                       // rendert im Hintergrund, falls sich etwas geändert hat
    juce::File takeBounce();                                    // fertige WAV im Export-Ordner, sonst leer
    juce::File bounce();                                        // dasselbe, wartet auf das Ergebnis
    static juce::File bounceDir() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("VIERKLANG Export"); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static std::unique_ptr<juce::XmlElement> toXml(const vk::Patch&);
    static bool fromXml(const juce::XmlElement&, vk::Patch&);
    std::atomic<float>* raw[vk::NUM_PARAMS] {};
    std::atomic<int> program { 0 }; std::atomic<bool> resetFlag { false };
    struct Snap { vk::Patch p; int program; juce::File file; }; std::vector<Snap> hist; int hpos = -1;
    static bool same(const vk::Patch&, const vk::Patch&);
    struct Job { vk::Patch p; double sr = 48000, bpm = 120; int runs = 1; bool loop = true; juce::File file; juce::String base; bool placed = false; std::atomic<int> state { 0 }; std::atomic<bool> cancel { false }; ~Job() { if (!placed) file.deleteFile(); } };
    static void renderJob(Job&); std::shared_ptr<Job> take; juce::ThreadPool pool { 1 };
    juce::StringArray bankNames; juce::File currentFile;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VierklangProcessor)
};
