#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace gz;

static juce::String showValue (const ParamDef& d, float v)
{
    const juce::String u (d.unit);
    if (u == "%")  return juce::String (juce::roundToInt (v * 100)) + " %";
    if (u == "Hz") return v >= 1000 ? juce::String (v / 1000, 2) + " kHz" : juce::String (v, v < 10 ? 2 : v < 100 ? 1 : 0) + " Hz";
    if (u == "s")  return v < 1 ? juce::String (v * 1000, v < 0.01f ? 1 : 0) + " ms" : juce::String (v, 2) + " s";
    return juce::String (v, 1) + " " + u;
}

juce::AudioProcessorValueTreeState::ParameterLayout GezeitenProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;
    for (auto& d : params())
    {
        const juce::ParameterID pid { juce::String (d.id), 1 };
        if (d.kind == Choice)
        {
            out.add (std::make_unique<juce::AudioParameterChoice> (pid, U (d.name), juce::StringArray::fromTokens (U (d.choices), "|", ""), (int) d.def));
            continue;
        }
        juce::NormalisableRange<float> r (d.lo, d.hi);
        if (d.kind == Log)
            r = { d.lo, d.hi, [] (float a, float b, float x) { return a * std::pow (b / a, x); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); }, [] (float a, float b, float v) { return juce::jlimit (a, b, v); } };
        const ParamDef* def = &d;
        out.add (std::make_unique<juce::AudioParameterFloat> (pid, U (d.name), r, d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([def] (float v, int) { return showValue (*def, v); })
            .withValueFromStringFunction ([def] (const juce::String& t)
            {
                const juce::String u (def->unit); const float v = t.replaceCharacter (',', '.').getFloatValue(); const auto s = t.toLowerCase();
                if (u == "%") return v / 100;
                if (u == "Hz") return s.contains ("k") ? v * 1000 : v;
                if (u == "s") return s.contains ("ms") ? v / 1000 : v;
                return v;
            })));
    }
    return out;
}

GezeitenProcessor::GezeitenProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GEZEITEN", createLayout())
{
    for (size_t i = 0; i < kNumParams; ++i) raw[i] = apvts.getRawParameterValue (juce::String (params()[i].id));
    setCurrentProgram (0);
    engine.prepare (48000);
}

bool GezeitenProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void GezeitenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0) return;
    if (getTotalNumInputChannels() == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // Im Plugin gibt die DAW Tempo, Position und Start/Stopp vor; die App hat keinen Host und laeuft durch
    double bpm = 120.0, ppq = 0.0; bool havePos = false, playing = wrapperType == wrapperType_Standalone;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 999.0, *b);
            if (pos->getIsPlaying())
            {
                playing = true;
                if (auto q = pos->getPpqPosition()) { ppq = *q; havePos = true; }
            }
        }
    engine.hostBpm = (float) bpm; engine.hostPlaying = playing;
    pull();
    auto* L = buffer.getWritePointer (0); auto* R = buffer.getWritePointer (1);
    int at = 0;
    auto advance = [&] (int to)
    {
        if (to <= at) return;
        engine.process (L + at, R + at, to - at, bpm, ppq + at * bpm / 60.0 / getSampleRate(), havePos, playing);
        at = to;
    };
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (! msg.isNoteOnOrOff() && ! msg.isAllNotesOff() && ! msg.isAllSoundOff()) continue;
        advance (juce::jlimit (0, n, m.samplePosition));
        if (msg.isNoteOn()) engine.noteOn (msg.getNoteNumber());
        else if (msg.isNoteOff()) engine.noteOff (msg.getNoteNumber());
        else engine.allOff();
    }
    advance (n);
    midi.clear();
}

void GezeitenProcessor::setValue (int id, float plain)
{
    auto* p = apvts.getParameter (juce::String (params()[(size_t) id].id));
    p->setValueNotifyingHost (p->convertTo0to1 (plain));
}

void GezeitenProcessor::setCurrentProgram (int i)
{
    if (i < 0 || i >= kPresets) return;
    program = i; userName.clear();
    const auto d = std::make_unique<PresetData> (makePreset (i));
    for (int k = 0; k < kNumParams; ++k) setValue (k, d->p[(size_t) k]);
    applyPatterns (engine, *d);
}

void GezeitenProcessor::step (int delta)
{
    if (userName.isEmpty()) { setCurrentProgram ((program + delta + kPresets) % kPresets); return; }
    const auto f = files(); int at = -1;
    for (int i = 0; i < f.size(); ++i) if (f[i].getFileNameWithoutExtension() == userName) at = i;
    if (at < 0) setCurrentProgram (program); else loadFile (f[(at + delta + f.size()) % f.size()]);
}

void GezeitenProcessor::remember()
{
    history.push_back (stateXml());
    if (history.size() > 40) history.erase (history.begin());
}
void GezeitenProcessor::undo()
{
    if (history.empty()) return;
    const auto x = std::move (history.back()); history.pop_back();
    applyXml (*x);
}

