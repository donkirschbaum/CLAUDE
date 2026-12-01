// Ritmo – Editor: zeigt die HTML-Oberfläche in einer WebView.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class RitmoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RitmoEditor (RitmoProcessor&);
    ~RitmoEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff07090d)); }

private:
    void timerCallback() override;
    void emit (const juce::var& m);
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    RitmoProcessor& proc;
    std::unique_ptr<juce::WebBrowserComponent> web;
    bool ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RitmoEditor)
};
