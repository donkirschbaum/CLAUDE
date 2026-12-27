#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>
#include <cstdlib>

static void check (bool ok, const char* what, int a = 0)
{
    if (! ok) { std::printf ("FEHLER: %s (%d)\n", what, a); std::exit (1); }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    SternProcessor p;
    p.setPlayConfigDetails (2, 2, 48000, 512);
    p.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    long t = 0;
    auto run = [&] (float seconds)
    {
        double sum = 0; long n = 0;
        for (int b = 0; b < (int) (seconds * 48000 / 512); ++b)
        {
            for (int i = 0; i < 512; ++i, ++t)
                for (int c = 0; c < 2; ++c) buf.setSample (c, i, 0.4f * (float) std::sin (t * 0.0288));
            p.processBlock (buf, midi);
            for (int i = 0; i < 512; ++i, ++n) { const float x = buf.getSample (0, i); check (std::isfinite (x) && std::abs (x) <= 1.0f, "Ausgang"); sum += x * x; }
        }
        return std::sqrt (sum / juce::jmax (1L, n));
    };

    run (3.0f);
    for (int i = 0; i < p.getNumPrograms(); ++i)
    {
        p.setCurrentProgram (i);
        check (run (2.0f) > 0.02, "Preset stumm", i);
    }

    // Zustand speichern und laden
    p.setCurrentProgram (12);
    juce::MemoryBlock state;
    p.getStateInformation (state);
    const float before = p.value (stern::size);
    p.setCurrentProgram (30);
    p.setStateInformation (state.getData(), (int) state.getSize());
    check (p.getCurrentProgram() == 12 && std::abs (p.value (stern::size) - before) < 0.5f, "Zustand");

    // Eigene Presets
    const juce::String name ("Plugintest Preset");
    check (p.saveUserPreset (name), "Speichern");
    const auto file = SternProcessor::userPresetFolder().getChildFile (name + ".sternpreset");
    p.setCurrentProgram (0);
    check (p.loadUserPreset (file) && std::abs (p.value (stern::size) - before) < 0.5f, "Laden");
    file.deleteFile();

    // Oberfläche als Bild
    p.setCurrentProgram (5);
    p.userPreset.clear();
    run (3.0f);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    const auto png = outDir.getChildFile ("sternenstaub.png");
    png.deleteFile();
    juce::FileOutputStream os (png);
    check (os.openedOk() && juce::PNGImageFormat().writeImageToStream (img, os), "Bild");
    std::puts ("Plugin OK");
}
