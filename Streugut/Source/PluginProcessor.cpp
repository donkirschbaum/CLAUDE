#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::String textFor (int i, float v)
{
    const auto& p = sg::kParams[i]; const juce::String unit (p.unit), choices (p.choices);
    if (choices.isNotEmpty()) return juce::StringArray::fromTokens (choices, "|", "")[juce::roundToInt (v)];
    if (p.kind == sg::Toggle) return v > .5f ? "On" : "Off";
    if (unit == "%") return juce::String (v * 100, 1) + " %";
    if (p.kind == sg::Int) return juce::String (juce::roundToInt (v)) + (unit.isEmpty() ? "" : " " + unit);
    return juce::String (v, 2) + (unit.isEmpty() ? "" : " " + unit);
}
static float valueFor (int i, const juce::String& t)
{
    const auto& p = sg::kParams[i]; const juce::String choices (p.choices);
    if (choices.isNotEmpty()) { const int k = juce::StringArray::fromTokens (choices, "|", "").indexOf (t.trim(), true); return k >= 0 ? (float) k : t.getFloatValue(); }
    if (p.kind == sg::Toggle) return t.equalsIgnoreCase ("on") || t.getFloatValue() > .5f ? 1.f : 0.f;
    return juce::String (p.unit) == "%" ? t.getFloatValue() / 100 : t.getFloatValue();
}

StreugutProcessor::StreugutProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    last.fill (-1);
    for (int i = 0; i < sg::kNumParams; ++i)
    {
        const auto& p = sg::kParams[i];
        juce::NormalisableRange<float> r (p.min, p.max, [i] (float, float, float n) { return sg::toValue (i, n); }, [i] (float, float, float v) { return juce::jlimit (0.f, 1.f, sg::toNorm (i, v)); },
                                          [i] (float a, float b, float v) { v = juce::jlimit (a, b, v); return sg::kParams[i].kind >= sg::Int ? std::round (v) : v; });
        if (p.kind >= sg::Int) r.interval = 1;
        auto* a = new juce::AudioParameterFloat (juce::ParameterID (p.id, 1), p.name, r, p.def, juce::AudioParameterFloatAttributes()
                      .withStringFromValueFunction ([i] (float v, int) { return textFor (i, v); }).withValueFromStringFunction ([i] (const juce::String& t) { return valueFor (i, t); }));
        params[(size_t) i] = a; addParameter (a);
    }
    engine.prepare (44100); selectSource (28);
}

void StreugutProcessor::prepareToPlay (double rate, int) { const juce::SpinLock::ScopedLockType l (audioLock); engine.prepare (rate); }

void StreugutProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; buf.clear(); const int n = buf.getNumSamples(); if (buf.getNumChannels() < 2 || n == 0) return;
    const juce::SpinLock::ScopedLockType l (audioLock);
    for (int i = 0; i < sg::kNumParams; ++i) if (const float v = params[(size_t) i]->getValue(); v != last[(size_t) i]) { last[(size_t) i] = v; engine.setNorm (i, v); }

    bool synced = false, tempo = false;
    if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition()) if (const auto bpm = p->getBpm(); bpm.hasValue() && *bpm > 1)
    {
        tempo = true; hostPlaying = p->getIsPlaying();
        if (hostSync) { synced = true; const auto ppq = p->getPpqPosition(); engine.transport (true, p->getIsPlaying() && ppq.hasValue(), ppq.orFallback (0), *bpm); }
    }
    haveHost = tempo; if (! synced) engine.transport (false, false, 0, 0);

    float* L = buf.getWritePointer (0); float* R = buf.getWritePointer (1); int done = 0;
    for (const auto m : midi)
    {
        const int at = juce::jlimit (done, n, m.samplePosition); if (at > done) { engine.process (L + done, R + done, at - done); done = at; }
        const auto e = m.getMessage();
        if (e.isNoteOn()) engine.noteOn (e.getNoteNumber(), e.getFloatVelocity());
        else if (e.isNoteOff()) engine.noteOff (e.getNoteNumber());
        else if (e.isPitchWheel()) engine.bend ((float) (e.getPitchWheelValue() - 8192) / 8192.f);
        else if (e.isControllerOfType (1)) engine.wheel ((float) e.getControllerValue() / 127.f);
        else if (e.isSustainPedalOn()) engine.setSustain (true);
        else if (e.isSustainPedalOff()) engine.setSustain (false);
        else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff();
    }
    if (done < n) engine.process (L + done, R + done, n - done);
}

