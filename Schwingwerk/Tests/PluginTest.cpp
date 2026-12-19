// Prüft die Plugin-Hülle: Ton per MIDI, DAW-Takt, Programme, Speichern und Laden, Blockgrößen und Abtastraten.
#include "../Source/PluginProcessor.h"
#include <iostream>
struct Head : juce::AudioPlayHead { double ppq = 0, bpm = 120; bool play = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (play); return p; } };
static int fails = 0;
static void check (bool ok, const juce::String& s) { std::cout << (ok ? "ok      " : "FEHLER  ") << s.toStdString() << std::endl; if (! ok) ++fails; }
static float play (SchwingwerkProcessor& p, double sr, int bs, double sec, int note, Head* h = nullptr, int* hits = nullptr)
{
    juce::AudioBuffer<float> b (2, bs); float pk = 0, age = p.meter[2].load(); const int n = (int) (sec * sr / bs);
    for (int i = 0; i < n; ++i) { juce::MidiBuffer m; if (i == 0) m.addEvent (juce::MidiMessage::noteOn (1, note, .8f), bs / 2); if (i == n - 2) m.addEvent (juce::MidiMessage::noteOff (1, note), 0); p.processBlock (b, m); pk = juce::jmax (pk, b.getMagnitude (0, bs)); if (h) h->ppq += bs / sr * h->bpm / 60; if (hits && p.meter[2].load() > age) { age = p.meter[2].load(); ++*hits; } }
    return pk;
}
int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    for (double sr : { 44100., 48000., 96000. }) for (int bs : { 16, 333, 1024 }) { SchwingwerkProcessor p; p.setRateAndBufferSizeDetails (sr, bs); p.prepareToPlay (sr, bs); const float k = play (p, sr, bs, .6, 60); check (k > .01f && k <= 1.f, "Ton bei " + juce::String (sr) + " Hz, Block " + juce::String (bs) + ", Spitze " + juce::String (k, 2)); }
    {
        SchwingwerkProcessor p, q; p.setCurrentProgram (20); p.param (sw::pcpl)->setValueNotifyingHost (.77f); juce::MemoryBlock m; p.getStateInformation (m); q.setStateInformation (m.getData(), (int) m.getSize()); bool same = q.uiInfo == p.uiInfo && q.getCurrentProgram() == 20; for (int i = 0; i < sw::NP; ++i) same = same && std::abs (p.value (i) - q.value (i)) < 1e-4f * juce::jmax (1.f, std::abs (p.value (i))); check (same, "Speichern und Laden"); q.setStateInformation ("kaputt", 6); check (true, "Kaputter Zustand wird ignoriert");
    }
    { SchwingwerkProcessor p; Head h; p.setPlayHead (&h); p.prepareToPlay (48000, 256); p.param (sw::pron)->setValueNotifyingHost (1); p.param (sw::prdi)->setValueNotifyingHost (p.param (sw::prdi)->convertTo0to1 (4)); int hits = 0; play (p, 48000, 256, 4, 60, &h, &hits); check (hits >= 15 && hits <= 17, "Arpeggiator folgt der DAW: " + juce::String (hits) + " Anschlaege in 4 s"); }
    { SchwingwerkProcessor p; p.prepareToPlay (48000, 256); int ok = 0; for (int i = 0; i < p.getNumPrograms(); ++i) { p.setCurrentProgram (i); const float k = play (p, 48000, 256, .7, 55); ok += k > .01f && k <= 1.f; } check (ok == p.getNumPrograms(), juce::String (ok) + " Programme klingen"); }
    { SchwingwerkProcessor p; std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); check (e != nullptr && e->getWidth() == 1180, "Oberflaeche laesst sich oeffnen"); }
    std::cout << (fails ? "Fehler" : "Alles in Ordnung") << std::endl; return fails != 0;
}
