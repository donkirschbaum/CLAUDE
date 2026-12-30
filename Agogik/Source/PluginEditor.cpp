#include "PluginEditor.h"
using namespace agui;

static juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

#if JUCE_WINDOWS
 static const char* const kLoopback = "loopMIDI";   // Windows has no IAC driver
#else
 static const char* const kLoopback = "IAC";
#endif

//==============================================================================
Segments::Segments (const juce::StringArray& names)
{
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (names[i]));
        b->setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0) | (i < names.size() - 1 ? juce::Button::ConnectedOnRight : 0));
        b->onClick = [this, i] { setIndex (i); if (onChange) onChange (i); };
        addAndMakeVisible (b);
    }
    setIndex (0);
}

void Segments::setIndex (int i)
{
    index = juce::jlimit (0, buttons.size() - 1, i);
    for (int b = 0; b < buttons.size(); ++b) buttons[b]->setToggleState (b == index, juce::dontSendNotification);
}

void Segments::resized()
{
    auto r = getLocalBounds();
    for (int i = 0; i < buttons.size(); ++i) buttons[i]->setBounds (r.removeFromLeft (r.getWidth() / (buttons.size() - i)));
}

void Roll::showPitches (int lowest, int highest)
{
    rows = juce::jmax (30, highest - lowest + 3);
    low = juce::jlimit (0, 127 - rows, lowest - (rows - 1 - (highest - lowest)) / 2);
    repaint();
}

//==============================================================================
Roll::Roll (AgogikProcessor& p) : proc (p) {}

void Roll::paint (juce::Graphics& g)
{
    const auto m = proc.getModel();
    const float sw = stepW(), rh = rowH();
    ag::Scale sc;
    sc.root = (int) proc.param ("root");
    sc.type = (int) proc.param ("scale");
    sc.degrees = proc.param ("tmode") > 0.5f;
    g.fillAll (card);

    for (int r = 0; r < rows; ++r)
    {
        const int pitch = low + rows - 1 - r;
        const float y = r * rh;
        if (! sc.contains (pitch)) { g.setColour (faint.withAlpha (0.45f)); g.fillRect ((float) kKeys, y, (float) getWidth(), rh); }
        g.setColour (juce::MidiMessage::isMidiNoteBlack (pitch) ? ink : juce::Colours::white);
        g.fillRect (0.0f, y, kKeys - 6.0f, rh - 1.0f);
        g.setColour (faint);
        g.fillRect ((float) kKeys, y + rh - 1.0f, (float) getWidth(), 0.5f);
        if (pitch % 12 == 0)
        {
            g.setColour (ink);
            g.setFont (juce::FontOptions (10.0f));
            g.drawText (juce::MidiMessage::getMidiNoteName (pitch, true, true, 3), 2, (int) y, kKeys - 10, (int) rh, juce::Justification::centredRight);
        }
    }
    for (int s = 0; s <= ag::kMaxSteps; ++s)
    {
        g.setColour (s % 16 == 0 ? soft : s % 4 == 0 ? faint.darker (0.15f) : faint.withAlpha (0.6f));
        g.fillRect (kKeys + s * sw, 0.0f, s % 16 == 0 ? 1.5f : 1.0f, (float) getHeight());
    }

    auto rect = [&] (const ag::Note& n, int pitch) {
        return juce::Rectangle<float> (kKeys + n.start * sw + 1, (low + rows - 1 - pitch) * rh + 1, n.length * sw - 2, rh - 2); };

    for (int i = 0; i < m.pattern.count; ++i)
    {
        const auto& n = m.pattern.notes[(size_t) i];
        g.setColour (ink.withAlpha (0.35f + 0.65f * n.velocity / 127.0f));
        g.fillRoundedRectangle (rect (n, n.pitch), 3.0f);
    }

    // behind the end of the sequence
    const float end = kKeys + proc.param ("seqlen") * sw;
    g.setColour (paper.withAlpha (0.75f));
    g.fillRect (end, 0.0f, getWidth() - end, (float) getHeight());
    g.setColour (ink);
    g.fillRect (end - 1.0f, 0.0f, 2.0f, (float) getHeight());

    for (int h = 0; h < ag::kHeads; ++h)
    {
        const auto hd = proc.readHead (h);
        if (! hd.on) continue;
        const float pos = proc.getPosition (h);
        // loop region marker
        g.setColour (heads[h].withAlpha (0.8f));
        g.fillRect (kKeys + hd.loopStart * sw, getHeight() - 3.0f * (h + 1), hd.loopLength * sw, 2.0f);
        for (int i = 0; i < m.pattern.count; ++i)
        {
            const auto& n = m.pattern.notes[(size_t) i];
            if (n.start < hd.loopStart || n.start >= hd.loopStart + hd.loopLength) continue;
            const int pitch = sc.apply (n.pitch, hd.transpose);
            const bool sounding = pos >= n.start && pos < n.start + n.length;
            g.setColour (heads[h].withAlpha (sounding ? 0.95f : 0.55f));
            if (sounding) g.fillRoundedRectangle (rect (n, pitch), 3.0f);
            else if (pitch != n.pitch) g.drawRoundedRectangle (rect (n, pitch), 3.0f, 1.0f);
        }
        if (pos >= 0)
        {
            g.setColour (heads[h]);
            g.fillRect (kKeys + pos * sw - 1.0f, 0.0f, 2.0f, (float) getHeight());
            g.fillEllipse (kKeys + pos * sw - 5.0f, 2.0f + h * 9.0f, 10.0f, 10.0f);
        }
    }
}

