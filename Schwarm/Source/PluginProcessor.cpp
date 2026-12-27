#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace schwarm;

const std::vector<ParamDef>& layerParams()
{
    static const std::vector<ParamDef> d {
        { "on", "On", 0, 1, 0, 0, "Off|On" },
        { "mode", "Engine", 0, 1, 0, 0, "Granular|Oscillator" },
        { "source", "Source", 0, 6, 0, 0, "Glas|Chor|Saite|Wind|Metall|Puls|Own file" },
        { "wave", "Wave", 0, 3, 0, 0, "Sine|Triangle|Saw|Square" },
        { "position", "Position", 0, 1, 0.3f, 0, nullptr },
        { "scan", "Scan", -2, 2, 0, 0, nullptr },
        { "size", "Size ms", 5, 800, 90, 90, nullptr },
        { "density", "Density", 1, 120, 20, 20, nullptr },
        { "spray", "Spray", 0, 1, 0.05f, 0.2f, nullptr },
        { "detune", "Detune ct", 0, 1200, 8, 60, nullptr },
        { "shape", "Shape", 0, 1, 0.5f, 0, nullptr },
        { "reverse", "Reverse", 0, 1, 0, 0, nullptr },
        { "width", "Width", 0, 1, 0.5f, 0, nullptr },
        { "coarse", "Coarse", -36, 36, 0, 0, nullptr },
        { "fine", "Fine ct", -100, 100, 0, 0, nullptr },
        { "level", "Level", 0, 1, 0.7f, 0, nullptr },
        { "pan", "Pan", -1, 1, 0, 0, nullptr },
        { "fm", "FM Amt", 0, 1, 0.25f, 0, nullptr },
        { "filter", "Filter", 0, 3, 0, 0, "Off|Lowpass|Bandpass|Highpass" },
        { "cutoff", "Cutoff", 30, 18000, 18000, 1000, nullptr },
        { "reso", "Reso", 0, 1, 0.1f, 0, nullptr },
        { "filterenv", "Env>Cut", -1, 1, 0, 0, nullptr },
        { "attack", "Attack", 0.002f, 8, 0.01f, 0.4f, nullptr },
        { "decay", "Decay", 0.005f, 8, 0.4f, 0.6f, nullptr },
        { "sustain", "Sustain", 0, 1, 0.8f, 0, nullptr },
        { "release", "Release", 0.005f, 12, 0.5f, 1, nullptr } };
    return d;
}

const std::vector<ParamDef>& globalParams()
{
    static const char* targets = "Off|Position|Size|Density|Pitch|Cutoff|Level|Pan|FM";
    static const char* shapes = "Sine|Triangle|Saw|Square|Random";
    static const char* layers = "All|Layer 1|Layer 2|Layer 3|Layer 4";
    static const std::vector<ParamDef> d {
        { "algo", "FM Routing", 0, 5, 0, 0, "1 2 3 4 (no FM)|2>1, 3, 4|2>1, 4>3|4>3>2>1|2+3+4>1|3>2>1, 4" },
        { "lfo1rate", "LFO 1 Hz", 0.02f, 20, 0.3f, 1, nullptr }, { "lfo1depth", "Depth", 0, 1, 0, 0, nullptr },
        { "lfo1shape", "Shape", 0, 4, 0, 0, shapes }, { "lfo1target", "Target", 0, 8, 1, 0, targets }, { "lfo1layer", "Layer", 0, 4, 0, 0, layers },
        { "lfo2rate", "LFO 2 Hz", 0.02f, 20, 3, 1, nullptr }, { "lfo2depth", "Depth", 0, 1, 0, 0, nullptr },
        { "lfo2shape", "Shape", 0, 4, 0, 0, shapes }, { "lfo2target", "Target", 0, 8, 5, 0, targets }, { "lfo2layer", "Layer", 0, 4, 0, 0, layers },
        { "dtime", "Delay s", 0.02f, 1.5f, 0.375f, 0.3f, nullptr }, { "dfeedback", "Feedback", 0, 0.92f, 0.35f, 0, nullptr },
        { "dmix", "Delay", 0, 1, 0, 0, nullptr }, { "rsize", "Room", 0, 1, 0.7f, 0, nullptr },
        { "rmix", "Reverb", 0, 1, 0.25f, 0, nullptr }, { "volume", "Volume", 0, 1, 0.7f, 0, nullptr } };
    return d;
}

