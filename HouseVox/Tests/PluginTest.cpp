// Prueft die Plugin-Huelle ohne DAW: Loop annehmen, Host-Sync, Export, Speichern/Laden.
#include "PluginProcessor.h"
#include <iostream>

#define CHECK(x) do { if (! (x)) { std::cerr << "FEHLER Zeile " << __LINE__ << ": " #x << std::endl; return 1; } } while (false)

struct Head : juce::AudioPlayHead
{
    double ppq = 0.0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setBpm (124.0); i.setPpqPosition (ppq); i.setIsPlaying (playing); return i;
    }
};

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    HouseVoxProcessor p;
    Head head;
    p.setPlayHead (&head);
    p.prepareToPlay (48000.0, 512);

    // Loop: linke Haelfte still, rechte Haelfte 0.5
    const int frames = 48000;
    juce::MemoryOutputStream pcm;
    for (int i = 0; i < frames; ++i) { pcm.writeShort (i < frames / 2 ? 0 : 16384); pcm.writeShort (i < frames / 2 ? 0 : 16384); }
    auto* d = new juce::DynamicObject();
    d->setProperty ("sr", 48000); d->setProperty ("bars", 1); d->setProperty ("bpm", 124);
    d->setProperty ("pcm", juce::Base64::toBase64 (pcm.getData(), pcm.getDataSize()));
    p.handleUiEvent ("loop", juce::var (d));

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    p.processBlock (buffer, midi);
    CHECK (buffer.getMagnitude (0, 512) == 0.0f);          // ohne Sync/Play still

    auto* s = new juce::DynamicObject(); s->setProperty ("on", true);
    p.handleUiEvent ("sync", juce::var (s));
    head.ppq = 3.0; p.processBlock (buffer, midi);
    CHECK (std::abs (buffer.getSample (0, 0) - 0.5f) < 0.01f);   // Beat 4 = zweite Haelfte
    head.ppq = 4.0; p.processBlock (buffer, midi);
    CHECK (buffer.getMagnitude (0, 512) == 0.0f);          // neuer Takt = Loop-Anfang
    head.playing = false; p.processBlock (buffer, midi);
    CHECK (! p.isRunning());

    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("hvox-test");
    const auto wav = p.exportLoop (folder);
    CHECK (wav.existsAsFile() && wav.getSize() > frames * 6);
    folder.deleteRecursively();

    auto* st = new juce::DynamicObject(); st->setProperty ("json", "{\"a\":1}");
    p.handleUiEvent ("state", juce::var (st));
    juce::MemoryBlock block;
    p.getStateInformation (block);
    HouseVoxProcessor q;
    q.setStateInformation (block.getData(), (int) block.getSize());
    CHECK (q.getUiState() == "{\"a\":1}");
    juce::MemoryBlock again;
    q.getStateInformation (again);
    CHECK (again.getSize() == block.getSize());

    std::cout << "Plugin-Test bestanden" << std::endl;
    return 0;
}
