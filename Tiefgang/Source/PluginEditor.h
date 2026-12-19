#pragma once
#include "PluginProcessor.h"

// Fläche, aus der die fertige Datei auf eine Spur der DAW gezogen wird
class DragTile : public juce::Component
{
public:
    std::function<juce::File()> file; juce::String text; juce::Colour back, fore; bool ready = false;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent&) override;
private:
    bool dragging = false;
};

// MIDI und Audio des aktuellen Takes, im Hintergrund vorbereitet, damit das Ziehen sofort klappt
class ExportBar : public juce::Component, private juce::Timer
{
public:
    explicit ExportBar (TiefgangProcessor&);
    ~ExportBar() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    juce::File save (bool wav);
    TiefgangProcessor& proc; DragTile midi, wav; juce::TextButton show;
    juce::File temp; juce::String seen, done; TiefgangProcessor::Job ready; int still = 0; std::atomic<int> state { 0 };     // 0 nichts, 1 rechnet, 2 fertig, 3 Fehler
    std::map<juce::String, juce::File> saved; juce::ThreadPool pool { 1 };
};

// Zeigt dieselbe Oberfläche wie die Web-Version (Web/index.html) in einer WebView
class TiefgangEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TiefgangEditor (TiefgangProcessor&);
    ~TiefgangEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xfff3e2ab)); }
private:
    void timerCallback() override;
    void event (const juce::var&);
    void sendAll();
    TiefgangProcessor& proc; std::array<float, tiefgang::NP> sent {}; std::array<bool, tiefgang::NP> grabbed {}; bool ready = false; int version = 0;
    juce::WebBrowserComponent web; ExportBar bar;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TiefgangEditor)
};
