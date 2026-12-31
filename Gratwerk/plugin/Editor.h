#pragma once
#include "Processor.h"
struct GwLook : juce::LookAndFeel_V4 { GwLook(); void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override; void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override; juce::Font getTextButtonFont (juce::TextButton&, int) override; juce::Font getComboBoxFont (juce::ComboBox&) override; void positionComboBoxText (juce::ComboBox&, juce::Label&) override; };
class GwEditor;
struct Ctl : juce::Component { GwEditor& ed; int layer; int idx; Ctl (GwEditor& e, int l, int i) : ed (e), layer (l), idx (i) {} GwParam* p() const; virtual void sync() = 0; };
class MapView : public juce::Component
{
public:
    explicit MapView (GwEditor& e) : ed (e) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void tick();
private:
    juce::Point<float> proj (float, float, float) const; void build (const float*); float ht (int, int, float, float, float) const; GwEditor& ed; juce::Image back; juce::String shown; float yaw = 0.5f, w3 = 0, h3 = 0; juce::Point<float> last; float walk = 0; bool was = false; juce::String lastKey;
};
struct Browser : juce::Component, juce::ListBoxModel
{
    explicit Browser (GwEditor&); void paint (juce::Graphics&) override; void resized() override; int getNumRows() override { return (items.size() + 3) / 4; } void paintListBoxItem (int, juce::Graphics&, int, int, bool) override; void listBoxItemClicked (int, const juce::MouseEvent&) override; void fill();
    struct It { Sel s; juce::String n, sub; }; GwEditor& ed; juce::TextEditor q, name; juce::OwnedArray<juce::TextButton> cats; juce::ListBox list { {}, this }; juce::Array<It> items; juce::TextButton close { U ("Schließen") }, save { "Klang speichern" }, exp { "Projekt speichern" }, imp { "Projekt laden" }; juce::String cat { "Alle" };
};
class GwEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::MidiKeyboardState::Listener
{
public:
    explicit GwEditor (GwProcessor&); ~GwEditor() override; void paint (juce::Graphics&) override; void resized() override; void showTab (int); void setLayer (int); void step (int);
    GwProcessor& pr; int layer = 0, osc = 0; std::unique_ptr<juce::FileChooser> chooser; juce::Component stage; void openBrowser (bool);
private:
    void timerCallback() override; void handleNoteOn (juce::MidiKeyboardState*, int, int n, float v) override { pr.uiNote (n, juce::jmax (0.05f, v)); } void handleNoteOff (juce::MidiKeyboardState*, int, int n, float) override { pr.uiNote (n, 0); }
    struct Face : juce::Component { GwEditor& e; explicit Face (GwEditor& x) : e (x) {} void paint (juce::Graphics&) override; } face { *this }; struct Group { juce::String n; juce::Rectangle<int> r; };
    friend struct Face; GwLook look; juce::MidiKeyboardState ks; juce::MidiKeyboardComponent kb { ks, juce::MidiKeyboardComponent::horizontalKeyboard }; MapView map { *this }; juce::OwnedArray<juce::TextButton> tabs, layB, oscB, terrB; juce::OwnedArray<Ctl> ctls, gctls; std::vector<Group> groups; int tab = 0, seen = -1;
    juce::TextButton prev { U ("‹") }, next { U ("›") }, title, dice { "Zufall" }, undo { U ("Rückgängig") }, stop { "Stopp" }; juce::Slider mod; std::unique_ptr<Browser> browser; juce::TooltipWindow tips { this, 600 };
};