void Roll::mouseDown (const juce::MouseEvent& e)
{
    if (e.position.x < kKeys) return;
    auto m = proc.getModel();
    const int step = stepAt (e.position.x), pitch = pitchAt (e.position.y);
    int hit = -1;
    for (int i = 0; i < m.pattern.count; ++i)
    {
        const auto& n = m.pattern.notes[(size_t) i];
        if (n.pitch == pitch && step >= n.start && step < n.start + n.length) hit = i;
    }
    if (e.mods.isPopupMenu() || e.mods.isAltDown() || (e.getNumberOfClicks() > 1 && hit >= 0))
    {
        if (hit >= 0) { m.pattern.remove (hit); proc.setModel (m); }
        dragIndex = -1;
    }
    else if (hit >= 0)
    {
        const auto& n = m.pattern.notes[(size_t) hit];
        resizing = kKeys + (n.start + n.length) * stepW() - e.position.x < juce::jmax (5.0f, stepW() * 0.4f);
        grab = step - n.start;
        dragIndex = hit;
    }
    else if (m.pattern.add ({ step, juce::jmin (lastLength, ag::kMaxSteps - step), pitch, 100 }))
    {
        dragIndex = m.pattern.count - 1;
        resizing = true;
        proc.setModel (m);
    }
    repaint();
}

void Roll::mouseDrag (const juce::MouseEvent& e)
{
    auto m = proc.getModel();
    if (dragIndex < 0 || dragIndex >= m.pattern.count) return;
    auto& n = m.pattern.notes[(size_t) dragIndex];
    const int step = stepAt (e.position.x);
    if (resizing) { n.length = juce::jlimit (1, ag::kMaxSteps - n.start, step - n.start + 1); lastLength = n.length; }
    else { n.start = juce::jlimit (0, ag::kMaxSteps - n.length, step - grab); n.pitch = pitchAt (e.position.y); }
    proc.setModel (m);
    repaint();
}

void Roll::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    auto m = proc.getModel();
    for (int i = 0; i < m.pattern.count; ++i)
    {
        auto& n = m.pattern.notes[(size_t) i];
        if (n.pitch == pitchAt (e.position.y) && stepAt (e.position.x) >= n.start && stepAt (e.position.x) < n.start + n.length)
        {
            n.velocity = juce::jlimit (1, 127, n.velocity + (w.deltaY > 0 ? 6 : -6));
            proc.setModel (m);
            repaint();
            return;
        }
    }
    shiftView (w.deltaY > 0 ? 2 : -2);
}

//==============================================================================
Control::Control (AgogikProcessor& p, const juce::String& id, const juce::String& caption, bool menu) : isMenu (menu)
{
    label.setText (caption, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.0f));
    label.setColour (juce::Label::textColourId, soft);
    addAndMakeVisible (label);
    if (menu)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id))) box.addItemList (c->choices, 1);
        addAndMakeVisible (box);
        ca = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id, box);
    }
    else
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
        addAndMakeVisible (slider);
        sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, id, slider);
        slider.textFromValueFunction = [] (double v) { return std::abs (v - std::round (v)) < 0.001 ? juce::String ((int) std::round (v)) : juce::String (v, 2); };
        if (id.endsWith ("llen"))
            slider.textFromValueFunction = [] (double v) { return v < 0.5 ? juce::String ("Auto") : juce::String ((int) v); };
        slider.updateText();
    }
}

void Control::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    if (isMenu) box.setBounds (r.removeFromTop (26).reduced (2, 0));
    else slider.setBounds (r);
}

