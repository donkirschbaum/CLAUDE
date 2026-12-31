#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>
struct Tile : juce::Component // laesst sich als WAV-Datei in die DAW ziehen
{
    Tile (juce::String n, juce::StringArray f, bool h) : name (n), files (f), hot (h) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTitle ("Drag " + n + " to the DAW"); }
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { juce::File (files[0]).revealToUser(); } int width() const;
    juce::String name; juce::StringArray files; bool hot, busy = false;
};
struct SamEditor : juce::AudioProcessorEditor, private juce::Timer
{
    explicit SamEditor (SamProcessor&); ~SamEditor() override; void resized() override; void paint (juce::Graphics&) override; void showFiles (const juce::Array<juce::File>&); bool ready = false; int ticks = 0; juce::OwnedArray<Tile> tiles;
private:
    void timerCallback() override; void event (const juce::var&); void send (juce::DynamicObject*); void say (const juce::String&); static juce::File userFile(); void sendAll();
    SamProcessor& proc; juce::WebBrowserComponent web; juce::Array<int> watch, all; int version = 0; std::unique_ptr<juce::FileChooser> chooser; juce::String pending;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamEditor)
};
