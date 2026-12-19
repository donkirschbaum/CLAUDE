// Test der Plugin-Hülle: Host-Tempo, MIDI ein und aus, Zustand, Export
#include "../Source/PluginProcessor.h"
#include <cstdio>
using namespace tiefgang;
static int bad = 0; static void ok (bool c, const char* t) { std::printf ("%s  %s\n", c ? "ok    " : "FEHLER", t); if (! c) ++bad; }
struct Head : juce::AudioPlayHead { double ppq = 0, bpm = 100; bool on = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (on); return p; } };
struct Out { float peak = 0; int on = 0, off = 0, first = -1; };
static Out run (TiefgangProcessor& p, Head& h, double sec, juce::MidiBuffer midi = {})
{
    Out o; const int n = (int) (sec * 48000) / 480; juce::AudioBuffer<float> b (2, 480);
    for (int i = 0; i < n; ++i) { p.processBlock (b, midi); for (const auto m : midi) { if (m.getMessage().isNoteOn()) { if (o.first < 0) o.first = m.getMessage().getNoteNumber(); ++o.on; } else if (m.getMessage().isNoteOff()) ++o.off; } midi.clear(); o.peak = juce::jmax (o.peak, b.getMagnitude (0, 480)); if (h.on) h.ppq += 480 / 48000. * h.bpm / 60; } return o;
}
// "fenster": Oberfläche offen halten, zum Durchklicken und für Bildschirmfotos
struct Window : juce::Timer
{
    TiefgangProcessor p; std::unique_ptr<juce::AudioProcessorEditor> e { p.createEditor() }; Head h; int n = 0;
    Window() { p.setPlayHead (&h); p.prepareToPlay (48000, 480); e->setTopLeftPosition (0, 0); e->addToDesktop (0); e->setVisible (true); startTimer (50); }
    void timerCallback() override { run (p, h, .05); if (++n < 300) return; std::printf ("Take %g  Style %g  Info %s\n", p.value (p_take), p.value (p_style), p.uiInfo.toRawUTF8()); stopTimer(); p.setPlayHead (nullptr); e.reset(); juce::MessageManager::getInstance()->stopDispatchLoop(); }
};
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; if (argc > 1 && juce::String (argv[1]) == "fenster") { Window w; juce::MessageManager::getInstance()->runDispatchLoop(); return 0; }
    Head h; TiefgangProcessor p; p.setPlayHead (&h); p.prepareToPlay (48000, 480); auto o = run (p, h, 5); std::printf ("        Pegel %.2f, %d Noten an, %d aus\n", o.peak, o.on, o.off);
    ok (o.peak > .2f && o.on > 4 && std::abs (o.on - o.off) <= 1, "Läuft mit der DAW und gibt MIDI aus"); ok (std::abs (p.meter[4].load() - 100) < .01f, "Tempo der DAW");
    h.on = false; o = run (p, h, 4); ok (o.on == 0 && run (p, h, .5).peak < .01f, "Stop: still, keine Noten"); p.playReq = 1; ok (run (p, h, 4).on > 3, "Play im Plugin, während die DAW steht"); p.playReq = 0; run (p, h, 4);
    { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 40, .9f), 10); o = run (p, h, .5, m); ok (o.peak > .1f && o.first == 40, "Taste spielt den Bass"); m.clear(); m.addEvent (juce::MidiMessage::noteOff (1, 40), 10); o = run (p, h, 3, m); ok (o.off == 1 && run (p, h, .2).peak < .01f, "Loslassen beendet die Note"); }
    p.param (p_synth)->setValueNotifyingHost (0); p.playReq = 1; o = run (p, h, 4); ok (o.on > 3 && o.peak < .001f, "Synth aus: nur MIDI"); p.param (p_synth)->setValueNotifyingHost (1); p.playReq = 0; run (p, h, 1);
    auto t = p.getTakes()[6]; t[DEG] = 3; t[ON] = 1; p.setTake (6, t.data(), PATN); p.param (p_cut)->setValueNotifyingHost (.77f); p.uiInfo = "{\"sound\":3}"; juce::MemoryBlock d; p.getStateInformation (d); TiefgangProcessor q; q.setStateInformation (d.getData(), (int) d.getSize());
    bool same = q.getTakes() == p.getTakes() && q.uiInfo == p.uiInfo; for (int i = 0; i < NP; ++i) same = same && std::abs (q.value (i) - p.value (i)) < 1e-3f * (kParams[i].max - kParams[i].min); ok (same, "Projekt speichern und laden, alle 8 Takes");
    const auto j = q.job(); const auto f = juce::File::createTempFile ("wav"), g = juce::File::createTempFile ("mid"); ok (TiefgangProcessor::writeWav (j, f, [] { return false; }) && TiefgangProcessor::writeMidi (j, g), "Export geschrieben"); std::printf ("        %s\n", j.name.toRawUTF8());
    { juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> r (w.createReaderFor (f.createInputStream().release(), true)); ok (r != nullptr && r->lengthInSamples == std::lround ((16 << (int) j.p[p_bars]) / 4. * 60 / j.p[p_bpm] * j.rate), "WAV: exakte Länge"); }
    { juce::FileInputStream in (g); juce::MidiFile m; ok (m.readFrom (in) && m.getNumTracks() == 1 && m.getTrack (0)->getNumEvents() > 6, "MIDI-Datei lesbar"); } f.deleteFile(); g.deleteFile();
    std::unique_ptr<juce::AudioProcessorEditor> e (q.createEditor()); ok (e != nullptr && e->getWidth() == 1180, "Editor öffnet"); e.reset(); std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
