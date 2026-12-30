#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

class KabelbaumEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KabelbaumEditor (KabelbaumProcessor&); ~KabelbaumEditor() override;
    void resized() override; void event (const juce::var&); bool ready = false;
private:
    void timerCallback() override; void sendAll(); void say (const juce::String&); static juce::File userFile();
    KabelbaumProcessor& proc; juce::WebBrowserComponent web; int version = -1, held[2] { -1, -1 }; std::array<float, kb::NumSlots> sent {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KabelbaumEditor)
};
