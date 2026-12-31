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
    bool on = false; double ppq = 0; float tempo = value (bpm);
    if (auto* h = getPlayHead()) if (auto p = h->getPosition()) { if (auto t = p->getBpm(); t && *t > 1) tempo = (float) juce::jlimit (20., 400., *t); if (auto q = p->getPpqPosition()) { on = p->getIsPlaying(); ppq = *q; } }
    e.p[bpm] = tempo; seen[bpm] = -1; if (hostOn && ! on) inner = false; hostOn = on; // die DAW haelt auch die eigene Wiedergabe an
    e.start (inner || (on && e.p[follow] > .5f)); e.host (on ? std::max (0., ppq) : -1.);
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
void EigensinnProcessor::getStateInformation (juce::MemoryBlock& out)
{
    juce::ValueTree s ("EIGENSINN"); for (int i = 0; i < NumPar; ++i) s.setProperty (juce::Identifier (par[(size_t) i]->getParameterID()), value (i), nullptr);
    s.setProperty ("ui", uiInfo, nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr); juce::MemoryOutputStream m (out, false); s.writeToStream (m);
}
void EigensinnProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return; const auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("EIGENSINN")) return;
    for (int i = 0; i < NumPar; ++i) if (const juce::Identifier id (par[(size_t) i]->getParameterID()); s.hasProperty (id)) setValue (i, (float) s[id]);
    uiInfo = s["ui"].toString(); editorW = juce::jlimit (480, 2600, (int) s.getProperty ("w", 1320)); editorH = juce::jlimit (420, 1700, (int) s.getProperty ("h", 900)); ++stateVersion;
}
juce::AudioProcessorEditor* EigensinnProcessor::createEditor() { return new EigensinnEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EigensinnProcessor(); }
