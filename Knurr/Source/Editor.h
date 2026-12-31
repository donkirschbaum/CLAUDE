#pragma once
#include "Processor.h"
#include <juce_gui_extra/juce_gui_extra.h>

// A tile that hands a freshly written file to the DAW when dragged
struct DragTile : juce::Component
{
    std::function<juce::File()> make; juce::String text; bool dragging = false;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent&) override;
};
class KnurrEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KnurrEditor (KnurrProcessor&);
    ~KnurrEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void event (const juce::var&);
    juce::File exportFile (bool midi);
    bool ready = false;
private:
    void timerCallback() override; void sendAll(); void emit (juce::DynamicObject*); void grab (int); static juce::File userFile();
    KnurrProcessor& proc; juce::WebBrowserComponent web; DragTile wav, mid; juce::ComboBox len; juce::TextButton show;
    int version = -1, held = -1; float sent[knurr::NP] {}; bool sentHost = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnurrEditor)
};
