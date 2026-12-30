#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Start.h"
using namespace hw;
using Lock = juce::SpinLock::ScopedLockType;

HundertwerkProcessor::HundertwerkProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), engine (std::make_unique<Engine>())
{
    for (int i = 0; i < NumSlots; ++i) { addParameter (slots[(size_t) i] = new juce::AudioParameterFloat (juce::ParameterID ("r" + juce::String (i + 1), 1), "Control " + juce::String (i + 1), 0.f, 1.f, 0.f)); applied[(size_t) i] = 0.f; }
    addParameter (follow = new juce::AudioParameterBool (juce::ParameterID ("host", 1), "Host Sync", true));
    uiInfo = startInfo; loadPatch (startPatch, false); engine->c.bpm = engine->tempo;
}
bool HundertwerkProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
void HundertwerkProcessor::prepareToPlay (double sr, int) { const Lock l (lock); engine->prepare ((float) sr); }

void HundertwerkProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; b.clear(); if (b.getNumChannels() < 2) { midi.clear(); return; } auto& e = *engine; const int n = b.getNumSamples();
    { // take over DAW automation; if the rack is locked right now this follows in the next block
        const juce::SpinLock::ScopedTryLockType l (lock);
        if (l.isLocked()) for (int i = 0; i < NumSlots; ++i) if (const float v = slots[(size_t) i]->get(); v != applied[(size_t) i].load()) { applied[(size_t) i] = v; if (const auto& a = e.assign[i]; a.mid >= 0) e.set (a.mid, a.pid, a.at (v)); }
    }
    bool host = false, on = false; double ppq = 0; const bool sync = follow->get();
    if (auto* h = getPlayHead()) if (auto p = h->getPosition()) { if (auto t = p->getBpm(); t && *t > 1) { host = true; if (sync) e.c.bpm = juce::jlimit (20., 400., *t); } if (auto q = p->getPpqPosition()) { on = sync && p->getIsPlaying(); ppq = *q; } }
    hasHost = host; if (! host || ! sync) e.c.bpm = e.tempo; if (hostOn && ! on) inner = false; hostOn = on; // HOST on: tempo, position and start/stop come from the DAW
    if (on) e.transport (true, ppq, true); else e.transport (inner, 0, false);
    juce::MidiBuffer out; for (int i = 0; i < numOffs;) { auto& o = offs[i]; if (o.left < n || ! e.c.run) { out.addEvent (juce::MidiMessage::noteOff (o.ch, o.note), e.c.run ? juce::jlimit (0, n - 1, (int) o.left) : 0); o = offs[--numOffs]; } else { o.left -= n; ++i; } }
    { int a, x, c, y; fifo.prepareToRead (64, a, x, c, y); for (int i = 0; i < x + y; ++i) { const auto& t = taps[i < x ? a + i : c + i - x]; e.note (t.n, t.v); } fifo.finishedRead (x + y); }
    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage(); const int to = juce::jlimit (at, n, m.samplePosition); if (to > at) { e.process (L + at, R + at, to - at); midiOut (out, at, n); at = to; }
        if (msg.isNoteOn()) e.note (msg.getNoteNumber(), msg.getFloatVelocity()); else if (msg.isNoteOff()) e.note (msg.getNoteNumber(), 0); else if (msg.isAllNotesOff() || msg.isAllSoundOff()) e.notesOff();
    }
    if (n > at) { e.process (L + at, R + at, n - at); midiOut (out, at, n); } midi.swapWith (out);
}
void HundertwerkProcessor::midiOut (juce::MidiBuffer& out, int from, int n)
{
    auto& e = *engine; const double spb = 60.0 / e.c.bpm * e.c.sr;
    for (int i = 0; i < e.nev; ++i) for (int k = 0; k < e.ev[i].n; ++k)
    {
        const auto& v = e.ev[i]; const int ch = midiChan (v.role), nt = v.note[k], at = juce::jmin (n - 1, from + v.off);
        for (int q = 0; q < numOffs; ++q) if (offs[q].ch == ch && offs[q].note == nt) { out.addEvent (juce::MidiMessage::noteOff (ch, nt), at); offs[q] = offs[--numOffs]; break; }
        if (numOffs >= 256) continue; out.addEvent (juce::MidiMessage::noteOn (ch, nt, v.vel), at); const double len = juce::jmax (64., v.len * spb); if (at + len < n) out.addEvent (juce::MidiMessage::noteOff (ch, nt), at + (int) len); else offs[numOffs++] = { ch, nt, at + len - n };
    }
}
void HundertwerkProcessor::setHostSync (bool on) { if (on != follow->get()) { follow->beginChangeGesture(); follow->setValueNotifyingHost (on ? 1.f : 0.f); follow->endChangeGesture(); } }
void HundertwerkProcessor::note (int n, float v) { int a, x, c, y; fifo.prepareToWrite (1, a, x, c, y); if (x + y > 0) { taps[x > 0 ? a : c] = { juce::jlimit (0, 127, n), juce::jlimit (0.f, 1.f, v) }; fifo.finishedWrite (1); } }
bool HundertwerkProcessor::loadPatch (const juce::String& t, bool keep) { { const Lock l (lock); if (! engine->load (t.toStdString(), keep)) return false; } matchSlots(); return true; }
juce::String HundertwerkProcessor::patch() { const Lock l (lock); return juce::String (engine->save()); }
void HundertwerkProcessor::matchSlots()
{
    for (int i = 0; i < NumSlots; ++i) { float v = 0; { const Lock l (lock); const auto a = engine->assign[i]; if (a.mid < 0) continue; v = a.norm (engine->get (a.mid, a.pid)); }
        auto* q = slots[(size_t) i]; if (std::abs (q->get() - v) > 1e-5f) { applied[(size_t) i] = v; q->setValueNotifyingHost (v); } applied[(size_t) i] = q->get(); }
}
int HundertwerkProcessor::slotOf (int mid, int pid) { const Lock l (lock); for (int i = 0; i < NumSlots; ++i) if (engine->assign[i].mid == mid && engine->assign[i].pid == pid) return i; return -1; }
void HundertwerkProcessor::setKnob (int mid, int pid, float v)
{
    { const Lock l (lock); engine->set (mid, pid, v); }
    if (const int s = slotOf (mid, pid); s >= 0) { float n; { const Lock l (lock); n = engine->assign[s].norm (v); } auto* q = slots[(size_t) s]; applied[(size_t) s] = n; q->setValueNotifyingHost (n); applied[(size_t) s] = q->get(); }
}
void HundertwerkProcessor::gesture (int mid, int pid, bool on) { if (const int s = slotOf (mid, pid); s >= 0) { if (on) slots[(size_t) s]->beginChangeGesture(); else slots[(size_t) s]->endChangeGesture(); } }
void HundertwerkProcessor::setTempo (float v) { const Lock l (lock); engine->tempo = juce::jlimit (40.f, 220.f, v); }

