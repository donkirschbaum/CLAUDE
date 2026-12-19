#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace tui
{
const juce::Colour bg { 0xffd3df68 }, ink { 0xff2a1024 }, panel { 0xfff4f7d8 }, berry { 0xff6b1b4e }, leaf { 0xff6f8420 }, hot { 0xffe23d1c }, line { 0xffb3c04a };

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return juce::FontOptions (juce::jmin (15.0f, (float) h * 0.55f), juce::Font::bold); }
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (15.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

struct Vine : juce::Component
{
    void paint (juce::Graphics&) override;
    traube::Pattern pattern;
    int playStep = -1;
};

/** Feld zum Herausziehen eines MIDI-Clips; ein Klick öffnet den Ordner mit der Datei. */
struct DragChip : juce::Component, juce::SettableTooltipClient
{
    DragChip (TraubeProcessor& pr, TraubeProcessor::Part pa, juce::String t) : proc (pr), part (pa), text (std::move (t)) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { started = false; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    TraubeProcessor& proc; TraubeProcessor::Part part; juce::String text; bool started = false;
};

struct Knob : juce::Component
{
    Knob (TraubeProcessor&, const char* id, const char* name, std::function<juce::String (double)>);
    void resized() override;
    juce::Slider slider; juce::Label label;
    std::unique_ptr<juce::SliderParameterAttachment> attach;
};

struct Body : juce::Component, private juce::Timer
{
    explicit Body (TraubeProcessor&);
    ~Body() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override { if (e.eventComponent != this) mark(); }
    void refresh();

    static constexpr int W = 1000, H = 700;
private:
    void timerCallback() override { refresh(); }
    void mark();
    void change (std::function<void()> f) { mark(); f(); refresh(); }

    TraubeProcessor& proc;
    Look look;
    Vine vine;
    juce::TextButton play { "Play" }, undo { "Undo" }, rollH { "Roll harmony" }, rollR { "Roll rhythm" }, randomAll { "Random all" }, store { "Store" };
    DragChip all, chords, bassChip;
    std::array<juce::TextButton, 4> chord, down, up;
    std::array<juce::TextButton, 16> pad;
    std::array<juce::TextButton, 3> laneBtn;
    std::array<juce::TextButton, 8> slot;
    std::array<juce::TextButton, 4> toggle;
    std::array<juce::ComboBox, 4> combo;
    std::vector<std::unique_ptr<juce::ComboBoxParameterAttachment>> comboAttach;
    std::vector<std::unique_ptr<juce::ButtonParameterAttachment>> buttonAttach;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<TraubeProcessor::Snapshot> history;
    juce::TooltipWindow tips { this, 600 };
    int lane = 0, currentSlot = 0;
    juce::Slider tempo;                        // nur Standalone; im Plugin gilt immer das Host-Tempo
    std::unique_ptr<juce::SliderParameterAttachment> tempoAttach;
    const bool standalone;
    juce::String tempoText;
};
}

class TraubeEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit TraubeEditor (TraubeProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (tui::bg); }
private:
    tui::Body body;
};
