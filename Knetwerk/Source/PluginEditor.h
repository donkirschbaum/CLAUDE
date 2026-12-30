#pragma once
#include "PluginProcessor.h"
// Shows the same page as the browser version (Web/index.html)
class KnetEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KnetEditor (KnetProcessor&);
    ~KnetEditor() override;
    void resized() override { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); }
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1d4d45)); }
    bool drawn = false;                                     // the page asked for its waveforms, so it is up (for the test)
private:
    void timerCallback() override;
    void event (const juce::var&);
    void reply (const std::string&, const char* key = "r");
    void sendUser(); void sendHost() { reply (proc.hostSync ? "1" : "0", "h"); }
    static juce::File folder();
    KnetProcessor& proc; std::array<int, (size_t) kw::kParams> grab {}; bool ready = false; int loads = 0; juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnetEditor)
};
