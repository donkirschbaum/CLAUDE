#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static const double kRates[] = { 0.25, 1.0 / 3, 0.5, 2.0 / 3, 0.75, 1.0, 4.0 / 3, 1.5, 2.0, 3.0, 4.0 };
juce::StringArray AgogikProcessor::rateNames() { return { "1/4x", "1/3x", "1/2x", "2/3x", "3/4x", "1x", "4/3x", "3/2x", "2x", "3x", "4x" }; }
juce::StringArray AgogikProcessor::curveNames()
{
    return { "Gerade", "Swing", "Strum", "Beschleunigen", "Bremsen", "Bounce", "Elastisch", "Welle", "Stottern" };
}

APVTS::ParameterLayout AgogikProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout layout;
    auto b = [&] (const String& id, const String& n, bool d) { layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, n, d)); };
    auto i = [&] (const String& id, const String& n, int lo, int hi, int d) { layout.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, n, lo, hi, d)); };
    auto f = [&] (const String& id, const String& n, float lo, float hi, float d) { layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, n, NormalisableRange<float> (lo, hi, 0.01f), d)); };
    auto c = [&] (const String& id, const String& n, const StringArray& items, int d) { layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, n, items, d)); };

    StringArray scales;
    for (int s = 0; s < ag::Scale::kNum; ++s) scales.add (ag::Scale::name (s));

    b ("play", "Play", false);
    b ("hostsync", "Host Sync", true);
    f ("bpm", "Tempo", 30, 240, 100);
    i ("seqlen", juce::String::fromUTF8 ("Sequenzlänge"), 1, ag::kMaxSteps, 32);
    c ("root", "Grundton", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);
    c ("scale", "Skala", scales, 2);
    c ("tmode", "Transpose in", { juce::String::fromUTF8 ("Halbtönen"), "Skalenstufen" }, 1);
    b ("synth", "Synth", true);
    f ("volume", "Volume", 0, 1, 0.7f);

    const int trDefault[] = { 0, -7, 4, 7, -14, 2, -3, 9 };
    const int rateDefault[] = { 5, 2, 7, 8, 2, 4, 6, 9 };
    for (int h = 0; h < ag::kHeads; ++h)
    {
        const String n = "Playhead " + String (h + 1) + " ";
        auto id = [h] (const char* s) { return headId (h, s); };
        b (id ("on"), n + "an", h < 2);
        c (id ("rate"), n + "Rate", rateNames(), rateDefault[h]);
        c (id ("dir"), n + "Richtung", { juce::String::fromUTF8 ("Vorwärts"), juce::String::fromUTF8 ("Rückwärts"), "Ping-Pong" }, 0);
        i (id ("start"), n + "Start", 0, ag::kMaxSteps - 1, 0);
        i (id ("llen"), n + "Loop", 0, ag::kMaxSteps, 0);
        f (id ("offset"), n + "Versatz", 0, 64, 0);
        i (id ("delay"), n + "Offset-Timer", 0, ag::kMaxSteps, 0);
        i (id ("tr"), n + "Transpose", -24, 24, trDefault[h]);
        f (id ("vel"), n + "Velocity", 0, 1.5f, 1);
        f (id ("comp"), n + "Kompression", -1, 1, 0);
        f (id ("gate"), n + "Gate", 0.05f, 2, 0.95f);
        i (id ("ch"), n + "Kanal", 1, 16, h + 1);
        c (id ("curve"), n + "Zeitkurve", curveNames(), 0);
        f (id ("amount"), n + juce::String::fromUTF8 ("Kurvenstärke"), 0, 1, 0.6f);
        c (id ("cycle"), n + "Kurvenzyklus", { "1/8", "1/4", "1/2", "1 Takt", "2 Takte", "4 Takte" }, 3);
        i (id ("echo"), n + "Echos", 0, 6, 0);
        f (id ("etime"), n + "Echozeit", 0.5f, 16, 3);
        f (id ("edecay"), n + "Echoabfall", 0.1f, 1, 0.65f);
        i (id ("epitch"), n + juce::String::fromUTF8 ("Echotonhöhe"), -12, 12, 0);
    }
    return layout;
}

