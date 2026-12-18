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
struct BounceButton : juce::TextButton {                          // Ziehen = Audiodatei in die DAW ziehen, Klick = Menü
    std::function<juce::File()> make; std::function<void()> menu; bool dragging = false;
    void mouseDown(const juce::MouseEvent& e) override { dragging = false; juce::TextButton::mouseDown(e); }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (dragging || e.getDistanceFromDragStart() < 6) return; dragging = true; setState(buttonNormal); const auto f = make ? make() : juce::File();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this);
    }
    void mouseUp(const juce::MouseEvent& e) override { setState(buttonNormal); if (!dragging && contains(e.getPosition()) && menu) menu(); dragging = false; }
};
struct Scope : juce::Component { explicit Scope(VierklangProcessor& p) : proc(p) {} void paint(juce::Graphics&) override; VierklangProcessor& proc; };
struct Mini : juce::Component { explicit Mini(VierklangProcessor& p) : proc(p) {} void paint(juce::Graphics&) override; void mouseUp(const juce::MouseEvent&) override { if (onClick) onClick(); } VierklangProcessor& proc; std::function<void()> onClick; };
struct Steps : juce::Component, private juce::Timer {            // großes Notenraster bzw. Motion-Spur
    explicit Steps(VierklangProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override; void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    int ROWS = 24; static constexpr int GUT = 44, STRIP = 66;
    VierklangProcessor& proc; int lane = -1, part = -1, col = 0, low = 48, chord = -1, inv = 0, dragNote = 0; bool setOn = false, existed = false, moved = false; float newLen = 1; vk::Seq before; struct DN { int s, n, vel; }; std::vector<DN> dn; float wheelAcc = 0;
    int rollH() const { return getHeight() - STRIP; } float rowH() const { return (float)rollH() / (float)ROWS; } float colW() const { return (float)(getWidth() - GUT) / 16.f; }
    int colAt(int x) const { return juce::jlimit(0, 15, (int)((float)(x - GUT) / colW())); }
    void fit(); void stretch(float end); void ping(const std::vector<int>&); std::vector<int> shape(int n) const; std::vector<int> sounding;
    void timerCallback() override { stopTimer(); for (int n : sounding) proc.keys.noteOff(1, n, 0); sounding.clear(); }
    ~Steps() override { for (int n : sounding) proc.keys.noteOff(1, n, 0); }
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
    void setLane(int l); void setView(int v); ui::Steps& grid() { return steps; }
    void mouseDown(const juce::MouseEvent&) override { touched = 8; }
private:
    void timerCallback() override; void presetMenu(); void saveDialog(); void doImport(); void say(const juce::String&);
    VierklangProcessor& proc; ui::Look look;
    struct Page : juce::Component { VierklangEditor& e; explicit Page(VierklangEditor& x) : e(x) {} void paint(juce::Graphics&) override; } page;
    struct Sec { juce::Rectangle<int> r; juce::String name; juce::Colour c; int view; }; std::vector<Sec> secs;
    std::vector<std::unique_ptr<juce::Component>> items; std::vector<ui::Knob*> knobs; std::map<int, juce::Component*> by;
    struct Cap { juce::Rectangle<int> r; juce::String t; int view; }; std::vector<Cap> caps;
    juce::TextButton prev { "<" }, next { ">" }, name, save { "Speichern" }, import { "Import" }, rec { "Aufnahme" }, clear { "Leeren" }, rest { "Auslassen" }, tabs[5], smooth { "Gleitend" },
        undo, redo, viewTab[2], play, pause, restart, host { "Host" }, patPrev { "<" }, patNext { ">" }, patName, patSave { "Sichern" }, octDn { "-" }, octUp { "+" };
    juce::ComboBox laneTgt, chordBox, invBox, lenBox; ui::BounceButton bounce; ui::Knob* topTempo = nullptr; ui::Scope scope; ui::Mini mini; ui::Steps steps; juce::MidiKeyboardComponent kb; juce::TextEditor nameEdit;
    std::unique_ptr<juce::FileChooser> chooser; juce::String message; int msgTicks = 0, serial = -1, lastType = -1, view = 0, touched = 0; bool namingPattern = false; std::vector<std::pair<juce::Component*, int>> perView; void patternMenu(); void bounceMenu(); juce::File doBounce(); void startNaming(bool pattern); std::vector<int> laneIds;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VierklangEditor)
};