void StreugutProcessor::install (std::unique_ptr<sg::Sample> s)
{
    { const juce::SpinLock::ScopedLockType l (audioLock); s = engine.swapSample (std::move (s)); }   // alte Daten gibt der aufrufende Thread frei
}
void StreugutProcessor::selectSource (int i)
{
    auto s = std::make_unique<sg::Sample>();
    if (i == kUser) { const juce::ScopedLock l (dataLock); if (user.pcm.empty()) i = 0; else { std::vector<float> f (user.pcm.size()); for (size_t k = 0; k < f.size(); ++k) f[k] = (float) user.pcm[k] / 32767.f; s->set (f.data(), (int) f.size(), (float) user.rate); } }
    if (i != kUser) { i = juce::jlimit (0, sg::kNumSources - 1, i); const auto d = sg::SourceMaker::make (i); s->set (d.data(), (int) d.size(), 44100); }
    install (std::move (s)); source = i;
}
void StreugutProcessor::setUserSample (std::vector<int16_t> pcm, double rate, const juce::String& name)
{
    if (pcm.size() < 64) return; { const juce::ScopedLock l (dataLock); user.pcm = std::move (pcm); user.rate = rate > 1000 ? rate : 44100; user.name = name; } selectSource (kUser);
}
void StreugutProcessor::play (int key, float v) { const juce::SpinLock::ScopedLockType l (audioLock); if (v > 0) engine.noteOn (key, v); else engine.noteOff (key); }
void StreugutProcessor::control (Control c, float v) { const juce::SpinLock::ScopedLockType l (audioLock); if (c == Bend) engine.bend (v); else if (c == Wheel) engine.wheel (v); else engine.allOff(); }
int StreugutProcessor::packView (float* o) { const juce::SpinLock::ScopedLockType l (audioLock); return engine.packView (o); }

// Zustand: Kopf als JSON (Regler nach Namen), danach das eigene Sample als 16-Bit-PCM
void StreugutProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto* o = new juce::DynamicObject(); const juce::var root (o); auto* p = new juce::DynamicObject(); o->setProperty ("params", juce::var (p));
    for (int i = 0; i < sg::kNumParams; ++i) p->setProperty (sg::kParams[i].id, (double) params[(size_t) i]->getValue());
    o->setProperty ("source", source.load()); o->setProperty ("host", hostSync.load()); o->setProperty ("w", editorW.load()); o->setProperty ("h", editorH.load());
    const juce::ScopedLock l (dataLock); const bool withUser = source == kUser && ! user.pcm.empty();
    o->setProperty ("ui", ui); if (withUser) { o->setProperty ("name", user.name); o->setProperty ("rate", user.rate); o->setProperty ("frames", (int) user.pcm.size()); }
    juce::MemoryOutputStream s (d, false); s.writeString ("STREUGUT1"); s.writeString (juce::JSON::toString (root, true)); if (withUser) s.write (user.pcm.data(), user.pcm.size() * 2);
}
void StreugutProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size < 12) return; juce::MemoryInputStream s (data, (size_t) size, false); if (s.readString() != "STREUGUT1") return;
    const auto root = juce::JSON::parse (s.readString()); if (! root.isObject()) return; const auto p = root["params"];
    for (int i = 0; i < sg::kNumParams; ++i) if (p.hasProperty (sg::kParams[i].id)) params[(size_t) i]->setValueNotifyingHost (juce::jlimit (0.f, 1.f, (float) (double) p[sg::kParams[i].id]));
    hostSync = (bool) root.getProperty ("host", true); editorW = juce::jlimit (900, 2560, (int) root.getProperty ("w", 1280)); editorH = juce::jlimit (562, 1600, (int) root.getProperty ("h", 800));
    { const juce::ScopedLock l (dataLock); ui = root["ui"].toString(); }
    const int frames = root.getProperty ("frames", 0);
    if (frames >= 64 && (juce::int64) frames * 2 <= s.getNumBytesRemaining()) { std::vector<int16_t> pcm ((size_t) frames); s.read (pcm.data(), frames * 2); setUserSample (std::move (pcm), root["rate"], root["name"].toString()); }
    else selectSource (juce::jlimit (0, sg::kNumSources - 1, (int) root.getProperty ("source", 0)));
    ++loads;
}

juce::AudioProcessorEditor* StreugutProcessor::createEditor() { return new StreugutEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StreugutProcessor(); }
