// Prüft die Plugin-Hülle: MIDI, DAW-Transport, Speichern und Laden. "fenster" öffnet die Oberfläche.
#include "../Source/PluginProcessor.h"
#include <iostream>
using namespace ob; using P = ObertonProcessor; static int fails = 0; static void check (bool ok, const juce::String& s) { std::cout << (ok ? "ok      " : "FEHLER  ") << s << std::endl; if (! ok) ++fails; }
struct Head : juce::AudioPlayHead { double ppq = 0, bpm = 120; bool play = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (play); return p; } };
static float run (P& p, Head* h, int blocks, juce::MidiBuffer first = {}) { juce::AudioBuffer<float> b (2, 480); float pk = 0; for (int k = 0; k < blocks; ++k) { juce::MidiBuffer m; if (k == 0) m = first; b.clear(); p.processBlock (b, m); pk = juce::jmax (pk, b.getMagnitude (0, 480)); if (h && h->play) h->ppq += 480. / 48000 * h->bpm / 60; } return pk; }
static juce::MidiBuffer msg (juce::MidiMessage m) { juce::MidiBuffer b; b.addEvent (m, 100); return b; }
struct Window : juce::Timer { P p; Head h; std::unique_ptr<juce::AudioProcessorEditor> e { p.createEditor() }; int n = 0;
    Window() { p.setPlayHead (&h); p.prepareToPlay (48000, 480); e->setTopLeftPosition (0, 0); e->addToDesktop (juce::ComponentPeer::windowAppearsOnTaskbar); e->setVisible (true); startTimer (20); }
    // Wartet auf den ersten Groove (WebView2 startet auf frischen Rechnern langsam), dreht dann einen Regler und prüft nach 6 weiteren Sekunden
    const juce::uint32 t0 = juce::Time::getMillisecondCounter(); juce::uint32 at = 0;
    void timerCallback() override
    {
        run (p, &h, 2); const auto now = juce::Time::getMillisecondCounter();
        if (at == 0 && p.meta.isNotEmpty()) { at = now; std::cout << "Oberfläche bereit nach " << (now - t0) << " ms" << std::endl; p.put (0, t_cut, 900, true); }
        if (at == 0 ? now - t0 < 60000 : now - at < 6000) return;
        const int s = juce::JSON::parse (p.project())["st"].size(); std::cout << "Steps " << s << " Cutoff " << p.t[0][t_cut] << " Meta " << p.meta.substring (0, 60) << " Pegel " << p.meter[34] << std::endl;
        check (s > 20 && at != 0 && std::abs (p.t[0][t_cut] - 900) < 1 && p.meter[34] > .02f, "Oberfläche lädt den ersten Groove ins Plugin"); stopTimer(); e.reset(); juce::MessageManager::getInstance()->stopDispatchLoop();
    }
};
int main (int c, char** a)
{
    juce::ScopedJuceInitialiser_GUI gui; if (c > 1 && juce::String (a[1]) == "fenster") { { auto w = std::make_unique<Window>(); juce::MessageManager::getInstance()->runDispatchLoop(); } return fails; }
    { auto pp = std::make_unique<P>(); P& p = *pp; p.prepareToPlay (48000, 480); check (run (p, nullptr, 50, msg (juce::MidiMessage::noteOn (1, 60, .8f))) > .03f, "Ton per MIDI"); run (p, nullptr, 1, msg (juce::MidiMessage::noteOff (1, 60))); run (p, nullptr, 900); check (run (p, nullptr, 10) < .001f, "Stille nach dem Loslassen"); p.put (-1, g_mch, 1, false); run (p, nullptr, 20, msg (juce::MidiMessage::noteOn (5, 60, .8f))); check (p.meter[4] > .01f && p.meter[0] < .001f, "MIDI-Kanal 5 spielt Spur 5"); }
    { auto pp = std::make_unique<P>(); P& p = *pp; Head h; h.play = false; p.setPlayHead (&h); p.prepareToPlay (48000, 480); float s[SF]; Engine::blank (s); s[0] = 1; for (int i = 0; i < 16; i += 4) p.setStep (0, 0, i, s); check (run (p, &h, 50) < 1e-4f && p.meter[40] > .5f, "Wartet, solange die DAW steht"); h.play = true; h.ppq = 8; check (run (p, &h, 50) > .03f, "Startet mit der DAW"); bool ok = true; for (int i = 0; i < 100; ++i) { const int want = (int) (h.ppq * 4 + .0773) % 16; run (p, &h, 1); ok = ok && std::abs (p.meter[16] - (float) want) < .5f; } check (ok, "Schritte folgen der DAW-Position"); h.play = false; run (p, &h, 400); check (run (p, &h, 5) < .002f, "Stille nach dem Stopp"); p.go = true; check (run (p, &h, 30) > .03f, "Play startet trotz stehender DAW"); p.setPlayHead (nullptr); }
    { auto xp = std::make_unique<P>(), yp = std::make_unique<P>(); P &x = *xp, &y = *yp; juce::Random r (5); for (int k = -1; k < NT; ++k) for (int i = 0; i < (k < 0 ? NGP : NTP); ++i) { const auto& q = k < 0 ? kGlobal[i] : kTrack[i]; x.put (k, i, ObParam::from01 (q, r.nextFloat()), true); } float s[SF]; Engine::blank (s); s[0] = 1; s[s_nn] = 1; s[s_note] = 47; s[s_nl] = 1; s[s_lock] = t_res; s[s_lock + 1] = .73f; x.setStep (6, 11, 101, s); x.setLen (6, 11, 102, 6); x.setChain ({ 1, 6 }); x.meta = juce::String::fromUTF8 ("Löwe"); juce::MemoryBlock m; x.getStateInformation (m); y.setStateInformation (m.getData(), (int) m.getSize());
      bool ok = true; for (int k = 0; k < NT; ++k) for (int i = 0; i < NTP; ++i) ok = ok && std::abs (x.t[(size_t) k][(size_t) i] - y.t[(size_t) k][(size_t) i]) < 1e-3f * juce::jmax (1.f, std::abs (x.t[(size_t) k][(size_t) i])); for (size_t i = 0; i < NGP; ++i) ok = ok && std::abs (x.g[i] - y.g[i]) < 1e-3f * juce::jmax (1.f, std::abs (x.g[i])); check (ok, "Alle Regler kommen zurück"); juce::MemoryBlock n; y.getStateInformation (n); check (m == n && x.meta == y.meta, "Sequenz, Kette und Namen kommen zurück"); y.setStateInformation ("Quatsch", 7); check (true, "Defekter Zustand stürzt nicht ab"); std::cout << "Projekt " << m.getSize() / 1024 << " KB, " << x.getParameters().size() << " DAW-Regler" << std::endl; }
    { auto pp = std::make_unique<P>(); P& p = *pp; p.prepareToPlay (48000, 480); p.put (-1, g_bpm, 120, false); p.put (0, t_mut, 1, false); float s[SF]; Engine::blank (s); s[0] = 1; for (int i = 0; i < 16; i += 4) p.setStep (0, 0, i, s); p.setLen (0, 0, 32, 4); p.setStep (0, 1, 2, s); juce::AudioBuffer<float> a, b; double r = 0, t = 0;
      check (p.renderTrack (0, a, r, t) && a.getNumSamples() == 192000 && a.getMagnitude (0, a.getNumSamples()) > .03f, "Spur als Audio: genau 2 Takte, auch wenn sie stumm ist"); check (p.renderTrack (1, b, r, t) && b.getMagnitude (0, 11900) < .1f * b.getMagnitude (12000, 6000), "Nur die gewählte Spur ist zu hören"); check (! p.renderTrack (5, a, r, t), "Leere Spur gibt keine Datei");
      p.meta = "{\"n\":[{\"n\":\"Test/Kick\"}]}"; const auto f = p.exportTrack (0); check (f.getSize() == 44 + 192000 * 6, "WAV-Datei geschrieben: " + f.getFileName()); f.deleteFile(); }
    std::cout << (fails ? "Fehler gefunden" : "Alles in Ordnung") << std::endl; return fails ? 1 : 0;
}