//==============================================================================
HeadPanel::HeadPanel (AgogikProcessor& p) : proc (p) { select (0); }

void HeadPanel::select (int h)
{
    current = h;
    controls.clear();
    struct D { const char* id; const char* name; bool menu; };
    static const D defs[] = {
        { "rate", "Rate", true }, { "dir", "Richtung", true }, { "curve", "Zeitkurve", true }, { "cycle", "Kurvenzyklus", true },
        { "amount", "Kurvenst\xc3\xa4rke", false }, { "start", "Loop-Start", false }, { "llen", "Loop-L\xc3\xa4nge", false }, { "offset", "Lese-Versatz", false }, { "delay", "Offset-Timer", false },
        { "tr", "Transpose", false }, { "ch", "MIDI-Kanal", false },
        { "vel", "Velocity", false }, { "comp", "Kompression", false }, { "gate", "Gate", false },
        { "echo", "Echos", false }, { "etime", "Echozeit", false }, { "edecay", "Echoabfall", false }, { "epitch", "Echo-Ton", false } };
    for (const auto& d : defs)
    {
        controls.push_back (std::make_unique<Control> (proc, AgogikProcessor::headId (h, d.id), u8 (d.name), d.menu));
        addAndMakeVisible (*controls.back());
    }
    sendLookAndFeelChange();
    resized();
    repaint();
}

void HeadPanel::resized()
{
    if (controls.size() < 18) return;
    auto r = getLocalBounds().reduced (8);
    auto first = r.removeFromTop (48);
    curveArea = first.removeFromRight (240);
    for (int i = 0; i < 4; ++i) controls[(size_t) i]->setBounds (first.removeFromLeft (first.getWidth() / (4 - i)));
    r.removeFromTop (6);
    auto a = r.removeFromTop (r.getHeight() / 2);
    for (int i = 4; i < 11; ++i) controls[(size_t) i]->setBounds (a.removeFromLeft (a.getWidth() / (11 - i)));
    for (int i = 11; i < 18; ++i) controls[(size_t) i]->setBounds (r.removeFromLeft (r.getWidth() / (18 - i)));
}

void HeadPanel::paint (juce::Graphics& g)
{
    g.setColour (card);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    g.setColour (heads[current]);
    g.fillRect (0, 0, getWidth(), 3);

    // preview: position (vertical) over time (horizontal) for one cycle
    const auto hd = proc.readHead (current);
    const auto a = curveArea.toFloat().reduced (10.0f, 4.0f);
    g.setColour (faint);
    g.drawRect (a);
    juce::Path path;
    for (int i = 0; i <= 200; ++i)
    {
        const double x = i / 200.0, amount = hd.curve == ag::Linear ? 0.0 : hd.amount;
        const double y = (1 - amount) * x + amount * ag::shape (hd.curve, x);
        const float px = a.getX() + (float) x * a.getWidth(), py = a.getBottom() - (float) juce::jlimit (-0.1, 1.2, y) * a.getHeight() * 0.83f;
        if (i == 0) path.startNewSubPath (px, py); else path.lineTo (px, py);
    }
    g.setColour (heads[current]);
    g.strokePath (path, juce::PathStrokeType (2.0f));
}

//==============================================================================
static const double laneLengths[] = { 8, 16, 32, 64, 128 };

LaneEditor::LaneEditor (AgogikProcessor& p, int i) : proc (p), index (i)
{
    target.addItemList ({ "Aus", "Transpose", "Velocity", "Gate", "Zeitkurve" }, 1);
    head.addItem ("Alle", 1);
    for (int h = 0; h < ag::kHeads; ++h) head.addItem ("Playhead " + juce::String (h + 1), h + 2);
    length.addItemList ({ "1/2 Takt", "1 Takt", "2 Takte", "4 Takte", "8 Takte" }, 1);
    for (auto* c : std::initializer_list<juce::Component*> { &target, &head, &length, &smooth }) addAndMakeVisible (c);
    target.onChange = [this] { change ([this] (ag::Lane& l) { l.target = target.getSelectedId() - 1; }); };
    head.onChange   = [this] { change ([this] (ag::Lane& l) { l.head = head.getSelectedId() - 2; }); };
    length.onChange = [this] { change ([this] (ag::Lane& l) { l.length = laneLengths[juce::jlimit (0, 4, length.getSelectedId() - 1)]; }); };
    smooth.onClick  = [this] { change ([this] (ag::Lane& l) { l.smooth = smooth.getToggleState(); }); };
    refresh();
}

