#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
// Zeigt dieselbe Oberflaeche wie die Web-Version (Web/index.html) in einer WebView.
class HammerwerkEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HammerwerkEditor (HammerwerkProcessor&); ~HammerwerkEditor() override;
    void resized() override; void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff5d7050)); }
    void event (const juce::var&);                      // Nachricht der Oberflaeche
    bool ready = false;
private:
    void timerCallback() override; void sendAll(); void say (const juce::String&); static juce::File userFile();
    HammerwerkProcessor& proc; std::array<float, hw::NP> sent {}; std::array<bool, hw::NP> grabbed {}; int version = 0;
    juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HammerwerkEditor)
};