ag::Head AgogikProcessor::readHead (int h) const
{
    auto get = [this, h] (const char* n) { return param (headId (h, n)); };
    static const double cycles[] = { 2, 4, 8, 16, 32, 64 };
    ag::Head d;
    d.on = get ("on") > 0.5f;
    d.rate = kRates[juce::jlimit (0, 10, (int) get ("rate"))];
    d.direction = (int) get ("dir");
    d.loopStart = (int) get ("start");
    const int own = (int) get ("llen"), whole = juce::jmax (1, (int) param ("seqlen") - d.loopStart);
    d.loopLength = juce::jmin (own > 0 ? own : whole, ag::kMaxSteps - d.loopStart);
    d.offset = get ("offset");
    d.delay = get ("delay");
    d.transpose = (int) get ("tr");
    d.velScale = get ("vel");
    d.velComp = get ("comp");
    d.gate = get ("gate");
    d.channel = (int) get ("ch");
    d.curve = (int) get ("curve");
    d.amount = get ("amount");
    d.cycle = cycles[juce::jlimit (0, 5, (int) get ("cycle"))];
    d.echoes = (int) get ("echo");
    d.echoTime = get ("etime");
    d.echoDecay = get ("edecay");
    d.echoPitch = (int) get ("epitch");
    return d;
}

AgogikProcessor::AgogikProcessor()
    : AudioProcessor (AGOGIK_MIDI_FX ? BusesProperties()
                                     : BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AGOGIK", createLayout())
{
    for (auto& d : destPort) d = -1;
    for (auto& p : positions) p = -1.0f;
    events.reserve (8192);

    const int pitches[] = { 60, 63, 67, 70, 68, 67, 63, 65, 62, 58 };
    const int starts[]  = {  0,  3,  6,  8, 12, 16, 19, 22, 26, 28 };
    const int lens[]    = {  3,  3,  2,  4,  4,  3,  3,  4,  2,  4 };
    ag::Model m;
    for (int i = 0; i < 10; ++i) m.pattern.add ({ starts[i], lens[i], pitches[i], i % 4 == 0 ? 112 : 92 });
    for (auto& l : m.lanes) l.length = 64;
    setModel (m);
}

AgogikProcessor::~AgogikProcessor()
{
    for (int d = 0; d < kDests; ++d) setDestination (d, {}, {});
}

ag::Model AgogikProcessor::getModel() const { const juce::SpinLock::ScopedLockType l (modelLock); return shared; }

void AgogikProcessor::setModel (const ag::Model& m)
{
    { const juce::SpinLock::ScopedLockType l (modelLock); shared = m; dirty = true; }
    ++version;
}

//==============================================================================
static void allOff (juce::MidiOutput& out)
{
    for (int ch = 1; ch <= 16; ++ch)
    {
        out.sendMessageNow (juce::MidiMessage::allNotesOff (ch));
        for (int n = 0; n < 128; ++n) out.sendMessageNow (juce::MidiMessage::noteOff (ch, n));
    }
}

bool AgogikProcessor::setDestination (int dest, const juce::String& id, const juce::String& name)
{
    if (dest < 0 || dest >= kDests) return false;
    destId[(size_t) dest] = id;
    destName[(size_t) dest] = name;

    // rebuild the port table: each device is opened once and shared by all destinations using it
    std::array<Port, kDests> old;
    {
        const juce::SpinLock::ScopedLockType l (portLock);
        std::swap (old, ports);
        for (auto& d : destPort) d = -1;
    }
    for (auto& p : old)
        if (p.out != nullptr) { p.out->stopBackgroundThread(); p.out->clearAllPendingMessages(); allOff (*p.out); }

    std::array<Port, kDests> next;
    std::array<int, kDests> map;
    map.fill (-1);
    int used = 0;
    const auto devices = juce::MidiOutput::getAvailableDevices();

    for (int d = 0; d < kDests; ++d)
    {
        const auto& want = destId[(size_t) d];
        if (want.isEmpty()) continue;
        for (int i = 0; i < used; ++i) if (next[(size_t) i].id == want) map[(size_t) d] = i;
        if (map[(size_t) d] >= 0) continue;

        auto& p = next[(size_t) used];
        for (auto& o : old) if (o.id == want && o.out != nullptr) p.out = std::move (o.out);   // keep open ports
        if (p.out == nullptr && want == kVirtualId)
        {
           #if JUCE_MAC || JUCE_LINUX
            p.out = juce::MidiOutput::createNewDevice (kVirtualName);
           #endif
        }
        else if (p.out == nullptr)
        {
            for (const auto& dv : devices) if (dv.identifier == want) { p.out = juce::MidiOutput::openDevice (dv.identifier); break; }
            if (p.out == nullptr)   // identifiers can change: fall back to the name
                for (const auto& dv : devices) if (dv.name == destName[(size_t) d]) { p.out = juce::MidiOutput::openDevice (dv.identifier); break; }
        }
        if (p.out == nullptr) continue;
        p.id = want;
        p.pending.ensureSize (4096);
        p.out->startBackgroundThread();
        map[(size_t) d] = used++;
    }

    {
        const juce::SpinLock::ScopedLockType l (portLock);
        std::swap (ports, next);
        for (int d = 0; d < kDests; ++d) destPort[(size_t) d] = map[(size_t) d];
    }
    routingChanged = true;
    return id.isEmpty() || map[(size_t) dest] >= 0;
}

void AgogikProcessor::silencePorts()
{
    const juce::SpinLock::ScopedLockType l (portLock);
    for (auto& p : ports)
        if (p.out != nullptr) { p.out->clearAllPendingMessages(); allOff (*p.out); }
}

void AgogikProcessor::sendTestNote (int dest)
{
    const juce::SpinLock::ScopedLockType l (portLock);
    int idx = destPort[(size_t) dest].load();
    if (idx < 0) idx = destPort[0].load();
    if (idx < 0 || ports[(size_t) idx].out == nullptr) return;
    const int ch = dest == 0 ? 1 : (int) param (headId (dest - 1, "ch"));
    juce::MidiBuffer b;
    b.addEvent (juce::MidiMessage::noteOn (ch, 60, (juce::uint8) 100), 0);
    b.addEvent (juce::MidiMessage::noteOff (ch, 60), 400);
    ports[(size_t) idx].out->sendBlockOfMessages (b, juce::Time::getMillisecondCounter() + 1.0, 1000.0);
}

//==============================================================================
bool AgogikProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return o.isDisabled() || o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo();
}

