#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace vk;

static juce::String u8(const std::string& s) { return juce::String::fromUTF8(s.c_str()); }
static juce::String u8(const char* s) { return juce::String::fromUTF8(s); }

juce::AudioProcessorValueTreeState::ParameterLayout VierklangProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < NUM_PARAMS; ++i) {
        const Def& d = defs()[i]; const juce::ParameterID id(d.id, 1); const auto name = u8(d.name);
        if (d.kind == Choice) l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray::fromTokens(u8(d.choices), "|", ""), (int)d.def));
        else if (d.kind == IntK) l.add(std::make_unique<juce::AudioParameterInt>(id, name, (int)d.lo, (int)d.hi, (int)d.def));
        else l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def,
                 juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; })
                                                      .withValueFromStringFunction([](const juce::String& s) { return s.getFloatValue() * 0.01f; })));
    }
    return l;
}

VierklangProcessor::VierklangProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "VIERKLANG", layout())
{
    for (int i = 0; i < NUM_PARAMS; ++i) raw[i] = apvts.getRawParameterValue(defs()[i].id);
    for (int i = 0; i < 128; ++i) bankNames[i] = u8(factory(i).name);
    loadPatch(factory(32), 32);
}
bool VierklangProcessor::isBusesLayoutSupported(const BusesLayout& b) const { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || b.getMainOutputChannelSet() == juce::AudioChannelSet::mono(); }
void VierklangProcessor::prepareToPlay(double sr, int) { for (int i = 0; i < NUM_PARAMS; ++i) engine.p[i] = raw[i]->load(); engine.prepare(sr); }

void VierklangProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (n == 0) return;
    if (resetFlag.exchange(false)) engine.reset();
    for (int i = 0; i < NUM_PARAMS; ++i) engine.p[i] = raw[i]->load(std::memory_order_relaxed);
    keys.processNextMidiBuffer(midi, 0, n, true);
    Transport t;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
        t.playing = pos->getIsPlaying(); t.bpm = pos->getBpm().orFallback(0.0);
        if (auto q = pos->getPpqPosition()) t.ppq = *q; else t.playing = false;
        if (t.bpm <= 0) t.playing = false;
    }
    hostPlaying = t.playing;
    float* L = buf.getWritePointer(0); juce::HeapBlock<float> dummy; float tmp[512]; const bool stereo = buf.getNumChannels() > 1;
    auto render = [&](int a, int b) {
        while (a < b) {
            const int m = std::min(512, b - a); float* R = stereo ? buf.getWritePointer(1) + a : tmp;
            engine.process(L + a, R, m, t); if (!stereo) for (int i = 0; i < m; ++i) L[a + i] = 0.5f * (L[a + i] + R[i]);
            t.ppq += (double)m / getSampleRate() * t.bpm / 60.0; a += m;
        }
    };
    int at = 0;
    for (const auto md : midi) {
        const auto m = md.getMessage(); const int s = juce::jlimit(0, n, md.samplePosition); if (s > at) { render(at, s); at = s; }
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
        else if (m.isPitchWheel()) engine.setBend((float)(m.getPitchWheelValue() - 8192) / 8192.f);
        else if (m.isControllerOfType(1)) engine.setWheel((float)m.getControllerValue() / 127.f);
        else if (m.isSustainPedalOn()) engine.setSustain(true);
        else if (m.isSustainPedalOff()) engine.setSustain(false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
    }
    render(at, n); midi.clear();
}

// ---- Presets und Zustand
void VierklangProcessor::loadPatch(const Patch& p, int idx)
{
    engine.recStep = -1;
    for (int i = 0; i < NUM_PARAMS; ++i) if (auto* q = apvts.getParameter(defs()[i].id)) q->setValueNotifyingHost(q->convertTo0to1(p.p[i]));
    engine.seq = p.seq; patchName = u8(p.name); patchGroup = u8(p.cat); if (idx >= 0) { program = idx; currentFile = juce::File(); } ++patchSerial;
}
Patch VierklangProcessor::currentPatch() const
{
    Patch p; for (int i = 0; i < NUM_PARAMS; ++i) p.p[i] = raw[i]->load();
    p.seq = engine.seq; p.name = patchName.toStdString(); p.cat = patchGroup.toStdString(); return p;
}
void VierklangProcessor::setCurrentProgram(int i) { if (juce::isPositiveAndBelow(i, 128) && i != program.load()) loadPatch(factory(i), i); }

