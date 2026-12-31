#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

// Drag it onto a DAW track, or click it to save the file
class DragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    DragTile (const juce::String& t, bool m) : text (t), strong (m) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTitle (t); } std::function<juce::StringArray()> files; std::function<void()> click;
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override { dragging = false; } void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent& e) override { if (! dragging && e.mouseWasClicked() && click) click(); }
    static bool dark;
private:
    juce::String text; bool strong, dragging = false;
};
class ExportBar : public juce::Component
{
public:
    explicit ExportBar (R1000Processor&); void look (bool dark); void paint (juce::Graphics&) override; void resized() override; juce::Array<juce::File> make (const juce::Array<int>& tracks); juce::Array<int> stems() const; std::function<void (juce::String)> say; void sync() { len.setSelectedId (proc.opt.bars == 0 ? 99 : proc.opt.bars, juce::dontSendNotification); }
private:
    R1000Processor& proc; juce::OwnedArray<DragTile> tiles; juce::ComboBox len; juce::TextButton show; juce::Label hint; juce::File last; struct Cache { juce::uint64 key; juce::Array<int> tracks; juce::Array<juce::File> files; }; juce::Array<Cache> cache;
};
class R1000Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit R1000Editor (R1000Processor&); ~R1000Editor() override; void resized() override; void event (const juce::var&); bool ready = false; ExportBar& exportBar() { return bar; } juce::StringArray said;
private:
    void timerCallback() override; void sendAll(); void sendLib (const juce::String& put); void emit (juce::DynamicObject*); void say (const juce::String&); void grab (int i); static juce::File lookFile() { return Library::folder().getChildFile ("Look.txt"); }
    R1000Processor& proc; juce::WebBrowserComponent web; ExportBar bar; juce::TooltipWindow tips { this }; std::unique_ptr<juce::FileChooser> chooser; int version = -1, held = -1; std::array<float, r1::NumPar> sent {}; juce::ThreadPool pool { 1 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (R1000Editor)
};
