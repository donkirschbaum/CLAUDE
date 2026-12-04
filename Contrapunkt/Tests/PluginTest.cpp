// Headless test: run the processor with the internal clock, write a WAV + editor screenshot.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto outDir = juce::File (argc > 1 ? argv[1] : "/tmp");

    ContrapunktProcessor proc;
    const double sr = 48000; const int bs = 512;
    proc.setPlayConfigDetails (0, 2, sr, bs);
    proc.prepareToPlay (sr, bs);
    proc.apvts.getParameter ("play")->setValueNotifyingHost (1.0f);

    juce::AudioBuffer<float> all (2, (int) (sr * 12));
    all.clear();
    int ons = 0, offs = 0; float peak = 0;
    std::map<int,int> bal;
    for (int pos = 0; pos + bs <= all.getNumSamples(); pos += bs)
    {
        juce::AudioBuffer<float> buf (2, bs);
        juce::MidiBuffer midi;
        proc.processBlock (buf, midi);
        for (const auto m : midi)
        {
            auto msg = m.getMessage();
            if (msg.isNoteOn()) { ++ons; bal[msg.getChannel()*128+msg.getNoteNumber()]++; }
            else if (msg.isNoteOff()) { ++offs; bal[msg.getChannel()*128+msg.getNoteNumber()]--; }
        }
        for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, bs);
        peak = std::max (peak, buf.getMagnitude (0, bs));
    }
    // stop -> all notes off
    proc.apvts.getParameter ("play")->setValueNotifyingHost (0.0f);
    { juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi; proc.processBlock (buf, midi);
      for (const auto m : midi) { auto msg = m.getMessage(); if (msg.isNoteOff()) { ++offs; bal[msg.getChannel()*128+msg.getNoteNumber()]--; } } }
    int unbalanced = 0; for (auto& [k,v] : bal) if (v != 0) ++unbalanced;

    std::cout << "note-ons " << ons << ", note-offs " << offs << ", unbalanced pitches " << unbalanced
              << ", peak " << peak << std::endl;

    juce::WavAudioFormat wav;
    auto f = outDir.getChildFile ("contrapunkt_demo.wav"); f.deleteFile();
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0));
    w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
    w.reset();

    // state round trip
    juce::MemoryBlock mb; proc.getStateInformation (mb);
    ContrapunktProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
    std::cout << "state roundtrip notes: " << proc.getPattern().count << " -> " << p2.getPattern().count << std::endl;

    // MIDI export
    {
        auto fAll = proc.exportMidi (-1);
        juce::FileInputStream in (fAll); juce::MidiFile mf; mf.readFrom (in);
        std::cout << "export all: " << fAll.getFileName() << " tracks=" << mf.getNumTracks();
        for (int t = 1; t < mf.getNumTracks(); ++t)
        {
            int on = 0, off = 0; for (auto* ev : *mf.getTrack (t)) { on += ev->message.isNoteOn(); off += ev->message.isNoteOff(); }
            std::cout << " [T" << t << " on=" << on << " off=" << off << " end=" << mf.getTrack (t)->getEndTime() / 3840.0 << " bars]";
        }
        std::cout << std::endl;
        auto f2 = proc.exportMidi (3);
        juce::FileInputStream in2 (f2); juce::MidiFile m2; m2.readFrom (in2);
        std::cout << "export P4: tracks=" << m2.getNumTracks() << " events=" << m2.getTrack (1)->getNumEvents() << std::endl;
    }

    // screenshot while "running"
    proc.apvts.getParameter ("play")->setValueNotifyingHost (1.0f);
    for (int i = 0; i < 200; ++i) { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; proc.processBlock (b, m); }
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    ed->setSize (1100, 720);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    juce::PNGImageFormat png; auto pf = outDir.getChildFile ("contrapunkt_ui.png"); pf.deleteFile();
    juce::FileOutputStream os (pf); png.writeImageToStream (img, os);
    ed.reset();
    proc.releaseResources();
    return (ons > 20 && unbalanced == 0 && peak > 0.01f) ? 0 : 1;
}
