// Headless: Prozessor mit eigener Uhr und simuliertem Host, WAV, MIDI-Export, Zustand, Screenshot.
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
#include <set>
#define CHECK(x) do { if (! (x)) { std::cout << "FEHLER Zeile " << __LINE__ << ": " #x << std::endl; return 1; } } while (0)

struct Host : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setBpm (128.0); i.setIsPlaying (on); i.setPpqPosition (ppq); return i;
    }
    bool on = false; double ppq = 0;
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File (argc > 1 ? argv[1] : "/tmp");
    TraubeProcessor proc; const double sr = 48000; const int bs = 480;
    proc.setPlayConfigDetails (0, 2, sr, bs); proc.prepareToPlay (sr, bs);
    std::map<int, int> held; int ons = 0; float peak = 0;
    juce::AudioBuffer<float> rec (2, (int) sr * 40); rec.clear(); int pos = 0;
    auto run = [&] (int blocks, juce::MidiBuffer in = {})
    {
        for (int k = 0; k < blocks; ++k)
        {
            juce::AudioBuffer<float> b (2, bs); auto m = in; in.clear();
            proc.processBlock (b, m);
            for (const auto e : m) { const auto x = e.getMessage(); if (x.isNoteOn()) { ++ons; ++held[x.getNoteNumber()]; } else if (x.isNoteOff()) --held[x.getNoteNumber()]; }
            peak = std::max (peak, b.getMagnitude (0, bs));
            if (pos + bs <= rec.getNumSamples()) { for (int c = 0; c < 2; ++c) rec.copyFrom (c, pos, b, c, 0, bs); pos += bs; }
        }
    };
    auto clean = [&] { for (auto& [n, c] : held) if (c != 0) return false; return true; };

    run (50); CHECK (ons == 0 && peak < 1e-6f);
    proc.preview (1); run (100); CHECK (ons == 5 && clean());            // Fmaj9: Bass + 4 Töne
    proc.set ("play", 1);
    for (int s = 0; s < 4; ++s) { proc.set ("sound", (float) s); run (400); }
    proc.set ("play", 0); run (1); CHECK (clean() && ons > 100 && peak > 0.05f && peak <= 1.5f);
    std::cout << "Noten " << ons << ", Spitze " << peak << std::endl;

    // Host läuft: 4 Takte, dann Schleifensprung zurück, live am Pattern drehen
    Host h; proc.setPlayHead (&h); h.on = true; ons = 0;
    const auto p = traube::build (proc.getSettings()); int expect = 0;
    for (int i = 0; i < p.count; ++i) expect += p.chords[(size_t) p.events[(size_t) i].chord].count;
    proc.set ("strum", 0);
    while (h.ppq < 16 - 1e-9) { run (1); h.ppq += 128.0 / 60 * bs / sr; }
    CHECK (ons == expect); CHECK (proc.hasHostTempo());
    for (int r = 0; r < 40; ++r)
    {
        h.ppq = r % 5; proc.rollHarmony(); proc.rollRhythm(); proc.toggleStep (r % 3, r % 16); proc.set ("density", (float) (1 + r % 16));
        juce::MidiBuffer in; in.addEvent (juce::MidiMessage::noteOn (1, 55 + r % 12, (juce::uint8) 100), 3);
        run (1, in); for (int i = 0; i < 30; ++i) { h.ppq += 128.0 / 60 * bs / sr; run (1); }
    }
    h.on = false; run (1); CHECK (clean()); run (600);
    CHECK (rec.getMagnitude (pos - bs, bs) < 1e-3f || pos + bs > rec.getNumSamples());

    // Zustand und Speicherplätze
    proc.storeSlot (2); const auto want = proc.getSettings();
    juce::MemoryBlock mb; proc.getStateInformation (mb);
    TraubeProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    CHECK (q.getSettings() == want && q.getSlot (2).valid && ! q.getSlot (1).valid);
    q.rollRhythm(); q.rollHarmony(); CHECK (q.getSettings() != want); q.applySnapshot (q.getSlot (2)); CHECK (q.getSettings() == want);
    q.setStateInformation ("kaputt", 6); CHECK (q.getSettings() == want);

    // Random All: alles ändert sich, Tempo und Lautstärke bleiben, Zurück stellt alles her; Dauerlauf ohne Hänger
    {
        const auto before = proc.takeSnapshot(); const float bpm = proc.get ("bpm"), vol = proc.get ("volume");
        std::vector<std::set<float>> seen (before.values.size());
        h.on = true; h.ppq = 0;
        for (int r = 0; r < 200; ++r)
        {
            proc.randomAll(); const auto s = proc.takeSnapshot();
            for (size_t i = 0; i < seen.size(); ++i) seen[i].insert (s.values[i]);
            for (int i = 0; i < 12; ++i) { run (1); h.ppq += 128.0 / 60 * bs / sr; }
        }
        for (auto& x : seen) CHECK (x.size() > 1);
        h.on = false; run (1); CHECK (clean() && std::isfinite (peak) && peak <= 1.6f);
        CHECK (proc.get ("bpm") == bpm && proc.get ("volume") == vol);
        proc.applySnapshot (before); { const auto a = proc.takeSnapshot(); float d = 0; for (size_t i = 0; i < a.values.size(); ++i) d = std::max (d, std::abs (a.values[i] - before.values[i]));
          std::cout << "Abweichung nach Undo " << d << std::endl; CHECK (a.sameAs (before)); }
    }
    // Speicherplatz aus 1.0 (ohne Klang) lässt den aktuellen Klang stehen
    {
        auto x = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        for (auto* s : x->getChildWithTagNameIterator ("SLOT")) for (auto* a : { "sound", "cutoff", "decay", "release", "chorus", "reverb" }) s->removeAttribute (a);
        juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*x, old);
        TraubeProcessor o; o.setStateInformation (old.getData(), (int) old.getSize()); o.set ("sound", 2);
        o.applySnapshot (o.getSlot (2)); CHECK (o.get ("sound") == 2 && o.getSettings() == want);
    }

    // MIDI-Export: Akkorde + Bass = Alles, keine Überlappung, Länge 4 Takte
    int counts[3]; int k = 0;
    for (auto part : { TraubeProcessor::Part::All, TraubeProcessor::Part::Chords, TraubeProcessor::Part::Bass })
    {
        juce::MemoryOutputStream o; proc.makeMidiFile (part).writeTo (o, 0);
        juce::MemoryInputStream in (o.getData(), o.getDataSize(), false); juce::MidiFile f; CHECK (f.readFrom (in));
        std::map<int, int> a; int n = 0;
        for (auto* e : *f.getTrack (0)) { const auto& m = e->message; if (m.isNoteOn()) { ++n; CHECK (++a[m.getNoteNumber()] == 1); } else if (m.isNoteOff()) CHECK (--a[m.getNoteNumber()] == 0); }
        CHECK (f.getTrack (0)->getEndTime() == 16 * 960); counts[k++] = n;
    }
    CHECK (counts[0] == counts[1] + counts[2] && counts[2] > 0);
    const auto file = proc.exportMidi (TraubeProcessor::Part::All); CHECK (file.existsAsFile()); file.deleteFile();

    juce::WavAudioFormat wav; auto wf = dir.getChildFile ("traube_demo.wav"); wf.deleteFile();
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (wf), sr, 2, 24, {}, 0)); w->writeFromAudioSampleBuffer (rec, 0, pos); w.reset();

    TraubeProcessor v; v.setPlayConfigDetails (0, 2, sr, bs); v.prepareToPlay (sr, bs); v.storeSlot (0); v.set ("play", 1); v.setPlayHead (&h);
    for (int i = 0; i < 62; ++i) { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; v.processBlock (b, m); }
    std::unique_ptr<juce::AudioProcessorEditor> ed (v.createEditor());
    const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
    auto pf = dir.getChildFile ("traube_ui.png"); pf.deleteFile(); { juce::FileOutputStream os (pf); juce::PNGImageFormat().writeImageToStream (img, os); }
    ed.reset();
    std::cout << "Plugintest bestanden" << std::endl;
    return 0;
}
