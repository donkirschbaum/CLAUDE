#pragma once
#include "PluginProcessor.h"

// Kachel, aus der eine fertige WAV-Datei auf eine Spur der DAW gezogen wird
class DragTile : public juce::Component
{
public:
    std::function<juce::File()> file; juce::String text; bool ready = false, main = false;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent&) override;
private:
    bool dragging = false;
};

class ExportBar : public juce::Component, private juce::Timer
{
public:
    explicit ExportBar (KreuzProcessor&);
    ~ExportBar() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0e181f)); }
    void resized() override;
    void visibilityChanged() override { if (isVisible()) startTimerHz (4); else stopTimer(); }
private:
    void timerCallback() override;
    juce::File save (size_t);
    KreuzProcessor& proc; juce::ComboBox bars; juce::TextButton show; std::array<DragTile, 9> tile;
    std::array<juce::File, 9> temp, saved; std::array<juce::String, 9> savedKey; std::array<bool, 9> used {}; juce::String seen, done, name; double bpm = 120; int still = 0;
    std::atomic<int> state { 0 }; juce::ThreadPool pool { 1 };
};

// Zeigt dieselbe Oberflaeche wie die Browser-Version (Web/index.html)
class KreuzEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KreuzEditor (KreuzProcessor&);
    ~KreuzEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff14212a)); }
    bool drawn = false;                                    // Seite hat ein Projekt erhalten und gezeichnet (fuer den Test)
private:
    void timerCallback() override;
    void event (const juce::var&);
    void setHost (int, float);
    void reply (const std::string&, const char* key = "r");
    void sendUser();
    static juce::File folder();
    KreuzProcessor& proc; std::array<int, KreuzProcessor::kHost> grab {}; bool ready = false; int loads = 0;
    juce::WebBrowserComponent web; ExportBar bar;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KreuzEditor)
};
