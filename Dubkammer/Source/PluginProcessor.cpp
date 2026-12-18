#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace dub;

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& k : kParams)
    {
        const juce::ParameterID id (k.id, 1);
        static const std::pair<const char*, const char*> gn[] = { { "osc1", "Osc 1" }, { "osc2", "Osc 2" }, { "mix", "Mix" }, { "filter", "Filter" }, { "fenv", "Filter Env" }, { "aenv", "Amp Env" }, { "lfo1", "LFO 1" }, { "lfo2", "LFO 2" }, { "chord", "Chord" }, { "drive", "Drive" }, { "phaser", "Phaser" }, { "chorus", "Chorus" }, { "reverse", "Reverse" }, { "echo", "Space Echo" }, { "tape", "Tape Delay" }, { "reverb", "Reverb" }, { "pan", "Auto Pan" }, { "pump", "Pump" }, { "lofi", "Lo-Fi" }, { "out", "Output" }, { "seq", "Sequencer" }, { "global", "" } };
        juce::String name = juce::String::fromUTF8 (k.name);
        for (auto& g : gn) if (juce::String (g.first) == k.group) { const auto t = juce::String::fromUTF8 (g.second); if (t.isNotEmpty() && t != name) name = t + ": " + name; }
        if (k.kind == 'c')      l.add (std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (juce::String::fromUTF8 (k.info), "|", ""), (int) k.def));
        else if (k.kind == 'b') l.add (std::make_unique<juce::AudioParameterBool> (id, name, k.def > .5f));
        else if (k.kind == 'i') l.add (std::make_unique<juce::AudioParameterInt> (id, name, (int) k.min, (int) k.max, (int) k.def));
        else
        {
            const float a = k.min, b = k.max; const juce::String unit (k.info);
            juce::NormalisableRange<float> r (a, b);
            if (k.kind == 'e') r = juce::NormalisableRange<float> (a, b, [] (float lo, float hi, float n) { return lo * std::pow (hi / lo, n); }, [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); });
            l.add (std::make_unique<juce::AudioParameterFloat> (id, name, r, k.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([unit] (float v, int) { return unit == "%" ? juce::String (juce::roundToInt (v * 100)) + " %" : juce::String (v, v < 10 ? 2 : 0) + " " + unit; })
                       .withValueFromStringFunction ([unit] (const juce::String& s) { return s.getFloatValue() * (unit == "%" ? .01f : 1.f); })));
        }
    }
    return l;
}

DubkammerProcessor::DubkammerProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "DUBKAMMER", layout())
{
    for (int i = 0; i < NP; ++i) { raw[(size_t) i] = apvts.getRawParameterValue (kParams[i].id); par[(size_t) i] = apvts.getParameter (kParams[i].id); }
    meter[2] = -1.f; startTimerHz (90);
    // Startklang: erstes Preset mit seiner Sequenz
    const auto& s = kSounds[0]; const auto& q = kSeqs[0];
    for (int k = 0; k < s.n; ++k) par[(size_t) s.set[k].p]->setValueNotifyingHost (par[(size_t) s.set[k].p]->convertTo0to1 (s.set[k].v));
    for (int k = 0; k < NSEQP; ++k) par[(size_t) (SEQ0 + k)]->setValueNotifyingHost (par[(size_t) (SEQ0 + k)]->convertTo0to1 (q.p[k]));
    for (int i = 0; i < MAXSTEP; ++i) for (int f = 0; f < STEPF; ++f) steps[i][f] = i < (int) q.p[1] && f < 8 ? q.s[i].v[f] : (f == 2 ? -1.f : f == 3 || f == 4 ? .8f : f == 7 || f == 8 ? 1.f : f == 9 ? .5f : 0.f);
}

void DubkammerProcessor::prepareToPlay (double sr, int) { for (int i = 0; i < NP; ++i) engine.P[i] = value (i); engine.prepare (sr); dirty = true; }
bool DubkammerProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled(); }

void DubkammerProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2) { buf.clear(); return; }
    for (int i = 0; i < NP; ++i) engine.P[i] = value (i);
    if (dirty.load()) { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { std::memcpy (engine.step, steps, sizeof steps); dirty = false; } }
    bool playing = false; double ppq = 0;
    const bool follow = engine.P[phst] > .5f; bool dawTempo = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) if (*b > 0 && follow) { engine.P[pbpm] = (float) *b; dawTempo = true; } if (pos->getIsPlaying()) if (auto p = pos->getPpqPosition()) { playing = true; ppq = *p; } }
    engine.host (playing, ppq); if (force.exchange (false)) engine.restart(); keys.processNextMidiBuffer (midi, 0, n, true);
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int at = 0;
    for (const auto m : midi)
    {
        const int t = juce::jlimit (at, n, m.samplePosition); if (t > at) { engine.process (L + at, R + at, t - at); at = t; }
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity()); else if (msg.isNoteOff()) engine.noteOff (msg.getNoteNumber()); else if (msg.isController() && msg.getControllerNumber() < 120)
        {
            const Cc c { (msg.getChannel() - 1) * 128 + msg.getControllerNumber(), msg.getControllerValue() };
            if (isNonRealtime()) { applyCc (c, false); for (int i = 0; i < NP; ++i) if (i != pbpm) engine.P[i] = value (i); }      // Export der DAW: ohne Umweg über den Timer
            else { const auto w = fifo.write (1); if (w.blockSize1 > 0) ccs[(size_t) w.startIndex1] = c; }
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allOff();
    }
    if (n > at) engine.process (L + at, R + at, n - at); midi.clear();
    for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    for (size_t i = 0; i < meter.size(); ++i) meter[i].store (i == 14 ? (dawTempo ? 1.f : 0.f) : engine.meter[i], std::memory_order_relaxed);
    for (size_t w = 0; w < 4; ++w) { juce::uint32 b = 0; for (size_t i = 0; i < 32; ++i) if (engine.lit[w * 32 + i]) b |= 1u << i; lit[w].store (b, std::memory_order_relaxed); }
}

void DubkammerProcessor::timerCallback()
{
    const auto r = fifo.read (fifo.getNumReady()); for (int i = 0; i < r.blockSize1; ++i) applyCc (ccs[(size_t) (r.startIndex1 + i)], true); for (int i = 0; i < r.blockSize2; ++i) applyCc (ccs[(size_t) (r.startIndex2 + i)], true);
}
void DubkammerProcessor::applyCc (Cc c, bool mayLearn)
{
    const juce::ScopedLock l (mapLock); if (mayLearn && learn.isNotEmpty()) { map[learn] = c.id; learn.clear(); ++mapVersion; return; }
    const float n = (float) c.value / 127.f;
    for (const auto& [key, id] : map)
    {
        if (id != c.id) continue;
        if (key.startsWith ("p:")) { for (int i = 0; i < NP; ++i) if (key.substring (2) == kParams[i].id) { if (std::abs (param (i)->getValue() - n) > 1e-6f) param (i)->setValueNotifyingHost (n); break; } }
        else
        {
            const auto t = juce::StringArray::fromTokens (key, ":", ""); if (t.size() != 3) continue; const int f = t[2].getIntValue(); float v = n;
            switch (f) { case 0: case 5: case 6: v = n >= .5f ? 1.f : 0.f; break; case 1: v = std::round (n * 48 - 24); break; case 2: v = std::round (n * NCHORD) - 1; break; case 3: v = .1f + .9f * n; break; case 4: v = .1f * std::pow (640.f, n); break; default: break; }
            setStep (t[1].getIntValue(), f, v); ++stepVersion;
        }
    }
}
void DubkammerProcessor::setLearn (const juce::String& k) { const juce::ScopedLock l (mapLock); learn = k; }
void DubkammerProcessor::setMap (const juce::String& s)
{
    const juce::ScopedLock l (mapLock); map.clear();
    for (const auto& t : juce::StringArray::fromTokens (s, ";", "")) { const auto k = t.upToFirstOccurrenceOf ("=", false, false); const int v = t.fromFirstOccurrenceOf ("=", false, false).getIntValue(); if ((k.startsWith ("p:") || k.startsWith ("s:")) && v >= 0 && v < 2048) map[k] = v; }
    ++mapVersion;
}
juce::String DubkammerProcessor::getMap() const { const juce::ScopedLock l (mapLock); juce::StringArray a; for (const auto& [k, v] : map) a.add (k + "=" + juce::String (v)); return a.joinIntoString (";"); }

void DubkammerProcessor::setStep (int s, int f, float v) { if (s < 0 || s >= MAXSTEP || f < 0 || f >= STEPF || ! std::isfinite (v)) return; const juce::SpinLock::ScopedLockType l (lock); steps[s][f] = v; dirty = true; }
void DubkammerProcessor::setSteps (const float (&a)[MAXSTEP][STEPF]) { const juce::SpinLock::ScopedLockType l (lock); std::memcpy (steps, a, sizeof steps); dirty = true; }
void DubkammerProcessor::getSteps (float (&a)[MAXSTEP][STEPF]) const { const juce::SpinLock::ScopedLockType l (lock); std::memcpy (a, steps, sizeof steps); }

void DubkammerProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto t = apvts.copyState(); float a[MAXSTEP][STEPF]; getSteps (a); juce::StringArray s; for (auto& r : a) for (float v : r) s.add (juce::String (v, 3));
    t.setProperty ("steps", s.joinIntoString (" "), nullptr); t.setProperty ("info", uiInfo, nullptr); t.setProperty ("map", getMap(), nullptr); t.setProperty ("w", editorW, nullptr); t.setProperty ("h", editorH, nullptr);
    if (auto x = t.createXml()) copyXmlToBinary (*x, d);
}
void DubkammerProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; const auto t = juce::ValueTree::fromXml (*x);
    apvts.replaceState (t); const auto s = juce::StringArray::fromTokens (t["steps"].toString(), " ", "");
    const int w = s.size() == MAXSTEP * STEPF ? STEPF : 8;             // Projekte aus 1.0 (32 x 8) und 1.1 (64 x 8) weiter laden
    if (s.size() == MAXSTEP * STEPF || s.size() == MAXSTEP * 8 || s.size() == 32 * 8)
    {
        float a[MAXSTEP][STEPF] {}; for (auto& r : a) { r[2] = -1; r[3] = r[4] = .8f; r[7] = r[8] = 1; r[9] = .5f; }
        for (int i = 0; i < s.size(); ++i) a[i / w][i % w] = s[i].getFloatValue(); setSteps (a);
    }
    setMap (t["map"].toString()); uiInfo = t["info"].toString(); editorW = juce::jlimit (760, 2400, (int) t.getProperty ("w", 1180)); editorH = juce::jlimit (560, 1600, (int) t.getProperty ("h", 880)); ++stateVersion;
}
DubkammerProcessor::Job DubkammerProcessor::exportJob (int bars, bool loop) const
{
    Job j; for (int i = 0; i < NP; ++i) j.p[(size_t) i] = value (i); for (int i : { pson, phst, phol, pthr, pfrz }) j.p[(size_t) i] = 0; getSteps (j.steps); const float b = meter[12].load(); j.bpm = meter[14].load() > .5f && b > 20 ? b : value (pbpm); j.p[pbpm] = (float) j.bpm;
    j.rate = getSampleRate() > 0 ? getSampleRate() : 48000.0; j.bars = bars; j.loop = loop; j.trans = value (pson) > .5f ? (int) meter[15].load() : 0;
    auto n = juce::JSON::parse (uiInfo)["sN"].toString(); if (n.isEmpty()) n = juce::String::fromUTF8 (kSounds[0].name);
    j.name = juce::File::createLegalFileName ("Dubkammer " + n + " " + juce::String (juce::roundToInt (j.bpm)) + " BPM " + juce::String (bars) + (bars == 1 ? " Bar" : " Bars") + (loop ? "" : " Tail")); return j;
}
juce::String DubkammerProcessor::Job::key() const
{
    juce::MemoryBlock m; m.append (p.data(), sizeof p); m.append (steps, sizeof steps); const double d[] = { bpm, rate, (double) bars, loop ? 1. : 0., (double) trans }; m.append (d, sizeof d); return juce::String::toHexString (juce::String (m.toBase64Encoding()).hashCode64()) + name;
}
bool DubkammerProcessor::render (const Job& j, const juce::File& f, const std::function<bool()>& cancelled)
{
    bool any = false; for (int s = 0; s < juce::jlimit (1, MAXSTEP, (int) (j.p[psle] + .5f)); ++s) any = any || j.steps[s][0] > .5f; if (! any) return false;
    juce::ScopedNoDenormals nd; auto r = std::make_unique<Render>(); std::memcpy (r->e.P, j.p.data(), sizeof r->e.P); std::memcpy (r->e.step, j.steps, sizeof j.steps); r->e.prepare (j.rate); r->sr = j.rate; r->begin (j.bars, j.bpm, j.loop, j.trans);
    std::vector<float> c[2]; float L[512], R[512]; int n, k = 0;
    while ((n = r->next (L, R, 512)) >= 0) { if ((++k & 31) == 0 && cancelled()) return false; c[0].insert (c[0].end(), L, L + n); c[1].insert (c[1].end(), R, R + n); }
    if (j.loop) for (auto& x : c) { Render::blend (x.data(), r->len, r->fold); x.resize ((size_t) r->len); }
    f.deleteFile(); f.getParentDirectory().createDirectory(); auto os = f.createOutputStream(); if (os == nullptr) return false;
    juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), j.rate, 2, 24, {}, 0)); if (wr == nullptr) return false; os.release();
    const float* ch[] = { c[0].data(), c[1].data() }; return wr->writeFromFloatArrays (ch, 2, (int) c[0].size());
}
juce::AudioProcessorEditor* DubkammerProcessor::createEditor() { return new DubkammerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DubkammerProcessor(); }
