#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessor::BusesProperties KnetProcessor::buses()
{
    auto b = BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), juce::JUCEApplicationBase::isStandaloneApp()).withOutput ("Mix", juce::AudioChannelSet::stereo(), true);
    for (int t = 1; t <= kw::kTracks; ++t) b = b.withOutput ("Track " + juce::String (t), juce::AudioChannelSet::stereo(), false);
    return b;
}
KnetProcessor::KnetProcessor() : AudioProcessor (buses())
{
    for (int i = 0; i < kw::kParams; ++i) addParameter (params[(size_t) i] = new Param (engine.norm[i], i));
    bridge.locked = [this] (const std::function<void()>& f) { const juce::SpinLock::ScopedLockType l (audioLock); f(); }; bridge.make = [this] (int s) { loader->make (s); };
    bridge.preset (0); bridge.rng.seed ((uint32_t) juce::Random::getSystemRandom().nextInt());
    bridge.put = [this] (int i, float v) { auto* p = params[(size_t) i]; if (std::abs (p->getValue() - v) > 1e-7f) p->setValueNotifyingHost (v); };
    hostSync = ! juce::JUCEApplicationBase::isStandaloneApp(); engine.prepare (44100); startTimerHz (10);
}
void KnetProcessor::timerCallback() { const juce::ScopedTryLock l (bridgeLock); if (l.isLocked()) bridge.need(); }
bool KnetProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto st = juce::AudioChannelSet::stereo(); if (l.getMainOutputChannelSet() != st) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (const auto& b = l.outputBuses.getReference (i); ! b.isDisabled() && b != st) return false;
    for (const auto& b : l.inputBuses) if (! b.isDisabled() && b != st && b != juce::AudioChannelSet::mono()) return false;
    return true;
}
void KnetProcessor::prepareToPlay (double sr, int block) { const juce::ScopedLock l (bridgeLock); const juce::SpinLock::ScopedLockType a (audioLock); engine.prepare (sr); inBuf.setSize (2, juce::jmax (64, block)); }

void KnetProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); const juce::SpinLock::ScopedLockType l (audioLock); bool synced = false;
    if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition())
    {
        haveHost = p->getPpqPosition().hasValue() && p->getBpm().hasValue() && *p->getBpm() > 0;
        if (hostSync && haveHost) { synced = true; engine.hostSync (p->getIsPlaying(), *p->getPpqPosition(), *p->getBpm()); playWanted = false; }
    }
    if (! synced) { engine.hostBpm = 0; if (engine.playing != playWanted.load()) engine.setPlaying (playWanted); }
    // keep the input: JUCE hands over inputs and outputs in the same buffer
    if (inBuf.getNumSamples() < n) inBuf.setSize (2, n);
    inBuf.clear(); const bool in = getBusCount (true) > 0 && getBus (true, 0)->isEnabled();
    if (in) { auto ib = getBusBuffer (buf, true, 0); for (int c = 0; c < 2 && ib.getNumChannels() > 0; ++c) inBuf.copyFrom (c, 0, ib, juce::jmin (c, ib.getNumChannels() - 1), 0, n); }
    buf.clear(); auto out = getBusBuffer (buf, false, 0); if (out.getNumChannels() < 2) return;
    float* st[kw::kTracks][2] {}; for (int t = 0; t < kw::kTracks; ++t) if (auto* b = getBus (false, t + 1); b != nullptr && b->isEnabled()) { auto o = getBusBuffer (buf, false, t + 1); if (o.getNumChannels() > 1) { st[t][0] = o.getWritePointer (0); st[t][1] = o.getWritePointer (1); } }
    int pos = 0; auto render = [&] (int to) { if (to <= pos) return; const float* ip[2] = { inBuf.getReadPointer (0) + pos, inBuf.getReadPointer (1) + pos }; float* s[kw::kTracks][2]; for (int t = 0; t < kw::kTracks; ++t) for (int c = 0; c < 2; ++c) s[t][c] = st[t][c] ? st[t][c] + pos : nullptr; engine.process (ip, out.getWritePointer (0) + pos, out.getWritePointer (1) + pos, s, to - pos); pos = to; };
    for (const auto m : midi) { render (juce::jlimit (0, n, m.samplePosition)); const auto g = m.getMessage(); if (g.isNoteOn()) engine.noteOn (g.getChannel() - 1, g.getNoteNumber(), g.getFloatVelocity()); else if (g.isNoteOff()) engine.noteOff (0, g.getNoteNumber()); else if (g.isAllNotesOff() || g.isAllSoundOff()) engine.allOff(); }
    render (n);
}

void KnetProcessor::getStateInformation (juce::MemoryBlock& d) { std::string s = "H " + std::to_string (hostSync ? 1 : 0) + " " + std::to_string (editorW.load()) + "\n"; { const juce::ScopedLock l (bridgeLock); s += bridge.save (true); } d.replaceAll (s.data(), s.size()); }
void KnetProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n < 16) return; const std::string s (static_cast<const char*> (d), (size_t) n); const auto e = s.find ('\n'); if (s[0] != 'H' || e == std::string::npos) return;
    { const juce::ScopedLock l (bridgeLock); if (! bridge.load (s.substr (e + 1), true)) return; } int h = 1, w = 1120; if (std::sscanf (s.c_str(), "H %d %d", &h, &w) == 2) { hostSync = h != 0; editorW = juce::jlimit (900, 2400, w); } ++loads;
}
juce::AudioProcessorEditor* KnetProcessor::createEditor() { return new KnetEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KnetProcessor(); }