void LaneEditor::change (std::function<void (ag::Lane&)> f)
{
    auto m = proc.getModel();
    f (m.lanes[(size_t) index]);
    proc.setModel (m);
    repaint();
}

void LaneEditor::refresh()
{
    const auto l = proc.getModel().lanes[(size_t) index];
    target.setSelectedId (l.target + 1, juce::dontSendNotification);
    head.setSelectedId (l.head + 2, juce::dontSendNotification);
    for (int i = 0; i < 5; ++i) if (l.length <= laneLengths[i] + 0.1) { length.setSelectedId (i + 1, juce::dontSendNotification); break; }
    smooth.setToggleState (l.smooth, juce::dontSendNotification);
    repaint();
}

void LaneEditor::resized()
{
    auto r = getLocalBounds().reduced (6);
    auto left = r.removeFromLeft (250);
    auto a = left.removeFromTop (24);
    target.setBounds (a.removeFromLeft (122)); a.removeFromLeft (6); head.setBounds (a);
    auto b = left.removeFromBottom (24);
    length.setBounds (b.removeFromLeft (122)); b.removeFromLeft (6); smooth.setBounds (b);
    r.removeFromLeft (8);
    graph = r;
}

void LaneEditor::paint (juce::Graphics& g)
{
    g.setColour (card);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    const auto l = proc.getModel().lanes[(size_t) index];
    const float w = graph.getWidth() / (float) ag::kLanePoints, mid = (float) graph.getCentreY(), half = graph.getHeight() * 0.5f;
    g.setColour (faint);
    g.fillRect ((float) graph.getX(), mid, (float) graph.getWidth(), 1.0f);
    const auto c = (l.head < 0 ? ink : heads[l.head]).withAlpha (l.target == ag::LaneOff ? 0.2f : 0.7f);
    for (int i = 0; i < ag::kLanePoints; ++i)
    {
        const float x = graph.getX() + i * w, h = l.v[(size_t) i] * half;
        g.setColour (c);
        g.fillRect (x + 1.0f, h >= 0 ? mid - h : mid, w - 2.0f, std::max (2.0f, std::abs (h)));
    }
}

void LaneEditor::draw (const juce::MouseEvent& e)
{
    if (! graph.expanded (0, 8).contains (e.getPosition())) return;
    const int i = juce::jlimit (0, ag::kLanePoints - 1, (e.x - graph.getX()) * ag::kLanePoints / juce::jmax (1, graph.getWidth()));
    float v = juce::jlimit (-1.0f, 1.0f, (graph.getCentreY() - e.y) / (graph.getHeight() * 0.5f));
    if (std::abs (v) < 0.08f || e.mods.isAltDown()) v = 0;
    change ([i, v] (ag::Lane& l) { l.v[(size_t) i] = v; });
}

//==============================================================================
SettingsPage::SettingsPage (AgogikProcessor& p) : proc (p)
{
    title.setText (u8 ("Einstellungen \xe2\x80\x93 MIDI-Ausgabe (") + kLoopback + ")", juce::dontSendNotification);
    title.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    addAndMakeVisible (title);
   #if JUCE_WINDOWS
    help.setText (u8 ("Einmalig: das kostenlose Programm loopMIDI (Tobias Erichsen) installieren, dort mit \"+\" einen Port anlegen "
                      "und loopMIDI laufen lassen. Dann hier \"Neu suchen\".\n"
                      "Ableton: Einstellungen > Link, Tempo & MIDI > beim loopMIDI-Eingang \"Track\" an. Auf der Zielspur \"MIDI From\" = "
                      "loopMIDI Port, Kanal = Kanal des Playheads, Monitor = In."), juce::dontSendNotification);
   #else
    help.setText (u8 ("IAC einmalig aktivieren: Audio-MIDI-Setup \xc3\xb6""ffnen > Fenster > MIDI-Studio anzeigen > IAC-Treiber doppelklicken > "
                      "\"Ger\xc3\xa4t ist online\". Dann hier \"Neu suchen\".\n"
                      "Ableton: Einstellungen > Link, Tempo & MIDI > beim IAC-Eingang \"Track\" an. Auf der Zielspur \"MIDI From\" = IAC, "
                      "Kanal = Kanal des Playheads, Monitor = In."), juce::dontSendNotification);
   #endif
    help.setFont (juce::FontOptions (13.5f));
    help.setColour (juce::Label::textColourId, soft);
    help.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (help);

    for (int d = 0; d < AgogikProcessor::kDests; ++d)
    {
        const auto i = (size_t) d;
        names[i].setText (d == 0 ? "Standard-Ausgang" : "Playhead " + juce::String (d), juce::dontSendNotification);
        if (d > 0) names[i].setColour (juce::Label::textColourId, heads[d - 1]);
        states[i].setFont (juce::FontOptions (13.0f));
        tests[i].setButtonText ("Testnote");
        tests[i].onClick = [this, d] { proc.sendTestNote (d); };
        menus[i].onChange = [this, d] { choose (d); };
        for (auto* c : std::initializer_list<juce::Component*> { &names[i], &menus[i], &tests[i], &states[i] }) addAndMakeVisible (c);
    }
    for (auto* b : { &rescan, &iacAll, &done }) addAndMakeVisible (b);
    rescan.onClick = [this] { refresh(); };
    iacAll.onClick = [this]
    {
        for (const auto& d : devices)
            if (d.name.containsIgnoreCase (kLoopback))
            {
                for (int i = 1; i < AgogikProcessor::kDests; ++i) proc.setDestination (i, {}, {});
                proc.setDestination (0, d.identifier, d.name);
                break;
            }
        refresh();
    };
    iacAll.setButtonText (juce::String (kLoopback) + u8 (" f\xc3\xbcr alle w\xc3\xa4hlen"));
    done.onClick = [this] { if (onClose) onClose(); };
}