void GezeitenProcessor::randomise (Section s)
{
    remember();
    auto& rnd = juce::Random::getSystemRandom();
    const int cat = s == All || userName.isNotEmpty() ? rnd.nextInt (kCats - 1) : juce::jmin (program / kPerCat, kCats - 2);
    const auto d = std::make_unique<PresetData> (generate (cat, (uint32_t) rnd.nextInt (1 << 28) + 64));
    auto take = [&] (int a, int b) { for (int i = a; i <= b; ++i) setValue (i, d->p[(size_t) i]); };
    if (s == All)
    {
        // Mix und Pegel gehoeren zum Stil; der Rezept-Durchschnitt haelt die Lautstaerke im Rahmen
        float g = 0; for (int i = 0; i < kPerCat; ++i) g += kLevels[cat * kPerCat + i] / kPerCat;
        d->p[pOut] = juce::jlimit (-24.0f, 6.0f, d->p[pOut] + g);
        take (0, pPadX - 1);
    }
    if (s == FilterA || s == FilterB) { const int o = s == FilterA ? 0 : kFilterParams; take (o, o + kFilterParams - 1); }
    if (s == Source) take (pDrive, pFolRel);
    if (s == Envelopes) take (pFA, pTrig);
    if (s == Effect)
    {
        take (pFxType, pFxMix);
        if (value (pFxMix) < 0.15f) { setValue (pFxType, (float) rnd.nextInt (kFx)); setValue (pFxMix, 0.2f + 0.4f * rnd.nextFloat()); for (int k : { pFx1, pFx2, pFx3 }) setValue (k, rnd.nextFloat()); }
    }
    if (s == All) applyPatterns (engine, *d);
    if (s == Sequence)
    {
        Rand R ((uint32_t) rnd.nextInt()); auto& P = engine.pat[(size_t) value (pPattern)]; const int len = R.of ({ 4, 8, 8, 16 });
        for (int l = 0; l < kLanes; ++l)
        {
            float v[kSteps]; if (l == lGate) { const int hits = 3 + R.i (9); euclid (v, hits, 16, R.i (8)); } else motif (R, v, R.i (6), len);
            for (int i = 0; i < kSteps; ++i) P.v[(size_t) l][(size_t) i] = v[i];
        }
    }
    if (s == All) userName = "Random";
}

std::unique_ptr<juce::XmlElement> GezeitenProcessor::stateXml()
{
    auto xml = apvts.copyState().createXml();
    xml->setAttribute ("program", program); xml->setAttribute ("userName", userName);
    auto* pats = xml->createNewChildElement ("PATTERNS");
    for (int k = 0; k < kPatterns; ++k)
        for (int l = 0; l < kLanes; ++l)
        {
            juce::StringArray s;
            for (auto& v : engine.pat[(size_t) k].v[(size_t) l]) s.add (juce::String (v.load(), 3));
            auto* e = pats->createNewChildElement ("P");
            e->setAttribute ("pattern", k); e->setAttribute ("lane", l); e->setAttribute ("steps", s.joinIntoString (" "));
        }
    return xml;
}

bool GezeitenProcessor::applyXml (const juce::XmlElement& in)
{
    if (! in.hasTagName (apvts.state.getType())) return false;
    juce::XmlElement xml (in);
    program = juce::jlimit (0, kPresets - 1, xml.getIntAttribute ("program"));
    userName = xml.getStringAttribute ("userName");
    if (auto* pats = xml.getChildByName ("PATTERNS"))
    {
        for (auto* e : pats->getChildIterator())
        {
            auto& lane = engine.pat[(size_t) juce::jlimit (0, kPatterns - 1, e->getIntAttribute ("pattern"))].v[(size_t) juce::jlimit (0, kLanes - 1, e->getIntAttribute ("lane"))];
            const auto s = juce::StringArray::fromTokens (e->getStringAttribute ("steps"), " ", "");
            for (int i = 0; i < juce::jmin (kSteps, s.size()); ++i) lane[(size_t) i] = juce::jlimit (-1.0f, 1.0f, s[i].getFloatValue());
        }
        xml.removeChildElement (pats, true);
    }
    apvts.replaceState (juce::ValueTree::fromXml (xml));
    return true;
}

juce::File& GezeitenProcessor::folder()
{
    static juce::File f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("GEZEITEN Presets");
    return f;
}
juce::Array<juce::File> GezeitenProcessor::files() { auto f = folder().findChildFiles (juce::File::findFiles, false, "*.gezeiten"); f.sort(); return f; }

bool GezeitenProcessor::saveFile (const juce::File& f)
{
    const auto before = userName; userName = f.getFileNameWithoutExtension();
    if (f.getParentDirectory().createDirectory().wasOk() && stateXml()->writeTo (f)) return true;
    userName = before; return false;
}
bool GezeitenProcessor::loadFile (const juce::File& f)
{
    auto xml = juce::parseXML (f);
    if (xml == nullptr || ! applyXml (*xml)) return false;
    userName = f.getFileNameWithoutExtension(); return true;
}

void GezeitenProcessor::getStateInformation (juce::MemoryBlock& dest) { copyXmlToBinary (*stateXml(), dest); }
void GezeitenProcessor::setStateInformation (const void* data, int size) { if (auto xml = getXmlFromBinary (data, size)) applyXml (*xml); }
juce::AudioProcessorEditor* GezeitenProcessor::createEditor() { return new GezeitenEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GezeitenProcessor(); }
