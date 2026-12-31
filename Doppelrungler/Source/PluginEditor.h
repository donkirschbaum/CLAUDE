#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

// Zeigt Web/index.html, dieselbe Oberflaeche wie im Browser
class DoppelrunglerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DoppelrunglerEditor (DoppelrunglerProcessor&);
    ~DoppelrunglerEditor() override;
    void resized() override;
    void event (const juce::var&);
    bool ready = false;

private:
    void timerCallback() override;
    void sendAll();
    void emit (juce::DynamicObject*);
    void grab (int i);
    void setCables (const juce::var&);
    static juce::File userFile();

    DoppelrunglerProcessor& proc;
    juce::WebBrowserComponent web;
    int version = -1, held = -1;
    std::array<float, dr::NumPar> sent {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DoppelrunglerEditor)
};
