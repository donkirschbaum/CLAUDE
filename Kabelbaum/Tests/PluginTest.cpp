// Test der Plugin-Huelle: Host-Sync, MIDI, Automation, Oberflaechen-Nachrichten, Projektzustand, Export
#include "../Source/PluginEditor.h"
#include <cstdio>
using namespace kb; static int bad = 0; static void ok (bool c, const char* t, double v = 0) { std::printf ("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (! c) ++bad; }
struct Head : juce::AudioPlayHead { double ppq = 0; bool on = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (120.); i.setIsPlaying (on); i.setPpqPosition (ppq); return i; } };
static float run (KabelbaumProcessor& p, double sec, juce::MidiBuffer m = {}, Head* h = nullptr) { juce::AudioBuffer<float> b (2, 480); float pk = 0; for (int i = 0; i < (int) (sec * 100); ++i) { p.processBlock (b, m); m.clear(); pk = std::max (pk, b.getMagnitude (0, 480)); if (h && h->on) h->ppq += .02; } return pk; }
static juce::var js (const juce::String& s) { return juce::JSON::parse (s); }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; std::setvbuf (stdout, nullptr, _IONBF, 0); KabelbaumProcessor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480);
    Head h; p.setPlayHead (&h); run (p, 1); h.on = true; ok (run (p, 4, {}, &h) > .3f && p.running(), "DAW-Start spielt das Startrack"); ok (std::abs (p.engine->c.beat - h.ppq) < .001, "Position folgt der DAW", p.engine->c.beat - h.ppq); h.ppq = 64; run (p, 1, {}, &h); ok (std::abs (p.engine->c.beat - h.ppq) < .001, "Sprung in der DAW"); h.on = false; run (p, .1, {}, &h); ok (! p.running(), "DAW-Stopp");
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ke = dynamic_cast<KabelbaumEditor*> (e.get()); ok (ke != nullptr, "Fenster oeffnet"); if (! ke) return 1;
    if (argc > 1) { e->addToDesktop (0); e->setVisible (true); for (int i = 0; i < 300 && ! ke->ready; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (50); juce::MessageManager::getInstance()->runDispatchLoopUntil (1500); ok (ke->ready, "WebView meldet sich"); if (juce::String (argv[1]) == "halten") for (int i = 0; i < 500; ++i) { run (p, .03); juce::MessageManager::getInstance()->runDispatchLoopUntil (30); } }
    ke->event (js (R"({"t":"run","v":1})")); ok (run (p, 3) > .3f && p.running(), "Start in der Oberflaeche");
    const auto a = p.engine->assign[0]; ok (a.mid >= 0, "Regler 1 ist belegt"); p.slots[0]->setValueNotifyingHost (.25f); run (p, .05); ok (std::abs (p.engine->get (a.mid, a.pid) - a.at (.25f)) < 1e-4f, "Automation bewegt den Regler im Rack");
    ke->event (js ("{\"t\":\"set\",\"m\":" + juce::String (a.mid) + ",\"p\":" + juce::String (a.pid) + ",\"v\":0.9}")); ok (std::abs (p.slots[0]->get() - a.norm (.9f)) < 1e-4f, "Rack bewegt den DAW-Regler", p.slots[0]->get());
    bool lg = false; for (auto& x : p.engine->assign) if (x.mid >= 0 && x.lg) { lg = true; ok (std::abs (x.norm (x.at (.4f)) - .4f) < 1e-3f, "Logarithmischer Regler", x.at (.4f)); } ok (lg, "Filterfrequenz ist logarithmisch");
    juce::MidiBuffer on; on.addEvent (juce::MidiMessage::noteOn (1, 67, .8f), 100); run (p, .05, on); ok (p.engine->c.keyGate && std::abs (p.engine->c.keyTon - 7.f / 120.f) < 1e-5f, "MIDI-Note erreicht das Tastfeld");
    juce::MemoryBlock m; p.getStateInformation (m); KabelbaumProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); ok (q.patch() == p.patch() && q.uiInfo == p.uiInfo && std::abs (q.slots[0]->get() - p.slots[0]->get()) < 1e-4f, "Projekt speichern und laden, KB", (double) m.getSize() / 1024); run (q, .2); ok (q.patch() == p.patch(), "Projekt bleibt nach dem Laden unveraendert");
    { KabelbaumProcessor x; const auto s = x.patch(); x.setStateInformation ("kaputt", 6); juce::ValueTree t ("KABELBAUM"); juce::MemoryOutputStream o; t.writeToStream (o); x.setStateInformation (o.getData(), (int) o.getDataSize()); ok (x.patch() == s, "Leere und kaputte Projektdaten"); }
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("kabelbaum-test.wav"); ok (KabelbaumProcessor::exportWav (p.patch(), 120, f) && f.getSize() > 4000000, "WAV-Export, MB", (double) f.getSize() / 1e6); f.deleteFile();
    e.reset(); std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
