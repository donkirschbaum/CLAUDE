#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessor::BusesProperties SchlagProcessor::buses()
{
    auto b = BusesProperties().withInput ("Eingang", juce::AudioChannelSet::stereo(), juce::JUCEApplicationBase::isStandaloneApp())
                                                    .withOutput ("Mix", juce::AudioChannelSet::stereo(), true);
    for (int t = 0; t < 4; ++t) b = b.withOutput ("Gruppe " + juce::String::charToString ((juce::juce_wchar) ('A' + t)), juce::AudioChannelSet::stereo(), false);
    return b;
}

SchlagProcessor::SchlagProcessor() : AudioProcessor (buses())
{
    using F = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>; size_t n = 0;
    auto add = [&] (juce::RangedAudioParameter* p) { params[n++] = p; addParameter (p); };
    for (int i = 0; i < kHost; ++i)
    {
        using namespace sf; juce::String n, id ("p" + juce::String (i)); auto grp = [] (int g) { return "Gruppe " + juce::String::charToString ((juce::juce_wchar) ('A' + g)) + " "; }; auto u = [] (const char* t) { return juce::String::fromUTF8 (t); };
        if (i == 0) n = "Master"; else if (i < H_MUTE) n = grp ((i - 1) / NF) + u (faderNames()[(i - 1) % NF]); else if (i < H_FX) n = grp (i - H_MUTE) + "Stumm"; else if (i < H_PUNCH) n = u (fxNames()[(i - H_FX) / 2]) + " " + u (fxLabel ((i - H_FX) / 2, (i - H_FX) % 2)); else if (i < H_CDRV) n = "Punch " + u (punchNames()[i - H_PUNCH]); else n = i == H_CDRV ? "Summe Drive" : "Summe Tempo";
        if (i >= H_MUTE && i < H_FX) add (new juce::AudioParameterBool (juce::ParameterID (id, 1), n, false)); else add (new F (juce::ParameterID (id, 1), n, R (0, 1), hostDef (i)));
    }
    bridge.locked = [this] (const std::function<void()>& f) { const juce::SpinLock::ScopedLockType l (audioLock); f(); };
    hostSync = ! juce::JUCEApplicationBase::isStandaloneApp(); engine.prepare (44100); pushHost();
}

void SchlagProcessor::pushHost()
{
    if (! bridge.hostDirty) return; bridge.hostDirty = false;
    for (int i = 0; i < kHost; ++i) { const float v = engine.H[i].load(); auto* p = params[(size_t) i]; last[(size_t) i] = v; if (std::abs (host (i) - v) > 1e-5f) { p->setValueNotifyingHost (v); last[(size_t) i] = host (i); engine.setHost (i, host (i)); } }
}

bool SchlagProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto st = juce::AudioChannelSet::stereo();
    if (l.getMainOutputChannelSet() != st) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (const auto& b = l.outputBuses.getReference (i); ! b.isDisabled() && b != st) return false;
    for (const auto& b : l.inputBuses) if (! b.isDisabled() && b != st && b != juce::AudioChannelSet::mono()) return false;
    return true;
}

void SchlagProcessor::prepareToPlay (double sr, int block)
{
    const juce::ScopedLock l (bridgeLock); const juce::SpinLock::ScopedLockType a (audioLock);
    engine.prepare (sr); inBuf.setSize (2, juce::jmax (64, block)); scratch.setSize (2, juce::jmax (64, block));
}

void SchlagProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); const juce::SpinLock::ScopedLockType l (audioLock);
    for (int i = 0; i < kHost; ++i) if (const float v = host (i); v != last[(size_t) i].load()) { last[(size_t) i] = v; engine.setHost (i, v); }
    // Transport
    bool synced = false;
    if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition())
    {
        haveHost = p->getPpqPosition().hasValue() && p->getBpm().hasValue();
        if (hostSync && haveHost) { synced = true; engine.hostSync (p->getIsPlaying(), *p->getPpqPosition(), *p->getBpm()); playWanted = false; }
    }
    if (! synced) { engine.hostBpm = 0; if (engine.isPlaying() != playWanted.load()) engine.setPlaying (playWanted); }
    // Eingang sichern, da JUCE Ein- und Ausgaenge im selben Puffer uebergibt
    if (inBuf.getNumSamples() < n) { inBuf.setSize (2, n); scratch.setSize (2, n); }
    inBuf.clear(); const bool in = getBusCount (true) > 0 && getBus (true, 0)->isEnabled();
    if (in) { auto ib = getBusBuffer (buf, true, 0); for (int c = 0; c < 2 && ib.getNumChannels() > 0; ++c) inBuf.copyFrom (c, 0, ib, juce::jmin (c, ib.getNumChannels() - 1), 0, n); }
    buf.clear();
    for (const auto m : midi)                                // Kanal 1: Pads ab C1 (A, B, C, D). Kanal 2-5: gewaehltes Pad der Gruppe A-D chromatisch, C3 = Originalton
    {
        const auto msg = m.getMessage(); const int at = juce::jlimit (0, juce::jmax (0, n - 1), m.samplePosition), ch = msg.getChannel(), k = msg.getNoteNumber();
        if (msg.isNoteOnOrOff())
        {
            const float v = msg.isNoteOn() ? juce::jmax (.01f, msg.getFloatVelocity()) : 0.f; int g, p, note = 0;
            if (ch >= 2 && ch <= 5) { g = ch - 2; p = engine.sel[g]; note = juce::jlimit (-36, 36, k - 60); } else { if (k < 36 || k >= 84) continue; g = (k - 36) / 12; p = (k - 36) % 12; }
            if (v > 0) engine.padOn (g, p, note, v, at); else engine.padOff (g, p, note);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allOff();
    }
    float* st[4][2] {}; bool any = false;
    for (int t = 0; t < 4; ++t) if (auto* b = getBus (false, t + 1); b != nullptr && b->isEnabled()) { auto o = getBusBuffer (buf, false, t + 1); if (o.getNumChannels() > 1) { st[t][0] = o.getWritePointer (0); st[t][1] = o.getWritePointer (1); any = true; } }
    auto out = getBusBuffer (buf, false, 0); if (out.getNumChannels() < 2) return; const float* ip[2] = { inBuf.getReadPointer (0), inBuf.getReadPointer (1) };
    engine.process (in ? ip : nullptr, out.getWritePointer (0), out.getWritePointer (1), any ? st : nullptr, n);
}

