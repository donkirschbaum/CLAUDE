// Test der Plugin-Hülle: Ausgänge, Host-Tempo, MIDI, Zustand, Export
#include "../Source/PluginProcessor.h"
#include <cstdio>
using namespace wucht;
static int bad = 0; static void ok (bool c, const char* t) { std::printf ("%s  %s\n", c ? "ok    " : "FEHLER", t); if (! c) ++bad; }
struct Head : juce::AudioPlayHead { double ppq = 0, bpm = 100; bool on = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (on); return p; } };
static juce::AudioBuffer<float> run (WuchtProcessor& p, Head& h, double sec, juce::MidiBuffer midi = {})
{
    const int n = (int) (sec * 48000) / 480; juce::AudioBuffer<float> all (p.getTotalNumOutputChannels(), n * 480), b (p.getTotalNumOutputChannels(), 480);
    for (int i = 0; i < n; ++i) { p.processBlock (b, midi); midi.clear(); for (int c = 0; c < b.getNumChannels(); ++c) all.copyFrom (c, i * 480, b, c, 0, 480); if (h.on) h.ppq += 480 / 48000. * h.bpm / 60; } return all;
}
// "fenster": Oberfläche 25 s offen halten, Ton mitlaufen lassen und am Ende die Werte melden (zum Durchklicken)
struct Window : juce::Timer
{
    WuchtProcessor p; std::unique_ptr<juce::AudioProcessorEditor> e { p.createEditor() }; Head h; int n = 0;
    Window() { h.on = false; p.setPlayHead (&h); p.prepareToPlay (48000, 480); e->setTopLeftPosition (0, 0); e->addToDesktop (0); e->setVisible (true); startTimer (50); }
    void timerCallback() override { run (p, h, .05); if (++n == 200) p.param (pbcut)->setValueNotifyingHost (1); if (n < 500) return; std::printf ("Mute %g  Cutoff %g  Slot %g  Play %g  Info %s\n", p.value (pkmut), p.value (pbcut), p.value (pslot), p.meter[4].load(), p.uiInfo.toRawUTF8()); stopTimer(); p.setPlayHead (nullptr); e.reset(); juce::MessageManager::getInstance()->stopDispatchLoop(); }
};
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; if (argc > 1 && juce::String (argv[1]) == "fenster") { Window w; juce::MessageManager::getInstance()->runDispatchLoop(); return 0; }
    Head h; WuchtProcessor p; p.setPlayHead (&h);
    auto l = p.getBusesLayout(); for (auto& b : l.outputBuses) b = juce::AudioChannelSet::stereo(); ok (p.setBusesLayout (l) && p.getTotalNumOutputChannels() == 6, "Drei Stereo-Ausgänge: Mix, Kick, Bass");
    p.prepareToPlay (48000, 480); auto a = run (p, h, 3); ok (a.getMagnitude (0, 0, a.getNumSamples()) > .3f && a.getMagnitude (2, 0, a.getNumSamples()) > .3f && a.getMagnitude (4, 0, a.getNumSamples()) > .1f, "Läuft mit der DAW, Kick und Bass einzeln"); ok (std::abs (p.meter[6].load() - 100) < .01f && p.meter[15].load() > .5f, "Host an: Tempo der DAW");
    p.param (phost)->setValueNotifyingHost (0); run (p, h, .1); ok (std::abs (p.meter[6].load() - p.value (pbpm)) < .01f && p.meter[4].load() < .5f, "Host aus: eigenes Tempo, DAW-Start wird ignoriert"); p.playReq = 1; run (p, h, .2); ok (p.meter[4].load() > .5f, "Play im Plugin"); p.playReq = 0; run (p, h, 4);
    p.param (phost)->setValueNotifyingHost (1); h.on = false; run (p, h, 4); ok (run (p, h, .5).getMagnitude (0, 24000) < .01f, "Still, wenn die DAW steht");
    { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 24, .9f), 10); a = run (p, h, .5, m); ok (a.getMagnitude (2, 0, 24000) > .2f && a.getMagnitude (4, 0, 24000) < .01f, "MIDI C0 spielt die Kick"); run (p, h, 4); m.clear(); m.addEvent (juce::MidiMessage::noteOn (1, 48, .9f), 10); a = run (p, h, .5, m); ok (a.getMagnitude (4, 0, 24000) > .1f && a.getMagnitude (2, 0, 24000) < .01f, "MIDI C2 spielt den Bass"); }
    p.param (pkdec)->setValueNotifyingHost (.77f); const float one = 1; p.setPattern (5, OK_ + 127 * FIELDS, &one, 1); p.uiInfo = "{\"sN\":\"Test\"}"; juce::MemoryBlock d; p.getStateInformation (d); std::printf ("        Projektdaten %d KB\n", (int) d.getSize() / 1024);
    WuchtProcessor q; q.setStateInformation (d.getData(), (int) d.getSize()); bool same = q.getPatterns() == p.getPatterns(); for (int i = 0; i < NP; ++i) same = same && std::abs (q.value (i) - p.value (i)) < 1e-3f * (kParams[i].max - kParams[i].min); ok (same && q.uiInfo == p.uiInfo, "Projekt speichern und laden, alle 8 Slots");
    auto j = q.exportJob (0, true); std::array<juce::File, 3> f; for (auto& x : f) x = juce::File::createTempFile ("wav"); ok (WuchtProcessor::render (j, f, [] { return false; }), "Export gerechnet");
    juce::WavAudioFormat w; std::vector<std::unique_ptr<juce::AudioFormatReader>> r; for (auto& x : f) r.emplace_back (w.createReaderFor (x.createInputStream().release(), true)); const auto want = std::lround (j.bars * 240 / j.bpm * j.rate);
    juce::AudioBuffer<float> k (2, (int) r[1]->lengthInSamples), b (2, (int) r[2]->lengthInSamples); r[1]->read (&k, 0, k.getNumSamples(), 0, true, true); r[2]->read (&b, 0, b.getNumSamples(), 0, true, true); ok (r[0]->lengthInSamples == want && r[1]->lengthInSamples == want && k.getMagnitude (0, k.getNumSamples()) > .3f && b.getMagnitude (0, b.getNumSamples()) > .1f, "Kick, Bass und Mix als eigene WAV, exakte Länge"); r.clear(); for (auto& x : f) x.deleteFile();
    std::printf ("        %s\n", j.name.toRawUTF8()); std::unique_ptr<juce::AudioProcessorEditor> e (q.createEditor()); ok (e != nullptr && e->getWidth() == 1240, "Editor öffnet"); e.reset();
    std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