void AgogikProcessor::prepareToPlay (double sampleRate, int block)
{
    synth.prepare (sampleRate);
    engine.reset();
    mono.resize ((size_t) juce::jmax (block, 8192));
    internalPpq = 0.0;
    running = false;
}

// releases all sounding notes through the routes they were started on
void AgogikProcessor::release()
{
    engine.flush ([this] (const ag::Event& e) { events.push_back (e); });
}

void AgogikProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int num = buffer.getNumSamples();
    buffer.clear();
    events.clear();

    if (dirty.load())
    {
        const juce::SpinLock::ScopedTryLockType l (modelLock);
        if (l.isLocked()) { audio = shared; dirty = false; }
    }

    ag::Setup setup;
    setup.lanes = audio.lanes;
    setup.scale.root = (int) param ("root");
    setup.scale.type = (int) param ("scale");
    setup.scale.degrees = param ("tmode") > 0.5f;
    for (int h = 0; h < ag::kHeads; ++h)
    {
        setup.heads[(size_t) h] = readHead (h);
        int port = destPort[(size_t) h + 1].load();
        if (port < 0) port = destPort[0].load();
        setup.heads[(size_t) h].route = port + 1;   // playheads sharing a port also share note tracking
    }

    const bool hostSync = param ("hostsync") > 0.5f;
    double bpm = param ("bpm"), hostPpq = 0.0;
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (hostSync) if (auto b = pos->getBpm()) bpm = *b;
            if (pos->getIsPlaying())
                if (auto p = pos->getPpqPosition()) { hostPlaying = true; hostPpq = *p; }
        }

    juce::MidiBuffer out;
    if (routingChanged.exchange (false))
    {
        release();
        synth.allOff();
        for (int ch = 1; ch <= 16; ++ch) out.addEvent (juce::MidiMessage::allNotesOff (ch), 0);
    }

    const bool shouldRun = hostPlaying || param ("play") > 0.5f;
    if (! shouldRun)
    {
        if (running.exchange (false)) release();
        internalPpq = 0.0;
        for (auto& p : positions) p = -1.0f;
    }
    else
    {
        if (! running.exchange (true)) internalPpq = 0.0;
        double ppq = internalPpq;
        if (hostSync && hostPlaying) ppq = hostPpq;
        else internalPpq += num * bpm / 60.0 / getSampleRate();

        engine.process (ppq, bpm, getSampleRate(), num, audio.pattern, setup,
                        [this] (const ag::Event& e) { events.push_back (e); });

        for (int h = 0; h < ag::kHeads; ++h)
        {
            const auto& hd = setup.heads[(size_t) h];
            double bend = 0;
            for (const auto& l : setup.lanes)
                if (l.target == ag::LaneBend && (l.head < 0 || l.head == h)) bend += l.valueAt (ppq * 4);
            const double w = ag::warp ((ppq * 4 - hd.delay) * hd.rate + hd.offset, hd.curve, juce::jlimit (0.0, 1.0, hd.amount + bend), hd.cycle);
            positions[(size_t) h] = hd.on && ppq * 4 >= hd.delay ? (float) ag::positionFor (w, hd) : -1.0f;
        }
    }

    // --- route: host MIDI (+ synth) or external port
    // Incoming MIDI is only passed through without an external default port (no IAC feedback loops).
    if (destPort[0].load() < 0) out.addEvents (midi, 0, num, 0);
    const bool synthOn = ! AGOGIK_MIDI_FX && param ("synth") > 0.5f;
    synth.setParams (0.4f, 0.25f, param ("volume"));

    float* l = buffer.getNumChannels() > 0 ? buffer.getWritePointer (0) : nullptr;
    float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (l != nullptr && r == nullptr) { std::fill (mono.begin(), mono.end(), 0.0f); r = mono.data(); }
    int rendered = 0;

    {
        const juce::SpinLock::ScopedTryLockType lock (portLock);
        if (lock.isLocked()) for (auto& p : ports) p.pending.clear();

        for (const auto& e : events)
        {
            const int at = juce::jlimit (0, juce::jmax (0, num - 1), e.sample);
            int port = destPort[(size_t) e.playhead + 1].load();
            if (port < 0) port = destPort[0].load();
            const auto msg = e.velocity > 0.0f
                ? juce::MidiMessage::noteOn (e.channel, e.pitch, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (e.velocity * 127.0f)))
                : juce::MidiMessage::noteOff (e.channel, e.pitch);
            if (port < 0) out.addEvent (msg, at);
            else if (lock.isLocked()) ports[(size_t) port].pending.addEvent (msg, at);

            if (l != nullptr)
            {
                if (at > rendered) { synth.render (l, r, rendered, at - rendered); rendered = at; }
                ag::Event s = e;
                s.pan = (float) (e.playhead % 2 == 0 ? -1 : 1) * 0.1f * (float) (e.playhead / 2 + 1);
                if (e.velocity <= 0.0f || (synthOn && port < 0)) synth.handle (s);
            }
        }
        if (lock.isLocked())
            for (auto& p : ports)
                if (p.out != nullptr && ! p.pending.isEmpty())
                    p.out->sendBlockOfMessages (p.pending, juce::Time::getMillisecondCounter() + 1.0, getSampleRate());
    }

    if (l != nullptr)
    {
        if (rendered < num) synth.render (l, r, rendered, num - rendered);
        if (buffer.getNumChannels() == 1) juce::FloatVectorOperations::add (l, r, num);
    }

    midi.swapWith (out);
}

