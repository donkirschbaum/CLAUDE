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
        else if (i == pGain) l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi, .1f), d.def, juce::AudioParameterFloatAttributes().withLabel("dB")));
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
    for (int i = 0; i < NBANK; ++i) bankNames.add(u8(factory(i).name));
    auto first = factory(32); if (wrapperType != wrapperType_Standalone) first.p[pSMode] = 0;      // in der DAW folgt der Sequencer dem Host
    loadPatch(first, 32, false);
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
    hostPlaying = t.playing; hostBpm = t.bpm;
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
void VierklangProcessor::loadPatch(const Patch& p, int idx, bool keep)
{
    engine.recStep = -1;
    // Ein Preset ohne eigenen Filtertyp lässt den gewählten Filtertyp stehen
    for (int i = 0; i < NUM_PARAMS; ++i) {
        if ((keep && (i == pSRun || i == pSMode || i == pMTune || i == pGain || (idx >= 0 && i == pScOn))) || (idx >= 0 && i == pFType && !p.hasFType)) continue;
        if (auto* q = apvts.getParameter(defs()[i].id)) q->setValueNotifyingHost(q->convertTo0to1(p.p[i]));
    }
    engine.seq = p.seq; patchName = u8(p.name); patchGroup = u8(p.cat); patternName = u8(p.pat); if (idx >= 0) { program = idx; currentFile = juce::File(); } ++patchSerial; commit();
}
Patch VierklangProcessor::currentPatch() const
{
    Patch p; for (int i = 0; i < NUM_PARAMS; ++i) p.p[i] = raw[i]->load();
    p.seq = engine.seq; p.name = patchName.toStdString(); p.cat = patchGroup.toStdString(); p.pat = patternName.toStdString(); return p;
}
void VierklangProcessor::setCurrentProgram(int i) { if (juce::isPositiveAndBelow(i, NBANK) && i != program.load()) loadPatch(factory(i), i); }

