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
        if (++n == 5) p.param (idx ("dfc"))->setValueNotifyingHost (p.param (idx ("dfc"))->convertTo0to1 (900)); if (n == 11) { p.prepareToPlay (48000, 480); juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::controllerEvent (1, 50, 100), 0); p.processBlock (b, m); } if (n < 14) return;
        float s[dub::MAXSTEP][dub::STEPF]; p.getSteps (s); std::cout << "son " << p.value (idx ("son")) << " dfc " << p.value (idx ("dfc")) << " map " << p.getMap().toStdString() << " lev " << p.value (idx ("lev")) << " cut " << p.value (idx ("cut")) << " Schritt1 " << s[0][0] << " Info " << p.uiInfo.toStdString() << std::endl; stopTimer(); e.reset(); juce::MessageManager::getInstance()->stopDispatchLoop();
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
        {   // Projekt aus 1.1: 64 x 8 Werte, keine Modulations-Regler
            if (auto x = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize())) { juce::StringArray o; for (int i = 0; i < 64; ++i) for (int f = 0; f < 8; ++f) o.add (i == 40 && f == 1 ? "5" : f == 2 ? "-1" : "0"); x->setAttribute ("steps", o.joinIntoString (" ")); juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*x, old); DubkammerProcessor q; q.setStateInformation (old.getData(), (int) old.getSize()); q.getSteps (s); check (s[40][1] == 5 && s[40][8] == 1 && s[40][9] == .5f, "Projekt aus Version 1.1 lädt richtig"); } else check (false, "XML");
        }
    }
    {
        DubkammerProcessor p; Head h; h.bpm = 97; p.setPlayHead (&h); p.setPlayConfigDetails (0, 2, 48000, 480); p.prepareToPlay (48000, 480); p.param (idx ("son"))->setValueNotifyingHost (1); juce::AudioBuffer<float> b (2, 480); auto run = [&] (int n) { for (int k = 0; k < n; ++k) { juce::MidiBuffer m; p.processBlock (b, m); h.ppq += 480. / 48000 * h.bpm / 60; } };
        h.play = false; run (50); check (p.meter[13].load() > .5f && p.meter[2].load() < 0, "Host an: wartet, bis die DAW startet"); p.force = true; run (5); check (p.meter[13].load() < .5f && p.meter[2].load() >= 0, "Play startet trotz stehender DAW");
        check (p.meter[12].load() == 97.f && p.meter[14].load() > .5f, "Host an: Tempo der DAW"); p.param (idx ("hst"))->setValueNotifyingHost (0); run (3); check (p.meter[12].load() == 124.f && p.meter[14].load() < .5f, "Host aus: eigenes Tempo"); p.setPlayHead (nullptr);
        {   // MIDI-Mapping: lernen, Regler, Schalter, Schritt, speichern
            DubkammerProcessor q; q.setPlayConfigDetails (0, 2, 48000, 480); q.prepareToPlay (48000, 480); auto cc = [&] (int ch, int n, int v) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::controllerEvent (ch, n, v), 10); q.processBlock (b, m); for (int k = 0; k < 12; ++k) { juce::Thread::sleep (10); juce::Timer::callPendingTimersSynchronously(); } };
            q.setLearn ("p:cut"); cc (2, 74, 5); check (q.getMap() == "p:cut=" + juce::String (128 + 74), "Mapping: CC wird gelernt"); std::cout << "        " << q.getMap().toStdString() << std::endl; cc (2, 74, 127); const float hi = q.value (idx ("cut")); cc (2, 74, 0); check (std::abs (hi - 18000) < 1 && std::abs (q.value (idx ("cut")) - 30) < .1f, "Mapping: Regler folgt über den ganzen Bereich"); cc (1, 74, 64); check (q.value (idx ("cut")) < 31, "Mapping: anderer Kanal ist getrennt");
            q.setMap (q.getMap() + ";s:3:8=20;p:von=21;p:dft=22;Unsinn;p:x=9999"); cc (1, 20, 0); cc (1, 21, 0); cc (1, 22, 127); float s[dub::MAXSTEP][dub::STEPF]; q.getSteps (s); check (s[3][8] == 0 && q.value (idx ("von")) < .5f && q.value (idx ("dft")) == 3, "Mapping: Schritt, Schalter und Auswahl");
            juce::MemoryBlock m; q.getStateInformation (m); DubkammerProcessor r; r.setStateInformation (m.getData(), (int) m.getSize()); check (r.getMap() == q.getMap() && r.getMap().contains ("s:3:8=20"), "Mapping wird im Projekt gespeichert");
            q.setNonRealtime (true); juce::MidiBuffer mm; mm.addEvent (juce::MidiMessage::controllerEvent (2, 74, 127), 0); q.processBlock (b, mm); check (q.value (idx ("cut")) > 17999, "Mapping: wirkt beim Offline-Export sofort");
        }
        auto f = juce::File::createTempFile ("wav"); const auto j = p.exportJob (4, true); const bool ok = DubkammerProcessor::render (j, f, [] { return false; }); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> rd (w.createReaderFor (f.createInputStream().release(), true));
        check (ok && rd != nullptr && rd->lengthInSamples == std::lround (16 * 60. / 124 * 48000) && rd->bitsPerSample == 24 && rd->numChannels == 2, j.name.toStdString().c_str()); rd.reset(); f.deleteFile();
        auto e = j; for (auto& s : e.steps) s[0] = 0; check (! DubkammerProcessor::render (e, f, [] { return false; }), "Leere Sequenz wird nicht exportiert");
    }
    std::cout << (fails ? "Fehler gefunden" : "Alles in Ordnung") << std::endl; return fails ? 1 : 0;
}
