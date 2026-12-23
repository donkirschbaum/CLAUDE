#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace glut;

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; State d; initState (d);
    for (int i = 0; i < NP; ++i)
    {
        const auto& m = meta (i); const int part = i < NG ? -1 : (i - NG) / NPP;
        const juce::ParameterID id (part < 0 ? juce::String (m.id) : "p" + juce::String (part) + "_" + m.id, 1);
        const auto name = part < 0 ? juce::String (m.name) : juce::String (kPartName[part]) + " " + m.name;
        const juce::String choices (m.choices);
        if (choices.isNotEmpty())  l.add (std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (choices, "|", ""), (int) (d.P[i] - m.min)));
        else if (m.step >= 1 && m.max - m.min <= 1) l.add (std::make_unique<juce::AudioParameterBool> (id, name, d.P[i] > .5f));
        else if (m.step >= 1)      l.add (std::make_unique<juce::AudioParameterInt> (id, name, (int) m.min, (int) m.max, (int) d.P[i]));
        else                       l.add (std::make_unique<juce::AudioParameterFloat> (id, name, juce::NormalisableRange<float> (m.min, m.max), d.P[i]));
    }
    return l;
}

GlutProcessor::GlutProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GLUTKASTEN", layout()), engine (std::make_unique<Engine>())
{
    for (int i = 0; i < NP; ++i) { auto* q = static_cast<juce::RangedAudioParameter*> (getParameters()[i]); par[(size_t) i] = q; raw[(size_t) i] = apvts.getRawParameterValue (q->getParameterID()); }
    steps.assign (engine->st.S, engine->st.S + NS);
}

void GlutProcessor::prepareToPlay (double sr, int) { engine->prepare (sr); stepsDirty = true; samplesDirty = 0xfff; }
bool GlutProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled(); }

void GlutProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2) { buf.clear(); return; }
    auto& e = *engine; for (int i = 0; i < NP; ++i) e.st.P[i] = value (i);
    if (stepsDirty.load() || samplesDirty.load() != 0)
    {
        const juce::SpinLock::ScopedTryLockType l (lock);
        if (l.isLocked())
        {
            if (stepsDirty.exchange (false)) std::memcpy (e.st.S, steps.data(), sizeof e.st.S);
            const auto d = samplesDirty.exchange (0);
            for (int t = 0; t < NPART; ++t) if (d >> t & 1u) { e.smp[t].d = samples[(size_t) t].d; e.smp[t].rate = samples[(size_t) t].rate; }   // kopiert nur beim Laden eines Samples
        }
    }
    bool dawPlays = false; double ppq = 0; const bool follow = e.st.P[gHOST] > .5f; float dawBpm = 0;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition())
    {
        if (auto b = pos->getBpm()) if (*b > 0 && follow) { dawBpm = (float) *b; e.st.P[gBPM] = dawBpm; }
        if (follow && pos->getIsPlaying()) if (auto p = pos->getPpqPosition()) { dawPlays = true; ppq = *p; }
    }
    e.host (dawPlays, ppq);
    if (const int r = playReq.exchange (-1); r >= 0 && ! dawPlays) e.setPlay (r == 1);
    if (const int t = trigReq.exchange (-1); t >= 0) e.trigger (t, 1);
    float peak = 0;
    auto run = [&] (int from, int to) { if (to > from) { e.process (buf.getWritePointer (0) + from, buf.getWritePointer (1) + from, to - from); peak = juce::jmax (peak, e.level); } };
    int at = 0;
    for (const auto m : midi)
    {
        const int t = juce::jlimit (at, n, m.samplePosition); run (at, t); at = t; const auto msg = m.getMessage(); const int note = msg.getNoteNumber();
        // C1 (36) bis B1 (47) spielen die 12 Spuren, ab C2 (48) spielt Synth 1 chromatisch
        if (msg.isNoteOn()) { if (note >= 36 && note < 48) e.trigger (note - 36, msg.getFloatVelocity()); else if (note >= 48) e.midiNote (note - 12, msg.getFloatVelocity()); }
        else if (msg.isNoteOff() && note >= 48) e.release (9);
    }
    run (at, n); midi.clear();
    uiStep = e.curStep; uiPlaying = e.playing ? 1 : 0; uiLevel = peak; uiBpm = dawBpm;
}

