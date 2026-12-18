// Plugin-Test: Zustand, Presets, Import aus ZIP, MIDI, Screenshots. Aufruf: VierklangTest <ausgabeordner>
#include "PluginEditor.h"
#include <iostream>
static int fails = 0; static void check(bool b, const char* w) { if (!b) { ++fails; std::cout << "FEHLER " << w << "\n"; } }
static void shot(juce::AudioProcessorEditor& e, const juce::File& f) { juce::MessageManager::getInstance()->runDispatchLoopUntil(120); auto im = e.createComponentSnapshot(e.getLocalBounds(), true, 1.f); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); }
int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File out(argc > 1 ? juce::String(argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName()); VierklangProcessor p; p.setRateAndBufferSizeDetails(48000, 512); p.prepareToPlay(48000, 512);
    juce::AudioBuffer<float> b(2, 512); auto run = [&](int n, std::initializer_list<int> on = {}, std::initializer_list<int> off = {}) { float pk = 0; for (int i = 0; i < n; ++i) { juce::MidiBuffer m; if (!i) { for (int k : on) m.addEvent(juce::MidiMessage::noteOn(1, k, .8f), 10); for (int k : off) m.addEvent(juce::MidiMessage::noteOff(1, k), 0); } b.clear(); p.processBlock(b, m); pk = juce::jmax(pk, b.getMagnitude(0, 512)); } return pk; };
    check(run(60, { 60, 64 }) > .02f, "Ton"); run(20, {}, { 60, 64 });
    p.setCurrentProgram(96); juce::MemoryBlock a, c; p.getStateInformation(a); const auto before = p.currentPatch(); p.setCurrentProgram(3); p.setStateInformation(a.getData(), (int)a.getSize()); const auto after = p.currentPatch(); bool same = before.name == after.name; for (int i = 0; i < vk::NUM_PARAMS; ++i) same &= std::abs(before.p[i] - after.p[i]) < 2e-3f; for (int s = 0; s < 16; ++s) same &= before.seq.note[s][0] == after.seq.note[s][0] && before.seq.vel[s][0] == after.seq.vel[s][0] && std::abs(before.seq.lval[0][s] - after.seq.lval[0][s]) < 1e-3f; check(same, "Zustand");
    { // selbst erzeugtes Archiv importieren
        juce::MemoryBlock mb(1024, true); auto* d = (char*)mb.getData(); memcpy(d, "PROG", 4); memcpy(d + 4, "Archivtest", 10); d[21] = 4; d[60] = (char)255; d[61] = 3; juce::ZipFile::Builder z; z.addEntry(new juce::MemoryInputStream(mb, true), 9, "Prog_000.prog_bin", juce::Time()); z.addEntry(new juce::MemoryInputStream(mb, true), 9, "Prog_001.prog_bin", juce::Time());
        const auto f = juce::File::createTempFile("mnlgxdlib"); { juce::FileOutputStream o(f); z.writeToStream(o, nullptr); } const auto msg = p.importFiles({ f.getFullPathName() }); std::cout << msg << "\n"; check(msg.startsWith("2 "), "Import"); check(p.patchName == "Archivtest", "Importname"); VierklangProcessor::userDir().getChildFile(f.getFileNameWithoutExtension()).deleteRecursively(); f.deleteFile(); }
    p.setCurrentProgram(0); p.setCurrentProgram(64); p.setCurrentProgram(96); std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); e->setSize(VierklangEditor::W, VierklangEditor::H); run(120, { 64 }); shot(*e, out.getChildFile("ui1.png"));
    static_cast<VierklangEditor*>(e.get())->setLane(0); shot(*e, out.getChildFile("ui2.png")); p.setCurrentProgram(34); static_cast<VierklangEditor*>(e.get())->setLane(-1); run(60, { 48, 55, 60, 64 }); shot(*e, out.getChildFile("ui3.png")); e->setSize(VierklangEditor::W * 6 / 10, VierklangEditor::H * 6 / 10); shot(*e, out.getChildFile("ui4.png"));
    std::cout << (fails ? "Plugin-Test fehlgeschlagen\n" : "Plugin-Test bestanden\n"); return fails;
}
