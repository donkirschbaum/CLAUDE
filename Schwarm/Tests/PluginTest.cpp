// Headless: alle Presets klingen, Zufall bleibt endlich, Sample-Import und Zustand, Screenshot.
#include "PluginEditor.h"
#include <iostream>
#define CHECK(x) do { if (! (x)) { std::cout << "FEHLER Zeile " << __LINE__ << ": " #x << std::endl; return 1; } } while (0)

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File (argc > 1 ? argv[1] : "/tmp");
    SchwarmProcessor proc; const double sr = 48000; const int bs = 480;
    proc.setPlayConfigDetails (0, 2, sr, bs); proc.prepareToPlay (sr, bs);
    auto run = [&] (SchwarmProcessor& p, int blocks, juce::MidiBuffer in = {})
    {
        float peak = 0;
        for (int k = 0; k < blocks; ++k)
        {
            juce::AudioBuffer<float> b (2, bs); auto m = in; in.clear();
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < bs; ++i) { const float x = b.getSample (c, i); if (! std::isfinite (x)) return -1.0f; peak = juce::jmax (peak, std::abs (x)); }
        }
        return peak;
    };
    auto note = [] (bool on) { juce::MidiBuffer m; m.addEvent (on ? juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, 60), 0); return m; };

    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        proc.loadPreset (i); proc.prepareToPlay (sr, bs);
        const float peak = run (proc, 250, note (true));
        std::cout << proc.getProgramName (i) << ": " << peak << std::endl;
        CHECK (peak > 0.02f && peak <= 1.0f);
        run (proc, 1, note (false));
    }
    for (int i = 0; i < 50; ++i) { proc.randomize(); CHECK (run (proc, 20, note (true)) >= 0); run (proc, 2, note (false)); }

    // Sample laden, Zustand speichern und wiederherstellen
    auto wf = dir.getChildFile ("schwarm_in.wav"); wf.deleteFile();
    {
        juce::AudioBuffer<float> b (1, 22050);
        for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, 0.5f * std::sin (i * 0.07f));
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (wf), 44100, 1, 24, {}, 0));
        CHECK (w != nullptr); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }
    proc.loadPreset (0); CHECK (! proc.loadFile (0, dir.getChildFile ("gibtesnicht.wav"))); CHECK (proc.loadFile (0, wf));
    proc.set ("l1_position", 0.42f);
    juce::MemoryBlock mb; proc.getStateInformation (mb);
    SchwarmProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    CHECK (q.sampleName (0) == "schwarm_in.wav" && q.sampleFor (0)->size() == 22050);
    CHECK (std::abs (q.get ("l1_position") - 0.42f) < 0.001f && juce::roundToInt (q.get ("l1_source")) == 6);
    q.setStateInformation ("kaputt", 6); CHECK (q.sampleName (0) == "schwarm_in.wav");
    wf.deleteFile();

    SchwarmProcessor v; v.setPlayConfigDetails (0, 2, sr, bs); v.prepareToPlay (sr, bs); v.loadPreset (1);
    run (v, 150, note (true));
    std::unique_ptr<juce::AudioProcessorEditor> ed (v.createEditor());
    const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    auto pf = dir.getChildFile ("schwarm_ui.png"); pf.deleteFile(); { juce::FileOutputStream os (pf); juce::PNGImageFormat().writeImageToStream (img, os); }
    ed.reset();
    std::cout << "Plugintest bestanden" << std::endl;
    return 0;
}