void AgogikProcessor::processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer& midi)
{
    events.clear();
    release();
    for (const auto& e : events) midi.addEvent (juce::MidiMessage::noteOff (e.channel, e.pitch), 0);
    if (running.exchange (false)) silencePorts();
}

//==============================================================================
juce::ValueTree AgogikProcessor::modelToTree (const ag::Model& m)
{
    juce::ValueTree t ("MODEL");
    for (int i = 0; i < m.pattern.count; ++i)
    {
        const auto& n = m.pattern.notes[(size_t) i];
        t.appendChild (juce::ValueTree ("NOTE", { { "s", n.start }, { "l", n.length }, { "p", n.pitch }, { "v", n.velocity } }), nullptr);
    }
    for (const auto& l : m.lanes)
    {
        juce::StringArray v;
        for (auto x : l.v) v.add (juce::String (x, 3));
        t.appendChild (juce::ValueTree ("LANE", { { "head", l.head }, { "target", l.target }, { "length", l.length },
                                                  { "smooth", l.smooth }, { "values", v.joinIntoString (" ") } }), nullptr);
    }
    return t;
}

ag::Model AgogikProcessor::modelFromTree (const juce::ValueTree& t)
{
    ag::Model m;
    int lane = 0;
    for (const auto& c : t)
    {
        if (c.hasType ("NOTE"))
            m.pattern.add ({ juce::jlimit (0, ag::kMaxSteps - 1, (int) c["s"]), juce::jlimit (1, ag::kMaxSteps, (int) c["l"]),
                             juce::jlimit (0, 127, (int) c["p"]), juce::jlimit (1, 127, (int) c["v"]) });
        else if (c.hasType ("LANE") && lane < ag::kLanes)
        {
            auto& l = m.lanes[(size_t) lane++];
            l.head = juce::jlimit (-1, ag::kHeads - 1, (int) c["head"]);
            l.target = juce::jlimit (0, 4, (int) c["target"]);
            l.length = juce::jlimit (1.0, 256.0, (double) c["length"]);
            l.smooth = (bool) c["smooth"];
            const auto v = juce::StringArray::fromTokens (c["values"].toString(), " ", "");
            for (int i = 0; i < juce::jmin (v.size(), ag::kLanePoints); ++i) l.v[(size_t) i] = juce::jlimit (-1.0f, 1.0f, v[i].getFloatValue());
        }
    }
    return m;
}