std::unique_ptr<juce::XmlElement> VierklangProcessor::toXml(const Patch& p)
{
    auto x = std::make_unique<juce::XmlElement>("VIERKLANG"); x->setAttribute("name", u8(p.name)); x->setAttribute("group", u8(p.cat)); x->setAttribute("pattern", u8(p.pat));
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
    p = Patch(); p.name = x.getStringAttribute("name", "Untitled").toStdString(); p.cat = x.getStringAttribute("group", "User").toStdString();
    { static const char* const old[9] = {"Flächen","Tasten","Gezupft","Streicher & Bläser","Sequenz & Arp","Perkussion & FX","Eigene","Eigenes Muster","Sequenz"}; static const char* const neu[6] = {"Pads","Keys","Plucks","Strings & Brass","Sequence & Arp","Percussion & FX"}; for (int i = 0; i < 6; ++i) if (p.cat == old[i]) p.cat = neu[i]; if (p.cat == old[6]) p.cat = "User"; }   // Gruppennamen bis 1.3
    if (auto* q = x.getChildByName("P")) for (int i = 0; i < NUM_PARAMS; ++i) { const Def& d = defs()[i]; p.p[i] = juce::jlimit(d.lo, i == pSMode ? 3.f : d.hi, (float)q->getDoubleAttribute(d.id, d.def)); if (i == NUM_PARAMS - 1 && !q->hasAttribute("srun")) migrate10(p.p); }
    p.pat = x.getStringAttribute("pattern", "Custom Pattern").toStdString(); if (p.pat.rfind("Eigenes Muster", 0) == 0) p.pat = "Custom Pattern"; p.p[pSMode] = juce::jmin(2.f, p.p[pSMode]);
    if (auto* s = x.getChildByName("SEQ")) {
        const auto on = juce::StringArray::fromTokens(s->getStringAttribute("on"), " ", "");
        for (int i = 0; i < STEPS; ++i) { p.seq.on[i] = i < on.size() ? (on[i].getIntValue() ? 1 : 0) : 1;
            for (auto& t : juce::StringArray::fromTokens(s->getStringAttribute("s" + juce::String(i)), " ", "")) { const auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() == 3) p.seq.add(i, f[0].getIntValue() & 127, juce::jlimit(1, 127, f[1].getIntValue()), juce::jlimit(0, TIE, f[2].getIntValue())); } }
        int l = 0; for (auto* e : s->getChildWithTagNameIterator("LANE")) { if (l >= LANES) break; p.seq.lane[l] = findParam(e->getStringAttribute("t").toRawUTF8()); p.seq.laneSmooth[l] = e->getIntAttribute("smooth", 1) ? 1 : 0; const auto v = juce::StringArray::fromTokens(e->getStringAttribute("v"), " ", ""); for (int i = 0; i < STEPS && i < v.size(); ++i) p.seq.lval[l][i] = juce::jlimit(0.f, 1.f, v[i].getFloatValue()); ++l; }
    }
    if (auto* q = x.getChildByName("P")) if (!q->hasAttribute("scroot")) { int r = 0, c = 0; detectKey(p.seq, r, c); p.p[pScRoot] = (float)r; p.p[pScale] = (float)c; }      // Stände bis 1.5
    return true;
}
void VierklangProcessor::getStateInformation(juce::MemoryBlock& m) { auto x = toXml(currentPatch()); x->setAttribute("program", program.load()); copyXmlToBinary(*x, m); }
void VierklangProcessor::setStateInformation(const void* d, int n)
{
    Patch p; if (auto x = getXmlFromBinary(d, n)) if (fromXml(*x, p)) { loadPatch(p, -1, false); program = juce::jlimit(0, NBANK - 1, x->getIntAttribute("program")); }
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
    for (auto& f : files) r.add({ f.getFileNameWithoutExtension(), f.getParentDirectory() == userDir() || f.getParentDirectory().getFileName() == "Eigene" ? juce::String("User") : f.getParentDirectory().getFileName(), f });
    return r;
}
void VierklangProcessor::loadUser(const juce::File& f)
{
    Patch p; if (auto x = juce::parseXML(f)) if (fromXml(*x, p)) { loadPatch(p, -1); currentFile = f; if (hpos >= 0) hist[(size_t)hpos].file = f; }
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
        if (f.hasFileExtension("vierklang")) { Patch p; auto x = juce::parseXML(f); if (x && fromXml(*x, p)) { auto d = userDir().getChildFile("User"); d.createDirectory(); const auto t = d.getChildFile(f.getFileName()); if (t != f) f.copyFileTo(t); if (!ok++) first = t; } else ++bad; continue; }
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
    return ok ? juce::String(ok) + (ok == 1 ? " sound imported" : " sounds imported") + (bad ? ", " + juce::String(bad) + " unreadable" : "") : juce::String("No readable sounds found in the file");
}
void VierklangProcessor::step(int dir)
{
    if (currentFile != juce::File()) { const auto l = listUser(); for (int i = 0; i < l.size(); ++i) if (l[i].file == currentFile) { loadUser(l[(i + dir + l.size()) % l.size()].file); return; } }
    const int i = (program.load() + dir + NBANK) % NBANK; loadPatch(factory(i), i);
}

