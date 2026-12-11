// TROMMEL-8 – Plugin-Test: Sequencer läuft, Mute/Solo, Export, Zustand, Screenshot der Oberfläche.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

static int fails = 0;
#define CHECK(c, ...) do { if (! (c)) { std::printf ("FEHLER: " __VA_ARGS__); std::printf ("\n"); ++fails; } } while (0)

static float runSeconds (Trommel8Processor& p, double secs)
{
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    float peak = 0;
    for (int i = 0; i < (int) (secs * 48000 / 512); ++i)
    {
        p.processBlock (buf, midi);
        peak = juce::jmax (peak, buf.getMagnitude (0, 0, 512));
    }
    return peak;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    Trommel8Processor p;
    p.prepareToPlay (48000, 512);

    CHECK (runSeconds (p, 0.5) < 1e-6f, "Stille ohne Start");
    p.playInternal = true;
    const float peak = runSeconds (p, 2.0);
    std::printf ("Peak intern: %.3f, Tick %lld\n", peak, p.lastTick.load());
    CHECK (peak > 0.1f && peak <= 1.5f, "Pegel %.3f", peak);
    CHECK (p.lastTick.load() >= 14, "Sequencer bewegt sich nicht");

    // Alle Spuren stumm -> Stille
    for (int v = 0; v < t8::kVoices; ++v) p.apvts.getParameter (Trommel8Processor::muteId (v))->setValueNotifyingHost (1.0f);
    runSeconds (p, 0.2);
    CHECK (runSeconds (p, 1.0) < 1e-4f, "Mute wirkt nicht");
    // Solo Kick hebt Mute auf
    p.apvts.getParameter (Trommel8Processor::soloId (0))->setValueNotifyingHost (1.0f);
    CHECK (runSeconds (p, 1.0) > 0.05f, "Solo wirkt nicht");
    for (int v = 0; v < t8::kVoices; ++v) p.apvts.getParameter (Trommel8Processor::muteId (v))->setValueNotifyingHost (0.0f);
    p.apvts.getParameter (Trommel8Processor::soloId (0))->setValueNotifyingHost (0.0f);

    // Zufall + Länge
    p.randomize (5);
    p.apvts.getParameter (Trommel8Processor::lenId (5))->setValueNotifyingHost (p.apvts.getParameter (Trommel8Processor::lenId (5))->convertTo0to1 (7));
    CHECK (p.trackLength (5) == 7, "Länge %d", p.trackLength (5));

    // Alles zufällig: Klangregler ändern sich, Volume bleibt
    {
        auto* dec = p.apvts.getRawParameterValue (Trommel8Processor::knobId (t8::Snare, 6));
        auto* vol = p.apvts.getRawParameterValue (Trommel8Processor::levelId (t8::Snare));
        int changed = 0;
        for (int i = 0; i < 5; ++i) { const float before = dec->load(); p.randomizeAll(); changed += dec->load() != before ? 1 : 0; }
        CHECK (changed >= 4, "Alles zufällig ändert den Klang nicht");
        CHECK (std::abs (vol->load() - t8::kLevelDefault) < 1e-6f, "Volume wurde verändert");
        CHECK (runSeconds (p, 1.0) > 0.05f, "nach Zufall still");
    }

    // Zustand speichern/laden
    juce::MemoryBlock mb; p.getStateInformation (mb);
    const auto bitsBefore = p.getBits (5);
    p.clear (5);
    p.setStateInformation (mb.getData(), (int) mb.getSize());
    CHECK (p.getBits (5) == bitsBefore, "Pattern nicht wiederhergestellt");
    CHECK (p.trackLength (5) == 7, "Länge nicht wiederhergestellt");

    // Werks-Preset laden, eigenes Preset speichern und wieder einlesen
    {
        const auto& fp = t8::factoryPresets()[37];
        p.applyPreset (fp);
        CHECK (p.getBits (0) == fp.bits[0], "Preset-Muster nicht geladen");
        CHECK (std::abs (p.apvts.getRawParameterValue (Trommel8Processor::knobId (t8::Snare, 6))->load() - fp.knobs[t8::Snare][6]) < 1e-4f, "Preset-Klang nicht geladen");
        CHECK (p.presetName == juce::String (fp.name), "Preset-Name");
        CHECK (runSeconds (p, 1.0) > 0.05f, "Preset still");
        const auto f = p.saveUserPreset ("Mein Test Preset");
        CHECK (f.existsAsFile(), "eigenes Preset nicht gespeichert");
        t8::PresetData back;
        CHECK (Trommel8Processor::readPresetFile (f, back), "Preset-Datei nicht lesbar");
        bool same = true;
        for (int v = 0; v < t8::kVoices; ++v)
        {
            if (back.bits[v] != p.getBits (v) || back.len[v] != p.trackLength (v)) { same = false; std::printf ("v%d bits %x/%x len %d/%d\n", v, back.bits[v], p.getBits (v), back.len[v], p.trackLength (v)); }
            for (int k = 0; k < t8::kKnobs; ++k)
                if (std::abs (back.knobs[v][k] - fp.knobs[v][k]) >= 1e-4f) { same = false; std::printf ("v%d k%d %f/%f\n", v, k, back.knobs[v][k], fp.knobs[v][k]); }
        }
        CHECK (same, "Preset-Datei weicht ab");
        CHECK (p.userPresetFiles().size() >= 1, "Liste eigener Presets");
        f.deleteFile();
        p.applyPreset (t8::initPreset());
    }

    // Export
    Trommel8Processor::ExportOptions o; o.bars = 2;
    juce::String info;
    auto files = p.renderExport (o, info);
    std::printf ("Export: %s (%d Dateien)\n", info.toRawUTF8(), files.size());
    CHECK (files.size() == 9, "Export-Dateien: %d", files.size());
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    for (auto& f : files)
    {
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
        CHECK (r && r->lengthInSamples == 192000, "%s Länge", f.getFileName().toRawUTF8());
    }
    if (! files.isEmpty()) files[0].getParentDirectory().deleteRecursively();

    // Screenshot
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        p.playInternal = true;
        runSeconds (p, 0.3);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const juce::File out (argc > 1 ? argv[1] : "/tmp/trommel8.png");
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("Screenshot: %s\n", out.getFullPathName().toRawUTF8());
    }

    std::printf (fails ? "%d Fehler\n" : "Alle Plugin-Tests bestanden\n", fails);
    return fails ? 1 : 0;
}
