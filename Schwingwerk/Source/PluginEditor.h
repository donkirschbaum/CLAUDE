#pragma once
#include "PluginProcessor.h"

// Zeigt dieselbe Oberfläche wie die Web-Version (Web/index.html) in einer WebView.
class SchwingwerkEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SchwingwerkEditor (SchwingwerkProcessor&);
    ~SchwingwerkEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xfff4b90c)); }
private:
    void timerCallback() override;
    void event (const juce::var&);
    void sendAll();
    static juce::File userFile();
    SchwingwerkProcessor& proc;
    std::array<float, sw::NP> sent {};
    std::array<bool, sw::NP> grabbed {};
    bool ready = false; int version = 0; juce::String keysSeen;
    juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SchwingwerkEditor)
};