// transport and monitoring settings stay when switching memory slots
bool AgogikProcessor::isSlotParameter (const juce::String& id)
{
    return ! juce::StringArray { "play", "hostsync", "bpm", "synth", "volume" }.contains (id);
}

void AgogikProcessor::saveSlot (int index)
{
    if (index < 0 || index >= kSlots) return;
    juce::ValueTree slot ("SLOT");
    slot.setProperty ("index", index, nullptr);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (isSlotParameter (rp->paramID)) slot.setProperty (rp->paramID, rp->getValue(), nullptr);
    slot.appendChild (modelToTree (getModel()), nullptr);
    const juce::ScopedLock l (slotLock);
    slots[(size_t) index] = slot;
    currentSlot = index;
}

bool AgogikProcessor::isSlotUsed (int i) const { const juce::ScopedLock l (slotLock); return slots[(size_t) i].isValid(); }

bool AgogikProcessor::loadSlot (int index)
{
    juce::ValueTree slot;
    { const juce::ScopedLock l (slotLock); slot = slots[(size_t) index].createCopy(); }
    if (! slot.isValid()) return false;
    setModel (modelFromTree (slot.getChildWithName ("MODEL")));
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (isSlotParameter (rp->paramID) && slot.hasProperty (rp->paramID))
                rp->setValueNotifyingHost ((float) slot[juce::Identifier (rp->paramID)]);
    currentSlot = index;
    return true;
}

void AgogikProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    for (auto name : { "MODEL", "SLOTS", "ROUTING" }) state.removeChild (state.getChildWithName (name), nullptr);
    state.appendChild (modelToTree (getModel()), nullptr);
    juce::ValueTree st ("SLOTS");
    {
        const juce::ScopedLock l (slotLock);
        for (const auto& s : slots) if (s.isValid()) st.appendChild (s.createCopy(), nullptr);
        st.setProperty ("current", currentSlot, nullptr);
    }
    state.appendChild (st, nullptr);
    juce::ValueTree rt ("ROUTING");
    for (int d = 0; d < kDests; ++d)
        rt.appendChild (juce::ValueTree ("DEST", { { "id", destId[(size_t) d] }, { "name", destName[(size_t) d] } }), nullptr);
    state.appendChild (rt, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void AgogikProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType (apvts.state.getType())) return;
    auto model = state.getChildWithName ("MODEL"), st = state.getChildWithName ("SLOTS"), rt = state.getChildWithName ("ROUTING");
    for (auto& c : { model, st, rt }) state.removeChild (c, nullptr);
    apvts.replaceState (state);
    if (model.isValid()) setModel (modelFromTree (model));
    {
        const juce::ScopedLock l (slotLock);
        for (auto& s : slots) s = {};
        for (const auto& s : st)
        {
            const int i = s.getProperty ("index", -1);
            if (i >= 0 && i < kSlots) slots[(size_t) i] = s.createCopy();
        }
        currentSlot = st.getProperty ("current", -1);
    }
    for (int d = 0; d < juce::jmin (kDests, rt.getNumChildren()); ++d)
        setDestination (d, rt.getChild (d)["id"].toString(), rt.getChild (d)["name"].toString());
}

juce::AudioProcessorEditor* AgogikProcessor::createEditor() { return new AgogikEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AgogikProcessor(); }
