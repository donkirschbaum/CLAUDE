#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class KernschlagProcessor : public juce::AudioProcessor {
public:
  KernschlagProcessor();
  void prepareToPlay (double, int) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported (const BusesLayout&) const override;
  void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "KERNSCHLAG 8"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 4.0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram (int) override {}
  const juce::String getProgramName (int) override { return "Init"; }
  void changeProgramName (int, const juce::String&) override {}
  void getStateInformation (juce::MemoryBlock&) override;
  void setStateInformation (const void*, int) override;

  // Zugriff für die Oberfläche (Message-Thread)
  float getValue (int i) const { return params[(size_t) i]->convertFrom0to1 (params[(size_t) i]->getValue()); }
  void setValue (int i, float v);
  void setSample (int track, const void* int16Data, int numSamples, float rate, const juce::String& name);

  std::unique_ptr<ks::Engine> engine;
  juce::String sampleNames[ks::NTRK];
  juce::SpinLock sampleLock;
  std::atomic<bool> manualPlay { false }, initialised { false };
  std::atomic<int> stateVersion { 0 };
  std::atomic<float> hostBpm { 0.0f };

private:
  static BusesProperties buses();
  std::vector<juce::RangedAudioParameter*> params;
  std::vector<std::atomic<float>*> raw;
  std::unique_ptr<juce::AudioProcessorValueTreeState> apvts;
  bool wasPlaying = false;
};