void SettingsPage::refresh()
{
    devices = juce::MidiOutput::getAvailableDevices();
    for (int i = devices.size(); --i >= 0;)
        if (devices[i].name == AgogikProcessor::kVirtualName) devices.remove (i);

    bool iac = false;
    for (const auto& d : devices) iac = iac || d.name.containsIgnoreCase (kLoopback);
    iacAll.setEnabled (iac);

    for (int d = 0; d < AgogikProcessor::kDests; ++d)
    {
        auto& m = menus[(size_t) d];
        m.clear (juce::dontSendNotification);
        m.addItem (d == 0 ? "Intern (DAW-MIDI + Synth)" : "wie Standard", 1);
       #if JUCE_MAC || JUCE_LINUX
        m.addItem ("Virtueller Port \"Agogik Out\"", 2);
       #endif
        const auto current = proc.getDestinationId (d);
        int selected = current.isEmpty() ? 1 : current == AgogikProcessor::kVirtualId ? 2 : 0;
        for (int i = 0; i < devices.size(); ++i)
        {
            m.addItem (devices[i].name, 10 + i);
            if (devices[i].identifier == current || (selected == 0 && devices[i].name == proc.getDestinationName (d))) selected = 10 + i;
        }
        m.setTextWhenNothingSelected (proc.getDestinationName (d) + " (fehlt)");
        m.setSelectedId (selected, juce::dontSendNotification);
    }
    updateStatus();
}

void SettingsPage::choose (int d)
{
    const int id = menus[(size_t) d].getSelectedId();
    if (id == 1) proc.setDestination (d, {}, {});
    else if (id == 2) proc.setDestination (d, AgogikProcessor::kVirtualId, AgogikProcessor::kVirtualName);
    else if (id >= 10 && id - 10 < devices.size()) proc.setDestination (d, devices[id - 10].identifier, devices[id - 10].name);
    updateStatus();
}

void SettingsPage::updateStatus()
{
    for (int d = 0; d < AgogikProcessor::kDests; ++d)
    {
        const bool wanted = proc.getDestinationId (d).isNotEmpty(), open = proc.isDestinationOpen (d);
        states[(size_t) d].setText (open ? "verbunden" : wanted ? u8 ("nicht verf\xc3\xbcgbar") : "", juce::dontSendNotification);
        tests[(size_t) d].setEnabled (open || (d > 0 && ! wanted && proc.isDestinationOpen (0)));
    }
}

void SettingsPage::paint (juce::Graphics& g)
{
    g.fillAll (paper);
    g.setColour (card);
    g.fillRoundedRectangle (getLocalBounds().reduced (16).toFloat(), 10.0f);
}

void SettingsPage::resized()
{
    auto r = getLocalBounds().reduced (40, 30);
    title.setBounds (r.removeFromTop (34));
    help.setBounds (r.removeFromTop (60));
    for (int d = 0; d < AgogikProcessor::kDests; ++d)
    {
        auto row = r.removeFromTop (d == 0 ? 42 : 34).removeFromTop (28);
        const auto i = (size_t) d;
        names[i].setBounds (row.removeFromLeft (150));
        menus[i].setBounds (row.removeFromLeft (380));
        row.removeFromLeft (10);
        tests[i].setBounds (row.removeFromLeft (100));
        row.removeFromLeft (10);
        states[i].setBounds (row);
    }
    auto bottom = r.removeFromBottom (32);
    done.setBounds (bottom.removeFromRight (110));
    rescan.setBounds (bottom.removeFromLeft (120));
    bottom.removeFromLeft (10);
    iacAll.setBounds (bottom.removeFromLeft (190));
}

