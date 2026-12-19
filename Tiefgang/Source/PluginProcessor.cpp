#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace tiefgang;

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& k : kParams)
    {
        const juce::ParameterID id (k.id, 1); const juce::String name (k.name), unit (k.info);
        if (k.kind == 'c')      l.add (std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (unit, "|", ""), (int) k.def));
        else if (k.kind == 'b') l.add (std::make_unique<juce::AudioParameterBool> (id, name, k.def > .5f));
        else if (k.kind == 'i') l.add (std::make_unique<juce::AudioParameterInt> (id, name, (int) k.min, (int) k.max, (int) k.def));
        else
        {
            juce::NormalisableRange<float> r (k.min, k.max);
            if (k.kind == 'e') r = { k.min, k.max, [] (float lo, float hi, float n) { return lo * std::pow (hi / lo, n); }, [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); } };
            l.add (std::make_unique<juce::AudioParameterFloat> (id, name, r, k.def, juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([unit] (float v, int) { return unit == "%" ? juce::String (juce::roundToInt (v * 100)) + " %" : juce::String (v, std::abs (v) < 10 ? 3 : 0) + " " + unit; })
                .withValueFromStringFunction ([unit] (const juce::String& s) { return s.getFloatValue() * (unit == "%" ? .01f : 1.f); })));
        }
    }
    return l;
}

TiefgangProcessor::TiefgangProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "TIEFGANG", layout())
{
    float P[NP]; for (int i = 0; i < NP; ++i) { raw[(size_t) i] = apvts.getRawParameterValue (kParams[i].id); par[(size_t) i] = apvts.getParameter (kParams[i].id); P[i] = kParams[i].def; }
    loadStyle (P, 0); loadSound (P, 0); P[p_scale] = (float) kStyles[0].scale; P[p_bpm] = (float) kStyles[0].bpm;
    juce::String seeds; for (int t = 0; t < TAKES; ++t) { generate (takes[(size_t) t].data(), P, (uint32_t) (t + 11), 0); seeds << (t ? "," : "") << "[" << (t + 11) << ",0]"; }
    for (int i = 0; i < NP; ++i) par[(size_t) i]->setValueNotifyingHost (par[(size_t) i]->convertTo0to1 (P[i]));
    uiInfo = "{\"seeds\":[" + seeds + "],\"sound\":0}";
}
void TiefgangProcessor::prepareToPlay (double sr, int) { for (int i = 0; i < NP; ++i) engine.P[i] = value (i); engine.prepare (sr); dirty = true; }
bool TiefgangProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled(); }

void TiefgangProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2 || n == 0) { buf.clear(); midi.clear(); return; }
    for (int i = 0; i < NP; ++i) engine.P[i] = value (i);
    if (dirty.load()) { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { dirty = false; std::memcpy (engine.pat, takes.data(), sizeof engine.pat); } }
    const bool follow = engine.P[p_host] > .5f; bool run = false; double ppq = 0;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (follow) if (auto b = pos->getBpm()) if (*b > 0) engine.P[p_bpm] = (float) *b; if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) { run = true; ppq = *q; } }
    juce::MidiBuffer out; auto collect = [&] (int from) { for (int i = 0; i < engine.nev; ++i) { const auto& e = engine.ev[i]; out.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.note, juce::jlimit (.01f, 1.f, e.vel)) : juce::MidiMessage::noteOff (1, e.note), juce::jlimit (0, n - 1, from + e.at)); } engine.nev = 0; };
    // Host-Start zählt nur, wenn die DAW läuft oder gerade gestoppt hat. Steht sie, darf Play im Plugin vorhören.
    if (follow && (run || hostRan)) engine.host (run, ppq);
    if (const int r = playReq.exchange (-1); r >= 0 && ! (run && follow)) engine.setPlay (r == 1);
    hostRan = run && follow; collect (0);
    if (const int k = uiNote.exchange (-1); k >= 0) { const float v = uiVel.load(); const float keep = engine.P[p_keys]; engine.P[p_keys] = 0; if (v > 0) engine.keyOn (k, v); else engine.keyOff (k); engine.P[p_keys] = keep; collect (0); }
    auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int at = 0; float pk[2] = { 0, 0 };
    auto go = [&] (int to) { if (to <= at) return; engine.process (L + at, R + at, to - at); collect (at); at = to; pk[0] = juce::jmax (pk[0], engine.meter[0]); pk[1] = juce::jmax (pk[1], engine.meter[1]); };
    for (const auto m : midi)
    {
        go (juce::jlimit (at, n, m.samplePosition)); const auto msg = m.getMessage();
        if (msg.isNoteOn()) engine.keyOn (msg.getNoteNumber(), msg.getFloatVelocity()); else if (msg.isNoteOff()) engine.keyOff (msg.getNoteNumber()); else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allOff();
        collect (juce::jmin (at, n - 1));
    }
    go (n); midi.swapWith (out); for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    for (size_t i = 0; i < 8; ++i) meter[i].store (i < 2 ? pk[i] : i == 7 ? (run && follow ? 1.f : 0.f) : engine.meter[i], std::memory_order_relaxed);
}

