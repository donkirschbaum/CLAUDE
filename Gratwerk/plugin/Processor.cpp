#include "Processor.h"
#include "Editor.h"
using namespace juce;
static bool layerOnly (int i) { using namespace gw; return i == ON || i == KLO || i == KHI || i == CHAN || i == PAN || i == TRANS; }
String gwFormat (const gw::ParamDef& d, float v)
{
    const String un = U (d.unit);
    if (d.opts[0] != 0) return StringArray::fromTokens (U (d.opts), "|", "")[roundToInt (v - d.mn)];
    if (un == "note") return MidiMessage::getMidiNoteName (roundToInt (v), true, true, 4);
    if (un == "%") return String (roundToInt (v * 100)) + " %";
    if (un == U ("°")) return String (roundToInt (v * 360)) + un;
    auto c = [] (float x, int dec) { return String (x, dec).replaceCharacter ('.', ','); };
    if (un == "s") return v < 0.1f ? c (v * 1000, v < 0.01f ? 1 : 0) + " ms" : c (v, 2) + " s";
    if (un == "Hz" && v >= 1000) return c (v / 1000, 1) + " kHz";
    if (d.curve == gw::INT) return String (roundToInt (v)) + (un.isEmpty() ? String() : " " + un);
    return (std::abs (v) >= 100 ? String (roundToInt (v)) : c (v, 2)) + (un.isEmpty() ? String() : " " + un);
}
float GwParam::getValueForText (const String& t) const
{
    if (def.opts[0] != 0) { const int i = StringArray::fromTokens (U (def.opts), "|", "").indexOf (t.trim()); return gw::valToNorm (def, i >= 0 ? def.mn + (float) i : def.def); }
    if (String (def.unit) == "note") { for (int n = 0; n < 128; ++n) if (MidiMessage::getMidiNoteName (n, true, true, 4) == t.trim()) return gw::valToNorm (def, (float) n); }
    float v = t.replaceCharacter (',', '.').getFloatValue(); if (t.contains ("%")) v /= 100; if (t.contains ("ms")) v /= 1000; if (t.contains ("kHz")) v *= 1000; if (U (def.unit) == U ("°")) v /= 360; return gw::valToNorm (def, v);
}
GwProcessor::GwProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true))
{
    tables = std::make_unique<gw::Tables>(); engine = std::make_unique<gw::Engine>(); engine->init (tables.get(), 48000);
    for (int k = 0; k < gw::PARTS; ++k) {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("e" + String (k + 1), "Ebene " + String (k + 1), " | ");
        for (int i = 0; i < gw::NP; ++i) { const auto& d = gw::PARAMS[i]; String grp = U (d.group).replace ("Oszillator", "Osz").upToFirstOccurrenceOf (U (" ·"), false, false); auto p = std::make_unique<GwParam> ("e" + String (k + 1) + "_" + d.id, "E" + String (k + 1) + " " + grp + " " + U (d.name), d); lp.push_back (p.get()); g->addChild (std::move (p)); }
        addParameterGroup (std::move (g));
    }
    for (int i = 0; i < gw::NG; ++i) { auto* p = new GwParam (gw::GLOBALS[i].id, U (gw::GLOBALS[i].name), gw::GLOBALS[i]); gp.push_back (p); addParameter (p); }
    par (0, gw::ON)->setValue (1);
    for (int i = 0; i < gw::NPRESET; ++i) if (U (gw::PRESET_CAT[i]) == U ("Flächen")) { choose (0, { 0, i }); break; }
    history.clear();
}
GwProcessor::~GwProcessor() = default;
void GwProcessor::prepareToPlay (double sr, int)
{
    engine->init (tables.get(), (float) sr); for (auto* p : lp) p->sent = -1; for (auto* p : gp) p->sent = -1; ready = true;
}
void GwProcessor::push (Ev e) { const auto w = fifo.write (1); if (w.blockSize1 > 0) evs[(size_t) w.startIndex1] = e; }
void GwProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer& midi)
{
    ScopedNoDenormals nd; const int n = b.getNumSamples(); if (! ready || b.getNumChannels() < 2) { b.clear(); return; }
    float bpm = glob (1)->real(); if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto t = pos->getBpm()) if (wrapperType != wrapperType_Standalone) bpm = (float) *t;
    for (int k = 0; k < gw::PARTS; ++k) for (int i = 0; i < gw::NP; ++i) { auto* p = par (k, i); const float v = p->v.load (std::memory_order_relaxed); if (v != p->sent) { p->sent = v; engine->setParam (k, i, gw::normToVal (p->def, v)); } }
    engine->setGlobal (0, glob (0)->real()); engine->setGlobal (1, bpm); engine->setGlobal (2, glob (2)->real());
    { const auto r = fifo.read (fifo.getNumReady()); auto run = [this] (int s, int c) { for (int i = s; i < s + c; ++i) { const auto e = evs[(size_t) i]; if (e.t == 0) engine->noteOn (0, e.n, e.v); else if (e.t == 1) engine->control (0, 1, e.v); else engine->panic(); } }; run (r.startIndex1, r.blockSize1); run (r.startIndex2, r.blockSize2); }
    int pos = 0; auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1);
    for (const auto meta : midi) {
        const int at = jlimit (pos, n, meta.samplePosition); if (at > pos) { engine->render (L + pos, R + pos, at - pos); pos = at; }
        const auto m = meta.getMessage(); const int c = m.getChannel();
        if (m.isNoteOn()) engine->noteOn (c, m.getNoteNumber(), m.getFloatVelocity()); else if (m.isNoteOff()) engine->noteOff (c, m.getNoteNumber());
        else if (m.isPitchWheel()) engine->control (c, 0, (float) (m.getPitchWheelValue() - 8192) / 8192.0f); else if (m.isControllerOfType (1)) engine->control (c, 1, m.getControllerValue() / 127.0f); else if (m.isControllerOfType (64)) engine->control (c, 3, m.getControllerValue() / 127.0f);
        else if (m.isChannelPressure()) engine->control (c, 2, m.getChannelPressureValue() / 127.0f); else if (m.isAllNotesOff() || m.isAllSoundOff()) engine->panic();
    }
    if (n > pos) engine->render (L + pos, R + pos, n - pos);
    for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
}
void GwProcessor::loadFactory (int k, int pr, bool all) { const uint16_t* q = gw::PRESET_DATA + pr * gw::NP; for (int i = 0; i < gw::NP; ++i) if (all || ! layerOnly (i)) set (k, i, gw::normToVal (gw::PARAMS[i], q[i] / 65535.0f)); }
void GwProcessor::loadMulti (int m)
{
    for (int k = 0; k < 4; ++k) { const auto& l = gw::MULTIS[m].l[k]; loadFactory (k, l.preset, true); set (k, gw::VOL, jlimit (0.0f, 1.5f, par (k, gw::VOL)->real() * l.vol * 1.15f)); set (k, gw::KLO, (float) l.lo); set (k, gw::KHI, (float) l.hi); set (k, gw::TRANS, (float) l.trans); set (k, gw::PAN, l.pan); set (k, gw::CHAN, 0); set (k, gw::ON, 1); }
}
void GwProcessor::choose (int k, Sel s)
{
    remember(); panic();
    if (sel.type == 1 && s.type != 1 && k == 0) for (int l = 0; l < 4; ++l) { set (l, gw::ON, l == 0 ? 1.0f : 0.0f); set (l, gw::KLO, 0); set (l, gw::KHI, 127); set (l, gw::PAN, 0); set (l, gw::TRANS, 0); set (l, gw::CHAN, 0); }   // Einzelklang nach Kombi
    sel = s;
    if (s.type == 0) { loadFactory (k, s.index); set (k, gw::ON, 1); title = U (gw::PRESET_NAME[s.index]); subtitle = U (gw::PRESET_CAT[s.index]); }
    else if (s.type == 1) { loadMulti (s.index); title = U (gw::MULTIS[s.index].name); subtitle = "Kombi: " + U (gw::MULTIS[s.index].kind); }
    else { const auto f = ownFiles(); if (isPositiveAndBelow (s.index, f.size())) loadOwn (k, f[s.index]); }
    ++version;
}
File GwProcessor::ownFolder() { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Gratwerk").getChildFile ("Klaenge"); }
Array<File> GwProcessor::ownFiles() { auto a = ownFolder().findChildFiles (File::findFiles, false, "*.json"); a.sort(); return a; }
void GwProcessor::loadOwn (int k, const File& f) { loadProject (f.loadFileAsString(), k); title = f.getFileNameWithoutExtension(); subtitle = "Eigener Klang"; }
void GwProcessor::saveOwn (int k, const String& name)
{
    auto* p = new DynamicObject(); for (int i = 0; i < gw::NP; ++i) if (! layerOnly (i)) p->setProperty (gw::PARAMS[i].id, par (k, i)->real()); auto* o = new DynamicObject(); o->setProperty ("format", "gratwerk-1"); o->setProperty ("name", name); o->setProperty ("params", var (p));
    ownFolder().createDirectory(); const auto legal = File::createLegalFileName (name).trim(); const auto f = ownFolder().getChildFile ((legal.isEmpty() ? String ("Eigener Klang") : legal) + ".json"); f.replaceWithText (JSON::toString (var (o))); title = f.getFileNameWithoutExtension(); subtitle = "Eigener Klang"; sel = { 2, ownFiles().indexOf (f) }; ++version;
}
void GwProcessor::randomise (int k)
{
    remember(); const uint16_t* q = gw::PRESET_DATA + rnd.nextInt (gw::NPRESET) * gw::NP; using namespace gw;
    for (int i = 0; i < NP; ++i) { const bool osc = i < XMOD && (i % 18) < O1_OCT, x = i == XMOD || i == RING || i == F_RES || (i >= L1 && i < MAC1); if (osc || x) set (k, i, normToVal (PARAMS[i], q[i] / 65535.0f)); }
    title = "Neuland"; subtitle = U ("Zufällig gemischt aus zwei Klängen"); ++version;
}
String GwProcessor::projectText() const
{
    auto* o = new DynamicObject(); o->setProperty ("format", "gratwerk-projekt-1"); o->setProperty ("name", title); o->setProperty ("sub", subtitle); auto* g = new DynamicObject(); for (int i = 0; i < gw::NG; ++i) g->setProperty (gw::GLOBALS[i].id, glob (i)->real()); o->setProperty ("globals", var (g));
    Array<var> ls, ts; for (int k = 0; k < 4; ++k) { auto* l = new DynamicObject(); for (int i = 0; i < gw::NP; ++i) l->setProperty (gw::PARAMS[i].id, par (k, i)->real()); ls.add (var (l)); } o->setProperty ("layers", ls);
    for (auto& u : user) ts.add (u.empty() ? var() : var (Base64::toBase64 (u.data(), u.size()))); o->setProperty ("terrains", ts); return JSON::toString (var (o), true);
}
bool GwProcessor::loadProject (const String& t, int k)
{
    const var j = JSON::parse (t); const String f = j["format"].toString();
    auto num = [] (const var& o, const gw::ParamDef& d) { const var v = o[d.id]; return v.isVoid() || v.isUndefined() ? d.def : (float) (double) v; };
    if (f == "gratwerk-1") { const var p = j["params"]; if (! p.isObject()) return false; for (int i = 0; i < gw::NP; ++i) if (! layerOnly (i)) set (k, i, num (p, gw::PARAMS[i])); title = j["name"].toString(); subtitle = "Geladener Klang"; ++version; return true; }
    if (f != "gratwerk-projekt-1" || ! j["layers"].isArray()) return false;
    for (int l = 0; l < jmin (4, j["layers"].size()); ++l) for (int i = 0; i < gw::NP; ++i) set (l, i, num (j["layers"][l], gw::PARAMS[i]));
    for (int i = 0; i < gw::NG; ++i) glob (i)->setReal (num (j["globals"], gw::GLOBALS[i]));
    if (j["terrains"].isArray()) for (int s = 0; s < jmin (4, j["terrains"].size()); ++s) { const String b = j["terrains"][s].toString(); if (b.length() > 1000) { MemoryOutputStream mo; if (Base64::convertFromBase64 (mo, b) && mo.getDataSize() == 65536) { auto* d = static_cast<const uint8_t*> (mo.getData()); user[(size_t) s].assign (d, d + 65536); applyTerrain (s); } } }
    title = j["name"].toString(); subtitle = j["sub"].toString(); if (subtitle.isEmpty()) subtitle = "Geladenes Projekt"; ++version; return true;
}
void GwProcessor::applyTerrain (int s) { const ScopedLock sl (getCallbackLock()); if (! user[(size_t) s].empty()) tables->setUser (s, user[(size_t) s].data()); ++version; }
bool GwProcessor::loadTerrain (int s, const File& f)
{
    std::vector<uint8_t> d (65536); auto img = ImageFileFormat::loadFrom (f);
    if (img.isValid()) { const int q = jmin (img.getWidth(), img.getHeight()); img = img.getClippedImage ({ (img.getWidth() - q) / 2, (img.getHeight() - q) / 2, q, q }).rescaled (256, 256, Graphics::highResamplingQuality); for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) { const auto c = img.getPixelAt (x, y); d[(size_t) (y * 256 + x)] = (uint8_t) (c.getRed() * 0.3f + c.getGreen() * 0.59f + c.getBlue() * 0.11f); } }
    else { AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (m.createReaderFor (f)); if (! r || r->lengthInSamples < 2) return false; const int len = (int) jmin<int64> (r->lengthInSamples, 20000000); AudioBuffer<float> b ((int) jmax (1u, r->numChannels), len); r->read (&b, 0, len, 0, true, true); const float pk = jmax (1e-6f, b.getMagnitude (0, 0, len)); for (int i = 0; i < 65536; ++i) d[(size_t) i] = (uint8_t) jlimit (0.0f, 255.0f, 127.5f + 127 * b.getSample (0, (int) ((int64) i * len / 65536)) / pk); }
    user[(size_t) s] = std::move (d); applyTerrain (s); return true;
}
void GwProcessor::remember() { if (lp.empty()) return; history.add (projectText()); if (history.size() > 30) history.remove (0); }
void GwProcessor::undo() { if (history.isEmpty()) return; const auto t = history[history.size() - 1]; history.remove (history.size() - 1); loadProject (t, 0); }
void GwProcessor::getStateInformation (MemoryBlock& m) { const auto t = projectText(); m.replaceAll (t.toRawUTF8(), t.getNumBytesAsUTF8()); }
void GwProcessor::setStateInformation (const void* d, int n) { loadProject (String::fromUTF8 (static_cast<const char*> (d), n), 0); }
AudioProcessorEditor* GwProcessor::createEditor() { return new GwEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GwProcessor(); }
