// Headless: Presets, Bibliothek (speichern/laden/Favoriten), Zustand, Oberflaeche als PNG.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    int fails = 0;
    auto check = [&] (bool ok, const char* what) { if (! ok) { std::printf ("FEHLER: %s\n", what); ++fails; } };

    const auto tmp = juce::File::createTempFile ("pwlib");
    pw::Library::overrideDir() = tmp;

    PulswerkProcessor p;
    p.setPlayConfigDetails (2, 2, 48000, 512);
    p.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    auto run = [&]
    {
        float peak = 0;
        for (int b = 0, t = 0; b < 100; ++b)
        {
            for (int i = 0; i < 512; ++i, ++t)
                for (int c = 0; c < 2; ++c) buf.setSample (c, i, 0.5f * std::sin (6.2831853f * 220 * (float) t / 48000));
            p.processBlock (buf, midi);
            peak = juce::jmax (peak, buf.getMagnitude (0, 512));
        }
        return peak;
    };
    for (int i = 0; i < p.getNumPrograms(); ++i) { p.setCurrentProgram (i); const float pk = run(); check (std::isfinite (pk) && pk > 0.02f && pk <= 1.0f, "Preset"); }
    for (int i = 0; i < 20; ++i) { p.randomise(); const float pk = run(); check (std::isfinite (pk) && pk <= 1.0f, "Zufall"); }

    // eigenes Preset speichern und wieder laden
    p.setCurrentProgram (45);
    p.engine.pat[2][1].v[5] = 0.625f; p.engine.pat[2][1].s[5] = pw::Pluck;
    p.moveLane (pw::Delay, -1);
    const auto file = pw::Library::fileFor ("Mein Klang", "Test");
    check (p.saveFile (file), "speichern");
    check (pw::Library::files().size() == 1, "Bibliothek listet Datei");
    PulswerkProcessor q;
    check (q.loadFile (file), "laden");
    check (q.currentName() == "Mein Klang", "Name");
    check (std::abs (q.engine.pat[2][1].v[5].load() - 0.625f) < 0.001f && q.engine.pat[2][1].s[5].load() == pw::Pluck, "Muster");
    check (q.engine.order[5].load() == pw::Delay, "Reihenfolge");
    for (int i = 0; i < pw::kNumParams; ++i) check (std::abs (q.value (i) - p.value (i)) < 0.001f, pw::params()[(size_t) i].id.c_str());

    juce::MemoryBlock state;
    p.getStateInformation (state);
    PulswerkProcessor s;
    s.setStateInformation (state.getData(), (int) state.getSize());
    check (s.currentName() == "Mein Klang" && s.engine.order[5].load() == pw::Delay, "Projektzustand");

    pw::Library::toggleFavourite ("w:Herzschlag");
    check (pw::Library::favourites().contains ("w:Herzschlag"), "Favorit");

    p.setCurrentProgram (141);
    for (int b = 0; b < 30; ++b) run();
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    auto shot = [&] (const char* fileName)
    {
        if (argc < 2) return;
        auto img = ed->createComponentSnapshot (ed->getLocalBounds());
        juce::File out = juce::File (juce::String (argv[1])).getChildFile (fileName);
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
    };
    shot ("screenshot.png");
    static_cast<PulswerkEditor*> (ed.get())->showBrowser (true);
    shot ("bibliothek.png");

    tmp.deleteRecursively();
    std::printf (fails ? "%d Fehler\n" : "Alle Plugin-Tests bestanden\n", fails);
    return fails ? 1 : 0;
}
