#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
// Zeigt dieselbe Oberflaeche wie die Web-Version (Web/index.html) in einer WebView.
class StellwerkEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StellwerkEditor (StellwerkProcessor&); ~StellwerkEditor() override;
    void resized() override; void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff5d6d4e)); }
    void event (const juce::var&);                      // Nachricht der Oberflaeche
private:
    void timerCallback() override; void sendSet (bool whole); static juce::File userFile();
    StellwerkProcessor& proc; std::vector<float> sent; std::vector<bool> grabbed; bool ready = false; int version = 0;
    juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StellwerkEditor)
};
