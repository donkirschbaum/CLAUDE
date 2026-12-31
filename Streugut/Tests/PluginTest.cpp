// Test der Plugin-Huelle: Host-Sync, MIDI, Zustand.  "window <sek>" oeffnet die Oberflaeche und bedient sie.
#include "../Source/PluginEditor.h"
static int bad = 0; static void ok (bool c, const char* t, double v = 0) { std::printf ("%s  %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); std::fflush (stdout); bad += ! c; }
struct Head : juce::AudioPlayHead { double ppq = 0, bpm = 100; bool on = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (on); return p; } };
static float run (StreugutProcessor& p, Head& h, double sec, juce::MidiBuffer m = {}) { juce::AudioBuffer<float> b (2, 480); float pk = 0; for (int i = 0; i < (int) (sec * 100); ++i) { p.processBlock (b, m); m.clear(); pk = juce::jmax (pk, b.getMagnitude (0, 480)); if (h.on) h.ppq += .01 * h.bpm / 60; } return pk; }
static juce::MidiBuffer note (int k, bool on) { juce::MidiBuffer m; m.addEvent (on ? juce::MidiMessage::noteOn (1, k, .9f) : juce::MidiMessage::noteOff (1, k), 7); return m; }
struct Window : juce::Timer
{
    StreugutProcessor p; Head h; std::unique_ptr<juce::AudioProcessorEditor> e; int n = 0, lim; int src0 = 0, changed = 0; bool ready = false, own = false, played = false; std::array<float, sg::kNumParams> before {};
    explicit Window (int s) : lim (s * 20) { p.setPlayHead (&h); h.bpm = 132; p.prepareToPlay (48000, 480); e.reset (p.createEditor()); e->setTopLeftPosition (0, 0); e->addToDesktop (0); e->setVisible (true); startTimer (50); }
    StreugutEditor& ed() { return *static_cast<StreugutEditor*> (e.get()); }
    void timerCallback() override
    {
        const float pk = run (p, h, .05); ++n; if (ed().ready && ! ready) { ready = true; n = juce::jmax (n, 1); lim = n + 260; base = n; }
        if (ready)
        {
            const int k = n - base;
            if (k == 40) { for (size_t i = 0; i < before.size(); ++i) before[i] = p.params[i]->getValue(); src0 = p.source; ed().script ("document.getElementById('random').click()"); }
            if (k == 80) for (size_t i = 0; i < before.size(); ++i) changed += std::abs (p.params[i]->getValue() - before[i]) > 1e-4f;
            if (k == 90) ed().script ("(()=>{const n=44100,b=new ArrayBuffer(44+n*2),d=new DataView(b),w=(o,s)=>[...s].forEach((c,i)=>d.setUint8(o+i,c.charCodeAt(0)));w(0,'RIFF');d.setUint32(4,36+n*2,true);w(8,'WAVEfmt ');d.setUint32(16,16,true);d.setUint16(20,1,true);d.setUint16(22,1,true);d.setUint32(24,44100,true);d.setUint32(28,88200,true);d.setUint16(32,2,true);d.setUint16(34,16,true);w(36,'data');d.setUint32(40,n*2,true);for(let i=0;i<n;i++)d.setInt16(44+i*2,9000*Math.sin(i*.037),true);loadFile(new File([b],'Probe.wav'))})()");
            if (k == 150) own = p.source == StreugutProcessor::kUser && p.user.name == "Probe" && p.user.pcm.size() == 44100;
            if (k == 155) { ed().script ("document.getElementById('next').click()"); }
            if (k == 180) { juce::MidiBuffer m = note (60, true); m.addEvents (note (64, true), 0, 480, 0); m.addEvents (note (67, true), 0, 480, 0); run (p, h, .02, m); }
            if (k > 190) played |= pk > .001f;
        }
        if (n < lim) return; stopTimer(); p.setPlayHead (nullptr); e.reset(); juce::MessageManager::getInstance()->stopDispatchLoop();
    }
    int base = 0;
};
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String (argv[1]) == "window") { Window w (argc > 2 ? juce::String (argv[2]).getIntValue() : 40); juce::MessageManager::getInstance()->runDispatchLoop(); ok (w.ready, "Oberflaeche geladen"); ok (w.changed > 15, "Random im Fenster verstellt das Plugin, Regler", w.changed); ok (w.own, "Eigenes Sample kommt im Plugin an"); ok (w.played, "Klingt nach Presetwechsel"); return bad != 0; }
    Head h; StreugutProcessor p; p.setPlayHead (&h); p.prepareToPlay (48000, 480);
    ok (run (p, h, .5) < 1e-6f, "Still ohne Noten"); ok (run (p, h, 1.5, note (60, true)) > .02f, "MIDI spielt"); run (p, h, .1, note (60, false)); float v[sg::Engine::kPack]; p.packView (v); ok (std::abs (v[1] - 100) < .01, "Tempo der DAW", v[1]);
    p.hostSync = false; run (p, h, .1); p.packView (v); ok (std::abs (v[1] - 120) < .01, "Host aus: eigenes Tempo", v[1]); p.hostSync = true; run (p, h, .1); p.packView (v); ok (std::abs (v[0] - h.ppq) < .1, "Position der DAW", v[0]);
    for (int i = 0; i < sg::kNumParams; ++i) p.params[(size_t) i]->setValueNotifyingHost ((float) i / 90.f); std::vector<int16_t> pcm (30000); for (size_t i = 0; i < pcm.size(); ++i) pcm[i] = (int16_t) (8000 * std::sin ((double) i * .05)); p.setUserSample (pcm, 48000, "Test"); p.ui = "{\"name\":\"X\"}";
    juce::MemoryBlock a, b; p.getStateInformation (a); StreugutProcessor q; q.setStateInformation (a.getData(), (int) a.getSize()); q.getStateInformation (b); ok (a == b && q.user.pcm == pcm && q.source == StreugutProcessor::kUser, "Projekt speichert alles samt Sample, KB", (double) a.getSize() / 1024);
    { StreugutProcessor r; r.setStateInformation (a.getData(), 40); r.setStateInformation ("Unsinn aus einer anderen Datei", 30); ok (true, "Kaputter Zustand wird verkraftet"); }
    { int wrong = 0; for (auto* x : p.params) for (float n : { 0.f, .3f, .7f, 1.f }) { const float t = x->convertTo0to1 (x->convertFrom0to1 (n)); const auto s = x->getText (t, 64); wrong += s.isEmpty() || std::abs (x->convertTo0to1 (x->convertFrom0to1 (t)) - t) > 1e-3f; } ok (wrong == 0, "Reglertexte und Rundung", wrong); }
    p.setPlayHead (nullptr); std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
