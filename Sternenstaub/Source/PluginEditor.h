#pragma once
#include "PluginProcessor.h"

namespace ui
{
    const juce::Colour night { 0xff0b1020 }, panel { 0xff141b33 }, line { 0xff2b3558 },
                       text { 0xffe6e9f5 }, dim { 0xff8d96b8 }, gold { 0xfff2c46d }, violet { 0xff9d8cff };
}

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

struct Knob : juce::Component
{
    Knob (SternProcessor&, int id);
    void resized() override;
    juce::Label label;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
};

struct Choice : juce::Component
{
    Choice (SternProcessor&, int id);
    void resized() override;
    juce::Label label;
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attach;
};

// Sternenkarte: jedes Korn ist ein Stern (waagrecht Alter im Puffer, senkrecht Panorama)
struct SkyView : juce::Component
{
    explicit SkyView (SternProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    SternProcessor& proc;
};

struct XYPad : juce::Component
{
    explicit XYPad (SternProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    SternProcessor& proc;
};

struct Title : juce::Component
{
    void paint (juce::Graphics&) override;
};

class SternEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SternEditor (SternProcessor&);
    ~SternEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void layout();
    void refreshPresetList();
    void choosePreset (int menuId);
    void step (int delta);
    void save();
    void saveAs();

    SternProcessor& proc;
    Look look;
    juce::Component content;
    Title title;
    juce::ComboBox presets;
    juce::TextButton prev { "<" }, next { ">" }, saveButton { "Speichern" }, saveAsButton { "Speichern unter" };
    std::array<juce::TextButton, 8> modes;
    juce::TextButton hold { "HOLD" }, sync { "TAKT-SYNC" }, freeze { "EINFRIEREN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> holdAttach, syncAttach, freezeAttach;
    SkyView sky;
    XYPad pad;
    juce::OwnedArray<Knob> knobs;
    std::unique_ptr<Choice> divisionChoice, magicChoice;
    std::unique_ptr<juce::AlertWindow> dialog;
    juce::Array<juce::File> userFiles;
};
