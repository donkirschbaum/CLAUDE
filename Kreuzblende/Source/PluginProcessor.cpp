#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessor::BusesProperties KreuzProcessor::buses()
{
    auto b = BusesProperties().withInput ("Eingang", juce::AudioChannelSet::stereo(), juce::JUCEApplicationBase::isStandaloneApp())
                                                    .withOutput ("Mix", juce::AudioChannelSet::stereo(), true);
    for (int t = 1; t <= 8; ++t) b = b.withOutput ("Spur " + juce::String (t), juce::AudioChannelSet::stereo(), false);
    return b;
}

KreuzProcessor::KreuzProcessor() : AudioProcessor (buses())
{
    using F = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>; size_t n = 0;
    auto add = [&] (juce::RangedAudioParameter* p) { params[n++] = p; addParameter (p); };
    auto id = [] (const char* s, int t) { return juce::ParameterID (juce::String (s) + (t ? juce::String (t) : juce::String()), 1); };
    add (new F (id ("xfade", 0), "Crossfader", R (0, 1), 0)); add (new F (id ("master", 0), "Master", R (0, 1), .8f));
    for (int t = 1; t <= 8; ++t) add (new F (id ("level", t), "Spur " + juce::String (t) + " Pegel", R (0, 1.5f), 1));
    for (int t = 1; t <= 8; ++t) add (new F (id ("filter", t), "Spur " + juce::String (t) + " DJ-Filter", R (-1, 1), 0));
    for (int t = 1; t <= 8; ++t) add (new juce::AudioParameterBool (id ("mute", t), "Spur " + juce::String (t) + " Stumm", false));
    for (int t = 1; t <= 8; ++t) add (new juce::AudioParameterBool (id ("solo", t), "Spur " + juce::String (t) + " Solo", false));
    bridge.locked = [this] (const std::function<void()>& f) { const juce::SpinLock::ScopedLockType l (audioLock); f(); };
    hostSync = ! juce::JUCEApplicationBase::isStandaloneApp(); engine.prepare (44100);
}

bool KreuzProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto st = juce::AudioChannelSet::stereo();
    if (l.getMainOutputChannelSet() != st) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (const auto& b = l.outputBuses.getReference (i); ! b.isDisabled() && b != st) return false;
    for (const auto& b : l.inputBuses) if (! b.isDisabled() && b != st && b != juce::AudioChannelSet::mono()) return false;
    return true;
}

void KreuzProcessor::prepareToPlay (double sr, int block)
{
    const juce::ScopedLock l (bridgeLock); const juce::SpinLock::ScopedLockType a (audioLock);
    engine.prepare (sr); engine.recMode = bridge.prj->recLoop ? 2 : 0; inBuf.setSize (2, juce::jmax (64, block)); scratch.setSize (2, juce::jmax (64, block));
}

void KreuzProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); const juce::SpinLock::ScopedLockType l (audioLock);
    for (int i = 0; i < kHost; ++i) kb::Bridge::setHost (engine, i, host (i));
    // Transport
    bool synced = false;
    if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition())
    {
        haveHost = p->getPpqPosition().hasValue() && p->getBpm().hasValue();
        if (hostSync && haveHost) { synced = true; engine.hostSync (p->getIsPlaying(), *p->getPpqPosition() * 4.0, *p->getBpm()); playWanted = false; }
    }
    if (! synced) { engine.hostBpm = 0; if (engine.isPlaying() != playWanted.load()) engine.setPlaying (playWanted); }
    // Eingang sichern, da JUCE Ein- und Ausgaenge im selben Puffer uebergibt
    if (inBuf.getNumSamples() < n) { inBuf.setSize (2, n); scratch.setSize (2, n); }
    inBuf.clear(); const bool in = getBusCount (true) > 0 && getBus (true, 0)->isEnabled();
    if (in) { auto ib = getBusBuffer (buf, true, 0); for (int c = 0; c < 2 && ib.getNumChannels() > 0; ++c) inBuf.copyFrom (c, 0, ib, juce::jmin (c, ib.getNumChannels() - 1), 0, n); }
    buf.clear();
    for (const auto m : midi) { const auto msg = m.getMessage(); if (msg.isNoteOn()) engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity(), juce::jlimit (0, juce::jmax (0, n - 1), m.samplePosition)); else if (msg.isNoteOff()) engine.noteOff (msg.getNoteNumber()); else if (msg.isAllNotesOff() || msg.isAllSoundOff()) for (int k = 0; k < 128; ++k) engine.noteOff (k); }
    float* st[8][2] {}; bool any = false;
    for (int t = 0; t < 8; ++t) if (auto* b = getBus (false, t + 1); b != nullptr && b->isEnabled()) { auto o = getBusBuffer (buf, false, t + 1); if (o.getNumChannels() > 1) { st[t][0] = o.getWritePointer (0); st[t][1] = o.getWritePointer (1); any = true; } }
    auto out = getBusBuffer (buf, false, 0); if (out.getNumChannels() < 2) return; const float* ip[2] = { inBuf.getReadPointer (0), inBuf.getReadPointer (1) };
    engine.process (in ? ip : nullptr, out.getWritePointer (0), out.getWritePointer (1), any ? st : nullptr, n);
}

