#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace wucht;
static constexpr int START = 60;                          // Startklang, wie in der Web-Version

static juce::String fullName (const Param& k)
{
    const juce::String g (k.group), n (k.name); if (g == "Global" || g == "Delay" || g == "Reverb" || n.startsWith (g.upToFirstOccurrenceOf (" ", false, false))) return n;
    return g + ": " + n;
}

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& k : kParams)
    {
        const juce::ParameterID id (k.id, 1); const auto name = fullName (k);
        if (k.kind == 'c')      l.add (std::make_unique<juce::AudioParameterChoice> (id, name, juce::StringArray::fromTokens (juce::String (k.info), "|", ""), (int) k.def));
        else if (k.kind == 'b') l.add (std::make_unique<juce::AudioParameterBool> (id, name, k.def > .5f));
        else if (k.kind == 'i' && juce::String (k.id).endsWith ("tg"))
            l.add (std::make_unique<juce::AudioParameterInt> (id, name, (int) k.min, (int) k.max, (int) k.def, juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v < 0 || v >= NP ? juce::String ("No Target") : fullName (kParams[v]); })));
        else if (k.kind == 'i') l.add (std::make_unique<juce::AudioParameterInt> (id, name, (int) k.min, (int) k.max, (int) k.def));
        else
        {
            const juce::String unit (k.info); juce::NormalisableRange<float> r (k.min, k.max);
            if (k.kind == 'e') r = juce::NormalisableRange<float> (k.min, k.max, [] (float lo, float hi, float n) { return lo * std::pow (hi / lo, n); }, [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); }, [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); });
            l.add (std::make_unique<juce::AudioParameterFloat> (id, name, r, k.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([unit] (float v, int) { return unit == "%" ? juce::String (juce::roundToInt (v * 100)) + " %" : juce::String (v, std::abs (v) < 10 ? 2 : 0) + " " + unit; })
                       .withValueFromStringFunction ([unit] (const juce::String& s) { return s.getFloatValue() * (unit == "%" ? .01f : 1.f); })));
        }
    }
    return l;
}

WuchtProcessor::WuchtProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Mix", juce::AudioChannelSet::stereo(), true).withOutput ("Kick", juce::AudioChannelSet::stereo(), false).withOutput ("Bass", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "WUCHT", layout())
{
    float P[NP]; for (int i = 0; i < NP; ++i) { raw[(size_t) i] = apvts.getRawParameterValue (kParams[i].id); par[(size_t) i] = apvts.getParameter (kParams[i].id); P[i] = kParams[i].def; }
    for (auto& p : pats) Engine::blank (p.data());
    loadSound (P, START); loadSeq (P, pats[0].data(), START);
    for (int i = 0; i < NP; ++i) par[(size_t) i]->setValueNotifyingHost (par[(size_t) i]->convertTo0to1 (P[i]));
    auto* o = new juce::DynamicObject(); o->setProperty ("s", START); o->setProperty ("q", START); o->setProperty ("sN", kSounds[START].name); o->setProperty ("qN", kSeqs[START].name); uiInfo = juce::JSON::toString (juce::var (o), true);
}

void WuchtProcessor::prepareToPlay (double sr, int) { for (int i = 0; i < NP; ++i) engine.P[i] = value (i); engine.prepare (sr); dirty = 0xff; held = -1; }
bool WuchtProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo() || ! l.getMainInputChannelSet().isDisabled()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false; return true;
}

void WuchtProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (getBusCount (false) < 1 || getChannelCountOfBus (false, 0) < 2) { buf.clear(); return; }
    for (int i = 0; i < NP; ++i) engine.P[i] = value (i);
    if (dirty.load() != 0) { const juce::SpinLock::ScopedTryLockType l (lock); if (l.isLocked()) { const auto d = dirty.exchange (0); for (size_t s = 0; s < NSLOT; ++s) if (d >> s & 1u) std::memcpy (engine.pat[s], pats[s].data(), sizeof engine.pat[s]); } }
    bool playing = false, dawTempo = false; double ppq = 0; const bool follow = engine.P[phost] > .5f;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) if (*b > 0 && follow) { engine.P[pbpm] = (float) *b; dawTempo = true; } if (pos->getIsPlaying()) if (auto p = pos->getPpqPosition()) { playing = true; ppq = *p; } }
    engine.host (playing, ppq); if (const int r = playReq.exchange (-1); r >= 0) engine.setPlay (r == 1 && ! (playing && follow));
    if (const float v = kickTrig.exchange (0); v > 0) engine.trigKick (v);
    if (const float v = bassTrig.exchange (-1); v > 0) engine.noteOn (bassNote.load(), v); else if (v == 0) engine.noteOff();
    std::array<float*, 6> dst {}; for (int b = 0; b < 3; ++b) if (b < getBusCount (false) && getChannelCountOfBus (false, b) == 2) { auto bb = getBusBuffer (buf, false, b); dst[(size_t) b * 2] = bb.getWritePointer (0); dst[(size_t) b * 2 + 1] = bb.getWritePointer (1); }
    auto run = [&] (int from, int to) { while (from < to) { const int m = juce::jmin (512, to - from); float* o[6]; for (size_t i = 0; i < 6; ++i) o[i] = dst[i] != nullptr ? dst[i] + from : scratch[i].data(); engine.process (o, m); for (int i = 0; i < 3; ++i) peak[i] = juce::jmax (peak[i], engine.meter[i]); from += m; } };
    peak[0] = peak[1] = peak[2] = 0; int at = 0;
    for (const auto m : midi)
    {
        const int t = juce::jlimit (at, n, m.samplePosition); run (at, t); at = t; const auto msg = m.getMessage();
        // Bis B0 (Note 35) spielt die Kick, ab C1 (36) chromatisch der Bass. C2 (48) = C im tiefen Register
        if (msg.isNoteOn()) { const int k = msg.getNoteNumber(); if (k < 36) engine.trigKick (msg.getFloatVelocity()); else { held = k; engine.noteOn ((float) (k - 12 - 26 - ((int) engine.P[proot] + 10) % 12), msg.getFloatVelocity()); } }
        else if (msg.isNoteOff()) { if (msg.getNoteNumber() == held) { held = -1; engine.noteOff(); } }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { held = -1; engine.allOff(); }
    }
    run (at, n); midi.clear();
    for (size_t i = 0; i < 16; ++i) meter[i].store (i < 3 ? peak[i] : i == 15 ? (dawTempo ? 1.f : 0.f) : engine.meter[i], std::memory_order_relaxed);
}

void WuchtProcessor::trigger (bool bass, float note, float vel) { if (bass) { bassNote = note; bassTrig = juce::jlimit (0.f, 1.f, vel); } else kickTrig = juce::jlimit (0.f, 1.f, vel); }
void WuchtProcessor::setPattern (int s, int o, const float* d, int n)
{
    if (s < 0 || s >= NSLOT || o < 0 || n < 0 || o + n > PATN) return; const juce::SpinLock::ScopedLockType l (lock);
    for (int i = 0; i < n; ++i) if (std::isfinite (d[i])) pats[(size_t) s][(size_t) (o + i)] = d[i];
    dirty.fetch_or (1u << s);
}
WuchtProcessor::Patterns WuchtProcessor::getPatterns() const { const juce::SpinLock::ScopedLockType l (lock); return pats; }

void WuchtProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto t = apvts.copyState(); const auto p = std::make_unique<Patterns> (getPatterns()); juce::MemoryOutputStream z; { juce::GZIPCompressorOutputStream g (z); g.write (p->data(), sizeof (Patterns)); }
    t.setProperty ("pats", z.getMemoryBlock().toBase64Encoding(), nullptr); t.setProperty ("info", uiInfo, nullptr); t.setProperty ("w", editorW, nullptr); t.setProperty ("h", editorH, nullptr); t.setProperty ("ex", exportBar, nullptr);
    if (auto x = t.createXml()) copyXmlToBinary (*x, d);
}
void WuchtProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; const auto t = juce::ValueTree::fromXml (*x); apvts.replaceState (t);
    juce::MemoryBlock z, raw8; if (z.fromBase64Encoding (t["pats"].toString())) { juce::MemoryInputStream in (z, false); juce::GZIPDecompressorInputStream g (in); g.readIntoMemoryBlock (raw8); if (raw8.getSize() == sizeof (Patterns)) for (int s = 0; s < NSLOT; ++s) setPattern (s, 0, static_cast<const float*> (raw8.getData()) + s * PATN, PATN); }
    uiInfo = t["info"].toString(); editorW = juce::jlimit (760, 2400, (int) t.getProperty ("w", 1240)); editorH = juce::jlimit (560, 1600, (int) t.getProperty ("h", 900)); exportBar = (bool) t.getProperty ("ex", true); ++stateVersion;
}

