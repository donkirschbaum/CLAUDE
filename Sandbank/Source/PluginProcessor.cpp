#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace sb;

SandbankProcessor::SandbankProcessor() : AudioProcessor (BusesProperties().withInput ("Audio In", juce::AudioChannelSet::stereo(), false).withOutput ("Output", juce::AudioChannelSet::stereo(), true)), engine (std::make_unique<Engine>())
{
    static const std::pair<const char*, const char*> names[] = { { "osc", "Osc" }, { "mix", "Mixer" }, { "env", "Env" }, { "bank", "Bank" }, { "lfo1", "LFO 1" }, { "lfo2", "LFO 2" }, { "seq", "Steps" }, { "arp", "Arp" }, { "fx", "FX" }, { "main", "Main" } };
    for (int i = 0; i < NumPar; ++i)
    {
        const auto idx = (size_t) i; const auto& t = table[i]; juce::String sec; for (auto& n : names) if (juce::String (n.first) == t.sec) sec = n.second; const juce::ParameterID id (t.id, 1); const auto nm = sec + " " + t.name;
        if (i == wave) { juce::StringArray w; for (auto* s : waveNames) w.add (s); par[idx] = new juce::AudioParameterChoice (id, nm, w, 0); }
        else if (t.kind == Pick) par[idx] = new juce::AudioParameterChoice (id, nm, juce::StringArray::fromTokens (t.opt, "|", ""), (int) t.def);
        else if (t.kind == Int) par[idx] = new juce::AudioParameterInt (id, nm, (int) t.lo, (int) t.hi, (int) t.def);
        else if (t.kind == Log) par[idx] = new juce::AudioParameterFloat (id, nm, juce::NormalisableRange<float> (t.lo, t.hi, [] (float a, float b, float x) { return a * std::pow (b / a, x); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); }, [] (float a, float b, float v) { return juce::jlimit (a, b, v); }), t.def);
        else par[idx] = new juce::AudioParameterFloat (id, nm, t.lo, t.hi, t.def);
        addParameter (par[idx]); seen[idx] = -1;
    }
}
bool SandbankProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto i = l.getMainInputChannelSet(); return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (i.isDisabled() || i == juce::AudioChannelSet::stereo() || i == juce::AudioChannelSet::mono()); }
void SandbankProcessor::prepareToPlay (double sr, int n) { engine->prepare ((float) sr); in.setSize (2, juce::jmax (n, 8192)); seen.fill (-1); }

void SandbankProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), ci = getTotalNumInputChannels(); const bool useIn = ci > 0 && b.getNumChannels() >= ci && n <= in.getNumSamples(); if (useIn) for (int c = 0; c < 2; ++c) in.copyFrom (c, 0, b, juce::jmin (c, ci - 1), 0, n);
    b.clear(); if (b.getNumChannels() < 2) { midi.clear(); return; } auto& e = *engine;
    for (int i = 0; i < NumPar; ++i) if (const float x = par[(size_t) i]->getValue(); x != seen[(size_t) i]) { seen[(size_t) i] = x; e.set (i, par[(size_t) i]->convertFrom0to1 (x)); }
    bool on = false; double ppq = 0; float tp = value (bpm); const bool sync = synced(); // ohne Host-Sync laeuft das eigene Tempo
    if (sync) if (auto* h = getPlayHead()) if (auto p = h->getPosition()) { if (auto t = p->getBpm(); t && *t > 1) tp = (float) juce::jlimit (20., 400., *t); if (auto q = p->getPpqPosition()) { on = p->getIsPlaying(); ppq = *q; } }
    tempo = tp; e.p[bpm] = tp; seen[bpm] = -1; if (hostOn && ! on) inner = false; hostOn = on; // die DAW haelt auch die eigene Wiedergabe an
    e.host (on ? juce::jmax (0., ppq) : -1.); e.start (inner || on);
    { int a, x, c, y; fifo.prepareToRead (64, a, x, c, y); for (int i = 0; i < x + y; ++i) { const auto& t = taps[i < x ? a + i : c + i - x]; e.note (t.n, t.v); } fifo.finishedRead (x + y); }
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); const float* il = useIn ? in.getReadPointer (0) : nullptr; const float* ir = useIn ? in.getReadPointer (1) : nullptr; int at = 0;
    const auto run = [&] (int to) { if (to > at) { e.process (il ? il + at : nullptr, ir ? ir + at : nullptr, L + at, R + at, to - at); at = to; } };
    for (const auto m : midi)
    {
        const auto msg = m.getMessage(); run (juce::jlimit (at, n, m.samplePosition));
        if (msg.isNoteOn()) e.note (msg.getNoteNumber(), msg.getFloatVelocity()); else if (msg.isNoteOff()) e.note (msg.getNoteNumber(), 0);
        else if (msg.isPitchWheel()) e.bend = (float) (msg.getPitchWheelValue() - 8192) / 8192.f; else if (msg.isControllerOfType (1)) e.wheel = (float) msg.getControllerValue() / 127.f;
        else if (msg.isAllSoundOff()) e.kill(); else if (msg.isAllNotesOff()) e.off();
    }
    run (n); midi.clear();
}
void SandbankProcessor::note (int n, float v) { int a, x, c, y; fifo.prepareToWrite (1, a, x, c, y); if (x + y > 0) { taps[x > 0 ? a : c] = { juce::jlimit (0, 127, n), juce::jlimit (0.f, 1.f, v) }; fifo.finishedWrite (1); } }
void SandbankProcessor::setValue (int i, float v) { if (i < 0 || i >= NumPar) return; auto* q = par[(size_t) i]; const float x = q->convertTo0to1 (clampPar (i, v)); if (std::abs (x - q->getValue()) > 1e-7f) q->setValueNotifyingHost (x); }
void SandbankProcessor::gesture (int i, bool on) { if (i >= 0 && i < NumPar) { if (on) par[(size_t) i]->beginChangeGesture(); else par[(size_t) i]->endChangeGesture(); } }
void SandbankProcessor::setPattern (const juce::String& hex) { juce::MemoryBlock m; m.loadFromHexString (hex); if (m.getSize() != (size_t) PatLen) return; for (int i = 0; i < PatLen; ++i) engine->pat.put (i, (uint8_t) m[i]); ++patVersion; }
SandbankProcessor::Job SandbankProcessor::job() const
{
    Job j; for (int i = 0; i < NumPar; ++i) j.v[(size_t) i] = value (i); std::copy (engine->pat.d, engine->pat.d + PatLen, j.pat.begin()); j.tempo = synced() ? tempo.load() : value (bpm); j.bars = bars; j.v[bpm] = 0; j.v[follow] = 0;
    j.name = juce::File::createLegalFileName (juce::JSON::parse (uiInfo).getProperty ("name", "Sound").toString()).trim(); if (j.name.isEmpty()) j.name = "Sound"; return j;
}
bool SandbankProcessor::render (const Job& j, const juce::File& f, const std::function<bool()>& stop) // zweiter Durchlauf, damit Ausklaenge am Loop-Anfang stimmen
{
    const double sr = 48000; auto e = std::make_unique<Engine>(); for (int i = 0; i < NumPar; ++i) e->set (i, j.v[(size_t) i]); std::copy (j.pat.begin(), j.pat.end(), e->pat.d); e->p[bpm] = j.tempo; e->prepare ((float) sr); e->start (true);
    const int len = (int) std::lround (240. / j.tempo * j.bars * sr); juce::AudioBuffer<float> b (2, len * 2);
    for (int i = 0; i < len * 2;) { if (stop()) return false; const int n = juce::jmin (480, len * 2 - i); e->process (nullptr, nullptr, b.getWritePointer (0, i), b.getWritePointer (1, i), n); i += n; }
    f.deleteFile(); auto s = f.createOutputStream(); if (! s) return false; juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w { wav.createWriterFor (s.get(), sr, 2, 24, {}, 0) }; if (! w) return false; s.release(); return w->writeFromAudioSampleBuffer (b, len, len);
}
void SandbankProcessor::getStateInformation (juce::MemoryBlock& out)
{
    juce::ValueTree s ("SANDBANK"); for (int i = 0; i < NumPar; ++i) s.setProperty (juce::Identifier (par[(size_t) i]->getParameterID()), value (i), nullptr);
    s.setProperty ("pattern", patternHex(), nullptr); s.setProperty ("ui", uiInfo, nullptr); s.setProperty ("bars", bars.load(), nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr); juce::MemoryOutputStream m (out, false); s.writeToStream (m);
}
void SandbankProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return; const auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("SANDBANK")) return;
    for (int i = 0; i < NumPar; ++i) if (const juce::Identifier id (par[(size_t) i]->getParameterID()); s.hasProperty (id)) setValue (i, (float) s[id]);
    setPattern (s["pattern"].toString()); uiInfo = s["ui"].toString(); bars = juce::jlimit (1, 16, (int) s.getProperty ("bars", 4)); editorW = juce::jlimit (480, 2600, (int) s.getProperty ("w", 1320)); editorH = juce::jlimit (420, 1700, (int) s.getProperty ("h", 900)); ++stateVersion;
}
juce::AudioProcessorEditor* SandbankProcessor::createEditor() { return new SandbankEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SandbankProcessor(); }
