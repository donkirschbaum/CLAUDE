// Headless: Presets rechnen, Zustand speichern/laden, Oberflaeche als PNG.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    int fails = 0;
    auto check = [&] (bool ok, const char* what) { if (! ok) { std::printf ("FEHLER: %s\n", what); ++fails; } };

    ScherbenProcessor p;
    p.setPlayConfigDetails (2, 2, 48000, 512);
    p.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    auto run = [&]
    {
        float peak = 0;
        for (int b = 0, t = 0; b < 200; ++b)
        {
            for (int i = 0; i < 512; ++i, ++t)
                for (int c = 0; c < 2; ++c) buf.setSample (c, i, 0.5f * std::sin (6.2831853f * 220 * (float) t / 48000));
            p.processBlock (buf, midi);
            peak = juce::jmax (peak, buf.getMagnitude (0, 512));
        }
        return peak;
    };
    for (int i = 0; i < p.getNumPrograms(); ++i) { p.setCurrentProgram (i); const float pk = run(); check (std::isfinite (pk) && pk > 0.05f && pk < 4, "Preset"); }
    for (int i = 0; i < 20; ++i) { p.randomise(); const float pk = run(); check (std::isfinite (pk) && pk < 100, "Zufall"); }

    p.setCurrentProgram (3);
    juce::MemoryBlock state;
    p.getStateInformation (state);
    ScherbenProcessor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    check (q.getCurrentProgram() == 3, "Programm geladen");
    for (auto& d : scherben::params())
        check (std::abs (q.apvts.getRawParameterValue (d.id)->load() - p.apvts.getRawParameterValue (d.id)->load()) < 0.001f, d.id);

    p.setCurrentProgram (13);
    run();
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
    if (argc > 1)
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds());
        juce::File out = juce::File (juce::String (argv[1])).getChildFile ("scherben.png");
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    std::printf (fails ? "%d Fehler\n" : "Alle Plugin-Tests bestanden\n", fails);
    return fails ? 1 : 0;
}
