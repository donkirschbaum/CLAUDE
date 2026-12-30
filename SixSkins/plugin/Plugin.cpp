// JUCE wrapper: audio, host parameters, host sync, state, the shared HTML interface and drag-to-DAW.
#include <JuceHeader.h>
#include "../core/groove.h"
#include "../core/defaults.gen.h"

using juce::var; using juce::String; using juce::File;
static constexpr int NS = gb::TRACKS * gb::STEPS;
static const gb::PInfo& info(int i) { return i < gb::TRACKS * gb::NT ? gb::TPI[i % gb::NT] : gb::GPI[i - gb::TRACKS * gb::NT]; }
static float toNorm(const gb::PInfo& p, float v) { v = juce::jlimit(p.min, p.max, v); return p.curve == 1 ? std::log(v / p.min) / std::log(p.max / p.min) : (v - p.min) / (p.max - p.min); }
static float fromNorm(const gb::PInfo& p, float n) { n = juce::jlimit(0.f, 1.f, n); float v = p.curve == 1 ? p.min * std::pow(p.max / p.min, n) : p.min + n * (p.max - p.min); return p.curve >= 2 ? std::round(v) : v; }

struct SampleBuf : juce::ReferenceCountedObject { using Ptr = juce::ReferenceCountedObjectPtr<SampleBuf>; std::vector<float> d; int ch = 1; float sr = 48000, root = 0; String name, id, b64; };

struct Param : juce::AudioProcessorParameterWithID {
  const int idx; const gb::PInfo& p; std::atomic<float> v; std::atomic<bool> toUi{false};
  static String nm(int i) { return i < gb::TRACKS * gb::NT ? "T" + String(i / gb::NT + 1) + " " + (String(info(i).label) == "Level" ? String(info(i).id).substring(0, 1).toUpperCase() + " " : String()) + info(i).label : String(info(i).label); }
  static String id(int i) { return i < gb::TRACKS * gb::NT ? "t" + String(i / gb::NT + 1) + "_" + info(i).id : "g_" + String(info(i).id); }
  Param(int i) : AudioProcessorParameterWithID(juce::ParameterID{id(i), 1}, nm(i)), idx(i), p(info(i)), v(DEFAULT_P[i]) {}
  float getValue() const override { return toNorm(p, v.load()); }
  void setValue(float n) override { float x = fromNorm(p, n); if (std::abs(x - v.load()) > 1e-7f) { v = x; toUi = true; } }
  float getDefaultValue() const override { return toNorm(p, DEFAULT_P[idx]); }
  int getNumSteps() const override { return p.curve >= 2 ? (int)(p.max - p.min) + 1 : AudioProcessorParameter::getNumSteps(); }
  bool isDiscrete() const override { return p.curve >= 2; }
  bool isBoolean() const override { return p.curve == 3; }
  String getText(float n, int) const override { float x = fromNorm(p, n); if (p.curve == 4) return juce::StringArray::fromTokens(p.opts, "|", "")[(int)x]; if (p.curve == 3) return x > .5f ? "On" : "Off"; return String(x, p.curve == 2 ? 0 : 2) + " " + String(p.unit).replace("note", ""); }
  float getValueForText(const String& t) const override { if (p.curve == 4) { int i = juce::StringArray::fromTokens(p.opts, "|", "").indexOf(t.trim(), true); if (i >= 0) return toNorm(p, (float)i); } return toNorm(p, t.getFloatValue()); }
};

class SixSkins : public juce::AudioProcessor {
public:
  std::vector<Param*> ps; std::atomic<uint32_t> steps[NS]; std::unique_ptr<gb::Core> core{new gb::Core()};
  SampleBuf::Ptr smp[gb::TRACKS]; std::atomic<SampleBuf*> cur[gb::TRACKS]; std::vector<SampleBuf::Ptr> keep;
  std::atomic<bool> uiPlay{false}, restored{false}; std::atomic<int> uiStep[gb::TRACKS]; std::atomic<float> uiMeter[gb::TRACKS]; std::atomic<bool> isPlaying{false};
  struct Hit { int t, s; float v, n; }; juce::AbstractFifo hitFifo{64}; Hit hits[64]; juce::CriticalSection hitLock;
  String presetName; double expected = -1; bool wasPlaying = false; juce::AudioBuffer<float> scratch;

