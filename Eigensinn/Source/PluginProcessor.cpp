#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace es;

EigensinnProcessor::EigensinnProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), engine (std::make_unique<Engine>())
{
    static const std::pair<const char*, const char*> names[] = { { "mod", "Mod Osc" }, { "osc", "Osc" }, { "gate", "Gate" }, { "env", "Env" }, { "cyc", "Cycler" }, { "xlfo", "XLFO" }, { "seq", "Seq" }, { "fx", "FX" }, { "main", "Main" } };
    for (int i = 0; i < NumPar; ++i)
    {
        const auto idx = (size_t) i;
        if (i >= matrix)
        {
            const int s = (i - matrix) / Dst, d = (i - matrix) % Dst; const auto& t = table[dstPar[d]]; juce::String sec; for (auto& n : names) if (juce::String (n.first) == t.sec) sec = n.second;
            par[idx] = new juce::AudioParameterFloat (juce::ParameterID ("m_" + juce::String (s) + "_" + t.id, 1), juce::String (srcName[s]) + " > " + sec + " " + t.name, -1.f, 1.f, 0.f);
        }
        else
        {
            const auto& t = table[i]; juce::String sec; for (auto& n : names) if (juce::String (n.first) == t.sec) sec = n.second; const juce::ParameterID id (t.id, 1); const auto nm = sec + " " + t.name;
            if (t.kind == Pick) par[idx] = new juce::AudioParameterChoice (id, nm, juce::StringArray::fromTokens (t.opt, "|", ""), (int) t.def);
            else if (t.kind == Int) par[idx] = new juce::AudioParameterInt (id, nm, (int) t.lo, (int) t.hi, (int) t.def);
            else if (t.kind == Log) par[idx] = new juce::AudioParameterFloat (id, nm, juce::NormalisableRange<float> (t.lo, t.hi, [] (float a, float b, float x) { return a * std::pow (b / a, x); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); }, [] (float a, float b, float v) { return juce::jlimit (a, b, v); }), t.def);
            else par[idx] = new juce::AudioParameterFloat (id, nm, t.lo, t.hi, t.def);
        }
        addParameter (par[idx]); seen[idx] = -1;
    }
}
bool EigensinnProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
void EigensinnProcessor::prepareToPlay (double sr, int) { engine->prepare ((float) sr); seen.fill (-1); }

void EigensinnProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; b.clear(); if (b.getNumChannels() < 2) { midi.clear(); return; } auto& e = *engine; const int n = b.getNumSamples();
    for (int i = 0; i < NumPar; ++i) if (const float x = par[(size_t) i]->getValue(); x != seen[(size_t) i]) { seen[(size_t) i] = x; e.set (i, par[(size_t) i]->convertFrom0to1 (x)); }
    bool on = false; double ppq = 0; float tp = value (bpm); const bool sync = synced(); // ohne Host-Sync laeuft das eigene Tempo
    if (sync) if (auto* h = getPlayHead()) if (auto p = h->getPosition()) { if (auto t = p->getBpm(); t && *t > 1) tp = (float) juce::jlimit (20., 400., *t); if (auto q = p->getPpqPosition()) { on = p->getIsPlaying(); ppq = *q; } }
    tempo = tp; e.p[bpm] = tp; seen[bpm] = -1; if (hostOn && ! on) inner = false; hostOn = on; // die DAW haelt auch die eigene Wiedergabe an
    e.start (inner || on); e.host (on ? std::max (0., ppq) : -1.);
    { int a, x, c, y; fifo.prepareToRead (64, a, x, c, y); for (int i = 0; i < x + y; ++i) { const auto& t = taps[i < x ? a + i : c + i - x]; e.note (t.n, t.v); } fifo.finishedRead (x + y); }
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage(); const int to = juce::jlimit (at, n, m.samplePosition); if (to > at) { e.process (L + at, R + at, to - at); at = to; }
        if (msg.isNoteOn()) e.note (msg.getNoteNumber(), msg.getFloatVelocity()); else if (msg.isNoteOff()) e.note (msg.getNoteNumber(), 0);
        else if (msg.isPitchWheel()) e.bendV = (float) (msg.getPitchWheelValue() - 8192) / 8192.f; else if (msg.isChannelPressure()) e.press = (float) msg.getChannelPressureValue() / 127.f; else if (msg.isControllerOfType (1)) e.press = (float) msg.getControllerValue() / 127.f;
        else if (msg.isAllSoundOff()) e.kill(); else if (msg.isAllNotesOff()) e.off();
    }
    if (n > at) e.process (L + at, R + at, n - at); midi.clear();
}
void EigensinnProcessor::note (int n, float v) { int a, x, c, y; fifo.prepareToWrite (1, a, x, c, y); if (x + y > 0) { taps[x > 0 ? a : c] = { juce::jlimit (0, 127, n), juce::jlimit (0.f, 1.f, v) }; fifo.finishedWrite (1); } }
void EigensinnProcessor::setValue (int i, float v) { if (i < 0 || i >= NumPar) return; auto* q = par[(size_t) i]; const float x = q->convertTo0to1 (clampPar (i, v)); if (std::abs (x - q->getValue()) > 1e-7f) q->setValueNotifyingHost (x); }
void EigensinnProcessor::gesture (int i, bool on) { if (i >= 0 && i < NumPar) { if (on) par[(size_t) i]->beginChangeGesture(); else par[(size_t) i]->endChangeGesture(); } }
EigensinnProcessor::Job EigensinnProcessor::job() const
{
    Job j; for (int i = 0; i < NumPar; ++i) j.v[(size_t) i] = value (i); j.tempo = synced() ? tempo.load() : value (bpm); j.bars = bars; j.v[bpm] = 0; j.v[follow] = 0;
    j.name = juce::File::createLegalFileName (juce::JSON::parse (uiInfo).getProperty ("name", "Sound").toString()).trim(); if (j.name.isEmpty()) j.name = "Sound"; return j;
}
bool EigensinnProcessor::render (const Job& j, const juce::File& f, const std::function<bool()>& stop) // zweiter Durchlauf, damit Ausklaenge am Loop-Anfang stimmen
{
    const double sr = 48000; auto e = std::make_unique<Engine>(); for (int i = 0; i < NumPar; ++i) e->set (i, j.v[(size_t) i]); e->p[bpm] = j.tempo; e->prepare ((float) sr); e->start (true); e->host (0);
    const int len = (int) std::lround (240. / j.tempo * j.bars * sr); juce::AudioBuffer<float> b (2, len * 2);
    for (int i = 0; i < len * 2;) { if (stop()) return false; const int n = juce::jmin (480, len * 2 - i); e->process (b.getWritePointer (0, i), b.getWritePointer (1, i), n); i += n; }
    f.deleteFile(); auto s = f.createOutputStream(); if (! s) return false; juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w { wav.createWriterFor (s.get(), sr, 2, 24, {}, 0) }; if (! w) return false; s.release(); return w->writeFromAudioSampleBuffer (b, len, len);
}
void EigensinnProcessor::getStateInformation (juce::MemoryBlock& out)
{
    juce::ValueTree s ("EIGENSINN"); for (int i = 0; i < NumPar; ++i) s.setProperty (juce::Identifier (par[(size_t) i]->getParameterID()), value (i), nullptr);
    s.setProperty ("ui", uiInfo, nullptr); s.setProperty ("bars", bars.load(), nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr); juce::MemoryOutputStream m (out, false); s.writeToStream (m);
}
void EigensinnProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return; const auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("EIGENSINN")) return;
    for (int i = 0; i < NumPar; ++i) if (const juce::Identifier id (par[(size_t) i]->getParameterID()); s.hasProperty (id)) setValue (i, (float) s[id]);
    uiInfo = s["ui"].toString(); bars = juce::jlimit (1, 16, (int) s.getProperty ("bars", 4)); editorW = juce::jlimit (480, 2600, (int) s.getProperty ("w", 1320)); editorH = juce::jlimit (420, 1700, (int) s.getProperty ("h", 900)); ++stateVersion;
}
juce::AudioProcessorEditor* EigensinnProcessor::createEditor() { return new EigensinnEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EigensinnProcessor(); }
