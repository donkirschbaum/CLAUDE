#pragma once
#include "PluginProcessor.h"

// Fläche, aus der die fertige WAV-Datei auf eine Spur der DAW gezogen wird
class DragTile : public juce::Component
{
public:
    std::function<juce::File()> file; juce::String text; bool ready = false;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent&) override;
private:
    bool dragging = false;
};

// Rechnet im Hintergrund, sobald sich Klang, Sequenz oder Länge ändern, damit das Ziehen sofort klappt
class ExportBar : public juce::Component, private juce::Timer
{
public:
    explicit ExportBar (DubkammerProcessor&);
    ~ExportBar() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff2b0711)); }
    void resized() override;
    void visibilityChanged() override;
    std::function<void()> onClose;
private:
    void timerCallback() override;
    juce::File save();
    DubkammerProcessor& proc;
    juce::ComboBox bars, mode; juce::TextButton show, close; DragTile tile;
    juce::File temp, saved; juce::String seen, done, savedKey, name; int still = 0;
    std::atomic<int> state { 0 };                         // 0 nichts, 1 rechnet, 2 fertig, 3 nichts zu exportieren
    juce::ThreadPool pool { 1 };
};

// Zeigt dieselbe Oberfläche wie die Web-Version (Web/index.html) in einer WebView.
class DubkammerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DubkammerEditor (DubkammerProcessor&);
    ~DubkammerEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff7a1730)); }
private:
    void timerCallback() override;
    void event (const juce::var&);
    void sendAll();
    static juce::File userFile();
    DubkammerProcessor& proc;
    std::array<float, dub::NP> sent {};
    std::array<bool, dub::NP> grabbed {};
    bool ready = false; int version = 0, mapSeen = 0, stepSeen = 0;
    juce::WebBrowserComponent web;
    ExportBar bar;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DubkammerEditor)
};