  static BusesProperties buses() { auto b = BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true); for (int i = 0; i < gb::TRACKS; i++) b = b.withOutput("Track " + String(i + 1), juce::AudioChannelSet::stereo(), false); return b.withOutput("FX Return", juce::AudioChannelSet::stereo(), false); }
  SixSkins() : AudioProcessor(buses()) {
    for (int i = 0; i < gb::NP; i++) { auto* p = new Param(i); ps.push_back(p); addParameter(p); }
    for (int i = 0; i < NS; i++) steps[i] = DEFAULT_S[i];
    for (int t = 0; t < gb::TRACKS; t++) { cur[t] = nullptr; uiStep[t] = -1; uiMeter[t] = 0; }
    core->init(48000); push(*core);
  }
  void push(gb::Core& c) { for (int i = 0; i < gb::NP; i++) c.P[i] = ps[(size_t)i]->v.load(std::memory_order_relaxed); for (int i = 0; i < NS; i++) (&c.S[0][0])[i] = steps[i].load(std::memory_order_relaxed); }
  void attach(gb::Core& c) { for (int t = 0; t < gb::TRACKS; t++) { auto* s = cur[t].load(); const float* d = s ? s->d.data() : nullptr; if (c.tr[t].smp.d != d) for (auto& v : c.tr[t].v) v.sStage = -1; c.tr[t].smp = s ? gb::Sample{d, (int)(s->d.size() / (size_t)s->ch), s->ch, s->sr, s->root} : gb::Sample{}; } }
  void setSample(int t, SampleBuf::Ptr b) { if (b) keep.push_back(b); smp[t] = b; cur[t] = b.get(); }  // buffers stay alive until the plug-in closes, so the audio thread never sees a freed one
  static SampleBuf::Ptr decode(const var& m) { juce::MemoryOutputStream o; if (!juce::Base64::convertFromBase64(o, m["b"].toString())) return nullptr; SampleBuf::Ptr s = new SampleBuf(); auto* i = static_cast<const int16_t*>(o.getData()); size_t n = o.getDataSize() / 2; if (n < 16) return nullptr; s->d.resize(n); for (size_t k = 0; k < n; k++) s->d[k] = i[k] / 32767.f; s->ch = juce::jlimit(1, 2, (int)m["ch"]); s->sr = juce::jmax(8000.f, (float)(double)m["sr"]); s->root = (float)(double)m["root"]; s->name = m["name"].toString(); s->id = m["id"].toString(); s->b64 = m["b"].toString(); return s; }
  void hit(int t, float v, float n, int s) { const juce::ScopedLock l(hitLock); auto w = hitFifo.write(1); if (w.blockSize1) hits[w.startIndex1] = {t, s, v, n}; }

  const String getName() const override { return "Six Skins"; }
  void prepareToPlay(double sr, int bs) override { push(*core); core->init((float)sr); push(*core); attach(*core); core->reset(); scratch.setSize(16, juce::jmax(bs, 64)); expected = -1; wasPlaying = false; }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override { if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false; for (int i = 1; i < l.outputBuses.size(); i++) if (!l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false; return true; }
  void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
    juce::ScopedNoDenormals nd; int n = buf.getNumSamples(); auto& c = *core; push(c); attach(c);
    { auto r = hitFifo.read(hitFifo.getNumReady()); auto f = [&](int a, int k) { for (int i = a; i < a + k; i++) c.trigger(hits[i].t, hits[i].v, hits[i].n, hits[i].s); }; f(r.startIndex1, r.blockSize1); f(r.startIndex2, r.blockSize2); }
    bool host = c.G(gb::G_host) > .5f, play = uiPlay.load();
    if (host) if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
      if (auto b = pos->getBpm()) { c.G(gb::G_bpm) = (float)juce::jlimit(20.0, 400.0, *b); lastBpm = c.G(gb::G_bpm); }
      bool hp = pos->getIsPlaying(); play = hp || play;
      if (hp) if (auto q = pos->getPpqPosition()) { double t = juce::jmax(0.0, *q); if (!wasPlaying || std::abs(t - expected) > 1e-3) c.ppq = t; expected = c.ppq + n * (double)c.G(gb::G_bpm) / 60.0 / getSampleRate(); }
    }
    if (play && !wasPlaying && !host) c.ppq = 0;
    if (!play && wasPlaying) for (auto& t : c.tr) t.curStep = -1;
    c.playing = play; wasPlaying = play; isPlaying = play;
    // C1..F1 (36-41) open, 48-53 slap, 60-65 mute, 72-77 bass
    for (const auto m : midi) { auto e = m.getMessage(); if (e.isNoteOn()) { int k = e.getNoteNumber() - 36; if (k >= 0 && k < 48 && k % 12 < 6) c.trigger(k % 12, e.getFloatVelocity(), 0, k / 12); } }
    midi.clear();
    if (scratch.getNumSamples() < n) scratch.setSize(16, n, false, false, true);
    float* st[14]; for (int i = 0; i < 14; i++) st[i] = scratch.getWritePointer(2 + i);
    c.process(scratch.getWritePointer(0), scratch.getWritePointer(1), st, n); buf.clear();
    for (int b = 0; b < getBusCount(false); b++) if (auto* bus = getBus(false, b); bus && bus->isEnabled()) { int o = getChannelIndexInProcessBlockBuffer(false, b, 0); for (int h = 0; h < 2; h++) if (o + h < buf.getNumChannels()) buf.copyFrom(o + h, 0, scratch, b * 2 + h, 0, n); }
    for (int t = 0; t < gb::TRACKS; t++) { uiStep[t] = c.tr[t].curStep; uiMeter[t] = c.tr[t].meter; }
  }
  juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
  bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 6; }
  int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {} const String getProgramName(int) override { return "Six Skins"; } void changeProgramName(int, const String&) override {}

  void getStateInformation(juce::MemoryBlock& mb) override {
    auto* o = new juce::DynamicObject(); var root(o); auto* p = new juce::DynamicObject(); for (auto* q : ps) p->setProperty(q->paramID, q->v.load()); o->setProperty("params", var(p));
    juce::Array<var> s, w; for (auto& x : steps) s.add((juce::int64)x.load()); o->setProperty("steps", s);
    for (auto& b : smp) { if (!b) { w.add(var()); continue; } auto* d = new juce::DynamicObject(); d->setProperty("name", b->name); d->setProperty("id", b->id); d->setProperty("ch", b->ch); d->setProperty("sr", b->sr); d->setProperty("root", b->root); d->setProperty("b", b->b64); w.add(var(d)); } o->setProperty("samples", w); o->setProperty("name", presetName);
    auto t = juce::JSON::toString(root, true); mb.append(t.toRawUTF8(), t.getNumBytesAsUTF8());
  }
  void setStateInformation(const void* d, int n) override {
    var r = juce::JSON::parse(String::fromUTF8(static_cast<const char*>(d), n)); if (!r.isObject()) return;
    for (auto* q : ps) { var v = r["params"][juce::Identifier(q->paramID)]; if (!v.isVoid()) q->v = juce::jlimit(q->p.min, q->p.max, (float)(double)v); }
    if (auto* a = r["steps"].getArray()) for (int i = 0; i < juce::jmin(NS, a->size()); i++) steps[i] = (uint32_t)(juce::int64)(*a)[i];
    if (auto* a = r["samples"].getArray()) for (int t = 0; t < juce::jmin(gb::TRACKS, a->size()); t++) setSample(t, (*a)[t].isObject() ? decode((*a)[t]) : nullptr);
    presetName = r["name"].toString(); restored = true;
  }

  // Offline render for drag and drop: a four-bar loop, taken from the second pass so tails wrap round
  juce::Array<File> bounce(int what) {  // 0 mix, 1 stems, 2 midi
    std::unique_ptr<gb::Core> c(new gb::Core()); const double sr = 48000; c->init((float)sr); push(*c); attach(*c); c->reset(); c->playing = true; float bpm = c->G(gb::G_bpm);
    if (c->G(gb::G_host) > .5f) bpm = c->G(gb::G_bpm) = lastBpm.load() > 0 ? lastBpm.load() : bpm;
    int len = (int)std::lround(16 * 60 / bpm * sr); juce::AudioBuffer<float> out(16, len); juce::MidiFile mf; mf.setTicksPerQuarterNote(480); juce::MidiMessageSequence seq[gb::TRACKS]; std::vector<float> tmp(16 * 512); float* q[16]; for (int i = 0; i < 16; i++) q[i] = tmp.data() + i * 512;
    for (int pos = -len; pos < len;) { int n = juce::jmin(512, pos < 0 ? -pos : len - pos); c->process(q[0], q[1], q + 2, n); if (pos >= 0) { for (int i = 0; i < 16; i++) out.copyFrom(i, pos, q[i], n); for (int e = 0; e < c->nev; e++) { double tk = (pos + c->ev[e].off) / sr * bpm / 60 * 480; seq[c->ev[e].track].addEvent(juce::MidiMessage::noteOn(10, 36 + c->ev[e].track, juce::jmax(.01f, c->ev[e].vel)), tk); seq[c->ev[e].track].addEvent(juce::MidiMessage::noteOff(10, 36 + c->ev[e].track), tk + 30); } } pos += n; }
    float top = 0; for (int i = 2; i < 16; i++) top = juce::jmax(top, out.getMagnitude(i, 0, len)); if (top > .98f) for (int i = 2; i < 16; i++) out.applyGain(i, 0, len, .98f / top);
    auto dir = File::getSpecialLocation(File::tempDirectory).getChildFile("SixSkins").getNonexistentChildFile("bounce", ""); dir.createDirectory(); juce::Array<File> fs; String base = "SixSkins " + File::createLegalFileName(presetName.isEmpty() ? "Groove" : presetName) + " " + String(juce::roundToInt(bpm)) + "bpm";
    auto wav = [&](int ch, const String& nm) { File f = dir.getChildFile(base + nm + ".wav"); juce::WavAudioFormat w; if (auto os = f.createOutputStream()) { std::unique_ptr<juce::AudioFormatWriter> wr(w.createWriterFor(os.get(), sr, 2, 24, {}, 0)); if (wr) { os.release(); const float* d[2] = {out.getReadPointer(ch), out.getReadPointer(ch + 1)}; wr->writeFromFloatArrays(d, 2, len); fs.add(f); } } };
    if (what == 0) wav(0, ""); else if (what == 1) { auto names = juce::StringArray::fromTokens(gb::TPI[0].opts, "|", ""); for (int t = 0; t < gb::TRACKS; t++) wav(2 + t * 2, " " + String(t + 1) + " " + names[(int)c->P[t * gb::NT]]); wav(14, " 7 FX Return"); }
    else { juce::MidiMessageSequence tempo; tempo.addEvent(juce::MidiMessage::tempoMetaEvent(juce::roundToInt(6e7 / bpm))); mf.addTrack(tempo); for (auto& s : seq) { s.sort(); s.updateMatchedPairs(); mf.addTrack(s); } File f = dir.getChildFile(base + ".mid"); if (auto os = f.createOutputStream()) { mf.writeTo(*os); fs.add(f); } }
    return fs;
  }
  std::atomic<float> lastBpm{0};
};

