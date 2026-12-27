#pragma once
#include "PluginProcessor.h"

namespace ui
{
const juce::Colour bg (0xff0d0f16), panel (0xff161a25), raised (0xff1f2433), line (0xff2c3346), text (0xffe8ebf4), dim (0xff838ca6);
inline juce::Colour lane (int i)
{
    static const juce::uint32 c[] = { 0xff4cc9f0, 0xffff6b6b, 0xffffb347, 0xffc77dff, 0xff5ef2a0, 0xffff7ac6, 0xff6c8cff, 0xff64dfdf };
    return juce::Colour (c[(size_t) i]);
}
}

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};

struct Knob : juce::Component
{
    Knob (const juce::String& caption);
    void attach (juce::AudioProcessorValueTreeState&, int id, juce::Colour);
    void resized() override;
    juce::Label label;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

struct LaneRow : juce::Component
{
    LaneRow (PulswerkProcessor& p, int l) : proc (p), lane (l) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (int)> onSelect;
    PulswerkProcessor& proc; int lane; bool selected = false;
};

struct StepGrid : juce::Component
{
    explicit StepGrid (PulswerkProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { edit (e); }
    void mouseDrag (const juce::MouseEvent& e) override { edit (e); }
    void edit (const juce::MouseEvent&);
    PulswerkProcessor& proc; int lane = 0, layer = 0, shape = 0;
};

struct Browser : juce::Component, juce::ListBoxModel
{
    explicit Browser (PulswerkProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    int getNumRows() override { return (int) items.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked (int, const juce::MouseEvent&) override;
    void save (bool overwrite);

    struct Item { juce::String name, category; int factory = -1; juce::File file; juce::String key() const { return factory >= 0 ? "w:" + name : "u:" + file.getRelativePathFrom (pw::Library::root()).replaceCharacter ('\\', '/'); } };
    PulswerkProcessor& proc;
    std::vector<Item> items;
    juce::StringArray categories;
    int category = 0;
    juce::TextEditor search, nameBox, catBox;
    juce::ListBox list;
    juce::OwnedArray<juce::TextButton> catButtons;
    juce::TextButton saveBtn { "Speichern" }, deleteBtn { pw::U ("Löschen") }, importBtn { "Importieren" }, exportBtn { "Exportieren" }, folderBtn { "Ordner" }, closeBtn { pw::U ("Schließen") };
    juce::Label status;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File armedDelete, armedSave;
};

class PulswerkEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PulswerkEditor (PulswerkProcessor&);
    ~PulswerkEditor() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int lane);
    void showBrowser (bool);

private:
    static constexpr int W = 1120, H = 720;
    void timerCallback() override;
    void layout();

    PulswerkProcessor& proc;
    Look look;
    juce::Component root;
    std::unique_ptr<juce::Component> backdrop;
    int sel = 0;
    juce::OwnedArray<LaneRow> rows;
    StepGrid grid;
    Browser browser;

    juce::TextButton prev { "<" }, next { ">" }, name, browse { "Bibliothek" }, dice { "Zufall" }, init { "Init" };
    Knob in { "Input" }, out { "Output" }, drywet { "Dry/Wet" }, swing { "Swing" }, bpm { "Tempo" };
    juce::ComboBox sync, limit, type, rate;
    juce::TextButton power { "AN" }, layerA { "Ebene A" }, layerB { "Ebene B" }, up { pw::U ("Früher") }, down { pw::U ("Später") };
    juce::OwnedArray<juce::TextButton> shapes;
    juce::TextButton rnd { pw::U ("Würfeln") }, clear { "Leeren" }, left { "< Schieben" }, right { "Schieben >" }, invert { "Invertieren" }, copy { "A/B kopieren" };
    Knob base { "Basis" }, k1 { "" }, k2 { "" }, mix { "Mix" }, smoothK { pw::U ("Glättung") }, len { "Schritte" }, depth { "Tiefe" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> syncAtt, limitAtt, typeAtt, rateAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAtt;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PulswerkEditor)
};