// ---- Sequenzen
void VierklangProcessor::usePattern(const Pattern& q)
{
    engine.recStep = -1; Patch p = currentPatch(); applyPattern(p, q); engine.seq = p.seq; patternName = u8(q.name);
    for (int i : { (int)pSLen, (int)pSRes, (int)pSSwing, (int)pScRoot, (int)pScale }) { auto* r = apvts.getParameter(defs()[i].id); r->setValueNotifyingHost(r->convertTo0to1(p.p[i])); }
    ++patchSerial; commit();
}
bool VierklangProcessor::loadUserPattern(const juce::File& f)
{
    Patch p; auto x = juce::parseXML(f); if (!x || !fromXml(*x, p)) return false;
    Pattern q; q.name = f.getFileNameWithoutExtension().toStdString(); q.seq = p.seq; q.slen = p.p[pSLen]; q.sres = p.p[pSRes]; q.swing = p.p[pSSwing]; q.root = (int)p.p[pScRoot]; q.scale = (int)p.p[pScale]; usePattern(q); return true;
}
void VierklangProcessor::saveUserPattern(const juce::String& n)
{
    patternDir().createDirectory(); const auto legal = juce::File::createLegalFileName(n); patternName = legal; toXml(currentPatch())->writeTo(patternDir().getChildFile(legal + ".vkseq")); ++patchSerial; commit();
}
juce::Array<juce::File> VierklangProcessor::listPatterns() const { auto l = patternDir().findChildFiles(juce::File::findFiles, false, "*.vkseq"); l.sort(); return l; }
void VierklangProcessor::stepPattern(int dir)
{
    const auto own = listPatterns(); const auto base = patternName.upToFirstOccurrenceOf(" *", false, false); const int n = NPAT + own.size(); int at = dir > 0 ? -1 : 0;
    for (int i = 0; i < NPAT && at <= 0; ++i) if (u8(pattern(i).name) == base) { at = i; break; }
    for (int i = 0; i < own.size(); ++i) if (own[i].getFileNameWithoutExtension() == base) at = NPAT + i;
    at = (at + dir + n) % n; if (at < NPAT) usePattern(pattern(at)); else loadUserPattern(own[at - NPAT]);
}

// ---- Zufall
void VierklangProcessor::random(int m)
{
    commit(); Patch p = currentPatch(); randomize(p, m, (uint32_t)juce::Random::getSystemRandom().nextInt()); const float sc = p.p[pScOn]; loadPatch(p, -1);
    auto* q = apvts.getParameter("scon"); q->setValueNotifyingHost(sc); if (m == gGlobal) currentFile = juce::File(); commit();
}

// ---- Audio-Export
void VierklangProcessor::renderJob(Job& t)
{
    auto fail = [&] { t.file.deleteFile(); t.state = -1; }; auto out = t.file.createOutputStream(); if (!out) return fail();
    const double beats = cycleBeats(t.p.p) * t.runs; juce::StringPairArray meta;                                                   // Tempo und Schlagzahl für DAWs, die es lesen
    if (t.loop) { using W = juce::WavAudioFormat; meta.set(W::acidOneShot, "0"); meta.set(W::acidStretch, "1"); meta.set(W::acidBeats, juce::String(juce::roundToInt(beats))); meta.set(W::acidDenominator, "4"); meta.set(W::acidNumerator, "4"); meta.set(W::acidTempo, juce::String(t.bpm, 4)); }
    juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(out.get(), t.sr, 2, 24, meta, 0)); if (!w) return fail(); out.release();
    auto b = std::make_unique<Bouncer>(); b->begin(t.p, t.sr, t.bpm, t.runs, t.loop); juce::AudioBuffer<float> buf(2, 4096); juce::ScopedNoDenormals nd; long long left = b->total(); int quiet = 0;
    while (left > 0) {
        if (t.cancel) { w.reset(); return fail(); }
        const int n = (int)juce::jmin<long long>(4096, left); b->render(buf.getWritePointer(0), buf.getWritePointer(1), n);
        for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::clip(buf.getWritePointer(c), buf.getReadPointer(c), -1.f, 1.f, n);
        if (!w->writeFromAudioSampleBuffer(buf, 0, n)) { w.reset(); return fail(); } left -= n;
        if (b->tailing && buf.getMagnitude(0, n) < 1e-4f) { if (++quiet > 3) break; } else quiet = 0;             // Ausklang endet bei Stille
    }
    w.reset(); t.state = 1;
}
VierklangProcessor::Take VierklangProcessor::prepareBounce()
{
    const Patch p = currentPatch(); bool any = false; for (int s = 0; s < (int)p.p[pSLen]; ++s) any |= p.seq.on[s] && !p.seq.empty(s); if (!any) return Take::empty;
    const double sr = getSampleRate() > 0 ? getSampleRate() : 48000.0, bpm = exportTempo();
    const bool fresh = take && take->state >= 0 && same(take->p, p) && std::abs(take->bpm - bpm) < 1e-4 && juce::approximatelyEqual(take->sr, sr) && take->runs == bounceRuns && take->loop == bounceLoop && !(take->state == 1 && !take->file.existsAsFile());
    if (!fresh) {
        if (take) take->cancel = true;
        auto t = std::make_shared<Job>(); t->p = p; t->sr = sr; t->bpm = bpm; t->runs = bounceRuns; t->loop = bounceLoop; t->file = juce::File::createTempFile(".wav");
        t->base = juce::File::createLegalFileName(patchName + " - " + patternName.upToFirstOccurrenceOf(" *", false, false) + " " + juce::String(bpm, std::abs(bpm - std::round(bpm)) < .005 ? 0 : 2) + " BPM");
        take = t; pool.addJob([t] { renderJob(*t); });
    }
    const int st = take->state; return st > 0 ? Take::ready : st < 0 ? Take::failed : Take::rendering;
}
juce::File VierklangProcessor::takeBounce()
{
    if (!take || take->state != 1) return {};
    if (!take->placed) {                                                                       // erst beim Ziehen in den dauerhaften Ordner, DAWs verweisen auf die Datei
        bounceDir().createDirectory(); const auto f = bounceDir().getNonexistentChildFile(take->base, ".wav"); if (!take->file.moveFileTo(f)) return {}; take->file = f; take->placed = true;
    }
    return take->file;
}
juce::File VierklangProcessor::bounce()
{
    auto s = prepareBounce(); for (int i = 0; s == Take::rendering && i < 12000; ++i) { juce::Thread::sleep(5); s = prepareBounce(); } return s == Take::ready ? takeBounce() : juce::File();
}

