#pragma once
#include "PluginProcessor.h"

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

struct Control : juce::Component
{
    Control (SchwarmProcessor&, const juce::String& id, const juce::String& title);
    void resized() override;
    juce::Label label;
    juce::Slider slider;
    juce::ComboBox box;
    bool choice = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
};

class WaveView : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit WaveView (SchwarmProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& f, int, int) override { proc.loadFile (layer, juce::File (f[0])); }
    int layer = 0;
private:
    SchwarmProcessor& proc;
    bool dragging = false;
};

class SchwarmEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SchwarmEditor (SchwarmProcessor&);
    ~SchwarmEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showLayer (int);
private:
    void timerCallback() override;
    SchwarmProcessor& proc;
    Look look;
    WaveView wave;
    juce::ComboBox preset;
    juce::TextButton random { "Random" }, load { "Load sample..." };
    std::array<juce::TextButton, schwarm::kLayers> tabs;
    std::array<std::vector<std::unique_ptr<Control>>, schwarm::kLayers> layers;
    std::vector<std::unique_ptr<Control>> globals;
    juce::MidiKeyboardComponent keys;
    std::unique_ptr<juce::FileChooser> chooser;
    int current = 0;
};
