#include "PluginProcessor.h"
#include <cstdio>
#define CHECK(c) do { if (!(c)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #c); return 1; } } while (0)
struct Head : juce::AudioPlayHead { double ppq = 0; juce::Optional<PositionInfo> getPosition() const override {
  PositionInfo i; i.setBpm (120.0); i.setPpqPosition (ppq); i.setIsPlaying (true); return i; } };
static float run (KernschlagProcessor& p, juce::MidiBuffer& midi, Head* h = nullptr) {
  juce::AudioBuffer<float> buf (p.getTotalNumOutputChannels(), 512); float pk = 0;
  for (int b = 0; b < 40; ++b) { p.processBlock (buf, midi); midi.clear(); pk = juce::jmax (pk, buf.getMagnitude (0, 512)); if (h) h->ppq += 512.0 / 48000.0 * 2.0; }
  return pk; }
int main() {
  juce::ScopedJuceInitialiser_GUI gui;
  KernschlagProcessor p; p.prepareToPlay (48000, 512);
  juce::MidiBuffer midi;
  midi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 17);
  CHECK (run (p, midi) > 0.05f);                                   // MIDI-Trigger
  p.prepareToPlay (48000, 512);
  p.engine->step (0, 0, 0)[ks::S_on] = 1;
  Head head; p.setPlayHead (&head);
  CHECK (run (p, midi, &head) > 0.05f);                            // Host-Transport
  p.setValue (ks::G_host, 0.0f); p.setValue (ks::G_bpm, 90.0f);    // Host aus: eigenes Tempo
  run (p, midi, &head);
  CHECK (std::abs (p.engine->P[ks::G_bpm] - 90.0f) < 0.01f);
  p.setValue (ks::G_host, 1.0f); run (p, midi, &head);
  CHECK (std::abs (p.engine->P[ks::G_bpm] - 120.0f) < 0.01f);
  p.setPlayHead (nullptr);
  p.setValue (ks::NG + ks::T_pitch, 0.77f);
  p.engine->steps[123] = 0.5f;
  const short pcm[4] = { 0, 16000, -16000, 0 }; p.setSample (5, pcm, 4, 44100.0f, "test.wav");
  juce::MemoryBlock state; p.getStateInformation (state);
  KernschlagProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
  CHECK (std::abs (q.getValue (ks::NG + ks::T_pitch) - 0.77f) < 1e-4f);
  CHECK (q.engine->steps[123] == 0.5f);
  CHECK (q.engine->slen[5] == 4 && q.sampleNames[5] == "test.wav");
  printf ("Plugin-Test OK\n"); return 0;
}
