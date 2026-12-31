#pragma once
#include "PluginProcessor.h"

// Zeigt dieselbe Oberflaeche wie die Browser-Version (Web/index.html)
class StreugutEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StreugutEditor (StreugutProcessor&);
    ~StreugutEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xffd3dce0)); }
    void script (const juce::String& s) { web.evaluateJavascript (s, {}); }
    bool ready = false;                                    // Seite hat sich gemeldet

private:
    void timerCallback() override;
    void event (const juce::var&);
    void sendState();
    void sendList();
    static juce::File folder();
    static juce::File presetFile (const juce::String& name) { return folder().getChildFile (juce::File::createLegalFileName (name) + ".json"); }
    std::optional<juce::WebBrowserComponent::Resource> resource (const juce::String& path);
    StreugutProcessor& proc; std::array<float, sg::kNumParams> shown {}; std::array<bool, sg::kNumParams> held {}; int loads = 0;
    juce::MemoryOutputStream upload; double uploadRate = 44100; juce::String uploadName;
    juce::WebBrowserComponent web;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StreugutEditor)
};
