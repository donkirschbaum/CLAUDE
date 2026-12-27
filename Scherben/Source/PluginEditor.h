#pragma once
#include "PluginProcessor.h"

namespace ui
{
    const juce::Colour bg (0xff101318), panel (0xff1a1f27), line (0xff2c3440), text (0xffdfe6ee),
                       dim (0xff7f8c9c), mint (0xff5ee6c0), amber (0xffffb454);
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

// Ein Parameter: Drehregler mit Beschriftung oder Auswahlfeld
class Control : public juce::Component
{
public:
    Control (ScherbenProcessor&, int id, const juce::String& caption);
    void resized() override;
    void setCaption (const juce::String& s) { label.setText (s, juce::dontSendNotification); resized(); }
private:
    juce::Label label;
    std::unique_ptr<juce::Slider> slider;
    std::unique_ptr<juce::ComboBox> box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ba;
};

class PitchPad : public juce::Component
{
public:
    explicit PitchPad (ScherbenProcessor& s) : proc (s) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (22.0f, 18.0f); }
    ScherbenProcessor& proc;
};

class GrainView : public juce::Component
{
public:
    explicit GrainView (ScherbenProcessor& s) : proc (s) {}
    void paint (juce::Graphics&) override;
private:
    ScherbenProcessor& proc;
};

class Content : public juce::Component, private juce::Timer
{
public:
    explicit Content (ScherbenProcessor&);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    Control* add (int id, const juce::String& caption, int x, int y, int w, int h);
    ScherbenProcessor& proc;
    juce::OwnedArray<Control> controls;
    GrainView view;
    PitchPad pad;
    juce::ComboBox presetBox;
    juce::TextButton freezeButton { "FREEZE" }, diceButton { "Zufall" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttach;
    Control* fxKnobs[2][3] {};
    int shownType[2] { -1, -1 };
};

class ScherbenEditor : public juce::AudioProcessorEditor
{
public:
    explicit ScherbenEditor (ScherbenProcessor&);
    ~ScherbenEditor() override { content.setLookAndFeel (nullptr); setLookAndFeel (nullptr); }
    void resized() override;
    static constexpr int W = 1120, H = 760;
private:
    Look look;
    Content content;
};
