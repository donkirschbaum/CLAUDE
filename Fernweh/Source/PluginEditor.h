#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
// Zeigt dieselbe Oberflaeche wie die Web-Version (Web/index.html) in einer WebView.
class FernwehEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FernwehEditor (FernwehProcessor&); ~FernwehEditor() override;
    void resized() override; void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff13212b)); }
    void event (const juce::var&);                      // Nachricht der Oberflaeche
private:
    void timerCallback() override; void sendAll(); void say (const juce::String&); static juce::File userFile();
    FernwehProcessor& proc; std::array<float, fw::NP> sent {}; std::array<bool, fw::NP> grabbed {}; bool ready = false; int version = 0;
    juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FernwehEditor)
};