std::unique_ptr<juce::XmlElement> VierklangProcessor::toXml(const Patch& p)
{
    auto x = std::make_unique<juce::XmlElement>("VIERKLANG"); x->setAttribute("name", u8(p.name)); x->setAttribute("group", u8(p.cat));
    auto* q = x->createNewChildElement("P"); for (int i = 0; i < NUM_PARAMS; ++i) q->setAttribute(defs()[i].id, p.p[i]);
    auto* s = x->createNewChildElement("SEQ"); juce::StringArray on;
    for (int i = 0; i < STEPS; ++i) { on.add(juce::String((int)p.seq.on[i])); juce::StringArray nn; for (int k = 0; k < POLY; ++k) if (p.seq.vel[i][k]) nn.add(juce::String((int)p.seq.note[i][k]) + ":" + juce::String((int)p.seq.vel[i][k]) + ":" + juce::String((int)p.seq.gate[i][k])); s->setAttribute("s" + juce::String(i), nn.joinIntoString(" ")); }
    s->setAttribute("on", on.joinIntoString(" "));
    for (int l = 0; l < LANES; ++l) { auto* e = s->createNewChildElement("LANE"); e->setAttribute("t", p.seq.lane[l] >= 0 ? defs()[(int)p.seq.lane[l]].id : ""); e->setAttribute("smooth", (int)p.seq.laneSmooth[l]); juce::StringArray v; for (auto& f : p.seq.lval[l]) v.add(juce::String((float)f, 4)); e->setAttribute("v", v.joinIntoString(" ")); }
    return x;
}
bool VierklangProcessor::fromXml(const juce::XmlElement& x, Patch& p)
{
    if (!x.hasTagName("VIERKLANG")) return false;
    p = Patch(); p.name = x.getStringAttribute("name", "Ohne Namen").toStdString(); p.cat = x.getStringAttribute("group", "Eigene").toStdString();
    if (auto* q = x.getChildByName("P")) for (int i = 0; i < NUM_PARAMS; ++i) { const Def& d = defs()[i]; p.p[i] = juce::jlimit(d.lo, d.hi, (float)q->getDoubleAttribute(d.id, d.def)); }
    if (auto* s = x.getChildByName("SEQ")) {
        const auto on = juce::StringArray::fromTokens(s->getStringAttribute("on"), " ", "");
        for (int i = 0; i < STEPS; ++i) { p.seq.on[i] = i < on.size() ? (on[i].getIntValue() ? 1 : 0) : 1;
            for (auto& t : juce::StringArray::fromTokens(s->getStringAttribute("s" + juce::String(i)), " ", "")) { const auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() == 3) p.seq.add(i, f[0].getIntValue() & 127, juce::jlimit(1, 127, f[1].getIntValue()), juce::jlimit(0, TIE, f[2].getIntValue())); } }
        int l = 0; for (auto* e : s->getChildWithTagNameIterator("LANE")) { if (l >= LANES) break; p.seq.lane[l] = findParam(e->getStringAttribute("t").toRawUTF8()); p.seq.laneSmooth[l] = e->getIntAttribute("smooth", 1) ? 1 : 0; const auto v = juce::StringArray::fromTokens(e->getStringAttribute("v"), " ", ""); for (int i = 0; i < STEPS && i < v.size(); ++i) p.seq.lval[l][i] = juce::jlimit(0.f, 1.f, v[i].getFloatValue()); ++l; }
    }
    return true;
}
void VierklangProcessor::getStateInformation(juce::MemoryBlock& m) { auto x = toXml(currentPatch()); x->setAttribute("program", program.load()); copyXmlToBinary(*x, m); }
void VierklangProcessor::setStateInformation(const void* d, int n)
{
    Patch p; if (auto x = getXmlFromBinary(d, n)) if (fromXml(*x, p)) { loadPatch(p, -1); program = juce::jlimit(0, 127, x->getIntAttribute("program")); }
}

