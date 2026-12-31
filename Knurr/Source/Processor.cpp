#include "Processor.h"
#include "Editor.h"
using namespace knurr;

KnurrProcessor::KnurrProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), engine (std::make_unique<Engine>())
{
    for (int i = 0; i < NP; ++i)
    {
        const auto& d = defs[i]; const juce::ParameterID id { d.id, 1 };
        const float def = i <= TEMPO ? initSound[i] : d.def;
        if (d.kind == CHOICE) par[i] = new juce::AudioParameterChoice (id, d.name, juce::StringArray::fromTokens (juce::String (d.choices), "|", ""), (int) def);
        else if (d.kind == INT) par[i] = new juce::AudioParameterInt (id, d.name, (int) d.lo, (int) d.hi, (int) def, juce::AudioParameterIntAttributes().withLabel (d.unit));
        else
        {
            juce::NormalisableRange<float> r (d.lo, d.hi);
            if (d.kind == LOG) r = { d.lo, d.hi, [] (float a, float b, float t) { return a * std::pow (b / a, t); }, [] (float a, float b, float v) { return juce::jlimit (0.f, 1.f, std::log (v / a) / std::log (b / a)); } };
            const bool pct = d.unit[0] == 0;
            par[i] = new juce::AudioParameterFloat (id, d.name, r, juce::jlimit (d.lo, d.hi, def), juce::AudioParameterFloatAttributes().withLabel (pct ? "%" : d.unit)
                .withStringFromValueFunction ([pct] (float v, int) { return pct ? juce::String (v * 100, 1) : juce::String (v, 1); })
                .withValueFromStringFunction ([pct] (const juce::String& s) { return pct ? s.getFloatValue() / 100 : s.getFloatValue(); }));
        }
        addParameter (par[i]);
    }
    for (int i = 0; i < STEPS; ++i) steps[i] = initSteps[i];
}
void KnurrProcessor::prepareToPlay (double sr, int n) { collector.reset (sr); right.setSize (1, juce::jmax (n, 64)); for (int i = 0; i < NP; ++i) engine->p[i] = value (i); engine->prepare ((float) sr); }
void KnurrProcessor::snapshot (float* p, unsigned* s) const { for (int i = 0; i < NP; ++i) p[i] = value (i); for (int i = 0; i < STEPS; ++i) s[i] = steps[i]; }
void KnurrProcessor::note (int n, float v)
{
    auto m = v > 0 ? juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, n), juce::jlimit (0.01f, 1.f, v)) : juce::MidiMessage::noteOff (1, juce::jlimit (0, 127, n));
    m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001); if (getSampleRate() > 0) collector.addMessageToQueue (m);
}
void KnurrProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (n == 0) return;
    for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
    if (right.getNumSamples() < n) right.setSize (1, n); // only if a host breaks its own promise
    collector.removeNextBlockOfMessages (midi, n); snapshot (engine->p, engine->steps);
    Transport t;
    if (auto* h = getPlayHead()) if (const auto pos = h->getPosition())
    {
        if (const auto bpm = pos->getBpm()) { t.hasHost = wrapperType != wrapperType_Standalone; t.bpm = *bpm; }
        if (const auto ppq = pos->getPpqPosition()) { t.ppq = *ppq; t.hostPlaying = t.hasHost && pos->getIsPlaying(); }
    }
    hostRuns = t.hostPlaying; tempoNow = t.hasHost ? (float) t.bpm : engine->p[TEMPO];
    float* l = b.getWritePointer (0); float* r = b.getNumChannels() > 1 ? b.getWritePointer (1) : right.getWritePointer (0);
    const double ppq0 = t.ppq, perSample = t.bpm / 60 / getSampleRate(); int at = 0; float peak = 0;
    const auto run = [&] (int to) { while (at < to) { const int k = juce::jmin (to - at, 512); t.ppq = ppq0 + at * perSample; engine->process (l + at, r + at, k, t); peak = juce::jmax (peak, engine->peak); at += k; } };
    for (const auto e : midi)
    {
        run (juce::jlimit (0, n, e.samplePosition)); const auto m = e.getMessage();
        if (m.isNoteOn()) engine->noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine->noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) engine->bend = (float) (m.getPitchWheelValue() - 8192) / 8192.f * 2;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine->allOff();
    }
    run (n); if (b.getNumChannels() == 1) { b.addFrom (0, 0, right, 0, 0, n); b.applyGain (0.5f); }
    meterStep = (float) engine->curStep; meterLfo = engine->lfoNow; meterCut = engine->cutNow; meterPeak = peak; midi.clear();
}
void KnurrProcessor::getStateInformation (juce::MemoryBlock& m)
{
    juce::XmlElement x ("KNURR"); x.setAttribute ("version", 1); x.setAttribute ("info", info); x.setAttribute ("w", editorW); x.setAttribute ("h", editorH); x.setAttribute ("bars", bars);
    juce::StringArray s; for (auto& v : steps) s.add (juce::String ((int) v.load())); x.setAttribute ("steps", s.joinIntoString (","));
    for (int i = 0; i < NP; ++i) x.setAttribute (defs[i].id, (double) value (i)); copyXmlToBinary (x, m);
}
void KnurrProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName ("KNURR")) return;
    for (int i = 0; i < NP; ++i) if (x->hasAttribute (defs[i].id)) { const float v = (float) x->getDoubleAttribute (defs[i].id); if (std::isfinite (v)) setValue (i, juce::jlimit (defs[i].lo, defs[i].hi, v)); }
    const auto s = juce::StringArray::fromTokens (x->getStringAttribute ("steps"), ",", ""); if (s.size() == STEPS) for (int i = 0; i < STEPS; ++i) steps[i] = pack (unpack ((unsigned) s[i].getIntValue()));
    info = x->getStringAttribute ("info", "Project|"); editorW = juce::jlimit (480, 2600, x->getIntAttribute ("w", editorW)); editorH = juce::jlimit (420, 1700, x->getIntAttribute ("h", editorH)); bars = juce::jlimit (1, 8, x->getIntAttribute ("bars", bars)); ++stateVersion;
}
bool KnurrProcessor::renderWav (const juce::File& f, int nbars) const
{
    const double sr = getSampleRate() > 0 ? getSampleRate() : 48000; auto e = std::make_unique<Engine>(); snapshot (e->p, e->steps); e->p[TEMPO] = juce::jlimit (30.f, 300.f, tempoNow.load()); e->p[PLAY] = 1; e->p[MODE] = 0; e->prepare ((float) sr);
    const int n = juce::roundToInt (nbars * 240.0 / e->p[TEMPO] * sr); juce::AudioBuffer<float> b (2, n); Transport t; for (int i = 0; i < n; i += 512) e->process (b.getWritePointer (0, i), b.getWritePointer (1, i), juce::jmin (512, n - i), t);
    f.deleteFile(); auto o = f.createOutputStream(); if (o == nullptr) return false; juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (o.get(), sr, 2, 24, {}, 0)); if (wr == nullptr) return false; o.release(); return wr->writeFromAudioSampleBuffer (b, 0, n);
}
bool KnurrProcessor::writeMidi (const juce::File& f) const { float p[NP]; unsigned s[STEPS]; snapshot (p, s); p[TEMPO] = juce::jlimit (30.f, 300.f, tempoNow.load()); std::vector<unsigned char> o (16384); const int n = buildMidi (p, s, o.data(), (int) o.size()); return n > 0 && f.replaceWithData (o.data(), (size_t) n); }
juce::AudioProcessorEditor* KnurrProcessor::createEditor() { return new KnurrEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KnurrProcessor(); }
