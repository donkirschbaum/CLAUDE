#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>
struct Tile : juce::Component // laesst sich als WAV-Datei in die DAW ziehen
{
    Tile (juce::String n, bool h) : name (n), hot (h) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTitle ("Drag " + n + " to the DAW"); }
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; int width() const;
    juce::String name; juce::File file; bool hot, busy = false, picked = false, ready = false;
};
struct SamEditor : juce::AudioProcessorEditor, private juce::Timer
{
    explicit SamEditor (SamProcessor&); ~SamEditor() override; void resized() override; void paint (juce::Graphics&) override; void showNames (const juce::StringArray&); void showFiles (const juce::Array<juce::File>&); void stale(); void say (const juce::String&); bool light = false, ready = false; int ticks = 0; juce::OwnedArray<Tile> tiles;
private:
    void timerCallback() override; void event (const juce::var&); void send (juce::DynamicObject*); static juce::File userFile (const char* name = "My racks.json"); void sendAll();
    SamProcessor& proc; juce::WebBrowserComponent web; juce::Array<int> watch, all; int version = 0; std::unique_ptr<juce::FileChooser> chooser; juce::String pending;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamEditor)
};
