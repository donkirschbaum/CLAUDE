#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace agui
{
    // "score paper and ink" look
    const juce::Colour paper { 0xfff3eee2 }, card { 0xfffbf8f0 }, ink { 0xff23202b }, faint { 0xffd8d0bf }, soft { 0xff7b7484 };
    const juce::Colour heads[8] = { juce::Colour (0xffc8432f), juce::Colour (0xff1f6f8b), juce::Colour (0xffb07a12), juce::Colour (0xff3d7a45),
                                    juce::Colour (0xff7a4fa3), juce::Colour (0xffb83b72), juce::Colour (0xff4a5bbf), juce::Colour (0xff8a5a3b) };
}

/** A row of buttons of which exactly one is active. */
class Segments : public juce::Component
{
public:
    Segments (const juce::StringArray& names);
    void resized() override;
    void setIndex (int);
    int getIndex() const { return index; }
    void setText (int i, const juce::String& t) { buttons[i]->setButtonText (t); }
    std::function<void (int)> onChange;
private:
    juce::OwnedArray<juce::TextButton> buttons;
    int index = 0;
};

class Roll : public juce::Component
{
public:
    explicit Roll (AgogikProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragIndex = -1; }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void shiftView (int semis) { low = juce::jlimit (0, 127 - rows, low + semis); repaint(); }
    void showPitches (int lowest, int highest);
private:
    static constexpr int kKeys = 40;
    int rows = 30;
    float stepW() const { return (float) (getWidth() - kKeys) / ag::kMaxSteps; }
    float rowH() const { return (float) getHeight() / rows; }
    int stepAt (float x) const { return juce::jlimit (0, ag::kMaxSteps - 1, (int) ((x - kKeys) / stepW())); }
    int pitchAt (float y) const { return juce::jlimit (low, low + rows - 1, low + rows - 1 - (int) (y / rowH())); }
    AgogikProcessor& proc;
    int low = 48, dragIndex = -1, grab = 0, lastLength = 2;
    bool resizing = false;
};

/** A knob or menu bound to a parameter, with caption. */
class Control : public juce::Component
{
public:
    Control (AgogikProcessor&, const juce::String& id, const juce::String& caption, bool menu);
    void resized() override;
private:
    juce::Label label;
    juce::Slider slider;
    juce::ComboBox box;
    bool isMenu;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
};

class HeadPanel : public juce::Component
{
public:
    explicit HeadPanel (AgogikProcessor&);
    void select (int head);
    int selected() const { return current; }
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    AgogikProcessor& proc;
    int current = 0;
    std::vector<std::unique_ptr<Control>> controls;
    juce::Rectangle<int> curveArea;
};

class LaneEditor : public juce::Component
{
public:
    LaneEditor (AgogikProcessor&, int lane);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override { draw (e); }
    void mouseDrag (const juce::MouseEvent& e) override { draw (e); }
private:
    void draw (const juce::MouseEvent&);
    void change (std::function<void (ag::Lane&)>);
    AgogikProcessor& proc;
    int index;
    juce::ComboBox target, head, length;
    juce::ToggleButton smooth { "weich" };
    juce::Rectangle<int> graph;
};

/** Settings page: MIDI destinations (IAC) for all playheads. */
class SettingsPage : public juce::Component
{
public:
    explicit SettingsPage (AgogikProcessor&);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onClose;
private:
    void choose (int dest);
    void updateStatus();
    AgogikProcessor& proc;
    juce::Label title, help;
    std::array<juce::Label, AgogikProcessor::kDests> names, states;
    std::array<juce::ComboBox, AgogikProcessor::kDests> menus;
    std::array<juce::TextButton, AgogikProcessor::kDests> tests;
    juce::TextButton rescan { "Neu suchen" }, iacAll { juce::String::fromUTF8 ("IAC f\xc3\xbcr alle w\xc3\xa4hlen") }, done { "Fertig" };
    juce::Array<juce::MidiDeviceInfo> devices;
};

class AgogikEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AgogikEditor (AgogikProcessor&);
    ~AgogikEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showSettings (bool);
    void randomise();
private:
    void timerCallback() override;
    void selectHead (int);
    void showAutomation (bool);

    AgogikProcessor& proc;
    juce::LookAndFeel_V4 lnf;
    juce::TextButton play { "Play" }, host { "Host Sync" }, synth { "Synth" }, setup { "Einstellungen" },
                     up { "Ansicht +" }, down { "Ansicht -" }, clear { "Leeren" }, tabHeads { "Playheads" }, tabAuto { "Automation" }, store { "Speichern" };
    std::vector<std::unique_ptr<Control>> top;
    juce::TextButton dice { juce::String::fromUTF8 ("Zufalls-Sequenz") };
    Segments rndNotes, rndSpan, rndLong;
    juce::Label lLength, lNotes, lSpan, lLong;
    std::array<juce::TextButton, 5> lengthPresets;
    juce::Slider lengthSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lengthAttachment;
    int labelledLength = 0;
    void updateRandomLabels();
    juce::Random random;
    std::array<juce::TextButton, AgogikProcessor::kSlots> slotButtons;
    std::array<juce::TextButton, ag::kHeads> headSelect;
    std::array<juce::ToggleButton, ag::kHeads> headOn;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> attachments;
    Roll roll;
    HeadPanel panel;
    std::array<std::unique_ptr<LaneEditor>, ag::kLanes> lanes;
    SettingsPage settings;
    bool automation = false;
    int seenVersion = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AgogikEditor)
};