WuchtProcessor::Job WuchtProcessor::exportJob (int bars, bool loop) const
{
    Job j; for (int i = 0; i < NP; ++i) j.p[(size_t) i] = value (i); for (int i : { phost, pkmut, pksol, pbmut, pbsol }) j.p[(size_t) i] = 0;
    j.pat = std::make_shared<Patterns> (getPatterns()); const auto& q = (*j.pat)[(size_t) juce::jlimit (0, NSLOT - 1, (int) value (pslot) - 1)];
    if (bars <= 0) bars = juce::jmax (1, (int) std::ceil (juce::jmax (q[0] / Engine::rate (q[2]), q[1] / Engine::rate (q[3])) / 4 - 1e-6));
    const float b = meter[6].load(); j.bpm = meter[15].load() > .5f && b > 20 ? b : value (pbpm); j.p[pbpm] = (float) j.bpm; j.rate = getSampleRate() > 0 ? getSampleRate() : 48000.0; j.bars = bars; j.loop = loop;
    auto n = juce::JSON::parse (uiInfo)["sN"].toString(); if (n.isEmpty()) n = "Sound"; const auto key = juce::StringArray::fromTokens (juce::String (kParams[proot].info), "|", "")[(int) value (proot)].replace ("#", "s");
    n = n.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_").trim();
    j.name = n + " @ " + juce::String (juce::roundToInt (j.bpm)) + " BPM " + key + " " + juce::String (bars) + (bars == 1 ? " Bar" : " Bars") + (loop ? "" : " Tail");   // @ wird durch Kick, Bass oder Mix ersetzt
    return j;
}
juce::String WuchtProcessor::Job::key() const
{
    juce::MemoryBlock m; m.append (p.data(), sizeof p); m.append (pat->data(), sizeof (Patterns)); const double d[] = { bpm, rate, (double) bars, loop ? 1. : 0. }; m.append (d, sizeof d); juce::uint64 x = 1469598103934665603ull; for (const auto c : m) x = (x ^ (juce::uint8) c) * 1099511628211ull; return juce::String::toHexString ((juce::int64) x) + name;
}
bool WuchtProcessor::render (const Job& j, const std::array<juce::File, 3>& files, const std::function<bool()>& cancelled)
{
    const int slot = juce::jlimit (0, NSLOT - 1, (int) j.p[pslot] - 1); bool any = false; const auto& q = (*j.pat)[(size_t) slot]; for (size_t i = 0; i < 2 * MAXSTEP; ++i) any = any || q[OK_ + i * FIELDS] > .5f; if (! any) return false;
    juce::ScopedNoDenormals nd; auto r = std::make_unique<Render>(); std::memcpy (r->e.P, j.p.data(), sizeof r->e.P); for (size_t s = 0; s < NSLOT; ++s) std::memcpy (r->e.pat[s], (*j.pat)[s].data(), sizeof r->e.pat[s]); r->e.prepare (j.rate); r->begin (j.bars * 4.0, j.bpm, j.loop);
    std::array<std::vector<float>, 6> c; int n, k = 0;
    while ((n = r->next()) >= 0) { if ((++k & 31) == 0 && cancelled()) return false; for (size_t i = 0; i < 6; ++i) c[i].insert (c[i].end(), r->buf[i], r->buf[i] + n); }
    if (j.loop) for (auto& x : c) { Render::blend (x.data(), r->len, r->fold); x.resize ((size_t) r->len); }
    for (size_t f = 0; f < 3; ++f)
    {
        files[f].deleteFile(); files[f].getParentDirectory().createDirectory(); auto os = files[f].createOutputStream(); if (os == nullptr) return false;
        juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), j.rate, 2, 24, {}, 0)); if (wr == nullptr) return false; os.release();
        const float* ch[] = { c[f * 2].data(), c[f * 2 + 1].data() }; if (! wr->writeFromFloatArrays (ch, 2, (int) c[0].size())) return false;
    }
    return true;
}
juce::AudioProcessorEditor* WuchtProcessor::createEditor() { return new WuchtEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WuchtProcessor(); }