void TiefgangProcessor::key (int note, float vel) { uiVel = vel; uiNote = note; }
void TiefgangProcessor::setTake (int t, const float* d, int n) { if (t < 0 || t >= TAKES || n != PATN) return; const juce::SpinLock::ScopedLockType l (lock); for (int i = 0; i < n; ++i) if (std::isfinite (d[i])) takes[(size_t) t][(size_t) i] = i % FIELDS == DEG ? juce::jlimit ((float) LOW, (float) HIGH, d[i]) : juce::jlimit (0.f, i % FIELDS == LEN ? 16.f : 1.f, d[i]); dirty = true; }
TiefgangProcessor::Takes TiefgangProcessor::getTakes() const { const juce::SpinLock::ScopedLockType l (lock); return takes; }

void TiefgangProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto t = apvts.copyState(); const auto p = getTakes(); t.setProperty ("takes", juce::MemoryBlock (p.data(), sizeof p).toBase64Encoding(), nullptr); t.setProperty ("info", uiInfo, nullptr); t.setProperty ("w", editorW, nullptr); t.setProperty ("h", editorH, nullptr);
    if (auto x = t.createXml()) copyXmlToBinary (*x, d);
}
void TiefgangProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; const auto t = juce::ValueTree::fromXml (*x); apvts.replaceState (t);
    juce::MemoryBlock m; if (m.fromBase64Encoding (t["takes"].toString()) && m.getSize() == sizeof (Takes)) for (int s = 0; s < TAKES; ++s) setTake (s, static_cast<const float*> (m.getData()) + s * PATN, PATN);
    uiInfo = t["info"].toString(); editorW = juce::jlimit (760, 2400, (int) t.getProperty ("w", 1180)); editorH = juce::jlimit (560, 1600, (int) t.getProperty ("h", 860)); ++stateVersion;
}

TiefgangProcessor::Job TiefgangProcessor::job() const
{
    Job j; for (int i = 0; i < NP; ++i) j.p[(size_t) i] = value (i); if (const float b = meter[4].load(); value (p_host) > .5f && b > 20) j.p[p_bpm] = b;
    const int t = (int) value (p_take); j.pat = getTakes()[(size_t) (t - 1)]; j.p[p_take] = 1; for (int i : { (int) p_host, (int) p_kick, (int) p_keys }) j.p[(size_t) i] = 0; j.p[p_synth] = 1; j.rate = getSampleRate() > 0 ? getSampleRate() : 48000.0;
    auto pick = [this] (int p) { return juce::StringArray::fromTokens (juce::String (kParams[p].info), "|", "")[(int) value (p)]; };
    j.name = (juce::String (kStyles[(int) value (p_style)].name) + " " + pick (p_key).replace ("#", "s") + " " + pick (p_scale) + " " + juce::String (juce::roundToInt (j.p[p_bpm])) + " BPM Take " + juce::String (t)).replace ("&", "and"); return j;
}
juce::String TiefgangProcessor::Job::hash() const { juce::uint64 x = 1469598103934665603ull; auto add = [&x] (const void* q, size_t n) { for (size_t i = 0; i < n; ++i) x = (x ^ static_cast<const juce::uint8*> (q)[i]) * 1099511628211ull; }; add (p.data(), sizeof p); add (pat.data(), sizeof pat); add (&rate, sizeof rate); return juce::String::toHexString ((juce::int64) x); }
bool TiefgangProcessor::writeMidi (const Job& j, const juce::File& f) { uint8_t b[2048]; const int n = midiFile (j.p.data(), j.pat.data(), b); return f.replaceWithData (b, (size_t) n); }
bool TiefgangProcessor::writeWav (const Job& j, const juce::File& f, const std::function<bool()>& cancelled)
{
    juce::ScopedNoDenormals nd; auto r = std::make_unique<Render>(); std::memcpy (r->e.P, j.p.data(), sizeof r->e.P); std::memcpy (r->e.pat[0], j.pat.data(), sizeof r->e.pat[0]); r->begin (j.rate);
    std::vector<float> a, b; int n, k = 0; while ((n = r->next()) != 0) { if ((++k & 31) == 0 && cancelled()) return false; if (n > 0) { a.insert (a.end(), r->b[0], r->b[0] + n); b.insert (b.end(), r->b[1], r->b[1] + n); } }
    f.deleteFile(); auto os = f.createOutputStream(); if (os == nullptr) return false; juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), j.rate, 2, 24, {}, 0)); if (wr == nullptr) return false; os.release();
    const float* ch[] = { a.data(), b.data() }; return wr->writeFromFloatArrays (ch, 2, (int) a.size());
}
juce::AudioProcessorEditor* TiefgangProcessor::createEditor() { return new TiefgangEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TiefgangProcessor(); }
