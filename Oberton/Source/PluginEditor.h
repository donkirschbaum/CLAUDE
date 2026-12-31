// Zeigt dieselbe Oberfläche wie die Browser-Version (Web/index.html) in einer WebView.
#pragma once
#include "PluginProcessor.h"
// Kleiner A-Knopf: ziehen legt die Spur als WAV in die DAW, Klick zeigt die Datei. Muss nativ sein, eine WebView kann keine Datei übergeben.
class DragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    DragTile (ObertonProcessor& p, int k) : proc (p), track (k) { setTooltip ("Track " + juce::String (k + 1) + ": drag the audio into your DAW, click to show the file"); setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTitle ("Audio track " + juce::String (k + 1)); }
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override { dragged = false; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void setReady (bool r) { if (r != ready) { ready = r; repaint(); } }
private:
    ObertonProcessor& proc; const int track; bool ready = false, over = false, dragged = false;
};

class ObertonEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ObertonEditor (ObertonProcessor&);
    ~ObertonEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0f3a3c)); }
private:
    void timerCallback() override;
    void event (const juce::var&);
    void sendAll (bool keep);
    static juce::File userFile();
    ObertonProcessor& proc; std::array<float, ob::NGP> gs {}; std::array<std::array<float, ob::NTP>, ob::NT> ts {}; bool ready = false; int version = 0; juce::AudioProcessorParameter* held = nullptr;
    juce::WebBrowserComponent web; juce::OwnedArray<DragTile> tiles; std::array<float, ob::NT> tx {}; float tw = 0; int tick = 0; juce::TooltipWindow tips { this, 500 };
    static constexpr int strip = 27; void placeTiles();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ObertonEditor)
};
