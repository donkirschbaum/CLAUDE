#pragma once
#include "Processor.h"

struct StreamLook : juce::LookAndFeel_V4
{
    StreamLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (15.0f)); }
};

struct Knob : juce::Component
{
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& caption, juce::Colour);
    void resized() override;
    juce::Slider slider; juce::Label label;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

struct DiceButton : juce::Button
{
    DiceButton (const juce::String& title, juce::Colour c, bool wide = false) : juce::Button (title), colour (c), showText (wide) { setTitle (title); setTooltip (title); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void clicked() override { face = 1 + juce::Random::getSystemRandom().nextInt (6); repaint(); }
    juce::Colour colour; bool showText; int face = 5;
};

struct Scope : juce::Component, juce::Timer
{
    explicit Scope (DoppelstromProcessor& p) : proc (p) { startTimerHz (30); setInterceptsMouseClicks (false, false); }
    void timerCallback() override { repaint(); }
    void paint (juce::Graphics&) override;
    DoppelstromProcessor& proc;
};

class DoppelstromEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DoppelstromEditor (DoppelstromProcessor&);
    ~DoppelstromEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Canvas : juce::Component { DoppelstromEditor* owner = nullptr; void paint (juce::Graphics& g) override { owner->paintCanvas (g); } };
    void paintCanvas (juce::Graphics&);
    void timerCallback() override;
    void showPreset (int index);
    void roll (DoppelstromProcessor::Section);
    Knob& add (const char* id, const char* caption, juce::Colour, int x, int y, int size);
    DoppelstromProcessor& proc;
    StreamLook look;
    Canvas canvas;
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ComboBox preset, program;
    juce::ToggleButton safe { "Limiter" }, bypass { "Bypass" }, lfoSync { "Sync" }, delaySync { "Sync" };
    juce::ArrowButton previous, next;
    DiceButton diceA, diceB, diceMid, diceAll;
    juce::Label tempo;
    juce::TooltipWindow tips { this };
    Scope scope;
    Knob *para1 = nullptr, *para2 = nullptr, *rate = nullptr, *note = nullptr;
    int shownProgram = -1, shownPreset = -2;
    bool shownSync = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> programLink;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> safeLink, bypassLink, lfoSyncLink, delaySyncLink;
};
