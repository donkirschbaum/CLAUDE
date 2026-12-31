// Test der Plugin-Huelle: MIDI, Automation, Oberflaechen-Nachrichten, DAW-Start, Projektzustand
#include "../Source/PluginEditor.h"
#include <cstdio>
using namespace es; static int bad = 0; static void ok (bool c, const char* t, double v = 0) { std::printf ("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (! c) ++bad; }
struct Head : juce::AudioPlayHead { double ppq = 0; bool on = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (120.); i.setIsPlaying (on); i.setPpqPosition (ppq); return i; } };
static float run (EigensinnProcessor& p, double sec, juce::MidiBuffer m = {}, Head* h = nullptr) { juce::AudioBuffer<float> b (2, 480); float pk = 0; for (int i = 0; i < (int) (sec * 100); ++i) { p.processBlock (b, m); m.clear(); pk = std::max (pk, b.getMagnitude (0, 480)); if (h && h->on) h->ppq += .02; } return pk; }
static juce::var js (const juce::String& s) { return juce::JSON::parse (s); }
int main (int argc, char**)
{
    juce::ScopedJuceInitialiser_GUI gui; std::setvbuf (stdout, nullptr, _IONBF, 0); EigensinnProcessor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480); Head h; p.setPlayHead (&h);
    ok (run (p, .5) < 1e-4f, "Still ohne Noten"); juce::MidiBuffer on; on.addEvent (juce::MidiMessage::noteOn (1, 60, .9f), 100); ok (run (p, .3, on) > .05f, "MIDI-Note klingt"); juce::MidiBuffer off; off.addEvent (juce::MidiMessage::noteOff (1, 60), 0); run (p, 6, off);
    h.on = true; run (p, 1, {}, &h); ok (! p.playing(), "DAW-Start allein spielt keine Sequenz"); h.on = false; run (p, .1); p.setValue (follow, 1); h.ppq = 8; h.on = true; ok (run (p, 2, {}, &h) > .05f && p.playing(), "DAW-Start spielt die Sequenz, wenn gewaehlt"); ok (std::abs (p.engine->cp - (float) (h.ppq * 2 - std::floor (h.ppq * 2))) < .1f || p.engine->cp > .9f, "Cycler folgt der DAW", p.engine->cp); h.on = false; run (p, .1); ok (! p.playing(), "DAW-Stopp");
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* w = dynamic_cast<EigensinnEditor*> (e.get()); ok (w != nullptr, "Fenster oeffnet"); if (! w) return 1;
    if (argc > 1) { e->addToDesktop (0); e->setVisible (true); for (int i = 0; i < 300 && ! w->ready; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (50); juce::MessageManager::getInstance()->runDispatchLoopUntil (2000); ok (w->ready, "WebView meldet sich"); ok (p.uiInfo.contains ("name"), "Oberflaeche laedt das erste Preset"); }
    w->event (js (R"({"t":"set","i":12,"v":0.7})")); run (p, .02); ok (std::abs (p.engine->p[timbre] - .7f) < 1e-4f, "Regler erreicht den Klangkern"); w->event (js (R"({"t":"run","v":1})")); run (p, 1); ok (p.playing(), "Play in der Oberflaeche");
    p.par[(size_t) eTime]->setValueNotifyingHost (.5f); run (p, .02); ok (std::abs (p.engine->p[eTime] - toVal (table[eTime], .5f)) < 1e-3f, "Automation, logarithmisch", p.engine->p[eTime]);
    { juce::Array<juce::var> a; for (int i = 0; i < NumPar; ++i) a.add (i < matrix ? table[i].hi : -.25f); auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("t", "all"); o->setProperty ("v", a); w->event (v); run (p, .02); bool same = true; for (int i = 0; i < NumPar; ++i) if (i != bpm) same &= std::abs (p.engine->p[i] - (i < matrix ? table[i].hi : -.25f)) < 1e-3f * std::max (1.f, table[std::min (i, matrix - 1)].hi); ok (same, "Ganzes Preset kommt vollstaendig an"); }
    p.uiInfo = "{\"name\":\"x\"}"; juce::MemoryBlock m; p.getStateInformation (m); EigensinnProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); float d = 0; for (int i = 0; i < NumPar; ++i) d = std::max (d, std::abs (p.value (i) - q.value (i))); ok (d < 1e-3f && q.uiInfo == p.uiInfo, "Projekt speichern und laden", d); q.setStateInformation ("kaputt", 6); ok (q.uiInfo == p.uiInfo, "Kaputte Projektdaten werden ignoriert");
    e.reset(); std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
