// BANDECHO – Oberfläche: Bandfenster mit Köpfen, VU-Meter, Regler.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace beui
{
class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label, bool big = false);
    void resized() override;
    juce::Slider slider;
private:
    juce::Label label;
    bool big;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Mode-Wahlschalter 1–12 mit Kopf-Anzeige rund herum
class ModeSelector : public juce::Component
{
public:
    explicit ModeSelector (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::Slider slider;
private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Animiertes Bandfenster: Schleife über Löschkopf, Aufnahmekopf und drei Wiedergabeköpfe
class TapeWindow : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void update (float delayMs, int mode, float dt);
private:
    float phase = 0, delayMs = 175;
    int mode = 11;
};

class VuMeter : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void setLevel (float lin);
private:
    float needle = 0, peakHold = 0;
};
} // namespace beui

class BandechoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BandechoEditor (BandechoProcessor&);
    ~BandechoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresetBox();

    BandechoProcessor& proc;
    beui::LookAndFeel lnf;
    beui::TapeWindow tape;
    beui::VuMeter vu;
    beui::ModeSelector mode;
    std::vector<std::unique_ptr<beui::Knob>> mainKnobs, smallKnobs;
    juce::ToggleButton sync { "SYNC" };
    juce::ComboBox syncDiv, presetBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divAtt;
    juce::TooltipWindow tooltips { this, 600 };
    double lastTime = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandechoEditor)
};