//==============================================================================
AgogikEditor::AgogikEditor (AgogikProcessor& p) : AudioProcessorEditor (&p), proc (p),
      rndNotes ({ "Zufall", "Wenig", "Mittel", "Viele", "Sehr viele" }),
      rndSpan ({ "Zufall", "Eng", "Mittel", "Weit", "Sehr weit" }),
      rndLong ({ "Zufall", "Ja", "Nein" }), roll (p), panel (p), settings (p)
{
    lnf.setColourScheme ({ paper, card, card, soft, ink, ink, juce::Colours::white, ink, ink });
    lnf.setColour (juce::TextButton::buttonColourId, card);
    lnf.setColour (juce::TextButton::buttonOnColourId, ink);
    lnf.setColour (juce::TextButton::textColourOffId, ink);
    lnf.setColour (juce::TextButton::textColourOnId, paper);
    lnf.setColour (juce::ToggleButton::textColourId, ink);
    lnf.setColour (juce::ToggleButton::tickColourId, ink);
    lnf.setColour (juce::ToggleButton::tickDisabledColourId, soft);
    lnf.setColour (juce::Slider::rotarySliderFillColourId, ink);
    lnf.setColour (juce::Slider::rotarySliderOutlineColourId, faint);
    lnf.setColour (juce::Slider::thumbColourId, ink);
    lnf.setColour (juce::Slider::textBoxTextColourId, ink);
    lnf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    lnf.setColour (juce::Label::textColourId, ink);
    setLookAndFeel (&lnf);

    auto toggle = [this] (juce::TextButton& b, const char* id)
    {
        b.setClickingTogglesState (true);
        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, b));
    };
    toggle (play, "play"); toggle (host, "hostsync"); toggle (synth, "synth");
    for (auto* b : { &play, &host, &synth, &setup, &up, &down, &clear, &tabHeads, &tabAuto, &store }) addAndMakeVisible (b);
    store.setClickingTogglesState (true);

    struct D { const char* id; const char* name; bool menu; };
    for (const auto& d : { D { "bpm", "Tempo", false }, D { "root", "Grundton", true }, D { "scale", "Skala", true },
                           D { "tmode", "Transpose in", true }, D { "volume", "Volume", false } })
    {
        top.push_back (std::make_unique<Control> (proc, d.id, d.name, d.menu));
        addAndMakeVisible (*top.back());
    }

    setup.onClick = [this] { showSettings (true); };
    up.onClick = [this] { roll.shiftView (12); };
    down.onClick = [this] { roll.shiftView (-12); };
    clear.onClick = [this] { auto m = proc.getModel(); m.pattern.count = 0; proc.setModel (m); };
    tabHeads.onClick = [this] { showAutomation (false); };
    tabAuto.onClick = [this] { showAutomation (true); };

    // random generator: "Zufall" leaves a setting open; choices are saved with the project
    for (auto& [seg, key] : { std::pair<Segments*, const char*> { &rndNotes, "rndNotes" }, { &rndSpan, "rndSpan" }, { &rndLong, "rndLong" } })
    {
        seg->setIndex ((int) proc.apvts.state.getProperty (key, 0));
        seg->onChange = [this, k = key] (int i) { proc.apvts.state.setProperty (k, i, nullptr); };
        addAndMakeVisible (*seg);
    }
    for (auto& [l, text] : { std::pair<juce::Label*, const char*> { &lLength, "Sequenzl\xc3\xa4nge" }, { &lNotes, "T\xc3\xb6ne" },
                             { &lSpan, "Range" }, { &lLong, "Lange T\xc3\xb6ne" } })
    {
        l->setText (u8 (text), juce::dontSendNotification);
        l->setFont (juce::FontOptions (13.0f));
        addAndMakeVisible (*l);
    }
    const int presets[] = { 8, 16, 32, 48, 64 };
    for (size_t i = 0; i < lengthPresets.size(); ++i)
    {
        const int steps = presets[i];
        lengthPresets[i].setButtonText (juce::String (steps));
        lengthPresets[i].onClick = [this, steps]
        {
            auto* param = proc.apvts.getParameter ("seqlen");
            param->setValueNotifyingHost (param->convertTo0to1 ((float) steps));
        };
        addAndMakeVisible (lengthPresets[i]);
    }
    lengthSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    lengthSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 170, 22);
    addAndMakeVisible (lengthSlider);
    lengthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "seqlen", lengthSlider);
    lengthSlider.textFromValueFunction = [] (double v)
    {
        const int n = juce::roundToInt (v);
        const auto bars = n % 16 == 0 ? juce::String (n / 16) : juce::String (n / 16.0, 2).trimCharactersAtEnd ("0").replaceCharacter ('.', ',');
        return juce::String (n) + " Steps = " + bars + (n == 16 ? " Takt" : " Takte");
    };
    lengthSlider.updateText();
    updateRandomLabels();
    dice.onClick = [this] { randomise(); };
    addAndMakeVisible (dice);

    for (int i = 0; i < AgogikProcessor::kSlots; ++i)
    {
        auto& b = slotButtons[(size_t) i];
        b.setButtonText (juce::String (i + 1));
        b.onClick = [this, i]
        {
            if (store.getToggleState()) { proc.saveSlot (i); store.setToggleState (false, juce::dontSendNotification); }
            else proc.loadSlot (i);
        };
        addAndMakeVisible (b);
    }
    for (int h = 0; h < ag::kHeads; ++h)
    {
        auto& s = headSelect[(size_t) h];
        s.setButtonText ("Playhead " + juce::String (h + 1));
        s.setColour (juce::TextButton::buttonOnColourId, heads[h]);
        s.setColour (juce::TextButton::textColourOffId, heads[h]);
        s.onClick = [this, h] { selectHead (h); };
        addAndMakeVisible (s);
        auto& on = headOn[(size_t) h];
        on.setColour (juce::ToggleButton::tickColourId, heads[h]);
        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, AgogikProcessor::headId (h, "on"), on));
        addAndMakeVisible (on);
    }

    addAndMakeVisible (roll);
    addAndMakeVisible (panel);
    for (int i = 0; i < ag::kLanes; ++i)
    {
        lanes[(size_t) i] = std::make_unique<LaneEditor> (proc, i);
        addChildComponent (*lanes[(size_t) i]);
    }
    addChildComponent (settings);
    settings.onClose = [this] { showSettings (false); };

    sendLookAndFeelChange();
    setSize (1100, 812);
    selectHead (0);
    showAutomation (false);
    startTimerHz (30);
}

