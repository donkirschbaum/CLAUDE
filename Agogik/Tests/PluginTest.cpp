// headless test: processor, state round trip, virtual port (macOS) and editor screenshots
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>

struct Counter : juce::MidiInputCallback
{
    std::atomic<int> ons { 0 }, offs { 0 };
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m) override
    {
        if (m.isNoteOn()) ++ons; else if (m.isNoteOff()) ++offs;
    }
};

static int fails = 0;
static void check (bool ok, const char* what) { std::cout << (ok ? "ok   " : "FAIL ") << what << std::endl; fails += ! ok; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    AgogikProcessor proc;
    const int bs = 512;
    proc.setPlayConfigDetails (0, 2, 48000.0, bs);
    proc.prepareToPlay (48000.0, bs);
    auto set = [&] (const juce::String& id, float v) { auto* p = proc.apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };

    int ons = 0, offs = 0;
    float peak = 0;
    auto run = [&] (int blocks, int sleepMs)
    {
        for (int i = 0; i < blocks; ++i)
        {
            juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m;
            proc.processBlock (b, m);
            for (const auto e : m) { ons += e.getMessage().isNoteOn(); offs += e.getMessage().isNoteOff(); }
            peak = juce::jmax (peak, b.getMagnitude (0, bs));
            if (sleepMs > 0) juce::Thread::sleep (sleepMs);
        }
    };
    set ("play", 1); run (400, 0);
    set ("play", 0); run (2, 0);
    check (ons > 10 && offs >= ons, "host MIDI notes, all released");
    check (peak > 0.01f && peak < 1.5f, "built-in synth audible");

    check (proc.readHead (0).loopLength == 32, "playheads follow sequence length");
    set ("seqlen", 24);
    check (proc.readHead (0).loopLength == 24, "sequence length changes loop");
    set (AgogikProcessor::headId (1, "llen"), 7);
    check (proc.readHead (1).loopLength == 7, "own loop length wins");

    proc.saveSlot (0);
    set (AgogikProcessor::headId (0, "tr"), 5);
    auto m = proc.getModel(); m.lanes[1].target = ag::LaneGate; m.lanes[1].v[3] = 0.5f; proc.setModel (m);
    juce::MemoryBlock state; proc.getStateInformation (state);
    {
        AgogikProcessor other;
        other.setStateInformation (state.getData(), (int) state.getSize());
        check (other.getModel().pattern.count == m.pattern.count && other.getModel().lanes[1].v[3] == 0.5f, "state: notes and automation");
        check ((int) other.param (AgogikProcessor::headId (0, "tr")) == 5 && other.isSlotUsed (0), "state: parameters and slots");
        check (other.loadSlot (0) && (int) other.param (AgogikProcessor::headId (0, "tr")) == 0, "slot recall");
    }

   #if JUCE_MAC
    {
        Counter counter;
        check (proc.setDestination (0, AgogikProcessor::kVirtualId, AgogikProcessor::kVirtualName), "virtual port created");
        std::unique_ptr<juce::MidiInput> in;
        for (int attempt = 0; attempt < 50 && in == nullptr; ++attempt)
        {
            juce::Thread::sleep (100);
            for (const auto& d : juce::MidiInput::getAvailableDevices())
                if (d.name.contains (AgogikProcessor::kVirtualName)) in = juce::MidiInput::openDevice (d.identifier, &counter);
        }
        check (in != nullptr, "virtual port visible");
        if (in != nullptr)
        {
            in->start();
            ons = 0; set ("play", 1); run (400, 10);
            const int got = counter.ons.load();
            set ("play", 0); run (2, 0); juce::Thread::sleep (500);
            std::cout << "port note-ons " << got << ", note-offs " << counter.offs.load() << ", host " << ons << std::endl;
            check (got > 10 && counter.offs.load() >= got && ons == 0, "MIDI arrives on CoreMIDI port only");
            in->stop();
        }
        proc.setDestination (0, {}, {});
    }
   #endif

    if (argc > 1)
    {
        const juce::File dir (juce::String::fromUTF8 (argv[1]));
        set ("seqlen", 32); set (AgogikProcessor::headId (1, "llen"), 0);
        set ("play", 1); run (130, 0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto shot = [&] (const char* name)
        {
            juce::PNGImageFormat png;
            auto f = dir.getChildFile (name); f.deleteFile();
            juce::FileOutputStream os (f);
            png.writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), os);
        };
        shot ("screenshot.png");
        static_cast<AgogikEditor*> (ed.get())->showSettings (true);
        shot ("settings.png");
    }
    std::cout << (fails ? "failed" : "all plugin tests passed") << std::endl;
    return fails ? 1 : 0;
}
