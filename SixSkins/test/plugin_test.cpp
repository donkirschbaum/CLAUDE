// Headless check of the plug-in wrapper: host sync, state recall, sample recall, bounce
#define createPluginFilter createPluginFilter_unused
#include "../plugin/Plugin.cpp"
#undef createPluginFilter
struct PH : juce::AudioPlayHead { double ppq = 0, bpm = 140; bool on = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm(bpm); p.setPpqPosition(ppq); p.setIsPlaying(on); return p; } };
#define CHECK(n, c) printf("%s %s\n", (c) ? "PASS" : "FAIL", n)
int main() {
  juce::ScopedJuceInitialiser_GUI gui; SixSkins a; PH ph; a.setPlayHead(&ph); a.setPlayConfigDetails(0, 2, 48000, 512); a.enableAllBuses(); a.prepareToPlay(48000, 512);
  auto par = [&](SixSkins& s, const char* id) -> Param* { for (auto* p : s.ps) if (p->paramID == id) return p; return nullptr; };
  par(a, "g_host")->v = 1; par(a, "g_gamt")->v = 0; for (int t = 1; t <= 6; t++) par(a, ("t" + String(t) + "_a_human").toRawUTF8())->v = 0;
  juce::AudioBuffer<float> b(a.getTotalNumOutputChannels(), 512); juce::MidiBuffer m; double err = 0, pk = 0; int n = 0;
  for (int i = 0; i < 600; i++) { a.processBlock(b, m); for (int e = 0; e < a.core->nev; e++) { double q = ph.ppq + a.core->ev[e].off / 48000.0 * ph.bpm / 60, g = q / .25; err = std::max(err, std::abs(g - std::round(g)) * .25 / ph.bpm * 60 * 48000); n++; } pk = std::max(pk, (double)b.getMagnitude(0, 512)); ph.ppq += 512 / 48000.0 * ph.bpm / 60; if (i == 300) ph.ppq = 4; }
  printf("%d hits, worst offset from host grid %.2f samples, peak %.2f, %d outputs\n", n, err, pk, b.getNumChannels()); CHECK("host sync incl. loop jump", n > 100 && err < 2); CHECK("separate outputs", b.getNumChannels() == 16);
  ph.on = false; a.processBlock(b, m); int before = a.core->nev; a.processBlock(b, m); CHECK("stops with host", before == 0 && a.core->nev == 0);
  m.addEvent(juce::MidiMessage::noteOn(1, 37, .9f), 0); a.processBlock(b, m); CHECK("MIDI note plays track 2", a.core->nev == 1 && a.core->ev[0].track == 1);
  auto* o = new juce::DynamicObject(); std::vector<int16_t> pcm(4800, 9000); o->setProperty("b", juce::Base64::toBase64(pcm.data(), 9600)); o->setProperty("ch", 1); o->setProperty("sr", 44100); o->setProperty("root", 57.0); o->setProperty("name", "x"); o->setProperty("id", "u1"); a.setSample(2, SixSkins::decode(var(o)));
  par(a, "t2_tune")->v = 61.5f; a.steps[70] = 12345u | 1u; juce::MemoryBlock mb; a.getStateInformation(mb); SixSkins c; c.setStateInformation(mb.getData(), (int)mb.getSize());
  bool same = true; for (size_t i = 0; i < a.ps.size(); i++) same &= std::abs(a.ps[i]->v - c.ps[i]->v) < 1e-3f * (1 + std::abs(a.ps[i]->v.load())); for (int i = 0; i < NS; i++) same &= a.steps[i] == c.steps[i]; CHECK("state recall", same); CHECK("sample recall", c.smp[2] && c.smp[2]->d == a.smp[2]->d && c.smp[2]->root == 57);
  for (int w = 0; w < 3; w++) { auto f = a.bounce(w); printf("bounce %d: %d files, %s %lld bytes\n", w, f.size(), f[0].getFileName().toRawUTF8(), (long long)f[0].getSize()); if (w == 0) { juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(f[0])); CHECK("bounce length follows host tempo", r && std::abs(r->lengthInSamples - 16 * 60 / 140. * 48000) < 1); } else CHECK("bounce files", f.size() == (w == 1 ? 7 : 1)); }
}
