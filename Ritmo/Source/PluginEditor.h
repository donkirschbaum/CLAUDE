// Ritmo – Editor: HTML-Oberfläche in einer WebView plus native Export-Leiste.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

// Fläche, aus der die gerenderte WAV-Datei in die DAW gezogen wird.
class DragTile : public juce::Component
{
public:
    std::function<juce::Array<juce::File>()> prepare;
    std::function<void()> clicked;
    juce::String text { "Groove in die DAW ziehen" };
    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    bool hover = false, dragging = false;
};

class ExportBar : public juce::Component
{
public:
    explicit ExportBar (RitmoProcessor&);
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    juce::Array<juce::File> prepareFiles();
    RitmoProcessor::ExportOptions options() const;

    RitmoProcessor& proc;
    juce::Label title, status;
    juce::ComboBox bars;
    juce::ToggleButton fill { "Fill am Ende" }, stems { "Einzelspuren" };
    juce::TextButton folder { "Im Finder zeigen" };
    DragTile drag;
    juce::String lastKey;
    juce::Array<juce::File> lastFiles;
};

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
    ExportBar exportBar;
    bool ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RitmoEditor)
};
