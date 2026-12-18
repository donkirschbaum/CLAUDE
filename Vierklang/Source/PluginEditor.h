#pragma once
#include "PluginProcessor.h"

namespace ui {
const juce::Colour ground { 0xffc3cfc8 }, panel { 0xffd9e1db }, ink { 0xff14282a }, soft { 0xff5c716f }, well { 0xff0f1f20 }, light { 0xffeef3ee };
const juce::Colour voice[4] = { juce::Colour(0xffe2552f), juce::Colour(0xffe0a526), juce::Colour(0xff1b8f88), juce::Colour(0xff5360b4) };

struct Look : juce::LookAndFeel_V4 {
    Look();
    juce::String face;
    juce::Font font(float h, bool bold = false) const;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return font(12.5f); }
    juce::Font getPopupMenuFont() override { return font(15.f); }
    void positionComboBoxText(juce::ComboBox& b, juce::Label& l) override { l.setBounds(4, 0, b.getWidth() - 18, b.getHeight()); l.setFont(font(12.5f)); }
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
};
struct Knob : juce::Component {                                   // Drehregler mit Beschriftung, beim Anfassen steht dort der Wert
    Knob(VierklangProcessor&, int param, const char* label, juce::Colour);
    void resized() override; void paint(juce::Graphics&) override;
    juce::String text() const; void refresh() { if (slider.isMouseOverOrDragging() != hot || hot) { hot = slider.isMouseOverOrDragging(); repaint(); } }
    VierklangProcessor& proc; int id; juce::String label; bool hot = false, always = false; struct S : juce::Slider { using Slider::Slider; } slider; juce::AudioProcessorValueTreeState::SliderAttachment att;
};
struct Seg : juce::Component {                                    // Auswahl als Tastenreihe, bei An/Aus ein einzelner Schalter
    Seg(VierklangProcessor&, int param, juce::StringArray, juce::Colour);
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override;
    juce::StringArray items; juce::Colour col; bool toggle; int cur = 0; juce::ParameterAttachment att;
};
struct Combo : juce::ComboBox { Combo(VierklangProcessor&, int param); std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att; };
struct Scope : juce::Component { explicit Scope(VierklangProcessor& p) : proc(p) {} void paint(juce::Graphics&) override; VierklangProcessor& proc; };
struct Steps : juce::Component {                                  // Notenraster bzw. Motion-Spur
    explicit Steps(VierklangProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override;
    VierklangProcessor& proc; int lane = -1, part = 0, col = 0, startNote = 0; int orig[vk::POLY] {}; bool setOn = false;
    juce::Rectangle<int> roll() const { return getLocalBounds().withTrimmedBottom(lane < 0 ? 40 : 0); }
    float colW() const { return (float)getWidth() / 16.f; }
    int yToNote(float y) const { return juce::jlimit(24, 96, juce::roundToInt(96.f - 72.f * y / (float)roll().getHeight())); }
};
} // namespace ui

class VierklangEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit VierklangEditor(VierklangProcessor&); ~VierklangEditor() override;
    void paint(juce::Graphics&) override; void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void filesDropped(const juce::StringArray& f, int, int) override { say(proc.importFiles(f)); }
    static constexpr int W = 1240, H = 884;
    void setLane(int l);
private:
    void timerCallback() override; void presetMenu(); void saveDialog(); void doImport(); void say(const juce::String&);
    VierklangProcessor& proc; ui::Look look;
    struct Page : juce::Component { VierklangEditor& e; explicit Page(VierklangEditor& x) : e(x) {} void paint(juce::Graphics&) override; } page;
    struct Sec { juce::Rectangle<int> r; juce::String name; juce::Colour c; }; std::vector<Sec> secs;
    std::vector<std::unique_ptr<juce::Component>> items; std::vector<ui::Knob*> knobs; std::map<int, juce::Component*> by;
    struct Cap { juce::Rectangle<int> r; juce::String t; }; std::vector<Cap> caps;
    juce::TextButton prev { "<" }, next { ">" }, name, save { "Speichern" }, import { "Import" }, rec { "Aufnahme" }, clear { "Leeren" }, rest { "Pause" }, tabs[5], smooth { "Gleitend" };
    juce::ComboBox laneTgt; ui::Scope scope; ui::Steps steps; juce::MidiKeyboardComponent kb; juce::TextEditor nameEdit;
    std::unique_ptr<juce::FileChooser> chooser; juce::String message; int msgTicks = 0, serial = -1, lastType = -1; std::vector<int> laneIds;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VierklangEditor)
};
