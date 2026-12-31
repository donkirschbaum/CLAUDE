#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

class EigensinnEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EigensinnEditor (EigensinnProcessor&); ~EigensinnEditor() override;
    void resized() override; void event (const juce::var&); bool ready = false;
private:
    void timerCallback() override; void sendAll(); void emit (juce::DynamicObject*); void grab (int i); static juce::File userFile();
    EigensinnProcessor& proc; juce::WebBrowserComponent web; int version = -1, held = -1; std::array<float, es::NumPar> sent {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EigensinnEditor)
};