juce::AudioProcessorValueTreeState::ParameterLayout SchwarmProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;
    auto add = [&] (const juce::String& id, const juce::String& name, const ParamDef& d, float def)
    {
        if (d.choices != nullptr)
            out.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, juce::StringArray::fromTokens (d.choices, "|", ""), (int) def));
        else
        {
            juce::NormalisableRange<float> r (d.lo, d.hi);
            if (d.skewMid > 0) r.setSkewForCentre (d.skewMid);
            out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def,
                     juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, std::abs (v) >= 100 ? 0 : std::abs (v) >= 10 ? 1 : 2); })));
        }
    };
    for (int l = 0; l < kLayers; ++l)
        for (auto& d : layerParams())
            add (lid (l, d.id), "L" + juce::String (l + 1) + " " + d.name, d, juce::String (d.id) == "on" && l == 0 ? 1.0f : d.def);
    for (auto& d : globalParams()) add (d.id, d.name, d, d.def);
    return out;
}

SchwarmProcessor::SchwarmProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SCHWARM", createLayout())
{
    for (int i = 0; i < kSources; ++i) factory[(size_t) i] = std::make_shared<const Sample> (makeSource (i));
    for (int l = 0; l < kLayers; ++l)
        for (size_t i = 0; i < layerParams().size(); ++i) layerRaw[(size_t) l][i] = apvts.getRawParameterValue (lid (l, layerParams()[i].id));
    for (size_t i = 0; i < globalParams().size(); ++i) globalRaw[i] = apvts.getRawParameterValue (globalParams()[i].id);
    loadPreset (0);
}

void SchwarmProcessor::set (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void SchwarmProcessor::prepareToPlay (double rate, int)
{
    sr = rate; engine.prepare (rate);
    delay.setSize (2, (int) (rate * 1.6) + 1); delay.clear(); delayPos = 0;
    delaySmooth = (float) (get ("dtime") * rate);
    reverb.setSampleRate (rate); reverb.reset();
}

void SchwarmProcessor::updateParams()
{
    for (int l = 0; l < kLayers; ++l)
    {
        int i = 0; auto next = [&] { return layerRaw[(size_t) l][(size_t) i++]->load(); };
        auto nexti = [&] { return juce::roundToInt (next()); };
        auto& p = engine.params.layer[(size_t) l];
        p.on = nexti(); p.mode = nexti(); const int source = nexti(); p.wave = nexti();
        p.position = next(); p.scan = next(); p.size = next(); p.density = next(); p.spray = next(); p.detune = next();
        p.shape = next(); p.reverse = next(); p.width = next(); p.coarse = (float) nexti(); p.fine = next();
        p.level = next(); p.pan = next(); p.fm = next(); p.filter = nexti(); p.cutoff = next(); p.reso = next();
        p.filterEnv = next(); p.attack = next(); p.decay = next(); p.sustain = next(); p.release = next();
        engine.sample[(size_t) l] = source < kSources ? factory[(size_t) source].get() : user[(size_t) l].get();
    }
    auto g = [&] (int i) { return globalRaw[(size_t) i]->load(); };
    engine.params.algo = juce::roundToInt (g (0));
    for (int i = 0; i < 2; ++i)
    {
        auto& f = engine.params.lfo[(size_t) i]; const int o = 1 + i * 5;
        f.rate = g (o); f.depth = g (o + 1); f.shape = juce::roundToInt (g (o + 2)); f.target = juce::roundToInt (g (o + 3)); f.layer = juce::roundToInt (g (o + 4));
    }
}

void SchwarmProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedLock lock (sampleLock);
    const int n = buffer.getNumSamples();
    buffer.clear();
    updateParams();
    keyboard.processNextMidiBuffer (midi, 0, n, true);

    auto* l = buffer.getWritePointer (0); auto* r = buffer.getWritePointer (1);
    int done = 0;
    auto renderTo = [&] (int to) { if (to > done) { engine.process (l + done, r + done, to - done); done = to; } };
    for (const auto meta : midi)
    {
        renderTo (juce::jlimit (0, n, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) engine.setBend ((m.getPitchWheelValue() - 8192) / 8192.0f * 2);
        else if (m.isController() && m.getControllerNumber() == 1) engine.setModWheel (m.getControllerValue() / 127.0f);
        else if (m.isController() && m.getControllerNumber() == 64) engine.setPedal (m.getControllerValue() >= 64);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
    }
    renderTo (n);

    // Ping-Pong-Delay
    const float target = (float) (get ("dtime") * sr), fb = get ("dfeedback"), mix = get ("dmix");
    const int len = delay.getNumSamples();
    auto* dl = delay.getWritePointer (0); auto* dr = delay.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        delaySmooth += (target - delaySmooth) * 0.0005f;
        float q = (float) delayPos - delaySmooth; if (q < 0) q += (float) len;
        const int a = (int) q % len, b = (a + 1) % len; const float f = q - std::floor (q);
        const float el = dl[a] + f * (dl[b] - dl[a]), er = dr[a] + f * (dr[b] - dr[a]);
        dl[delayPos] = 0.5f * (l[i] + r[i]) + er * fb; dr[delayPos] = el * fb;
        delayPos = (delayPos + 1) % len;
        l[i] += el * mix; r[i] += er * mix;
    }

    const float wet = get ("rmix");
    juce::Reverb::Parameters rp; rp.roomSize = get ("rsize"); rp.damping = 0.35f; rp.wetLevel = wet * 0.5f; rp.dryLevel = (1 - wet * 0.5f) * 0.5f; rp.width = 1;
    reverb.setParameters (rp); reverb.processStereo (l, r, n);

    const float gain = get ("volume") * get ("volume") * 3.0f;
    for (int c = 0; c < 2; ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < n; ++i) d[i] = std::tanh (d[i] * gain);
    }
}