void GlutProcessor::put (int i, float v)
{
    auto* q = par[(size_t) i]; const float n = q->convertTo0to1 (v);
    if (std::abs (n - q->getValue()) > 1e-6f) { q->beginChangeGesture(); q->setValueNotifyingHost (n); q->endChangeGesture(); }
}
std::unique_ptr<State> GlutProcessor::snapshot() const
{
    auto s = std::make_unique<State>(); for (int i = 0; i < NP; ++i) s->P[i] = value (i);
    const juce::SpinLock::ScopedLockType l (lock); std::memcpy (s->S, steps.data(), sizeof s->S); return s;
}
void GlutProcessor::setAll (const float* p, const float* s)
{
    for (int i = 0; i < NP; ++i) if (std::isfinite (p[i])) put (i, clampP (i, p[i]));
    const juce::SpinLock::ScopedLockType l (lock); for (int i = 0; i < NS; ++i) steps[(size_t) i] = std::isfinite (s[i]) ? s[i] : 0.f; stepsDirty = true;
}
void GlutProcessor::command (int op, int i, int j, int k, float v, juce::uint32 seed)
{
    if (op == opSET) { if (i >= 0 && i < NP && std::isfinite (v)) put (i, clampP (i, v)); return; }
    if (op == opSTEP && ! std::isfinite (v)) return;
    auto s = snapshot(); glut::command (*s, op, i, j, k, v, seed); setAll (s->P, s->S);
}
void GlutProcessor::setSample (int t, std::vector<float> d, float rate)
{
    if (t < 0 || t >= NPART) return; if (d.size() > SMAX) d.resize (SMAX);
    const juce::SpinLock::ScopedLockType l (lock); samples[(size_t) t].d = std::move (d); samples[(size_t) t].rate = juce::jlimit (8000.f, 192000.f, rate); samplesDirty.fetch_or (1u << t);
}
bool GlutProcessor::hasSample (int t) const { const juce::SpinLock::ScopedLockType l (lock); return ! samples[(size_t) t].d.empty(); }

void GlutProcessor::getStateInformation (juce::MemoryBlock& out)
{
    auto s = snapshot(); auto t = apvts.copyState(); juce::MemoryBlock z (s->S, sizeof s->S);
    t.setProperty ("steps", z.toBase64Encoding(), nullptr); t.setProperty ("kit", kit, nullptr); t.setProperty ("seq", seq, nullptr); t.setProperty ("w", editorW, nullptr); t.setProperty ("h", editorH, nullptr);
    {
        const juce::SpinLock::ScopedLockType l (lock);
        for (int i = 0; i < NPART; ++i)
        {
            const auto& d = samples[(size_t) i].d; const juce::Identifier a ("smp" + juce::String (i)), r ("rate" + juce::String (i));
            if (d.empty()) { t.removeProperty (a, nullptr); t.removeProperty (r, nullptr); continue; }
            t.setProperty (a, juce::MemoryBlock (d.data(), d.size() * sizeof (float)).toBase64Encoding(), nullptr); t.setProperty (r, samples[(size_t) i].rate, nullptr);
        }
    }
    if (auto x = t.createXml()) copyXmlToBinary (*x, out);
}
void GlutProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return;
    const auto t = juce::ValueTree::fromXml (*x); apvts.replaceState (t);
    juce::MemoryBlock z;
    if (z.fromBase64Encoding (t["steps"].toString()) && z.getSize() == sizeof (float) * NS)
    {
        const juce::SpinLock::ScopedLockType l (lock); std::memcpy (steps.data(), z.getData(), z.getSize()); stepsDirty = true;
    }
    for (int i = 0; i < NPART; ++i)
    {
        std::vector<float> v; juce::MemoryBlock b;
        if (b.fromBase64Encoding (t["smp" + juce::String (i)].toString())) { v.resize (b.getSize() / sizeof (float)); if (! v.empty()) std::memcpy (v.data(), b.getData(), v.size() * sizeof (float)); }
        setSample (i, std::move (v), (float) (double) t.getProperty ("rate" + juce::String (i), 48000.0));
    }
    kit = juce::jlimit (-1, NPRESET - 1, (int) t["kit"]); seq = juce::jlimit (-1, NPRESET - 1, (int) t["seq"]);
    editorW = juce::jlimit (720, 2000, (int) t.getProperty ("w", 1200)); editorH = juce::jlimit (500, 1400, (int) t.getProperty ("h", 780)); ++stateVersion;
}

juce::AudioProcessorEditor* GlutProcessor::createEditor() { return new GlutEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GlutProcessor(); }
