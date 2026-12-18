// Prüft die Plugin-Hülle: Ton per MIDI, DAW-Takt, Speichern und Laden, verschiedene Blockgrößen und Abtastraten.
#include "../Source/PluginProcessor.h"
#include <iostream>
struct Head : juce::AudioPlayHead { double ppq = 0, bpm = 120; bool play = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (play); return p; } };
static int fails = 0;
static void check (bool ok, const juce::String& s) { std::cout << (ok ? "ok      " : "FEHLER  ") << s.toStdString() << std::endl; if (! ok) ++fails; }
static void check (bool ok, const char* s) { check (ok, juce::String::fromUTF8 (s)); }
static int idx (const char* id) { for (int i = 0; i < dub::NP; ++i) if (juce::String (dub::kParams[i].id) == id) return i; return 0; }
// "fenster": öffnet die Oberfläche, setzt nach 5 s den Dub-Filter von außen und meldet nach 14 s die Werte (zum Durchklicken)
struct Window : juce::Timer
{
    DubkammerProcessor p; std::unique_ptr<juce::AudioProcessorEditor> e { p.createEditor() }; int n = 0;
    Window() { e->setTopLeftPosition (0, 0); e->addToDesktop (juce::ComponentPeer::windowAppearsOnTaskbar); e->setVisible (true); startTimer (1000); }
    void timerCallback() override
    {
        if (++n == 5) p.param (idx ("hpf"))->setValueNotifyingHost (p.param (idx ("hpf"))->convertTo0to1 (900)); if (n < 14) return;
        float s[dub::MAXSTEP][dub::STEPF]; p.getSteps (s); std::cout << "son " << p.value (idx ("son")) << " hpf " << p.value (idx ("hpf")) << " cut " << p.value (idx ("cut")) << " Schritt1 " << s[0][0] << " Info " << p.uiInfo.toStdString() << std::endl; stopTimer(); e.reset(); juce::MessageManager::getInstance()->stopDispatchLoop();
    }
};
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String (argv[1]) == "fenster") { Window w; juce::MessageManager::getInstance()->runDispatchLoop(); return 0; }
    for (double sr : { 44100., 48000., 96000. }) for (int bs : { 32, 441, 2048 })
    {
        DubkammerProcessor p; p.setPlayConfigDetails (0, 2, sr, bs); p.prepareToPlay (sr, bs); juce::AudioBuffer<float> b (2, bs); float pk = 0; bool fin = true;
        for (int k = 0; k < (int) (sr / bs) + 2; ++k) { juce::MidiBuffer m; if (k == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, .8f), bs / 2); p.processBlock (b, m); pk = juce::jmax (pk, b.getMagnitude (0, bs)); for (int i = 0; i < bs; ++i) fin = fin && std::isfinite (b.getSample (0, i)); }
        check (fin && pk > .03f && pk <= 1.f, "Ton bei " + juce::String (sr) + " Hz, Block " + juce::String (bs) + ", Spitze " + juce::String (pk, 2));
    }
    {
        DubkammerProcessor p; Head h; p.setPlayHead (&h); p.setPlayConfigDetails (0, 2, 48000, 480); p.prepareToPlay (48000, 480); p.param (idx ("son"))->setValueNotifyingHost (1); juce::AudioBuffer<float> b (2, 480); bool ok = true; h.ppq = 16;
        for (int k = 0; k < 400; ++k) { juce::MidiBuffer m; p.processBlock (b, m); const int want = (int) ((h.ppq + .0195) / .25) % 16; ok = ok && (int) p.meter[2].load() == want; h.ppq += 480. / 24000; } check (ok, "Schritte folgen der DAW-Position");
        h.play = false; for (int k = 0; k < 1500; ++k) { juce::MidiBuffer m; p.processBlock (b, m); } check (b.getMagnitude (0, 480) < .002f, "Stille nach dem Stopp der DAW");
        h.play = true; h.ppq = 0; float pk = 0; for (int k = 0; k < 100; ++k) { juce::MidiBuffer m; p.processBlock (b, m); pk = juce::jmax (pk, b.getMagnitude (0, 480)); h.ppq += 480. / 24000; } check (pk > .03f, "Läuft beim nächsten Start wieder"); p.setPlayHead (nullptr);
    }
    {
        DubkammerProcessor a, c; juce::Random r (7); for (int i = 0; i < dub::NP; ++i) a.param (i)->setValueNotifyingHost (r.nextFloat()); a.setStep (5, 1, -7); a.setStep (5, 4, 3.5f); a.uiInfo = "{\"sN\":\"Löwe\"}"; juce::MemoryBlock m; a.getStateInformation (m); c.setStateInformation (m.getData(), (int) m.getSize());
        bool ok = true; for (int i = 0; i < dub::NP; ++i) { const float x = a.value (i), y = c.value (i); if (std::abs (x - y) > 1e-3f * juce::jmax (1.f, std::abs (x))) { ok = false; std::cout << dub::kParams[i].id << " " << x << " " << y << "\n"; } } float s[dub::MAXSTEP][dub::STEPF]; c.getSteps (s);
        check (ok, "Alle Regler kommen aus dem Projekt zurück"); check (s[5][1] == -7 && s[5][4] == 3.5f && c.uiInfo == a.uiInfo, "Sequenz und Namen kommen zurück"); c.setStateInformation ("Quatsch", 7); check (true, "Defekter Zustand stürzt nicht ab");
    }
    std::cout << (fails ? "Fehler gefunden" : "Alles in Ordnung") << std::endl; return fails ? 1 : 0;
}
