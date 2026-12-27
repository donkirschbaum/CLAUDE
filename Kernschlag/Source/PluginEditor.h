#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class KernschlagEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit KernschlagEditor (KernschlagProcessor&);
  void resized() override;
  void fromUI (const juce::var&);   // öffentlich für den Test
private:
  void timerCallback() override;
  void sendState();
  KernschlagProcessor& proc;
  std::unique_ptr<juce::WebBrowserComponent> web;
  float shown[ks::NP] {};
  int version = -1;
  bool uiReady = false;
};
