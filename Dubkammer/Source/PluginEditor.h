#pragma once
#include "PluginProcessor.h"

// Zeigt dieselbe Oberfläche wie die Web-Version (Web/index.html) in einer WebView.
class DubkammerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DubkammerEditor (DubkammerProcessor&);
    ~DubkammerEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff7a1730)); }
private:
    void timerCallback() override;
    void event (const juce::var&);
    void sendAll();
    static juce::File userFile();
    DubkammerProcessor& proc;
    std::array<float, dub::NP> sent {};
    std::array<bool, dub::NP> grabbed {};
    bool ready = false; int version = 0;
    juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DubkammerEditor)
};