void KreuzProcessor::getStateInformation (juce::MemoryBlock& d)
{
    std::string s = "H"; char b[32]; for (int i = 0; i < kHost; ++i) { std::snprintf (b, sizeof b, " %.6g", (double) host (i)); s += b; }
    s += hostSync ? " 1" : " 0"; s += " " + std::to_string (editorW.load()) + " " + std::to_string (editorH.load()) + "\n"; { const juce::ScopedLock l (bridgeLock); s += bridge.save(); } d.replaceAll (s.data(), s.size());
}
void KreuzProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n < 16) return; const std::string s (static_cast<const char*> (d), (size_t) n); const auto e = s.find ('\n'); if (s[0] != 'H' || e == std::string::npos) return;
    { const juce::ScopedLock l (bridgeLock); if (! bridge.load (s.substr (e + 1))) return; }
    const auto t = juce::StringArray::fromTokens (juce::String (s.substr (1, e - 1)), " ", ""); juce::StringArray q; for (const auto& x : t) if (x.isNotEmpty()) q.add (x);
    for (int i = 0; i < kHost && i < q.size(); ++i) params[(size_t) i]->setValueNotifyingHost (params[(size_t) i]->convertTo0to1 (q[i].getFloatValue()));
    if (q.size() > kHost + 2) { hostSync = q[kHost].getIntValue() != 0; editorW = juce::jlimit (1100, 2400, q[kHost + 1].getIntValue()); editorH = juce::jlimit (720, 1600, q[kHost + 2].getIntValue()); } ++loads;
}

KreuzProcessor::Job KreuzProcessor::job (int bars)
{
    Job j; { const juce::ScopedLock l (bridgeLock); j.project = bridge.save(); j.name = juce::String::fromUTF8 (bridge.prj->name.c_str()); } j.bpm = engine.tempo(); j.bars = bars; for (int i = 0; i < kHost; ++i) j.host[(size_t) i] = host (i);
    j.key = juce::String ((juce::int64) std::hash<std::string>() (j.project)) + "/" + juce::String (bars) + "/" + juce::String (j.bpm, 3); for (float v : j.host) j.key << "/" << v; return j;
}
bool KreuzProcessor::render (const Job& j, const std::array<juce::File, 9>& files, std::array<bool, 9>& used, const std::function<bool()>& stop)
{
    auto e = std::make_unique<kb::Engine>(); e->prepare (44100); kb::Bridge b (*e); if (! b.load (j.project)) return false; b.prj->bpm = (float) j.bpm; e->songMode = false; e->recMode = b.prj->recLoop ? 2 : 0;
    for (int i = 0; i < kHost; ++i) kb::Bridge::setHost (*e, i, j.host[(size_t) i]); const int len = (int) std::lround (44100 * 240 / j.bpm * j.bars); std::array<juce::AudioBuffer<float>, 9> o; for (auto& x : o) { x.setSize (2, len); x.clear(); }
    juce::AudioBuffer<float> t (18, 512); e->setPlaying (true);
    for (int i = -len; i < len;) { if (stop()) return false; const int m = std::min (512, i < 0 ? -i : len - i); float* st[8][2]; for (int k = 0; k < 8; ++k) for (int c = 0; c < 2; ++c) st[k][c] = t.getWritePointer (2 + k * 2 + c); e->process (nullptr, t.getWritePointer (0), t.getWritePointer (1), st, m); if (i >= 0) for (int k = 0; k < 9; ++k) for (int c = 0; c < 2; ++c) o[(size_t) k].copyFrom (c, i, t, k * 2 + c, 0, m); i += m; }
    juce::WavAudioFormat f; for (size_t k = 0; k < 9; ++k) { used[k] = o[k].getMagnitude (0, len) > 1e-4f; files[k].deleteFile(); auto s = files[k].createOutputStream(); if (s == nullptr) return false; std::unique_ptr<juce::AudioFormatWriter> w (f.createWriterFor (s.get(), 44100, 2, 24, {}, 0)); if (w == nullptr) return false; s.release(); w->writeFromAudioSampleBuffer (o[k], 0, len); }
    return true;
}

juce::AudioProcessorEditor* KreuzProcessor::createEditor() { return new KreuzEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KreuzProcessor(); }
