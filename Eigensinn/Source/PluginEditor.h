#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

// Flaeche, aus der die fertige Audiodatei auf eine DAW-Spur gezogen wird
class DragTile : public juce::Component
{
public:
    std::function<juce::File()> file; juce::String text; bool ready = false;
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override { dragging = false; } void mouseDrag (const juce::MouseEvent&) override;
private:
    bool dragging = false;
};
class ExportBar : public juce::Component, private juce::Timer
{
public:
    explicit ExportBar (EigensinnProcessor&); ~ExportBar() override; void paint (juce::Graphics&) override; void resized() override; juce::File save(); bool done() const { return state == 2; }
private:
    void timerCallback() override;
    EigensinnProcessor& proc; DragTile wav; juce::ComboBox len; juce::TextButton show; juce::File tmp; EigensinnProcessor::Job seen, ready, savedJob; juce::File savedFile; int still = 0; std::atomic<int> state { 0 }; // 0 nichts, 1 rechnet, 2 fertig, 3 Fehler
    juce::ThreadPool pool { 1 };
};
class EigensinnEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EigensinnEditor (EigensinnProcessor&); ~EigensinnEditor() override;
    void resized() override; void event (const juce::var&); bool ready = false; ExportBar& exportBar() { return bar; }
private:
    void timerCallback() override; void sendAll(); void emit (juce::DynamicObject*); void grab (int i); static juce::File userFile();
    EigensinnProcessor& proc; juce::WebBrowserComponent web; ExportBar bar; int version = -1, held = -1; std::array<float, es::NumPar> sent {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EigensinnEditor)
};