// ---------------------------------------------------------------- editor
static File appDir() { auto d = File::getSpecialLocation(File::userApplicationDataDirectory);
 #if JUCE_MAC
  d = d.getChildFile("Application Support");
 #endif
  return d.getChildFile("Six Skins"); }

struct DragTile : juce::Component {
  String text; int what; SixSkins& pr; bool busy = false; DragTile(String t, int w, SixSkins& p) : text(std::move(t)), what(w), pr(p) { setMouseCursor(juce::MouseCursor::DraggingHandCursor); setTitle(text); }
  void paint(juce::Graphics& g) override { g.setColour(juce::Colour(isMouseOver() ? 0xfff0e7da : 0xffddd0be)); g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(3), 5); g.setColour(juce::Colour(0xff1c1210)); g.setFont(juce::Font(juce::FontOptions(14.f, juce::Font::bold))); g.drawText(text, getLocalBounds(), juce::Justification::centred); }
  void mouseEnter(const juce::MouseEvent&) override { repaint(); } void mouseExit(const juce::MouseEvent&) override { repaint(); }
  void mouseDrag(const juce::MouseEvent& e) override { if (busy || e.getDistanceFromDragStart() < 6) return; busy = true; juce::StringArray f; for (auto& x : pr.bounce(what)) f.add(x.getFullPathName()); juce::DragAndDropContainer::performExternalDragDropOfFiles(f, false, this, [this] { busy = false; }); }
  void mouseUp(const juce::MouseEvent&) override { busy = false; }
};

