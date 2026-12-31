#pragma once
#include "PluginProcessor.h"

namespace gzui
{
namespace col
{
    const juce::Colour paper { 0xffdfe7df }, sheet { 0xffeef3ec }, ink { 0xff12323b }, soft { 0xff5d7579 }, line { 0xffb9c8c1 },
                       a { 0xffd9482b }, b { 0xff2a55c9 }, land { 0xffe9c46a }, deep { 0xff12323b };
}
juce::Font font (float h, bool bold = false);

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (13); }
    void positionComboBoxText (juce::ComboBox& c, juce::Label& l) override { l.setBounds (6, 0, c.getWidth() - 20, c.getHeight()); l.setFont (font (13)); }
    juce::Font getPopupMenuFont() override { return font (15); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (13, true); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

// Drehregler mit Beschriftung; beim Anfassen erscheint der Wert an ihrer Stelle
struct Knob : juce::Component, juce::SettableTooltipClient
{
    Knob (GezeitenProcessor&, int id, const juce::String& label, juce::Colour);
    void resized() override;
    void paint (juce::Graphics&) override;
    struct S : juce::Slider { void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); getParentComponent()->repaint(); } void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); getParentComponent()->repaint(); } } slider;
    // Zweite Bauart: Notenwerte eines Auswahlparameters (Eintrag 0 = frei bleibt aussen vor)
    Knob (juce::RangedAudioParameter& choice, const juce::String& label, juce::Colour);
    juce::String label; std::function<juce::String()> text; bool showAlways = false;
    std::unique_ptr<juce::ParameterAttachment> choiceAtt;
    std::function<void (float)> onDelta; float lastProp = 0;
    std::unique_ptr<juce::SliderParameterAttachment> att;
};
struct Combo : juce::ComboBox
{
    Combo (GezeitenProcessor&, int id);
    std::unique_ptr<juce::ComboBoxParameterAttachment> att;
};
// Reihe gleichwertiger Knoepfe fuer einen Auswahlparameter
struct Segments : juce::Component
{
    Segments (GezeitenProcessor&, int id, juce::Colour, std::function<void (juce::Graphics&, int, juce::Rectangle<float>, juce::Colour)> draw);
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override;
    std::function<void (juce::Graphics&, int, juce::Rectangle<float>, juce::Colour)> draw; std::function<void (int)> onPick;
    juce::RangedAudioParameter& param; int count, value = 0; juce::Colour c; juce::ParameterAttachment att;
};
struct WaveView : juce::Component, juce::SettableTooltipClient
{
    WaveView (GezeitenProcessor&, int filter, juce::Colour);
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::RangedAudioParameter& param; int value = 0; float wheel = 0; juce::Colour c; juce::ParameterAttachment att;
};
struct Dice : juce::Button { Dice (std::function<void()>, const juce::String& tip); void paintButton (juce::Graphics&, bool, bool) override; };

struct Curves : juce::Component
{
    explicit Curves (GezeitenProcessor& x) : p (x) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    float xOf (float hz) const { return (float) getWidth() * std::log (hz / 20.0f) / std::log (1000.0f); }
    float yOfRes (float r) const { return (float) getHeight() * (0.86f - 0.72f * r); }
    void set (juce::Point<float>); int grab = -1; GezeitenProcessor& p;
};
struct Steps : juce::Component
{
    explicit Steps (GezeitenProcessor& x) : p (x) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override;
    void edit (const juce::MouseEvent&); int lane = 0, last = -1; float gateTo = 1; GezeitenProcessor& p;
};
struct Pad : juce::Component, juce::SettableTooltipClient
{
    explicit Pad (GezeitenProcessor& x) : p (x) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    void set (juce::Point<float>); GezeitenProcessor& p;
};
struct Meter : juce::Component { explicit Meter (GezeitenProcessor& x) : p (x) {} void paint (juce::Graphics&) override; GezeitenProcessor& p; };

struct Main : juce::Component, juce::Timer
{
    explicit Main (GezeitenProcessor&); ~Main() override;
    void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    void presetMenu(); void saveDialog(); void refresh();
    Knob& knob (int id, const juce::String& label, juce::Colour); Combo& combo (int id);
    GezeitenProcessor& p; Look look; juce::OwnedArray<Knob> knobs; juce::OwnedArray<Combo> combos; juce::OwnedArray<juce::Component> misc;
    juce::TextButton prev { "<" }, next { ">" }, name, random, undo, save, link, rec, clear, left { "<" }, right { ">" };
    juce::OwnedArray<juce::TextButton> lanes; juce::OwnedArray<juce::Button> dice;
    std::unique_ptr<Segments> modeA, modeB, route, pattern; std::unique_ptr<WaveView> waveA, waveB;
    Knob* div[2] {}; int lfoSyncShown[2] { -1, -1 }; Curves curves; Steps steps; Pad pad; Meter meter; std::unique_ptr<juce::AlertWindow> dialog; int fxShown = -1, fxSyncShown = -1; bool linking = false;
    std::unique_ptr<juce::TooltipWindow> tips;
    static constexpr int kFilterKnobs = 10;
    Knob *k[2][kFilterKnobs] {}, *fx[5] {};
};
} // namespace gzui

class GezeitenEditor : public juce::AudioProcessorEditor
{
public:
    explicit GezeitenEditor (GezeitenProcessor&);
    void resized() override; void paint (juce::Graphics& g) override { g.fillAll (gzui::col::paper); }
    static constexpr int W = 1200, H = 784;
    gzui::Main main;
};
