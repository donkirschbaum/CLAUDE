// Oberfläche: dieselbe Seite wie die Web-Version, in einem WebView
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class GlutEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GlutEditor (GlutProcessor&);
    ~GlutEditor() override;
    void resized() override;
private:
    void event (const juce::var&);
    void sendAll();
    void timerCallback() override;
    GlutProcessor& proc;
    juce::WebBrowserComponent web;
    std::array<float, glut::NP> sent {};
    std::array<bool, glut::NP> grabbed {};
    int version = 0; bool ready = false;
};