// ---- Verlauf
bool VierklangProcessor::same(const Patch& a, const Patch& b)
{
    if (a.name != b.name || a.pat != b.pat) return false;
    for (int i = 0; i < NUM_PARAMS; ++i) if (i != pSRun && std::abs(a.p[i] - b.p[i]) > 1e-6f) return false;
    for (int s = 0; s < STEPS; ++s) { if (a.seq.on[s] != b.seq.on[s]) return false; for (int k = 0; k < POLY; ++k) if (a.seq.vel[s][k] != b.seq.vel[s][k] || a.seq.note[s][k] != b.seq.note[s][k] || a.seq.gate[s][k] != b.seq.gate[s][k]) return false; }
    for (int l = 0; l < LANES; ++l) { if (a.seq.lane[l] != b.seq.lane[l] || a.seq.laneSmooth[l] != b.seq.laneSmooth[l]) return false; for (int s = 0; s < STEPS; ++s) if (a.seq.lval[l][s] != b.seq.lval[l][s]) return false; }
    return true;
}
void VierklangProcessor::commit()
{
    const auto p = currentPatch(); if (hpos >= 0 && same(hist[(size_t)hpos].p, p)) return;
    hist.resize((size_t)(hpos + 1)); hist.push_back({ p, program.load(), currentFile }); if (hist.size() > 200) hist.erase(hist.begin()); hpos = (int)hist.size() - 1;
}
void VierklangProcessor::travel(int dir)
{
    commit(); const int t = hpos + dir; if (t < 0 || t >= (int)hist.size()) return;
    hpos = t; const Snap s = hist[(size_t)t]; engine.recStep = -1;
    for (int i = 0; i < NUM_PARAMS; ++i) if (i != pSRun) { auto* q = apvts.getParameter(defs()[i].id); q->setValueNotifyingHost(q->convertTo0to1(s.p.p[i])); }
    engine.seq = s.p.seq; patchName = u8(s.p.name); patchGroup = u8(s.p.cat); patternName = u8(s.p.pat); program = s.program; currentFile = s.file; hist[(size_t)t].p = currentPatch(); ++patchSerial;
}

juce::AudioProcessorEditor* VierklangProcessor::createEditor() { return new VierklangEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VierklangProcessor(); }
