// Test der Plugin-Huelle: Ton, MIDI, Automation, Oberflaechen-Nachrichten, DAW-Takt, Projektzustand
#include "../Source/PluginEditor.h"
#include <cstdio>
using namespace dr;
static int bad = 0;
static void ok (bool c, const char* t, double v = 0) { std::printf ("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (! c) ++bad; }
struct Head : juce::AudioPlayHead { double ppq = 0; bool on = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (150.); i.setIsPlaying (on); i.setPpqPosition (ppq); return i; } };
static float run (DoppelrunglerProcessor& p, double sec, juce::MidiBuffer m = {}, Head* h = nullptr)
{
    juce::AudioBuffer<float> b (2, 480); float pk = 0;
    for (int i = 0; i < (int) (sec * 100); ++i) { p.processBlock (b, m); m.clear(); pk = std::max (pk, b.getMagnitude (0, 480)); if (h && h->on) h->ppq += .025; }
    return pk;
}
static juce::var js (const juce::String& s) { return juce::JSON::parse (s); }
int main (int argc, char**)
{
    juce::ScopedJuceInitialiser_GUI gui; std::setvbuf (stdout, nullptr, _IONBF, 0);
    DoppelrunglerProcessor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480); Head h; p.setPlayHead (&h);
    ok (run (p, .5) > .05f, "Klingt sofort"); p.setValue (POWER, 0); run (p, .5); ok (run (p, .1) < 1e-4f, "Power aus ist still"); p.setValue (POWER, 2); ok (run (p, .3) < 1e-4f, "With DAW: still bei Stopp");
    h.on = true; run (p, .3, {}, &h); ok (run (p, .3, {}, &h) > .05f, "With DAW: klingt bei Start"); ok (std::abs (p.engine.p[TEMPO] - 150) < .01f, "Clock folgt dem DAW-Tempo", p.engine.p[TEMPO]); h.on = false; run (p, .05); ok (std::abs (p.engine.p[TEMPO] - 120) < .01f, "Danach gilt wieder der Regler", p.engine.p[TEMPO]); p.setValue (POWER, 1);
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* w = dynamic_cast<DoppelrunglerEditor*> (e.get()); ok (w != nullptr, "Fenster oeffnet"); if (! w) return 1;
    if (argc > 1) { e->addToDesktop (0); e->setVisible (true); for (int i = 0; i < 300 && ! w->ready; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (50); juce::MessageManager::getInstance()->runDispatchLoopUntil (1500); ok (w->ready, "WebView meldet sich"); }
    w->event (js (R"({"t":"set","i":10,"v":0.33})")); run (p, .02); ok (std::abs (p.engine.p[CUT] - .33f) < 1e-4f, "Regler erreicht den Klangkern");
    { juce::StringArray c; for (int i = 0; i < NumIn; ++i) c.add (i == VCA ? juce::String (1u << GATE) : "0"); w->event (js ("{\"t\":\"patch\",\"c\":[" + c.joinIntoString (",") + "]}")); run (p, .3); ok (p.engine.cable[VCA] == (1u << GATE), "Kabelmaske stimmt"); }
    juce::MidiBuffer on; on.addEvent (juce::MidiMessage::noteOn (1, 60, .9f), 100); run (p, .1, on); ok (p.engine.u[0].vca > .99f, "MIDI-Note oeffnet den VCA", p.engine.u[0].vca); juce::MidiBuffer off; off.addEvent (juce::MidiMessage::noteOff (1, 60), 0); run (p, .3, off); ok (p.engine.u[0].vca < .01f, "Note aus schliesst ihn", p.engine.u[0].vca);
    p.par[CUT]->setValueNotifyingHost (.8f); run (p, .02); ok (std::abs (p.engine.p[CUT] - .8f) < 1e-3f, "Automation", p.engine.p[CUT]);
    p.patchName = "x"; juce::MemoryBlock m; p.getStateInformation (m); DoppelrunglerProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); float d = 0; for (int i = 0; i < NumPar; ++i) d = std::max (d, std::abs (p.value (i) - q.value (i))); bool same = true; for (int i = 0; i < NumIn; ++i) same &= p.engine.cable[i] == q.engine.cable[i];
    ok (d < 1e-3f && same && q.patchName == "x", "Projekt speichern und laden, samt Kabeln", d); q.setStateInformation ("kaputt", 6); ok (q.patchName == "x", "Kaputte Projektdaten werden ignoriert");
    e.reset(); std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