struct Web : juce::WebBrowserComponent { using WebBrowserComponent::WebBrowserComponent; bool pageAboutToLoad(const String& u) override { if (u.startsWith(getResourceProviderRoot()) || u.startsWith("about:") || u.startsWith("blob:")) return true; if (u.startsWith("https://")) juce::URL(u).launchInDefaultBrowser(); return false; } };

class Editor : public juce::AudioProcessorEditor, juce::Timer {
  SixSkins& pr; Web web; DragTile a{"Drag Mix WAV to DAW", 0, pr}, b{"Drag 6 Stems", 1, pr}, c{"Drag MIDI", 2, pr}; std::unique_ptr<juce::FileChooser> fc; bool ready = false;
  static std::optional<juce::WebBrowserComponent::Resource> page(const String& u) { if (u != "/" && u != "/index.html") return std::nullopt; auto* d = reinterpret_cast<const std::byte*>(BinaryData::index_html); return juce::WebBrowserComponent::Resource{std::vector<std::byte>(d, d + BinaryData::index_htmlSize), "text/html"}; }
  juce::WebBrowserComponent::Options opts() {
    auto o = juce::WebBrowserComponent::Options{}.withNativeIntegrationEnabled().withKeepPageLoadedWhenBrowserIsHidden();
   #if JUCE_WINDOWS
    // the DAW's own folder is often read-only, so WebView2 keeps its data in the user's temp folder
    o = o.withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
         .withWinWebView2Options(juce::WebBrowserComponent::Options::WinWebView2{}.withUserDataFolder(File::getSpecialLocation(File::tempDirectory).getChildFile("SixSkinsWebView2")));
   #endif
    return o.withResourceProvider([](const auto& u) { return page(u); }).withEventListener("msg", [this](var m) { msg(m); }).withEventListener("store", [this](var m) { store(m); });
  }
  void setP(int i, float v, bool notify) { if (i < 0 || i >= gb::NP) return; auto* p = pr.ps[(size_t)i]; v = juce::jlimit(p->p.min, p->p.max, v); if (std::abs(p->v.load() - v) < 1e-7f) return; if (notify) { p->beginChangeGesture(); p->setValueNotifyingHost(toNorm(p->p, v)); p->endChangeGesture(); } p->v = v; p->toUi = false; }
  void sendInit() { auto* o = new juce::DynamicObject(); juce::Array<var> p, s, w; for (auto* q : pr.ps) { p.add(q->v.load()); q->toUi = false; } for (auto& x : pr.steps) s.add((juce::int64)x.load()); for (auto& x : pr.smp) w.add(x ? var(x->id) : var()); o->setProperty("p", p); o->setProperty("s", s); o->setProperty("smp", w); o->setProperty("name", pr.presetName); o->setProperty("play", pr.isPlaying.load()); web.emitEventIfBrowserIsVisible("init", var(o)); }
  void msg(const var& m) {
    auto k = m["k"].toString();
    if (k == "ready") { ready = true; for (auto& s : pr.smp) if (s) library(*s); sendInit(); }
    else if (k == "p") setP((int)m["i"], (float)(double)m["v"], true);
    else if (k == "s") { int i = m["i"]; if (i >= 0 && i < NS) pr.steps[i] = (uint32_t)(juce::int64)m["v"]; pr.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); }
    else if (k == "all") { if (auto* p = m["p"].getArray()) for (int i = 0; i < juce::jmin(gb::NP, p->size()); i++) setP(i, (float)(double)(*p)[i], true); if (auto* s = m["s"].getArray()) for (int i = 0; i < juce::jmin(NS, s->size()); i++) pr.steps[i] = (uint32_t)(juce::int64)(*s)[i]; }
    else if (k == "play") pr.uiPlay = (bool)m["v"];
    else if (k == "trig") pr.hit(juce::jlimit(0, 5, (int)m["t"]), (float)(double)m["v"], (float)(double)m["n"], juce::jlimit(0, 3, (int)m["s"]));
    else if (k == "smp") pr.setSample(juce::jlimit(0, 5, (int)m["t"]), m.hasProperty("b") ? SixSkins::decode(m) : nullptr);
    else if (k == "name") pr.presetName = m["v"].toString();
    else if (k == "save") { auto data = std::make_shared<juce::MemoryOutputStream>(); juce::Base64::convertFromBase64(*data, m["b"].toString()); fc = std::make_unique<juce::FileChooser>("Save", File::getSpecialLocation(File::userMusicDirectory).getChildFile(File::createLegalFileName(m["name"].toString()))); fc->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [data](const juce::FileChooser& f) { if (auto r = f.getResult(); r != File()) r.replaceWithData(data->getData(), data->getDataSize()); }); }
  }
  // a project opened on another Mac brings its samples along: put them in this library too
  void library(const SampleBuf& s) { auto f = appDir().getChildFile("samples").getChildFile(File::createLegalFileName(s.id) + ".json"); if (s.id.isEmpty() || f.existsAsFile()) return; f.getParentDirectory().createDirectory(); auto* o = new juce::DynamicObject(); static const char* N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; o->setProperty("id", s.id); o->setProperty("name", s.name); o->setProperty("sr", s.sr); o->setProperty("ch", s.ch); o->setProperty("root", s.root); o->setProperty("key", s.root > 0 ? N[juce::roundToInt(s.root) % 12] : ""); o->setProperty("dur", (double)s.d.size() / s.ch / s.sr); o->setProperty("pcm", s.b64); f.replaceWithText(juce::JSON::toString(var(o), true)); }
  void store(const var& m) {
    auto c_ = m["c"].toString(), op = m["op"].toString(); if (!juce::StringArray{"global", "seq", "samples"}.contains(c_)) return; auto dir = appDir().getChildFile(c_), f = dir.getChildFile(File::createLegalFileName(m["id"].toString()) + ".json"); var res(true);
    if (op == "list") { for (auto& s : pr.smp) if (s && c_ == "samples") library(*s); juce::Array<var> l; for (auto& x : dir.findChildFiles(File::findFiles, false, "*.json")) l.add(x.loadFileAsString()); res = l; }
    else if (op == "put") { dir.createDirectory(); res = f.replaceWithText(m["d"].toString()); } else if (op == "del") res = f.deleteFile();
    auto* o = new juce::DynamicObject(); o->setProperty("r", m["r"]); o->setProperty("d", res); web.emitEventIfBrowserIsVisible("store", var(o));
  }
  void timerCallback() override {
    if (!ready) return; if (pr.restored.exchange(false)) { sendInit(); return; }
    juce::Array<var> l; for (auto* p : pr.ps) if (p->toUi.exchange(false)) { l.add(p->idx); l.add(p->v.load()); } if (l.size()) web.emitEventIfBrowserIsVisible("p", l);
    auto* o = new juce::DynamicObject(); juce::Array<var> s, m; for (int t = 0; t < gb::TRACKS; t++) { s.add(pr.uiStep[t].load()); m.add(pr.uiMeter[t].load()); } o->setProperty("s", s); o->setProperty("m", m); o->setProperty("play", pr.isPlaying.load()); web.emitEventIfBrowserIsVisible("tick", var(o));
  }
public:
  Editor(SixSkins& p) : AudioProcessorEditor(p), pr(p), web(opts()) { for (auto* x : std::initializer_list<juce::Component*>{&web, &a, &b, &c}) addAndMakeVisible(x); setResizable(true, true); setResizeLimits(760, 520, 2000, 1500); setSize(1200, 860); web.goToURL(juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz(30); }
  void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff5f150b)); }
  void resized() override { auto r = getLocalBounds(); auto s = r.removeFromBottom(36).reduced(12, 2); web.setBounds(r); a.setBounds(s.removeFromLeft(190)); b.setBounds(s.removeFromLeft(130)); c.setBounds(s.removeFromLeft(110)); }
};
juce::AudioProcessorEditor* SixSkins::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SixSkins(); }