HundertwerkProcessor::Job HundertwerkProcessor::job()
{
    Job j; j.patch = patch(); j.bars = bars; j.bpm = tempoNow(); auto n = juce::File::createLegalFileName (juce::JSON::parse (uiInfo)["name"].toString()).trim(); j.name = (n.isEmpty() ? juce::String ("Rack") : n) + " " + juce::String (juce::roundToInt (j.bpm)) + " BPM " + juce::String (j.bars) + " bars"; return j;
}
bool HundertwerkProcessor::render (const Job& j, const juce::File& wavFile, const juce::File& midFile, const std::function<bool()>& stop)
{
    const double sr = 48000; Engine e; e.prepare ((float) sr); if (! e.load (j.patch.toStdString(), false)) return false; e.c.bpm = j.bpm; e.transport (true, 0, false); std::vector<Ev> ev;
    const int len = (int) std::lround (240. / j.bpm * j.bars * sr); juce::AudioBuffer<float> b (2, len * 2); // the second pass holds the tails of the first, so the loop is seamless
    for (int i = 0; i < len * 2;) { if (stop && stop()) return false; const int n = juce::jmin (512, len * 2 - i); e.process (b.getWritePointer (0, i), b.getWritePointer (1, i), n); ev.insert (ev.end(), e.ev, e.ev + e.nev); i += n; }
    const auto mid = midiFile (ev, j.bars * 4., j.bars * 8., j.bpm); if (! midFile.replaceWithData (mid.data(), mid.size())) return false;
    wavFile.deleteFile(); auto s = wavFile.createOutputStream(); if (! s) return false; juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w { wav.createWriterFor (s.get(), sr, 2, 24, {}, 0) }; if (! w) return false; s.release(); return w->writeFromAudioSampleBuffer (b, len, len);
}
void HundertwerkProcessor::getStateInformation (juce::MemoryBlock& out)
{
    juce::ValueTree s ("HUNDERTWERK"); s.setProperty ("patch", patch(), nullptr); s.setProperty ("ui", uiInfo, nullptr); s.setProperty ("host", follow->get(), nullptr); s.setProperty ("bars", bars.load(), nullptr); s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr); juce::MemoryOutputStream m (out, false); s.writeToStream (m);
}
void HundertwerkProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return; const auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("HUNDERTWERK") || ! loadPatch (s["patch"].toString(), false)) return;
    uiInfo = s["ui"].toString(); *follow = (bool) s.getProperty ("host", true); bars = juce::jlimit (1, 32, (int) s.getProperty ("bars", 8)); editorW = juce::jlimit (480, 2600, (int) s.getProperty ("w", 1440)); editorH = juce::jlimit (420, 1700, (int) s.getProperty ("h", 960)); ++stateVersion;
}
juce::AudioProcessorEditor* HundertwerkProcessor::createEditor() { return new HundertwerkEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HundertwerkProcessor(); }