AgogikEditor::~AgogikEditor() { setLookAndFeel (nullptr); }

// the buttons show what each level means for the current sequence length
void AgogikEditor::updateRandomLabels()
{
    labelledLength = (int) proc.param ("seqlen");
    const char* notes[] = { "Wenig", "Mittel", "Viele", "Sehr viele" };
    const char* spans[] = { "Eng", "Mittel", "Weit", "Sehr weit" };
    for (int i = 1; i <= 4; ++i)
    {
        const auto n = ag::noteBounds (i, labelledLength);
        const auto s = ag::spanBounds (i);
        rndNotes.setText (i, juce::String (notes[i - 1]) + " " + juce::String (n.first) + "-" + juce::String (n.second));
        rndSpan.setText (i, juce::String (spans[i - 1]) + " " + juce::String (s.first) + "-" + juce::String (s.second));
    }
}

// replaces the notes over the whole sequence length
void AgogikEditor::randomise()
{
    ag::Scale sc;
    sc.root = (int) proc.param ("root");
    sc.type = (int) proc.param ("scale");
    auto m = proc.getModel();
    m.pattern = ag::randomPattern ({ rndNotes.getIndex(), rndSpan.getIndex(), rndLong.getIndex() },
                                   (int) proc.param ("seqlen"), sc, (uint32_t) random.nextInt());
    proc.setModel (m);
    int lo = 127, hi = 0;
    for (int i = 0; i < m.pattern.count; ++i)
    {
        lo = juce::jmin (lo, m.pattern.notes[(size_t) i].pitch);
        hi = juce::jmax (hi, m.pattern.notes[(size_t) i].pitch);
    }
    roll.showPitches (lo, hi);
}

void AgogikEditor::showSettings (bool s)
{
    if (s) settings.refresh();
    settings.setVisible (s);
    if (s) settings.toFront (false);
}

void AgogikEditor::selectHead (int h)
{
    panel.select (h);
    for (int i = 0; i < ag::kHeads; ++i) headSelect[(size_t) i].setToggleState (i == h, juce::dontSendNotification);
}

