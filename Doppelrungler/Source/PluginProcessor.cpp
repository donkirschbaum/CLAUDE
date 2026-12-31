#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace dr;

DoppelrunglerProcessor::DoppelrunglerProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    for (int i = 0; i < NumPar; ++i)
    {
        const auto& t = table[i]; const juce::ParameterID id (t.id, 1); auto& q = par[(size_t) i];
        if (t.kind == Pick) q = new juce::AudioParameterChoice (id, t.name, juce::StringArray::fromTokens (t.opt, "|", ""), (int) t.def);
        else                q = new juce::AudioParameterFloat (id, t.name, t.lo, t.hi, t.def);
        addParameter (q); seen[(size_t) i] = -1;
    }
}

bool DoppelrunglerProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

void DoppelrunglerProcessor::prepareToPlay (double sr, int)
{
    for (int i = 0; i < NumPar; ++i) { engine.set (i, value (i)); seen[(size_t) i] = -1; }
    engine.prepare ((float) sr);
}

void DoppelrunglerProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; b.clear();
    if (b.getNumChannels() < 2) { midi.clear(); return; }
    const int n = b.getNumSamples();

    for (int i = 0; i < NumPar; ++i)
        if (const float x = par[(size_t) i]->getValue(); x != seen[(size_t) i]) { seen[(size_t) i] = x; engine.set (i, par[(size_t) i]->convertFrom0to1 (x)); }

    // Solange die DAW spielt, gehoert ihr die CLOCK-Buchse
    engine.rolling = false;
    if (auto* h = getPlayHead())
        if (auto pos = h->getPosition(); pos && pos->getIsPlaying())
        {
            engine.rolling = true;
            if (auto t = pos->getBpm(); t && *t > 1) { engine.p[TEMPO] = (float) juce::jlimit (20., 400., *t); seen[TEMPO] = -1; }
            if (auto q = pos->getPpqPosition()) engine.host (juce::jmax (0., *q * 4));
        }

    { int a, x, c, y; fifo.prepareToRead (64, a, x, c, y); for (int i = 0; i < x + y; ++i) { const auto& t = taps[i < x ? a + i : c + i - x]; engine.note (t.n, t.v); } fifo.finishedRead (x + y); }

    auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage(); const int to = juce::jlimit (at, n, m.samplePosition);
        if (to > at) { engine.process (L + at, R + at, to - at); at = to; }
        if (msg.isNoteOn()) engine.note (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) engine.note (msg.getNoteNumber(), 0);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allOff();
    }
    if (n > at) engine.process (L + at, R + at, n - at);
    midi.clear();
}

void DoppelrunglerProcessor::note (int n, float v)
{
    int a, x, c, y; fifo.prepareToWrite (1, a, x, c, y);
    if (x + y > 0) { taps[x > 0 ? a : c] = { juce::jlimit (0, 127, n), juce::jlimit (0.f, 1.f, v) }; fifo.finishedWrite (1); }
}

void DoppelrunglerProcessor::setValue (int i, float v)
{
    if (i < 0 || i >= NumPar) return;
    auto* q = par[(size_t) i]; const float x = q->convertTo0to1 (clampPar (i, v));
    if (std::abs (x - q->getValue()) > 1e-7f) q->setValueNotifyingHost (x);
}

void DoppelrunglerProcessor::gesture (int i, bool on)
{
    if (i >= 0 && i < NumPar) { if (on) par[(size_t) i]->beginChangeGesture(); else par[(size_t) i]->endChangeGesture(); }
}

void DoppelrunglerProcessor::getStateInformation (juce::MemoryBlock& out)
{
    juce::ValueTree s ("DOPPELRUNGLER");
    for (int i = 0; i < NumPar; ++i) s.setProperty (juce::Identifier (table[i].id), value (i), nullptr);
    juce::StringArray c; for (auto& m : engine.cable) c.add (juce::String ((juce::int64) m.load()));
    s.setProperty ("cables", c.joinIntoString (","), nullptr); s.setProperty ("name", patchName, nullptr);
    s.setProperty ("w", editorW, nullptr); s.setProperty ("h", editorH, nullptr);
    juce::MemoryOutputStream m (out, false); s.writeToStream (m);
}

void DoppelrunglerProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n <= 0) return;
    const auto s = juce::ValueTree::readFromData (d, (size_t) n); if (! s.hasType ("DOPPELRUNGLER")) return;
    for (int i = 0; i < NumPar; ++i) if (const juce::Identifier id (table[i].id); s.hasProperty (id)) setValue (i, (float) s[id]);
    const auto c = juce::StringArray::fromTokens (s["cables"].toString(), ",", "");
    for (int i = 0; i < NumIn; ++i) engine.patch (i, (uint32_t) c[i].getLargeIntValue());
    patchName = s["name"].toString(); editorW = juce::jlimit (480, 2600, (int) s.getProperty ("w", 1240)); editorH = juce::jlimit (420, 1700, (int) s.getProperty ("h", 740));
    ++stateVersion;
}

juce::AudioProcessorEditor* DoppelrunglerProcessor::createEditor() { return new DoppelrunglerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DoppelrunglerProcessor(); }
