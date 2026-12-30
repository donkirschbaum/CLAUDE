#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

// Tile from which the finished file is dragged onto a DAW track
class DragTile : public juce::Component
{
public:
    std::function<juce::File()> file; juce::String text; juce::Colour back; bool ready = false;
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override { dragging = false; } void mouseDrag (const juce::MouseEvent&) override;
private:
    bool dragging = false;
};
class ExportBar : public juce::Component, private juce::Timer
{
public:
    explicit ExportBar (HundertwerkProcessor&); ~ExportBar() override; void paint (juce::Graphics&) override; void resized() override; juce::File save (bool wav); bool done() const { return state == 2; }
private:
    void timerCallback() override;
    HundertwerkProcessor& proc; DragTile midi, wav; juce::TextButton show; juce::File tmpWav, tmpMid; HundertwerkProcessor::Job seen, ready; int still = 0; std::atomic<int> state { 0 }; // 0 nothing, 1 rendering, 2 ready, 3 failed
    std::map<juce::String, juce::File> saved; juce::ThreadPool pool { 1 };
};
class HundertwerkEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HundertwerkEditor (HundertwerkProcessor&); ~HundertwerkEditor() override;
    void resized() override; void event (const juce::var&); bool ready = false;
private:
    void timerCallback() override; void sendAll(); void say (const juce::String&); static juce::File userFile();
    HundertwerkProcessor& proc; juce::WebBrowserComponent web; ExportBar bar; int version = -1, held[2] { -1, -1 }; std::array<float, hw::NumSlots> sent {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HundertwerkEditor)
};