void SchlagProcessor::getStateInformation (juce::MemoryBlock& d)
{
    std::string s = "H";
    s += hostSync ? " 1" : " 0"; s += " " + std::to_string (editorW.load()) + " " + std::to_string (editorH.load()) + " " + std::to_string (host (0)) + "\n"; { const juce::ScopedLock l (bridgeLock); s += bridge.save(); } d.replaceAll (s.data(), s.size());
}
void SchlagProcessor::setStateInformation (const void* d, int n)
{
    if (d == nullptr || n < 16) return; const std::string s (static_cast<const char*> (d), (size_t) n); const auto e = s.find ('\n'); if (s[0] != 'H' || e == std::string::npos) return;
    { const juce::ScopedLock l (bridgeLock); if (! bridge.load (s.substr (e + 1))) return; pushHost(); }
    const auto q = juce::StringArray::fromTokens (juce::String (s.substr (1, e - 1)).trim(), " ", "");
    if (q.size() > 2) { hostSync = q[0].getIntValue() != 0; editorW = juce::jlimit (1100, 2400, q[1].getIntValue()); editorH = juce::jlimit (740, 1600, q[2].getIntValue()); } if (q.size() > 3) params[0]->setValueNotifyingHost (juce::jlimit (0.f, 1.f, q[3].getFloatValue())); ++loads;
}

SchlagProcessor::Job SchlagProcessor::job (int bars)
{
    Job j; { const juce::ScopedLock l (bridgeLock); j.project = bridge.save(); j.name = juce::String::fromUTF8 (bridge.prj->name.c_str()); } j.bpm = engine.tempo(); j.bars = bars; for (int i = 0; i < kHost; ++i) j.host[(size_t) i] = i >= sf::H_PUNCH && i < sf::H_CDRV ? 0.f : host (i);
    j.key = juce::String ((juce::int64) std::hash<std::string>() (j.project)) + "/" + juce::String (bars) + "/" + juce::String (j.bpm, 3); for (float v : j.host) j.key << "/" << v; return j;
}
bool SchlagProcessor::render (const Job& j, const std::array<juce::File, 5>& files, std::array<bool, 5>& used, const std::function<bool()>& stop)
{
    auto e = std::make_unique<sf::Engine>(); e->prepare (44100); sf::Bridge b (*e); if (! b.load (j.project)) return false; b.prj->bpm = (float) j.bpm; e->songMode = false;
    for (int i = 0; i < kHost; ++i) e->setHost (i, j.host[(size_t) i]); const int len = (int) std::lround (44100 * 240 / j.bpm * j.bars); std::array<juce::AudioBuffer<float>, 5> o; for (auto& x : o) { x.setSize (2, len); x.clear(); }
    juce::AudioBuffer<float> t (10, 512); e->setPlaying (true);
    for (int i = -len; i < len;) { if (stop()) return false; const int m = std::min (512, i < 0 ? -i : len - i); float* st[4][2]; for (int k = 0; k < 4; ++k) for (int c = 0; c < 2; ++c) st[k][c] = t.getWritePointer (2 + k * 2 + c); e->process (nullptr, t.getWritePointer (0), t.getWritePointer (1), st, m); if (i >= 0) for (int k = 0; k < 5; ++k) for (int c = 0; c < 2; ++c) o[(size_t) k].copyFrom (c, i, t, k * 2 + c, 0, m); i += m; }
    juce::WavAudioFormat f; for (size_t k = 0; k < 5; ++k) { used[k] = o[k].getMagnitude (0, len) > 1e-4f; files[k].deleteFile(); auto s = files[k].createOutputStream(); if (s == nullptr) return false; std::unique_ptr<juce::AudioFormatWriter> w (f.createWriterFor (s.get(), 44100, 2, 24, {}, 0)); if (w == nullptr) return false; s.release(); w->writeFromAudioSampleBuffer (o[k], 0, len); }
    return true;
}

juce::AudioProcessorEditor* SchlagProcessor::createEditor() { return new SchlagEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SchlagProcessor(); }
