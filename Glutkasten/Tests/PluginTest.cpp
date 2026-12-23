#include "PluginProcessor.h"
#include <cstdio>
using namespace glut;
static int bad = 0; static void ok (bool c, const char* t) { std::printf ("%s %s\n", c ? "ok    " : "FEHLER", t); if (! c) ++bad; }
int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    GlutProcessor p; p.prepareToPlay (48000, 512); juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    p.playReq = 1; float pk = 0; for (int i = 0; i < 300; ++i) { p.processBlock (b, m); pk = juce::jmax (pk, b.getMagnitude (0, 512)); }
    ok (pk > .05f && pk <= 1.f, "spielt");
    p.command (opRNDALL, 0, 0, 0, 0, 7); p.command (opSTEP, 3, 5, fON, 2, 0); p.command (opSET, gROOT, 0, 0, 4, 0);
    p.setSample (6, std::vector<float> (1000, .5f), 44100); p.kit = 12;
    juce::MemoryBlock d; p.getStateInformation (d); GlutProcessor q; q.setStateInformation (d.getData(), (int) d.getSize());
    auto a = p.snapshot(), c = q.snapshot(); bool same = std::memcmp (a->S, c->S, sizeof a->S) == 0; for (int i = 0; i < NP; ++i) same = same && std::abs (a->P[i] - c->P[i]) < 1e-3f;
    ok (same && q.hasSample (6) && q.kit == 12, "Speichern und Laden");
    std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
