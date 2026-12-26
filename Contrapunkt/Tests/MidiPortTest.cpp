// macOS end-to-end test: play through the virtual CoreMIDI port and count what arrives.
#include "PluginProcessor.h"
#include <iostream>

struct Counter : juce::MidiInputCallback
{
    std::atomic<int> ons { 0 }, offs { 0 };
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m) override
    {
        if (m.isNoteOn()) ++ons;
        else if (m.isNoteOff()) ++offs;
    }
};

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    Counter counter;
    ContrapunktProcessor proc;
    const int bs = 512;
    proc.setPlayConfigDetails (0, 2, 48000.0, bs);
    proc.prepareToPlay (48000.0, bs);

    if (! proc.setMidiOutput (ContrapunktProcessor::kVirtualPortId, "Contrapunkt Out"))
    { std::cout << "could not create virtual port" << std::endl; return 1; }

    std::unique_ptr<juce::MidiInput> in;
    for (int attempt = 0; attempt < 50 && in == nullptr; ++attempt)
    {
        juce::Thread::sleep (100);
        for (const auto& d : juce::MidiInput::getAvailableDevices())
            if (d.name.contains ("Contrapunkt Out")) in = juce::MidiInput::openDevice (d.identifier, &counter);
    }
    if (in == nullptr) { std::cout << "virtual port not visible as input" << std::endl; return 1; }
    in->start();

    proc.apvts.getParameter ("play")->setValueNotifyingHost (1.0f);
    int hostNotes = 0;
    for (int i = 0; i < 400; ++i) // about 4 s in real time
    {
        juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m;
        proc.processBlock (b, m);
        for (const auto e : m) hostNotes += e.getMessage().isNoteOn();
        juce::Thread::sleep (10);
    }
    const int received = counter.ons.load();
    proc.apvts.getParameter ("play")->setValueNotifyingHost (0.0f);
    { juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer m; proc.processBlock (b, m); }
    juce::Thread::sleep (500);

    std::cout << "received note-ons " << received << ", note-offs " << counter.offs.load() << ", host note-ons " << hostNotes << std::endl;
    in->stop();
    return (received > 10 && counter.offs.load() >= received && hostNotes == 0) ? 0 : 1;
}
