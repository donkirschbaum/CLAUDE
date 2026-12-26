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

    // external MIDI output (virtual port): host MIDI and synth must be silent, then restore
    {
        const bool ok = proc.setMidiOutput (ContrapunktProcessor::kVirtualPortId, "Contrapunkt Out");
        proc.apvts.getParameter ("play")->setValueNotifyingHost (1.0f);
        int hostEvents = 0; float lastPeak = 0;
        for (int i = 0; i < 600; ++i) { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; proc.processBlock (b, m); hostEvents += m.getNumEvents(); if (i > 500) lastPeak = std::max (lastPeak, b.getMagnitude (0, bs)); }
        juce::MemoryBlock st; proc.getStateInformation (st);
        ContrapunktProcessor p3; p3.setStateInformation (st.getData(), (int) st.getSize());
        std::cout << "virtual port opened=" << ok << " external=" << proc.isExternalOutputActive() << " hostEvents=" << hostEvents
                  << " synthPeak=" << lastPeak << " restored=" << p3.getMidiOutputId() << std::endl;
        proc.setMidiOutput ({}, {});
        int after = 0;
        for (int i = 0; i < 300; ++i) { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; proc.processBlock (b, m); after += m.getNumEvents(); }
        std::cout << "back to internal: external=" << proc.isExternalOutputActive() << " hostEvents=" << after << std::endl;
        proc.apvts.getParameter ("play")->setValueNotifyingHost (0.0f);
    }
    if (auto* e2 = proc.createEditor())
    {
        std::unique_ptr<juce::AudioProcessorEditor> holder (e2);
        holder->setSize (1100, 720);
        for (auto* c : holder->getChildren())
            if (auto* sp = dynamic_cast<SettingsPage*> (c)) { sp->refresh(); sp->setVisible (true); sp->toFront (false); }
        auto simg = holder->createComponentSnapshot (holder->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat spng; auto sf = outDir.getChildFile ("contrapunkt_setup.png"); sf.deleteFile();
        juce::FileOutputStream sos (sf); spng.writeImageToStream (simg, sos);
    }

    // slots, matrix, random, state
    {
        auto set = [&] (const juce::String& id, float v) { auto* q = proc.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        auto val = [&] (const juce::String& id) { return proc.apvts.getRawParameterValue (id)->load(); };
        const auto patA = proc.getPattern();
        set (ContrapunktProcessor::matrixId (0, 0, 1), 0.5f);
        proc.saveSlot (0);
        cp::Pattern patB; patB.lengthSteps = 16; patB.add ({ 0, 2, 48, 100 }); proc.setPattern (patB, true);
        set (ContrapunktProcessor::matrixId (0, 0, 1), -0.25f);
        for (int i = 0; i < 4; ++i) proc.randomizePlayhead (i);
        proc.saveSlot (63);
        const float rateB = val ("ph1_rate");
        const bool okA = proc.loadSlot (0) && proc.getPattern().count == patA.count && (int) val ("length") == patA.lengthSteps
                      && std::abs (val (ContrapunktProcessor::matrixId (0, 0, 1)) - 0.5f) < 1e-3f;
        juce::MemoryBlock st; proc.getStateInformation (st);
        ContrapunktProcessor p4; p4.setStateInformation (st.getData(), (int) st.getSize());
        const bool okB = p4.isSlotUsed (0) && p4.isSlotUsed (63) && ! p4.isSlotUsed (1) && p4.loadSlot (63)
                      && p4.getPattern().count == 1 && p4.apvts.getRawParameterValue ("ph1_rate")->load() == rateB;
        std::cout << "slots: recall=" << okA << " persisted=" << okB << std::endl;
        if (! okA || ! okB) return 1;

        // some modulation for the screenshots
        set (ContrapunktProcessor::matrixId (1, 1, 0), 0.3f);
        set (ContrapunktProcessor::matrixId (2, 2, 2), -0.6f);
        set (ContrapunktProcessor::matrixId (3, 0, 3), 0.8f);
        // release notes still held from the previous section before counting
        { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; proc.processBlock (b, m); }
        proc.apvts.getParameter ("play")->setValueNotifyingHost (1.0f);
        int on = 0, off = 0;
        for (int i = 0; i < 1500; ++i) { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; proc.processBlock (b, m); for (const auto e : m) { on += e.getMessage().isNoteOn(); off += e.getMessage().isNoteOff(); } }
        proc.apvts.getParameter ("play")->setValueNotifyingHost (0.0f);
        { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; proc.processBlock (b, m); for (const auto e : m) off += e.getMessage().isNoteOff(); }
        std::cout << "modulated run: ons=" << on << " offs=" << off << std::endl;
        if (on != off || on == 0) return 1;
        auto fm = proc.exportMidi (-1);
        std::cout << "modulated export: " << fm.getFileName() << " " << fm.getSize() << " bytes" << std::endl;
        proc.apvts.getParameter ("play")->setValueNotifyingHost (1.0f);
        for (int i = 0; i < 130; ++i) { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; proc.processBlock (b, m); }
        std::unique_ptr<juce::AudioProcessorEditor> e3 (proc.createEditor());
        for (int page = 0; page < 2; ++page)
        {
            for (auto* c : e3->getChildren())
                if (auto* tb = dynamic_cast<juce::TextButton*> (c))
                    if (tb->getButtonText() == (page ? "LFO + Matrix" : "Playheads")) tb->onClick();
            auto im = e3->createComponentSnapshot (e3->getLocalBounds(), true, 1.0f);
            juce::PNGImageFormat pf2; auto f3 = outDir.getChildFile (page ? "ui_lfo.png" : "ui_heads.png"); f3.deleteFile();
            juce::FileOutputStream o (f3); pf2.writeImageToStream (im, o);
        }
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
