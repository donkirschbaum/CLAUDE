// Presets, Zufall, Speichern/Laden, Projektzustand, MIDI, Oberflaeche. Mit Ordner als Argument: Bildschirmfoto.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

struct FakeDaw : juce::AudioPlayHead
{
    double ppq = 0, bpm = 124; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setPpqPosition (ppq); i.setIsPlaying (playing); return i; }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; int fails = 0;
    auto check = [&] (bool ok, const juce::String& s) { if (! ok) { std::printf ("FEHLER: %s\n", s.toRawUTF8()); ++fails; } };
    const auto tmp = juce::File::createTempFile ("gz"); GezeitenProcessor::folder() = tmp;
    {
        GezeitenProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; int t = 0; FakeDaw daw; p.setPlayHead (&daw);
        auto run = [&] (int blocks, bool input = true) { float pk = 0; for (int b = 0; b < blocks; ++b) { for (int i = 0; i < 512; ++i, ++t) for (int c = 0; c < 2; ++c) buf.setSample (c, i, input ? 0.3f * (float) (2 * std::fmod (110.0 * t / 48000, 1.0) - 1) : 0.0f); p.processBlock (buf, midi); if (daw.playing) daw.ppq += 512 * daw.bpm / 60 / 48000; pk = juce::jmax (pk, buf.getMagnitude (0, 512)); } return pk; };
        for (int i = 0; i < p.getNumPrograms(); ++i) { p.setCurrentProgram (i); if (i >= 240) midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 3); const float k = run (60); check (std::isfinite (k) && k > 0.01f && k <= 1.001f, "Preset " + p.getProgramName (i) + " " + juce::String (k)); if (i >= 240) midi.addEvent (juce::MidiMessage::allNotesOff (1), 0); }
        run (2);
        for (int i = 0; i < 60; ++i) { p.randomise ((GezeitenProcessor::Section) (i % 7)); const float k = run (40); check (std::isfinite (k) && k <= 1.001f, "Zufall"); }
        const auto before = p.currentName(); const float cut = p.value (gz::fCut); p.randomise (GezeitenProcessor::All); p.undo(); check (p.currentName() == before && std::abs (p.value (gz::fCut) - cut) < cut * 0.001f, "Zurueck");

        p.setCurrentProgram (40); p.engine.pat[2].v[gz::lQB][5] = 0.625f; const auto file = GezeitenProcessor::folder().getChildFile (juce::String::fromUTF8 ("Mein Übungsklang.gezeiten")); check (p.saveFile (file), "speichern"); check (GezeitenProcessor::files().size() == 1, "Liste");
        juce::MemoryBlock state; p.getStateInformation (state); GezeitenProcessor q, s; check (q.loadFile (file), "laden"); s.setStateInformation (state.getData(), (int) state.getSize());
        for (auto* o : { &q, &s }) { check (o->currentName() == p.currentName(), "Name"); check (std::abs (o->engine.pat[2].v[gz::lQB][5].load() - 0.625f) < 0.001f, "Pattern"); for (int i = 0; i < gz::kNumParams; ++i) check (std::abs (o->value (i) - p.value (i)) <= 0.001f * juce::jmax (1.0f, std::abs (p.value (i))), gz::U (gz::params()[(size_t) i].name)); }

        // Pad-Aufnahme schreibt in die Cutoff-Spur
        p.setCurrentProgram (0); p.setValue (gz::pRun, 1); p.engine.pat[0].clear(); p.setValue (gz::pPadX, 0.9f); p.engine.rec = true; p.engine.padHeld = true; run (200); p.engine.rec = false; p.engine.padHeld = false; float m = 0; for (auto& v : p.engine.pat[0].v[gz::lCutA]) m = juce::jmax (m, v.load()); check (m > 0.7f, "Pad-Aufnahme"); p.setValue (gz::pPadX, 0.5f);

        // Sync: Step und LFO folgen der Songposition, auch nach Sprung, im Vorzaehler und bei Tempowechsel; Stopp haelt an
        {
            p.setCurrentProgram (0); p.setValue (gz::pRun, 2); p.setValue (gz::pRate, 3); p.setValue (gz::pSteps, 15); p.setValue (gz::pSwing, 0);
            for (double bpm : { 90.0, 124.0, 174.0 })
                for (double pos : { 0.0, 7.3, 100.26, -1.9, 64.0, 3.51 })
                {
                    daw.bpm = bpm; daw.ppq = pos; daw.playing = true; run (1);
                    const double last = pos + 496 * bpm / 60 / 48000; int a = (int) std::floor (pos * 4), b = (int) std::floor (last * 4); a = ((a % 16) + 16) % 16; b = ((b % 16) + 16) % 16;
                    const int s = p.engine.step; check (s == a || s == b, "Sync bei " + juce::String (pos) + ": " + juce::String (s) + " statt " + juce::String (a));
                }
            daw.playing = false; run (2); check (p.engine.step == -1, "Stopp"); check (std::abs (p.engine.hostBpm - 174) < 0.01f, "Tempo"); daw.playing = true; daw.bpm = 124;
            // LFO: Rechteck 1/4, erste Haelfte des Schlags oben, zweite unten
            p.setValue (gz::pRun, 0); p.setValue (gz::fLfoWave, 4); p.setValue (gz::fLfoSync, 7); p.setValue (gz::fLfoAmt, 0.5f); p.setValue (gz::fFolAmt, 0); p.setValue (gz::fCut, 1000);
            for (double b : { 0.1, 5.6, 33.2, 12.8 }) { daw.ppq = b; run (1); const bool up = b - std::floor (b) < 0.5; check ((p.engine.liveCut[0] > 1000) == up, "LFO-Sync bei " + juce::String (b)); }
        }
        for (int shot = 0; shot < 2; ++shot)
        {
            p.setCurrentProgram (shot ? 112 : 38); run (90); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            static_cast<GezeitenEditor*> (ed.get())->main.timerCallback();
            for (auto* k : static_cast<GezeitenEditor*> (ed.get())->main.knobs) if (k->isVisible() && k->slider.getTitle().contains ("LFO Rate")) check (false, "Hz-Regler trotz Sync sichtbar");
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f); check (img.getWidth() > 1000, "Oberflaeche");
            if (argc > 1) { auto f = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1])).getChildFile (shot ? "screenshot2.png" : "screenshot.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os); }
        }
    }
    tmp.deleteRecursively(); std::printf (fails ? "%d Fehler\n" : "Alle Plugin-Tests bestanden\n", fails); return fails ? 1 : 0;
}
