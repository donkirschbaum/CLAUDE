// Shruthi XT editor: hosts the HTML panel in a WebView. GPL v3.0.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

// Area from which the rendered WAV file is dragged into the DAW.
class DragTile : public juce::Component
{
public:
    std::function<juce::Array<juce::File>()> prepare;
    std::function<void()> clicked;
    juce::String text { "Jam in Ableton ziehen" };
    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    bool hover = false, dragging = false;
};

// Fixed bar at the bottom, shown while JAM is on.
class ExportBar : public juce::Component
{
public:
    explicit ExportBar (ShruthiProcessor&);
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    juce::Array<juce::File> prepareFiles();
    ShruthiProcessor& proc;
    juce::Label title, status;
    juce::ComboBox bars, sixteenths;
    int lengthInSixteenths() const;
    juce::TextButton folder { "Im Finder zeigen" };
    DragTile drag;
    juce::String lastKey;
    juce::Array<juce::File> lastFiles;
};

class ShruthiEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ShruthiEditor (ShruthiProcessor&);
    ~ShruthiEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0c0c0d)); }

private:
    void timerCallback() override;
    void onUIEvent (const juce::var& m);
    void emit (const juce::var& m);
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    ShruthiProcessor& proc;
    std::unique_ptr<juce::WebBrowserComponent> web;
    std::unique_ptr<juce::FileChooser> chooser;
    ExportBar exportBar;
    int lastParams[shruthi::kNumParams] {};
    int lastMtx[36] {};
    int lastStep = -2, lastVersion = -1, lastMapVersion = -1; bool lastJam = false, ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShruthiEditor)
};
