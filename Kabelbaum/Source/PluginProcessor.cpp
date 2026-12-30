#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Start.h"
using namespace kb;
using Lock = juce::SpinLock::ScopedLockType;

KabelbaumProcessor::KabelbaumProcessor() : AudioProcessor (BusesProperties().withOutput ("Ausgang", juce::AudioChannelSet::stereo(), true)), engine (std::make_unique<Engine>())
{
    for (int i = 0; i < NumSlots; ++i) { addParameter (slots[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID ("r" + juce::String (i + 1), 1), "Regler " + juce::String (i + 1), 0.f, 1.f, 0.f)); applied[(size_t) i] = 0.f; }
    uiInfo = startInfo; loadPatch (startPatch, false); engine->c.bpm = engine->tempo;
}
bool KabelbaumProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
void KabelbaumProcessor::prepareToPlay (double sr, int) { const Lock l (lock); engine->prepare ((float) sr); }

void KabelbaumProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; b.clear(); if (b.getNumChannels() < 2) { midi.clear(); return; } auto& e = *engine; const int n = b.getNumSamples();
    { // DAW-Regler uebernehmen; ist das Rack gerade gesperrt, folgt das im naechsten Block
        const juce::SpinLock::ScopedTryLockType l (lock);
        if (l.isLocked()) for (int i = 0; i < NumSlots; ++i) if (const float v = slots[(size_t) i]->get(); v != applied[(size_t) i].load()) { applied[(size_t) i] = v; if (const auto& a = e.assign[i]; a.mid >= 0) e.set (a.mid, a.pid, a.at (v)); }
    }
    bool host = false, on = false; double ppq = 0;
    if (auto* h = getPlayHead()) if (auto p = h->getPosition()) { if (auto t = p->getBpm(); t && *t > 1) { host = true; e.c.bpm = juce::jlimit (20., 400., *t); } if (auto q = p->getPpqPosition()) { on = p->getIsPlaying(); ppq = *q; } }
    hasHost = host; if (! host) e.c.bpm = e.tempo; if (hostOn && ! on) inner = false; hostOn = on;
    if (on) e.transport (true, ppq, true); else e.transport (inner, 0, false);
    { int a, x, c, y; fifo.prepareToRead (64, a, x, c, y); for (int i = 0; i < x + y; ++i) { const auto& t = taps[i < x ? a + i : c + i - x]; e.note (t.n, t.v); } fifo.finishedRead (x + y); }
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage(); const int to = juce::jlimit (at, n, m.samplePosition); if (to > at) { e.process (L + at, R + at, to - at); at = to; }
        if (msg.isNoteOn()) e.note (msg.getNoteNumber(), msg.getFloatVelocity()); else if (msg.isNoteOff()) e.note (msg.getNoteNumber(), 0); else if (msg.isAllNotesOff() || msg.isAllSoundOff()) e.notesOff();
    }
    if (n > at) e.process (L + at, R + at, n - at); midi.clear();
}
void KabelbaumProcessor::note (int n, float v) { int a, x, c, y; fifo.prepareToWrite (1, a, x, c, y); if (x + y > 0) { taps[x > 0 ? a : c] = { juce::jlimit (0, 127, n), juce::jlimit (0.f, 1.f, v) }; fifo.finishedWrite (1); } }
bool KabelbaumProcessor::loadPatch (const juce::String& t, bool keep) { { const Lock l (lock); if (! engine->load (t.toStdString(), keep)) return false; } matchSlots(); return true; }
juce::String KabelbaumProcessor::patch() { const Lock l (lock); return juce::String (engine->save()); }
void KabelbaumProcessor::matchSlots()
{
    for (int i = 0; i < NumSlots; ++i) { float v = 0; { const Lock l (lock); const auto a = engine->assign[i]; if (a.mid < 0) continue; v = a.norm (engine->get (a.mid, a.pid)); }
        auto* q = slots[(size_t) i]; if (std::abs (q->get() - v) > 1e-5f) { applied[(size_t) i] = v; q->setValueNotifyingHost (v); } applied[(size_t) i] = q->get(); }
}
int KabelbaumProcessor::slotOf (int mid, int pid) { const Lock l (lock); for (int i = 0; i < NumSlots; ++i) if (engine->assign[i].mid == mid && engine->assign[i].pid == pid) return i; return -1; }
void KabelbaumProcessor::setKnob (int mid, int pid, float v)
{
    { const Lock l (lock); engine->set (mid, pid, v); }
    if (const int s = slotOf (mid, pid); s >= 0) { float n; { const Lock l (lock); n = engine->assign[s].norm (v); } auto* q = slots[(size_t) s]; applied[(size_t) s] = n; q->setValueNotifyingHost (n); applied[(size_t) s] = q->get(); }
}
void KabelbaumProcessor::gesture (int mid, int pid, bool on) { if (const int s = slotOf (mid, pid); s >= 0) { if (on) slots[(size_t) s]->beginChangeGesture(); else slots[(size_t) s]->endChangeGesture(); } }
void KabelbaumProcessor::setTempo (float v) { const Lock l (lock); engine->tempo = juce::jlimit (40.f, 220.f, v); }

bool KabelbaumProcessor::exportWav (const juce::String& patch, float bpm, const juce::File& f)
{
    const double sr = 48000; Engine e; e.prepare ((float) sr); if (! e.load (patch.toStdString(), false)) return false; e.c.bpm = bpm; e.transport (true, 0, false);
    const int bars = (int) std::lround (240. / bpm * 8 * sr); juce::AudioBuffer<float> b (2, bars * 2); for (int i = 0; i < bars * 2;) { const int n = juce::jmin (512, bars * 2 - i); e.process (b.getWritePointer (0, i), b.getWritePointer (1, i), n); i += n; } // zweiter Durchlauf enthaelt die Ausklaenge
    f.deleteFile(); auto s = f.createOutputStream(); if (! s) return false; juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w { wav.createWriterFor (s.get(), sr, 2, 24, {}, 0) }; if (! w) return false; s.release(); return w->writeFromAudioSampleBuffer (b, bars, bars);
}
void KabelbaumProcessor::getStateInformation (juce::MemoryBlock& out)
{
    juce::ValueTree s ("KABELBAUM"); s.setProperty ("patch", patch(), nullptr); s.setProperty ("ui", uiInfo, nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr); juce::MemoryOutputStream m (out, false); s.writeToStream (m);
}
void KabelbaumProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return; const auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("KABELBAUM") || ! loadPatch (s["patch"].toString(), false)) return;
    uiInfo = s["ui"].toString(); editorW = juce::jlimit (480, 2600, (int) s.getProperty ("w", 1440)); editorH = juce::jlimit (420, 1700, (int) s.getProperty ("h", 920)); ++stateVersion;
}
juce::AudioProcessorEditor* KabelbaumProcessor::createEditor() { return new KabelbaumEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KabelbaumProcessor(); }
