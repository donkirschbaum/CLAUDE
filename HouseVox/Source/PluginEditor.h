#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

// Natives Ziehfeld: schreibt den Loop als WAV und uebergibt die Datei an die DAW.
class DragTile : public juce::Component
{
public:
    explicit DragTile (HouseVoxProcessor& p) : processor (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent&) override;
private:
    HouseVoxProcessor& processor;
    bool dragging = false;
};

class HouseVoxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HouseVoxEditor (HouseVoxProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff15181f)); }
private:
    void timerCallback() override;
    juce::WebBrowserComponent::Options options();

    HouseVoxProcessor& processor;
    DragTile dragTile;
    juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HouseVoxEditor)
};
