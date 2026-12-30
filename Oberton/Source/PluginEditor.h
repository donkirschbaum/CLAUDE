// Zeigt dieselbe Oberfläche wie die Browser-Version (Web/index.html) in einer WebView.
#pragma once
#include "PluginProcessor.h"
class ObertonEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ObertonEditor (ObertonProcessor&);
    ~ObertonEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0f3a3c)); }
private:
    void timerCallback() override;
    void event (const juce::var&);
    void sendAll (bool keep);
    static juce::File userFile();
    ObertonProcessor& proc; std::array<float, ob::NGP> gs {}; std::array<std::array<float, ob::NTP>, ob::NT> ts {}; bool ready = false; int version = 0; juce::AudioProcessorParameter* held = nullptr;
    juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ObertonEditor)
};