void AgogikEditor::showAutomation (bool a)
{
    automation = a;
    tabHeads.setToggleState (! a, juce::dontSendNotification);
    tabAuto.setToggleState (a, juce::dontSendNotification);
    panel.setVisible (! a);
    for (int h = 0; h < ag::kHeads; ++h) { headSelect[(size_t) h].setVisible (! a); headOn[(size_t) h].setVisible (! a); }
    for (auto& l : lanes) l->setVisible (a);
}

void AgogikEditor::timerCallback()
{
    if (proc.getModelVersion() != seenVersion)
    {
        seenVersion = proc.getModelVersion();
        for (auto& l : lanes) l->refresh();
    }
    for (int i = 0; i < AgogikProcessor::kSlots; ++i)
    {
        auto& b = slotButtons[(size_t) i];
        b.setColour (juce::TextButton::buttonColourId, proc.isSlotUsed (i) ? faint : card);
        b.setToggleState (proc.getCurrentSlot() == i, juce::dontSendNotification);
    }
    if ((int) proc.param ("seqlen") != labelledLength) updateRandomLabels();
    roll.repaint();
    panel.repaint();
}

void AgogikEditor::paint (juce::Graphics& g)
{
    g.fillAll (paper);
    g.setColour (ink);
    g.setFont (juce::FontOptions ("Georgia", 28.0f, juce::Font::italic));
    g.drawText ("Agogik", 14, 8, 120, 46, juce::Justification::centredLeft);
}

void AgogikEditor::resized()
{
    auto r = getLocalBounds().reduced (10);
    settings.setBounds (getLocalBounds());

    auto bar = r.removeFromTop (72);
    bar.removeFromLeft (120);
    auto buttons = [&bar] (juce::TextButton& b, int w) { b.setBounds (bar.removeFromLeft (w).withSizeKeepingCentre (w - 6, 30)); };
    buttons (play, 70); buttons (host, 96);
    const int widths[] = { 78, 80, 170, 130, 78 };
    for (size_t i = 0; i < top.size(); ++i)
    {
        if (i == 4) buttons (synth, 68);
        top[i]->setBounds (bar.removeFromLeft (widths[i]));
    }
    setup.setBounds (bar.removeFromRight (130).withSizeKeepingCentre (126, 30));

    auto row = r.removeFromTop (28);
    store.setBounds (row.removeFromLeft (90).reduced (2));
    for (auto& b : slotButtons) b.setBounds (row.removeFromLeft (34).reduced (2));
    clear.setBounds (row.removeFromRight (80).reduced (2));
    up.setBounds (row.removeFromRight (90).reduced (2));
    down.setBounds (row.removeFromRight (90).reduced (2));
    r.removeFromTop (6);

    auto len = r.removeFromTop (28);
    lLength.setBounds (len.removeFromLeft (110));
    for (auto& b : lengthPresets) b.setBounds (len.removeFromLeft (46).reduced (2));
    len.removeFromLeft (12);
    lengthSlider.setBounds (len.removeFromLeft (520));
    r.removeFromTop (4);

    auto rnd = r.removeFromTop (60);
    dice.setBounds (rnd.removeFromLeft (150).reduced (2));
    rnd.removeFromLeft (12);
    auto first = rnd.removeFromTop (30).reduced (0, 2), second = rnd.reduced (0, 2);
    lNotes.setBounds (first.removeFromLeft (52));
    rndNotes.setBounds (first.removeFromLeft (540));
    first.removeFromLeft (14);
    lLong.setBounds (first.removeFromLeft (92));
    rndLong.setBounds (first.removeFromLeft (180));
    lSpan.setBounds (second.removeFromLeft (52));
    rndSpan.setBounds (second.removeFromLeft (540));
    r.removeFromTop (6);

    roll.setBounds (r.removeFromTop (264));
    r.removeFromTop (8);
    auto tabs = r.removeFromTop (26);
    tabHeads.setBounds (tabs.removeFromLeft (110));
    tabAuto.setBounds (tabs.removeFromLeft (110));
    r.removeFromTop (6);

    auto laneArea = r;
    for (auto& l : lanes) if (l != nullptr) l->setBounds (laneArea.removeFromTop (r.getHeight() / ag::kLanes).reduced (0, 2));

    auto sel = r.removeFromTop (28);
    const int w = sel.getWidth() / ag::kHeads;
    for (int h = 0; h < ag::kHeads; ++h)
    {
        auto c = sel.removeFromLeft (w);
        headOn[(size_t) h].setBounds (c.removeFromLeft (28));
        headSelect[(size_t) h].setBounds (c.reduced (2));
    }
    r.removeFromTop (4);
    panel.setBounds (r);
}