juce::File VierklangProcessor::userDir()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support/VIERKLANG/Presets");
   #else
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("VIERKLANG/Presets");
   #endif
}
juce::Array<VierklangProcessor::User> VierklangProcessor::listUser() const
{
    juce::Array<User> r; auto files = userDir().findChildFiles(juce::File::findFiles, true, "*.vierklang"); files.sort();
    for (auto& f : files) r.add({ f.getFileNameWithoutExtension(), f.getParentDirectory() == userDir() ? "Eigene" : f.getParentDirectory().getFileName(), f });
    return r;
}
void VierklangProcessor::loadUser(const juce::File& f)
{
    Patch p; if (auto x = juce::parseXML(f)) if (fromXml(*x, p)) { loadPatch(p, -1); currentFile = f; }
}
void VierklangProcessor::saveUser(const juce::String& name, const juce::String& group)
{
    patchName = name; patchGroup = group; auto dir = userDir().getChildFile(juce::File::createLegalFileName(group)); dir.createDirectory();
    const auto f = dir.getChildFile(juce::File::createLegalFileName(name) + ".vierklang"); toXml(currentPatch())->writeTo(f); currentFile = f; ++patchSerial;
}
juce::String VierklangProcessor::importFiles(const juce::StringArray& files)
{
    int ok = 0, bad = 0; juce::File first;
    for (auto& path : files) {
        const juce::File f(path);
        if (f.hasFileExtension("vierklang")) { Patch p; auto x = juce::parseXML(f); if (x && fromXml(*x, p)) { auto d = userDir().getChildFile("Eigene"); d.createDirectory(); const auto t = d.getChildFile(f.getFileName()); if (t != f) f.copyFileTo(t); if (!ok++) first = t; } else ++bad; continue; }
        auto add = [&](const juce::MemoryBlock& mb, const juce::String& prefix) {
            Patch p; if (!importXd((const uint8_t*)mb.getData(), mb.getSize(), p)) { ++bad; return; }
            const auto grp = juce::File::createLegalFileName(f.getFileNameWithoutExtension()); p.cat = grp.toStdString(); auto d = userDir().getChildFile(grp); d.createDirectory();
            const auto t = d.getChildFile(juce::File::createLegalFileName(prefix + juce::String(p.name)) + ".vierklang"); if (toXml(p)->writeTo(t)) { if (!ok++) first = t; } else ++bad;
        };
        if (f.hasFileExtension("prog_bin")) { juce::MemoryBlock mb; f.loadFileAsData(mb); add(mb, ""); continue; }
        juce::ZipFile z(f); int cnt = 0; juce::Array<int> ix;
        for (int i = 0; i < z.getNumEntries(); ++i) if (z.getEntry(i)->filename.endsWithIgnoreCase(".prog_bin")) ix.add(i);
        std::sort(ix.begin(), ix.end(), [&](int a, int b) { return z.getEntry(a)->filename < z.getEntry(b)->filename; });
        for (int i : ix) if (std::unique_ptr<juce::InputStream> s { z.createStreamForEntry(i) }) { juce::MemoryBlock mb; s->readIntoMemoryBlock(mb, 4096); ++cnt; add(mb, ix.size() > 1 ? juce::String(cnt).paddedLeft('0', 3) + " " : juce::String()); }
        if (ix.isEmpty()) ++bad;
    }
    if (ok) loadUser(first);
    return ok ? juce::String(ok) + (ok == 1 ? " Klang importiert" : u8(" Klänge importiert")) + (bad ? ", " + juce::String(bad) + " nicht lesbar" : "") : u8("Keine lesbaren Klänge in der Datei gefunden");
}
void VierklangProcessor::step(int dir)
{
    if (currentFile != juce::File()) { const auto l = listUser(); for (int i = 0; i < l.size(); ++i) if (l[i].file == currentFile) { loadUser(l[(i + dir + l.size()) % l.size()].file); return; } }
    const int i = (program.load() + dir + 128) % 128; loadPatch(factory(i), i);
}

juce::AudioProcessorEditor* VierklangProcessor::createEditor() { return new VierklangEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VierklangProcessor(); }