bool SchwarmProcessor::loadFile (int layer, const juce::File& file)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 64 || reader->sampleRate <= 0) return false;
    const int n = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 30)); // höchstens 30 s
    juce::AudioBuffer<float> b (2, n); b.clear();
    reader->read (&b, 0, n, 0, true, true);
    if (reader->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, n);
    auto s = std::make_shared<Sample>(); s->rate = reader->sampleRate;
    s->l.assign (b.getReadPointer (0), b.getReadPointer (0) + n); s->r.assign (b.getReadPointer (1), b.getReadPointer (1) + n);
    {
        const juce::ScopedLock lock (sampleLock);
        user[(size_t) layer] = s; userName[(size_t) layer] = file.getFileName();
    }
    set (lid (layer, "source"), (float) kSources); set (lid (layer, "mode"), 0); set (lid (layer, "on"), 1);
    return true;
}

std::shared_ptr<const Sample> SchwarmProcessor::sampleFor (int layer)
{
    const juce::ScopedLock lock (sampleLock);
    const int source = juce::roundToInt (get (lid (layer, "source")));
    return source < kSources ? factory[(size_t) source] : user[(size_t) layer];
}

juce::String SchwarmProcessor::sampleName (int layer)
{
    const juce::ScopedLock lock (sampleLock);
    if (juce::roundToInt (get (lid (layer, "source"))) < kSources) return apvts.getParameter (lid (layer, "source"))->getCurrentValueAsText();
    return user[(size_t) layer] ? userName[(size_t) layer] : juce::String ("No file - drop audio here");
}

// Eigene Samples wandern als FLAC mit ins Projekt, damit das Set auf jedem Rechner gleich klingt.
void SchwarmProcessor::getStateInformation (juce::MemoryBlock& out)
{
    auto xml = apvts.copyState().createXml();
    xml->setAttribute ("program", program);
    const juce::ScopedLock lock (sampleLock);
    for (int l = 0; l < kLayers; ++l)
    {
        auto s = user[(size_t) l]; if (! s) continue;
        juce::AudioBuffer<float> b (2, s->size());
        b.copyFrom (0, 0, s->l.data(), s->size()); b.copyFrom (1, 0, s->r.data(), s->size());
        juce::MemoryBlock data;
        {
            juce::FlacAudioFormat flac;
            auto* stream = new juce::MemoryOutputStream (data, false);
            std::unique_ptr<juce::AudioFormatWriter> w (flac.createWriterFor (stream, s->rate, 2, 24, {}, 0));
            if (! w) { delete stream; continue; }
            w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        }
        auto* e = xml->createNewChildElement ("SAMPLE");
        e->setAttribute ("layer", l); e->setAttribute ("name", userName[(size_t) l]); e->setAttribute ("data", data.toBase64Encoding());
    }
    copyXmlToBinary (*xml, out);
}

void SchwarmProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (! xml || ! xml->hasTagName ("SCHWARM")) return;
    program = juce::jlimit (0, (int) presets().size() - 1, xml->getIntAttribute ("program"));
    std::array<std::shared_ptr<const Sample>, kLayers> loaded; std::array<juce::String, kLayers> names;
    for (auto* e : xml->getChildWithTagNameIterator ("SAMPLE"))
    {
        const int l = e->getIntAttribute ("layer", -1);
        juce::MemoryBlock mb;
        if (l < 0 || l >= kLayers || ! mb.fromBase64Encoding (e->getStringAttribute ("data"))) continue;
        juce::FlacAudioFormat flac;
        std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (mb, false), true));
        if (! r || r->lengthInSamples < 1 || r->lengthInSamples > 192000 * 30) continue;
        juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true);
        auto s = std::make_shared<Sample>(); s->rate = r->sampleRate;
        s->l.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples()); s->r.assign (b.getReadPointer (1), b.getReadPointer (1) + b.getNumSamples());
        loaded[(size_t) l] = s; names[(size_t) l] = e->getStringAttribute ("name");
    }
    { const juce::ScopedLock lock (sampleLock); user = loaded; userName = names; }
    xml->deleteAllChildElementsWithTagName ("SAMPLE");
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "Glass Cloud", "1.source=0 1.size=220 1.density=18 1.spray=0.25 1.scan=0.15 1.attack=0.6 1.release=2.5 rmix=0.4" },
        { "Choir Drift", "1.source=1 1.size=300 1.density=14 1.scan=0.1 1.spray=0.1 1.attack=1.2 1.release=3 2.on=1 2.source=1 2.coarse=12 2.level=0.35 2.size=180 2.position=0.6 2.attack=2 2.release=4 lfo1depth=0.25 lfo1rate=0.08 rmix=0.45" },
        { "Grain Pluck", "1.source=2 1.position=0.02 1.scan=1 1.size=60 1.density=35 1.spray=0.01 1.detune=4 1.decay=0.5 1.sustain=0 1.release=0.4 1.filter=1 1.cutoff=900 1.filterenv=0.6 dmix=0.3 rmix=0.2" },
        { "Wind Organ", "1.source=3 1.size=150 1.density=30 1.scan=0.5 1.attack=0.3 1.release=1.5 2.on=1 2.mode=1 2.wave=0 2.level=0.35 2.attack=0.4 2.release=1.5" },
        { "Metal Swarm", "1.source=4 1.size=40 1.density=60 1.spray=0.6 1.detune=40 1.reverse=0.5 1.width=1 lfo1depth=0.5 lfo1rate=0.15 rmix=0.35" },
        { "Pulse Machine", "1.source=5 1.position=0 1.scan=1 1.size=120 1.density=16 1.spray=0 1.detune=0 1.shape=0.8 1.width=0.2 dmix=0.25 dtime=0.375 rmix=0.15" },
        { "Frozen Strings", "1.source=2 1.position=0.27 1.size=400 1.density=25 1.spray=0.02 1.attack=0.8 1.release=3 2.on=1 2.source=2 2.position=0.53 2.size=350 2.coarse=7 2.level=0.4 2.attack=1.5 2.release=3 rmix=0.4" },
        { "FM Bell", "algo=1 1.mode=1 1.decay=2.5 1.sustain=0 1.release=2 2.on=1 2.mode=1 2.coarse=19 2.fine=7 2.fm=0.55 2.decay=1.2 2.sustain=0 2.release=1.5 rmix=0.35" },
        { "FM Grain Bass", "algo=1 1.source=2 1.position=0.01 1.size=70 1.density=50 1.spray=0 1.detune=3 1.coarse=-12 1.width=0 1.filter=1 1.cutoff=700 1.filterenv=0.4 1.decay=0.3 1.sustain=0.5 1.release=0.15 2.on=1 2.mode=1 2.coarse=-12 2.fm=0.35 2.decay=0.25 2.sustain=0.2 rmix=0.05" },
        { "Stacked FM Pad", "algo=2 1.mode=1 1.attack=1 1.release=3 2.on=1 2.mode=1 2.coarse=12 2.fm=0.3 2.attack=2 2.sustain=0.6 2.release=3 3.on=1 3.source=0 3.size=250 3.scan=0.1 3.attack=1.5 3.release=4 4.on=1 4.mode=1 4.coarse=7 4.fm=0.25 4.attack=3 4.release=4 lfo1target=8 lfo1depth=0.2 lfo1rate=0.1 lfo1layer=2 rmix=0.45" },
        { "Reverse Bloom", "1.source=0 1.reverse=1 1.size=600 1.density=8 1.spray=0.4 1.attack=1.5 1.release=4 1.width=1 dmix=0.35 dtime=0.6 dfeedback=0.55 rmix=0.5" },
        { "Saw Haze", "1.mode=1 1.wave=2 1.filter=1 1.cutoff=1200 1.reso=0.3 1.filterenv=0.3 1.attack=0.05 1.decay=1 2.on=1 2.source=1 2.level=0.5 2.size=200 2.scan=0.2 2.attack=0.8 2.release=2 lfo2depth=0.15 lfo2rate=0.3 rmix=0.3" } };
    return p;
}

