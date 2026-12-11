// TROMMEL-8 – Oberfläche: Kanalzüge, Step-Sequencer, Export-Leiste.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace t8ui
{
juce::Colour voiceColour (int v);

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

// Drehregler mit Beschriftung
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label, juce::Colour c,
          bool showValue = false, bool bipolar = false);
    void resized() override;
    juce::Slider slider;
private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class VoiceStrip : public juce::Component
{
public:
    VoiceStrip (Trommel8Processor&, int voice);
    void paint (juce::Graphics&) override;
    void resized() override;
    void flash() { led = 1.0f; }
    void decay();
private:
    Trommel8Processor& proc;
    int v;
    float led = 0;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::unique_ptr<Knob> pan, level;
    juce::TextButton hit { "HIT" }, rnd { "RND" }, open { "OPEN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> openAtt;
};

class StepGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit StepGrid (Trommel8Processor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    int rowHeight() const { return getHeight() / t8::kVoices; }
private:
    bool cellAt (juce::Point<int> p, int& row, int& col) const;
    void apply (int row, int col);
    Trommel8Processor& proc;
    int dragRow = -1, dragMode = 0;   // 1 = an, 2 = aus, 3 = Akzent an, 4 = Akzent aus
};

class TrackControls : public juce::Component
{
public:
    TrackControls (Trommel8Processor&, int voice);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    Trommel8Processor& proc;
    int v;
    juce::TextButton mute { "M" }, solo { "S" }, rnd { "RND" }, clr { "CLR" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAtt, soloAtt;
    std::unique_ptr<Knob> len;
};

// Preset-Browser: Genres als Untermenüs, eigene Presets speichern/löschen
class PresetBar : public juce::Component
{
public:
    explicit PresetBar (Trommel8Processor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshLabel();
private:
    struct Entry { juce::String genre, name; int factory = -1; juce::File file; };
    void rebuild();
    int currentIndex() const;
    void load (int index);
    void showMenu();
    void askSave();
    void deleteCurrent();
    Trommel8Processor& proc;
    std::vector<Entry> entries;
    juce::TextButton prev { "<" }, next { ">" }, name, save { "Speichern" }, del { juce::String::fromUTF8 ("Löschen") }, init { "Init" };
};

// Fläche, aus der die gerenderten WAV-Dateien in die DAW gezogen werden.
class DragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<juce::Array<juce::File>()> prepare;
    std::function<void()> clicked;
    juce::String text { "Export Audio to Ableton (alle Spuren)" };
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    bool hover = false, dragging = false;
};

class ExportBar : public juce::Component
{
public:
    explicit ExportBar (Trommel8Processor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::Array<juce::File> prepareFiles();
    Trommel8Processor& proc;
    juce::ComboBox bars;
    juce::ToggleButton mix { "+ Mix-Spur" }, respect { "Mute/Solo beachten" };
    juce::TextButton folder { "Im Finder zeigen" };
    juce::Label status;
    DragTile drag;
    juce::String lastKey;
    juce::Array<juce::File> lastFiles;
};
} // namespace t8ui

class Trommel8Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Trommel8Editor (Trommel8Processor&);
    ~Trommel8Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    Trommel8Processor& proc;
    t8ui::LookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    juce::TextButton play { "PLAY" }, rndAll { juce::String::fromUTF8 ("Alles zufällig") }, clrAll { juce::String::fromUTF8 ("Alles löschen") };
    juce::ToggleButton sync { "Host Sync" }, choke { "Hat Choke" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAtt, chokeAtt;
    juce::Slider tempo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoAtt;
    std::unique_ptr<t8ui::Knob> swing, accent, master;
    juce::Label clockInfo;

    std::vector<std::unique_ptr<t8ui::VoiceStrip>> strips;
    std::vector<std::unique_ptr<t8ui::TrackControls>> tracks;
    t8ui::StepGrid grid;
    t8ui::PresetBar presetBar;
    t8ui::ExportBar exportBar;

    juce::Rectangle<int> headerArea, presetArea, stripArea, seqArea;
    int labelTick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Trommel8Editor)
};
