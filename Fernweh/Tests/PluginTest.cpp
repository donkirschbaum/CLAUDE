// Test der Plugin-Huelle: MIDI, Parameter, Oberflaechen-Nachrichten, Tape, Projektzustand
#include "../Source/PluginEditor.h"
#include <cstdio>
using namespace fw; static int bad = 0; static void ok (bool c, const char* t, double v = 0) { std::printf ("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (! c) ++bad; }
static float run (FernwehProcessor& p, double sec, juce::MidiBuffer m = {}) { juce::AudioBuffer<float> b (2, 480); float pk = 0; for (int i = 0; i < (int) (sec * 100); ++i) { b.clear(); p.processBlock (b, m); m.clear(); pk = std::max (pk, b.getMagnitude (0, 480)); } return pk; }
static juce::var js (const char* s) { return juce::JSON::parse (s); }
// "fenster": Oberflaeche offen halten, Ton mitlaufen lassen und Werte melden (zum Durchklicken)
struct Window : juce::Timer { FernwehProcessor p; std::unique_ptr<juce::AudioProcessorEditor> e; int n = 0; float pk = 0; Window() { p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480); e.reset (p.createEditor()); e->setTopLeftPosition (0, 0); e->addToDesktop (0); e->setVisible (true); startTimer (50); }
    void timerCallback() override { pk = std::max (pk, run (p, .05)); if (++n == 160) { p.param (CUT)->setValueNotifyingHost (1); p.param (ENG)->setValueNotifyingHost (.5f); } if (n < 300) return; std::printf ("Peak %g  Mute1 %g  Seq %g  Info %s\n", pk, p.value (U1), p.value (SEQ), p.uiInfo.toRawUTF8()); stopTimer(); e.reset(); juce::MessageManager::getInstance()->stopDispatchLoop(); } };
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; if (argc > 1 && juce::String (argv[1]) == "fenster") { Window w; juce::MessageManager::getInstance()->runDispatchLoop(); return 0; }
    FernwehProcessor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480);
    juce::MidiBuffer on, off; on.addEvent (juce::MidiMessage::noteOn (1, 60, .8f), 100); off.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
    const float a = run (p, .5, on); ok (a > .02f, "MIDI-Note klingt", a); run (p, 9, off); ok (run (p, .2) < .001f, "klingt aus");
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* fe = dynamic_cast<FernwehEditor*> (e.get()); ok (fe && e->getWidth() == 1240, "Fenster oeffnet"); if (! fe) return 1;
    fe->event (js (R"({"t":"set","i":0,"v":5})")); ok (p.value (ENG) == 5, "Engine ueber die Oberflaeche", p.value (ENG));
    fe->event (js (R"({"t":"pat","i":2,"d":[4294967295,665124864]})")); ok (p.getPattern (2).size() == 2 && p.getPattern (2)[0] == 0xffffffffu, "Pattern ueber die Oberflaeche");
    fe->event (js (R"({"t":"set","i":40,"v":2})")); fe->event (js (R"({"t":"ctl","run":1,"rec":0,"sel":2,"chain":5})")); run (p, .1); ok (p.engine.run && p.engine.curStep >= 0, "Play startet das Grid", p.engine.curStep); fe->event (js (R"({"t":"ctl","run":0,"rec":0,"sel":2,"chain":5})")); fe->event (js (R"({"t":"set","i":40,"v":0})")); run (p, 1);
    fe->event (js (R"({"t":"tape","play":1,"rec":1,"arm":2})")); fe->event (js (R"({"t":"note","n":57,"v":0.9})")); run (p, 1); fe->event (js (R"({"t":"note","n":57,"v":0})")); run (p, 7.2); fe->event (js (R"({"t":"tape","play":1,"rec":0,"arm":2})")); run (p, 6); const float tp = run (p, 8); ok (tp > .01f, "Tape spielt ab", tp);
    { std::vector<float> d (22050); for (size_t i = 0; i < d.size(); ++i) d[i] = std::sin ((float) i * .1f) * .5f; p.setSample (d, 44100, "probe.wav"); } p.uiInfo = "{\"n\":\"Probe\"}";
    juce::MemoryBlock m; p.getStateInformation (m); FernwehProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); q.setRateAndBufferSizeDetails (44100, 480); q.prepareToPlay (44100, 480); bool same = q.getPattern (2) == p.getPattern (2) && q.engine.want == 2 && q.engine.chain == 5 && q.uiInfo == p.uiInfo; for (int i = 0; i < NP; ++i) same = same && std::abs (q.value (i) - p.value (i)) < 1e-3f; ok (same, "Projekt speichern und laden, KB", (double) m.getSize() / 1024);
    ok (q.engine.sample->name == "probe.wav" && q.engine.sample->d.size() == 22050, "Sample im Projekt"); q.tape (true, false, 2); const float tq = run (q, 8); ok (std::abs (tq - tp) < .3f * tp, "Tape im Projekt, andere Abtastrate", tq);
    auto f = juce::File::createTempFile ("wav"); ok (p.exportTape (f) && f.getSize() > 100000, "WAV-Export", (double) f.getSize()); f.deleteFile(); e.reset(); std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
