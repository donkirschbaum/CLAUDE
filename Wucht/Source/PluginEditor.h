#pragma once
#include "PluginProcessor.h"

// Fläche, aus der die fertige WAV-Datei auf eine Spur der DAW gezogen wird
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

// Rechnet Kick, Bass und Summe im Hintergrund, sobald sich Klang, Pattern oder Länge ändern, damit das Ziehen sofort klappt
class ExportBar : public juce::Component, private juce::Timer
{
public:
    explicit ExportBar (WuchtProcessor&);
    ~ExportBar() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff14171b)); }
    void resized() override;
    void visibilityChanged() override;
private:
    void timerCallback() override;
    juce::File save (size_t);
    WuchtProcessor& proc;
    juce::ComboBox bars, mode; juce::TextButton show; std::array<DragTile, 3> tile;
    std::array<juce::File, 3> temp, saved; std::array<juce::String, 3> savedKey; juce::String seen, done, name; int still = 0;
    std::atomic<int> state { 0 };                         // 0 nichts, 1 rechnet, 2 fertig, 3 nichts zu exportieren
    juce::ThreadPool pool { 1 };
};

// Zeigt dieselbe Oberfläche wie die Web-Version (Web/index.html) in einer WebView.
class WuchtEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WuchtEditor (WuchtProcessor&);
    ~WuchtEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xffd9dfe2)); }
private:
    void timerCallback() override;
    void event (const juce::var&);
    void sendAll();
    static juce::File userFile();
    WuchtProcessor& proc;
    std::array<float, wucht::NP> sent {};
    std::array<bool, wucht::NP> grabbed {};
    bool ready = false; int version = 0;
    juce::WebBrowserComponent web;
    ExportBar bar;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WuchtEditor)
};
