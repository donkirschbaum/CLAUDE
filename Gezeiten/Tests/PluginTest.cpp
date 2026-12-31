// Presets, Zufall, Speichern/Laden, Projektzustand, MIDI, Oberflaeche. Mit Ordner als Argument: Bildschirmfoto.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; int fails = 0;
    auto check = [&] (bool ok, const juce::String& s) { if (! ok) { std::printf ("FEHLER: %s\n", s.toRawUTF8()); ++fails; } };
    const auto tmp = juce::File::createTempFile ("gz"); GezeitenProcessor::folder() = tmp;
    {
        GezeitenProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; int t = 0;
        auto run = [&] (int blocks, bool input = true) { float pk = 0; for (int b = 0; b < blocks; ++b) { for (int i = 0; i < 512; ++i, ++t) for (int c = 0; c < 2; ++c) buf.setSample (c, i, input ? 0.3f * (float) (2 * std::fmod (110.0 * t / 48000, 1.0) - 1) : 0.0f); p.processBlock (buf, midi); pk = juce::jmax (pk, buf.getMagnitude (0, 512)); } return pk; };
        for (int i = 0; i < p.getNumPrograms(); ++i) { p.setCurrentProgram (i); if (i >= 240) midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 3); const float k = run (60); check (std::isfinite (k) && k > 0.01f && k <= 1.001f, "Preset " + p.getProgramName (i) + " " + juce::String (k)); if (i >= 240) midi.addEvent (juce::MidiMessage::allNotesOff (1), 0); }
        run (2);
        for (int i = 0; i < 60; ++i) { p.randomise ((GezeitenProcessor::Section) (i % 7)); const float k = run (40); check (std::isfinite (k) && k <= 1.001f, "Zufall"); }
        const auto before = p.currentName(); const float cut = p.value (gz::fCut); p.randomise (GezeitenProcessor::All); p.undo(); check (p.currentName() == before && std::abs (p.value (gz::fCut) - cut) < cut * 0.001f, "Zurueck");

        p.setCurrentProgram (40); p.engine.pat[2].v[gz::lQB][5] = 0.625f; const auto file = GezeitenProcessor::folder().getChildFile (juce::String::fromUTF8 ("Mein Übungsklang.gezeiten")); check (p.saveFile (file), "speichern"); check (GezeitenProcessor::files().size() == 1, "Liste");
        juce::MemoryBlock state; p.getStateInformation (state); GezeitenProcessor q, s; check (q.loadFile (file), "laden"); s.setStateInformation (state.getData(), (int) state.getSize());
        for (auto* o : { &q, &s }) { check (o->currentName() == p.currentName(), "Name"); check (std::abs (o->engine.pat[2].v[gz::lQB][5].load() - 0.625f) < 0.001f, "Pattern"); for (int i = 0; i < gz::kNumParams; ++i) check (std::abs (o->value (i) - p.value (i)) <= 0.001f * juce::jmax (1.0f, std::abs (p.value (i))), gz::U (gz::params()[(size_t) i].name)); }

        // Pad-Aufnahme schreibt in die Cutoff-Spur
        p.setCurrentProgram (0); p.setValue (gz::pRun, 1); p.engine.pat[0].clear(); p.setValue (gz::pPadX, 0.9f); p.engine.rec = true; p.engine.padHeld = true; run (200); p.engine.rec = false; p.engine.padHeld = false; float m = 0; for (auto& v : p.engine.pat[0].v[gz::lCutA]) m = juce::jmax (m, v.load()); check (m > 0.7f, "Pad-Aufnahme"); p.setValue (gz::pPadX, 0.5f);

        for (int shot = 0; shot < 2; ++shot)
        {
            p.setCurrentProgram (shot ? 112 : 38); run (90); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            static_cast<GezeitenEditor*> (ed.get())->main.timerCallback(); auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f); check (img.getWidth() > 1000, "Oberflaeche");
            if (argc > 1) { auto f = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1])).getChildFile (shot ? "screenshot2.png" : "screenshot.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os); }
        }
    }
    tmp.deleteRecursively(); std::printf (fails ? "%d Fehler\n" : "Alle Plugin-Tests bestanden\n", fails); return fails ? 1 : 0;
}