void SchwarmProcessor::loadPreset (int index)
{
    program = juce::jlimit (0, (int) presets().size() - 1, index);
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (r->getParameterID() != "volume") r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& token : juce::StringArray::fromTokens (presets()[(size_t) program].values, " ", ""))
    {
        auto id = token.upToFirstOccurrenceOf ("=", false, false);
        if (id[1] == '.') id = lid (id.substring (0, 1).getIntValue() - 1, id.substring (2));
        jassert (apvts.getParameter (id) != nullptr);
        set (id, token.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
    }
}

void SchwarmProcessor::randomize()
{
    auto& r = juce::Random::getSystemRandom();
    auto f = [&] (float a, float b) { return a + r.nextFloat() * (b - a); };
    auto chance = [&] (float p) { return r.nextFloat() < p; };
    set ("algo", chance (0.6f) ? 0.0f : (float) r.nextInt (kAlgos));
    for (int l = 0; l < kLayers; ++l)
    {
        auto s = [&] (const char* id, float v) { set (lid (l, id), v); };
        const bool osc = chance (0.2f), own = juce::roundToInt (get (lid (l, "source"))) == kSources;
        s ("on", l == 0 || chance (0.35f) ? 1.0f : 0.0f); s ("mode", osc ? 1.0f : 0.0f); s ("wave", (float) r.nextInt (4));
        if (! own) s ("source", (float) r.nextInt (kSources)); // eigene Samples bleiben
        s ("position", f (0, 1)); s ("scan", chance (0.5f) ? f (-0.5f, 1) : 0); s ("size", f (20, 400)); s ("density", f (6, 50));
        s ("spray", f (0, 0.4f)); s ("detune", chance (0.8f) ? f (0, 20) : f (20, 200)); s ("shape", f (0.2f, 0.9f)); s ("reverse", chance (0.3f) ? f (0, 1) : 0); s ("width", f (0, 1));
        const float steps[] = { -12, 0, 0, 0, 7, 12, 19 };
        s ("coarse", steps[r.nextInt (7)]); s ("fine", f (-6, 6)); s ("level", l == 0 ? 0.75f : f (0.3f, 0.65f)); s ("pan", f (-0.4f, 0.4f)); s ("fm", f (0.05f, 0.5f));
        s ("filter", chance (0.4f) ? 1.0f : 0.0f); s ("cutoff", f (500, 9000)); s ("reso", f (0, 0.5f)); s ("filterenv", f (0, 0.5f));
        s ("attack", chance (0.5f) ? f (0.005f, 0.05f) : f (0.2f, 2)); s ("decay", f (0.2f, 2)); s ("sustain", f (0.4f, 1)); s ("release", f (0.2f, 3));
    }
    set ("lfo1depth", chance (0.5f) ? f (0.1f, 0.5f) : 0); set ("lfo1rate", f (0.05f, 2)); set ("lfo1target", (float) (1 + r.nextInt (3)));
    set ("lfo2depth", chance (0.3f) ? f (0.05f, 0.3f) : 0); set ("lfo2rate", f (0.1f, 6));
    set ("dmix", chance (0.4f) ? f (0.1f, 0.4f) : 0); set ("rmix", f (0.1f, 0.5f)); set ("rsize", f (0.4f, 0.9f));
}

juce::AudioProcessorEditor* SchwarmProcessor::createEditor() { return new SchwarmEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SchwarmProcessor(); }
