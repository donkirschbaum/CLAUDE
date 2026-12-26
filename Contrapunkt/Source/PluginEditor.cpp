#include "PluginEditor.h"

using namespace cpui;

static juce::String noteName (int pitch)
{
    return juce::MidiMessage::getMidiNoteName (pitch, true, true, 3);
}

//==============================================================================
// PianoRoll
//==============================================================================
PianoRoll::PianoRoll (ContrapunktProcessor& p) : proc (p)
{
    pattern = proc.getPattern();
    seenVersion = proc.getPatternVersion();
    startTimerHz (40);
}

juce::Rectangle<float> PianoRoll::gridArea() const
{
    return getLocalBounds().toFloat().withTrimmedLeft ((float) keyWidth).withTrimmedTop (14.0f);
}

float PianoRoll::stepWidth() const { return gridArea().getWidth() / (float) cp::kMaxSteps; }
float PianoRoll::rowHeight() const { return gridArea().getHeight() / (float) numRows; }

int PianoRoll::stepAtX (float x) const
{
    return juce::jlimit (0, cp::kMaxSteps - 1, (int) std::floor ((x - gridArea().getX()) / stepWidth()));
}

int PianoRoll::pitchAtY (float y) const
{
    const int row = (int) std::floor ((y - gridArea().getY()) / rowHeight());
    return juce::jlimit (lowNote, lowNote + numRows - 1, lowNote + numRows - 1 - row);
}

int PianoRoll::noteAt (int step, int pitch) const
{
    for (int i = pattern.count - 1; i >= 0; --i)
    {
        const auto& n = pattern.notes[(size_t) i];
        if (n.pitch == pitch && step >= n.start && step < n.start + n.length)
            return i;
    }
    return -1;
}

void PianoRoll::commit()
{
    proc.setPattern (pattern);
    seenVersion = proc.getPatternVersion();
    repaint();
}

void PianoRoll::timerCallback()
{
    if (proc.getPatternVersion() != seenVersion)
    {
        pattern = proc.getPattern();
        seenVersion = proc.getPatternVersion();
    }
    repaint();
}

void PianoRoll::paint (juce::Graphics& g)
{
    const auto area = gridArea();
    const float sw = stepWidth(), rh = rowHeight();
    const int length = (int) proc.apvts.getRawParameterValue ("length")->load();

    cp::Scale sc;
    sc.root = (int) proc.apvts.getRawParameterValue ("root")->load();
    sc.type = (int) proc.apvts.getRawParameterValue ("scale")->load();

    g.fillAll (panel);

    // rows + keyboard
    for (int r = 0; r < numRows; ++r)
    {
        const int pitch = lowNote + numRows - 1 - r;
        const float y = area.getY() + r * rh;
        const bool black = juce::MidiMessage::isMidiNoteBlack (pitch);
        const bool inScale = sc.contains (pitch);
        const bool isRoot = ((pitch - sc.root) % 12 + 12) % 12 == 0;

        juce::Colour row = inScale ? panelHi : juce::Colour (0xff1a1d23);
        if (isRoot) row = row.brighter (0.12f);
        g.setColour (row);
        g.fillRect (area.getX(), y, area.getWidth(), rh);

        g.setColour (black ? juce::Colour (0xff2b2f38) : juce::Colour (0xffc9ccd3));
        g.fillRect (0.0f, y, (float) keyWidth - 4.0f, rh - 1.0f);
        if (pitch % 12 == 0)
        {
            g.setColour (juce::Colours::black.withAlpha (0.8f));
            g.setFont (juce::FontOptions (9.5f));
            g.drawText (noteName (pitch), juce::Rectangle<float> (2.0f, y, (float) keyWidth - 8.0f, rh),
                        juce::Justification::centredRight);
        }
        g.setColour (bg.withAlpha (0.6f));
        g.drawHorizontalLine ((int) (y + rh), area.getX(), area.getRight());
    }

    // vertical step lines
    for (int s = 0; s <= cp::kMaxSteps; ++s)
    {
        const float x = area.getX() + s * sw;
        g.setColour (s % 16 == 0 ? juce::Colour (0xff5a6070) : s % 4 == 0 ? juce::Colour (0xff3a3f4a) : juce::Colour (0xff262a32));
        g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
        if (s % 4 == 0 && s < cp::kMaxSteps)
        {
            g.setColour (dimText);
            g.setFont (juce::FontOptions (10.0f));
            g.drawText (juce::String (s / 16 + 1) + "." + juce::String ((s % 16) / 4 + 1),
                        juce::Rectangle<float> (x + 2, 0, sw * 4, 13), juce::Justification::left);
        }
    }

    // notes
    for (int i = 0; i < pattern.count; ++i)
    {
        const auto& n = pattern.notes[(size_t) i];
        if (n.pitch < lowNote || n.pitch >= lowNote + numRows) continue;
        const float y = area.getY() + (lowNote + numRows - 1 - n.pitch) * rh;
        juce::Rectangle<float> r (area.getX() + n.start * sw + 1, y + 1, n.length * sw - 2, rh - 2);
        const bool outside = n.start >= length;
        const float a = 0.45f + 0.55f * (n.velocity / 127.0f);
        g.setColour (juce::Colour (0xffeef1f6).withAlpha (outside ? 0.15f : a));
        g.fillRoundedRectangle (r, 3.0f);
        if (! sc.contains (n.pitch))
        {
            g.setColour (juce::Colour (0xffff6b6b).withAlpha (0.8f));
            g.drawRoundedRectangle (r, 3.0f, 1.2f);
        }
    }

    // inactive region beyond loop length
    if (length < cp::kMaxSteps)
    {
        g.setColour (bg.withAlpha (0.65f));
        g.fillRect (juce::Rectangle<float> (area.getX() + length * sw, 0, area.getRight() - (area.getX() + length * sw), area.getBottom()));
    }
    g.setColour (juce::Colour (0xffffffff).withAlpha (0.5f));
    g.drawVerticalLine ((int) (area.getX() + length * sw), 0.0f, area.getBottom());

    // playheads
    if (proc.isRunning())
    {
        for (int h = 0; h < cp::kNumPlayheads; ++h)
        {
            if (proc.apvts.getRawParameterValue ("ph" + juce::String (h + 1) + "_on")->load() < 0.5f) continue;
            const float x = area.getX() + proc.getPlayheadPosition (h) * sw;
            const auto c = headColours[h];
            g.setColour (c.withAlpha (0.18f));
            g.fillRect (x - 3.0f, area.getY(), 6.0f, area.getHeight());
            g.setColour (c);
            g.drawLine (x, area.getY(), x, area.getBottom(), 2.0f);
            juce::Path tri;
            tri.addTriangle (x - 5, 2, x + 5, 2, x, 11);
            g.fillPath (tri);
        }
    }
}

void PianoRoll::mouseDown (const juce::MouseEvent& e)
{
    if (! gridArea().contains (e.position)) return;
    const int step = stepAtX (e.position.x), pitch = pitchAtY (e.position.y);
    const int idx = noteAt (step, pitch);

    if (e.mods.isPopupMenu() || e.mods.isAltDown())
    {
        if (idx >= 0) { pattern.remove (idx); commit(); }
        return;
    }

    if (idx >= 0)
    {
        auto& n = pattern.notes[(size_t) idx];
        const float noteRight = gridArea().getX() + (n.start + n.length) * stepWidth();
        dragIndex = idx;
        drag = (noteRight - e.position.x < juce::jmax (5.0f, stepWidth() * 0.45f)) ? Drag::Resize : Drag::Move;
        dragStepOffset = step - n.start;
    }
    else
    {
        if (pattern.add ({ step, lastLength, pitch, 100 }))
        {
            dragIndex = pattern.count - 1;
            drag = Drag::Resize;
            commit();
        }
    }
}

void PianoRoll::mouseDrag (const juce::MouseEvent& e)
{
    if (dragIndex < 0 || dragIndex >= pattern.count) return;
    auto& n = pattern.notes[(size_t) dragIndex];
    const int step = stepAtX (e.position.x);

    if (drag == Drag::Resize)
    {
        const int len = juce::jlimit (1, cp::kMaxSteps - n.start, step - n.start + 1);
        if (len != n.length) { n.length = len; lastLength = len; commit(); }
    }
    else if (drag == Drag::Move)
    {
        const int newStart = juce::jlimit (0, cp::kMaxSteps - n.length, step - dragStepOffset);
        const int newPitch = pitchAtY (e.position.y);
        if (newStart != n.start || newPitch != n.pitch) { n.start = newStart; n.pitch = newPitch; commit(); }
    }
}

void PianoRoll::mouseUp (const juce::MouseEvent&)
{
    drag = Drag::None;
    dragIndex = -1;
}

void PianoRoll::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int idx = noteAt (stepAtX (e.position.x), pitchAtY (e.position.y));
    if (idx >= 0 && drag == Drag::None) { pattern.remove (idx); commit(); }
}

void PianoRoll::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int idx = noteAt (stepAtX (e.position.x), pitchAtY (e.position.y));
    if (idx >= 0)
    {
        auto& n = pattern.notes[(size_t) idx];
        n.velocity = juce::jlimit (1, 127, n.velocity + (w.deltaY > 0 ? 6 : -6));
        commit();
    }
    else
    {
        shiftOctave (w.deltaY > 0 ? 1 : -1);
    }
}

void PianoRoll::clear() { pattern.count = 0; commit(); }

void PianoRoll::generate()
{
    cp::Scale sc;
    sc.root = (int) proc.apvts.getRawParameterValue ("root")->load();
    sc.type = (int) proc.apvts.getRawParameterValue ("scale")->load();
    const int length = (int) proc.apvts.getRawParameterValue ("length")->load();

    pattern.count = 0;
    int pitch = sc.snap (lowNote + 12 + sc.root);
    int s = 0;
    while (s < length)
    {
        const int len = juce::jmin (length - s, rng.nextInt (10) < 6 ? 1 : (rng.nextBool() ? 2 : 4));
        if (rng.nextInt (10) < 8)
        {
            pattern.add ({ s, len, pitch, 80 + rng.nextInt (40) });
            int stepDeg = rng.nextInt (5) - 2;
            if (stepDeg == 0) stepDeg = rng.nextBool() ? 3 : -3;
            pitch = sc.stepDegrees (pitch, stepDeg);
            pitch = juce::jlimit (lowNote + 4, lowNote + numRows - 5, pitch);
        }
        s += len;
    }
    commit();
}

void PianoRoll::rotate (int steps)
{
    const int length = (int) proc.apvts.getRawParameterValue ("length")->load();
    for (int i = 0; i < pattern.count; ++i)
    {
        auto& n = pattern.notes[(size_t) i];
        if (n.start < length)
            n.start = ((n.start + steps) % length + length) % length;
    }
    commit();
}

void PianoRoll::transposePattern (int semis)
{
    for (int i = 0; i < pattern.count; ++i)   // keep intervals intact: refuse if any note would leave 0..127
    {
        const int np = pattern.notes[(size_t) i].pitch + semis;
        if (np < 0 || np > 127) return;
    }
    for (int i = 0; i < pattern.count; ++i)
        pattern.notes[(size_t) i].pitch = juce::jlimit (0, 127, pattern.notes[(size_t) i].pitch + semis);
    commit();
}

//==============================================================================
// MidiDragButton
//==============================================================================
void MidiDragButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool over = isMouseOver (true);
    g.setColour (colour.withAlpha (over ? 0.35f : 0.2f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (colour);
    g.drawRoundedRectangle (r, 5.0f, 1.3f);

    // little "drag" grip
    auto icon = r.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.28f);
    for (int i = 0; i < 3; ++i)
        g.fillRect (icon.getX(), icon.getY() + i * icon.getHeight() / 2.5f, icon.getWidth(), 1.6f);

    g.setColour (cpui::text);
    g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    g.drawText (label, r.withTrimmedRight (4), juce::Justification::centred);
}

void MidiDragButton::mouseDrag (const juce::MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() < 5) return;
    dragStarted = true;
    const auto f = proc.exportMidi (index);
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

void MidiDragButton::mouseUp (const juce::MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() >= 5) return;
    const auto f = proc.exportMidi (index);
    chooser = std::make_unique<juce::FileChooser> ("MIDI-Datei speichern", f, "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [f] (const juce::FileChooser& fc)
                          {
                              const auto target = fc.getResult();
                              if (target != juce::File() && target != f)
                                  f.copyFileTo (target.withFileExtension ("mid"));
                          });
}

//==============================================================================
// PlayheadStrip
//==============================================================================
PlayheadStrip::PlayheadStrip (ContrapunktProcessor& p, int i)
    : index (i), colour (headColours[i]), dragOut (p, i, "MIDI", headColours[i])
{
    addAndMakeVisible (dragOut);
    auto id = [i] (const char* n) { return "ph" + juce::String (i + 1) + "_" + n; };
    auto& s = p.apvts;

    onButton.setButtonText ("Playhead " + juce::String (i + 1));
    onButton.setColour (juce::ToggleButton::tickColourId, colour);
    addAndMakeVisible (onButton);
    onAtt = std::make_unique<BA> (s, id ("on"), onButton);

    rate.addItemList (ContrapunktProcessor::rateNames(), 1);
    dir.addItemList ({ "Forward", "Reverse", "Ping-Pong", "Rev. Ping-Pong" }, 1);
    for (auto* c : { &rate, &dir }) addAndMakeVisible (*c);
    rateAtt = std::make_unique<CA> (s, id ("rate"), rate);
    dirAtt  = std::make_unique<CA> (s, id ("dir"), dir);

    for (auto* sl : { &transpose, &velocity, &channel, &pan })
    {
        sl->setSliderStyle (juce::Slider::LinearHorizontal);
        sl->setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 18);
        sl->setColour (juce::Slider::thumbColourId, colour);
        sl->setColour (juce::Slider::trackColourId, colour.withAlpha (0.5f));
        addAndMakeVisible (*sl);
    }
    trAtt  = std::make_unique<SA> (s, id ("tr"), transpose);
    velAtt = std::make_unique<SA> (s, id ("vel"), velocity);
    chAtt  = std::make_unique<SA> (s, id ("ch"), channel);
    panAtt = std::make_unique<SA> (s, id ("pan"), pan);
    velocity.setNumDecimalPlacesToDisplay (2);
    pan.setNumDecimalPlacesToDisplay (2);

    const std::pair<juce::Label*, const char*> labels[] = { { &lRate, "Rate" }, { &lDir, "Direction" }, { &lTr, "Transpose" },
                                                            { &lVel, "Velocity" }, { &lCh, "MIDI Ch" }, { &lPan, "Pan" } };
    for (auto& [l, t] : labels)
    {
        l->setText (t, juce::dontSendNotification);
        l->setFont (juce::FontOptions (12.0f));
        l->setColour (juce::Label::textColourId, dimText);
        addAndMakeVisible (*l);
    }
}

void PlayheadStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (panel);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (colour);
    g.fillRoundedRectangle (r.removeFromTop (4.0f), 2.0f);
}

void PlayheadStrip::resized()
{
    auto r = getLocalBounds().reduced (8).withTrimmedTop (4);
    auto head = r.removeFromTop (24);
    dragOut.setBounds (head.removeFromRight (74));
    onButton.setBounds (head);
    r.removeFromTop (4);
    auto row = [&r] (juce::Label& l, juce::Component& c)
    {
        auto line = r.removeFromTop (24);
        l.setBounds (line.removeFromLeft (64));
        c.setBounds (line);
        r.removeFromTop (3);
    };
    row (lRate, rate);
    row (lDir, dir);
    row (lTr, transpose);
    row (lVel, velocity);
    row (lCh, channel);
    row (lPan, pan);
}

//==============================================================================
// SettingsPage
//==============================================================================
static juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

SettingsPage::SettingsPage (ContrapunktProcessor& p) : proc (p)
{
    title.setText ("Einstellungen", juce::dontSendNotification);
    title.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    outLabel.setText ("MIDI-Ausgang", juce::dontSendNotification);
    status.setColour (juce::Label::textColourId, headColours[1]);
    help.setColour (juce::Label::textColourId, dimText);
    help.setJustificationType (juce::Justification::topLeft);
    help.setFont (juce::FontOptions (14.0f));
    help.setText (u8 (
        "IAC-Treiber einrichten (einmalig)\n"
        "1.  Audio-MIDI-Setup \xc3\xb6""ffnen > Fenster > MIDI-Studio > IAC-Treiber > \"Ger\xc3\xa4t ist online\".\n"
        "2.  Hier den IAC-Bus als MIDI-Ausgang w\xc3\xa4hlen.\n"
        "3.  Ableton: Einstellungen > Link/Tempo/MIDI > beim Eingang \"IAC-Treiber\" \"Track\" aktivieren.\n"
        "4.  Neue MIDI-Spur: \"MIDI From\" = IAC-Treiber, Kanal 1-4 = Playhead 1-4, Monitor = In.\n\n"
        "Solange ein externer Ausgang aktiv ist, sind der eingebaute Synth, der MIDI-Ausgang an die DAW\n"
        "und die Transposition per MIDI-Taste pausiert."), juce::dontSendNotification);

    for (auto* c : std::initializer_list<juce::Component*> { &title, &outLabel, &outputs, &status, &help, &rescan, &test, &close })
        addAndMakeVisible (*c);

    outputs.onChange = [this] { select (outputs.getSelectedId()); };
    rescan.onClick = [this] { refresh(); };
    test.onClick   = [this] { proc.sendTestNote(); };
    close.onClick  = [this] { if (onClose) onClose(); };
}

void SettingsPage::refresh()
{
    devices = juce::MidiOutput::getAvailableDevices();
    // never offer our own virtual port as a regular device
    for (int i = devices.size(); --i >= 0;)
        if (devices[i].name == "Contrapunkt Out") devices.remove (i);

    outputs.clear (juce::dontSendNotification);
    outputs.addItem ("Intern (DAW + eingebauter Synth)", 1);
   #if JUCE_MAC || JUCE_LINUX
    outputs.addItem (u8 ("Virtueller Port \"Contrapunkt Out\""), 2);
   #endif
    const auto current = proc.getMidiOutputId();
    int selected = current.isEmpty() ? 1 : current == ContrapunktProcessor::kVirtualPortId ? 2 : 0;
    for (int i = 0; i < devices.size(); ++i)
    {
        outputs.addItem (devices[i].name, 10 + i);
        if (devices[i].identifier == current) selected = 10 + i;
    }
    outputs.setSelectedId (selected, juce::dontSendNotification);
    updateStatus();
}

void SettingsPage::select (int id)
{
    if (id == 1)       proc.setMidiOutput ({}, {});
    else if (id == 2)  proc.setMidiOutput (ContrapunktProcessor::kVirtualPortId, "Contrapunkt Out");
    else if (id >= 10 && id - 10 < devices.size())
        proc.setMidiOutput (devices[id - 10].identifier, devices[id - 10].name);
    updateStatus();
}

void SettingsPage::updateStatus()
{
    const bool external = proc.isExternalOutputActive();
    juce::String text;
    if (external)                              text = "Aktiv: MIDI geht an " + proc.getMidiOutputName();
    else if (proc.getMidiOutputId().isEmpty()) text = "Aktiv: intern";
    else                                       text = u8 ("Nicht verf\xc3\xbcgbar: ") + proc.getMidiOutputName() + " (es wird intern gespielt)";
    status.setText (text, juce::dontSendNotification);
    test.setEnabled (external);
}

void SettingsPage::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (panel);
    g.fillRoundedRectangle (getLocalBounds().reduced (20).toFloat(), 10.0f);
}

void SettingsPage::resized()
{
    auto r = getLocalBounds().reduced (44);
    title.setBounds (r.removeFromTop (34));
    r.removeFromTop (16);
    auto row = r.removeFromTop (30);
    outLabel.setBounds (row.removeFromLeft (110));
    outputs.setBounds (row.removeFromLeft (360));
    row.removeFromLeft (10);
    rescan.setBounds (row.removeFromLeft (110));
    row.removeFromLeft (10);
    test.setBounds (row.removeFromLeft (140));
    r.removeFromTop (8);
    status.setBounds (r.removeFromTop (24));
    r.removeFromTop (16);
    close.setBounds (r.removeFromBottom (32).removeFromRight (110));
    help.setBounds (r);
}

//==============================================================================
// Editor
//==============================================================================
ContrapunktEditor::ContrapunktEditor (ContrapunktProcessor& p)
    : AudioProcessorEditor (&p), proc (p), roll (p), settings (p)
{
    lnf.setColourScheme ({ bg, panel, panelHi, juce::Colour (0xff5a6070), text, juce::Colour (0xff3fd0c9),
                           juce::Colours::white, panelHi, text });
    setLookAndFeel (&lnf);

    auto& s = proc.apvts;

    playButton.setClickingTogglesState (true);
    playButton.setColour (juce::TextButton::buttonOnColourId, headColours[0].darker (0.3f));
    addAndMakeVisible (playButton);
    playAtt = std::make_unique<BA> (s, "play", playButton);

    hostButton.setClickingTogglesState (true);
    hostButton.setColour (juce::TextButton::buttonOnColourId, headColours[1].darker (0.45f));
    hostButton.setTooltip ("An: Tempo und Position kommen von der DAW. Aus: eigenes Tempo.");
    addAndMakeVisible (hostButton);
    hostAtt = std::make_unique<BA> (s, "hostsync", hostButton);

    setupCombo (exportBars, lExport, "Export", "exportbars");
    dragAll = std::make_unique<MidiDragButton> (proc, -1, "MIDI -> DAW", headColours[0]);
    addAndMakeVisible (*dragAll);

    addAndMakeVisible (keyFollow);
    keyAtt = std::make_unique<BA> (s, "keyfollow", keyFollow);

    setupSlider (bpm, "Tempo", "bpm");
    setupSlider (length, "Length", "length");
    setupSlider (master, "Transpose", "master");
    setupCombo (root, lRoot, "Root", "root");
    setupCombo (scale, lScale, "Scale", "scale");
    setupCombo (tmode, lTmode, "Transpose in", "tmode");

   #if ! CONTRAPUNKT_MIDI_FX
    addAndMakeVisible (synthOn);
    synthAtt = std::make_unique<BA> (s, "synth", synthOn);
    setupSlider (volume, "Volume", "volume");
    setupSlider (bright, "Tone", "bright");
    setupSlider (release, "Release", "release");
    for (auto* s2 : { &volume.slider, &bright.slider, &release.slider }) { s2->setNumDecimalPlacesToDisplay (2); s2->updateText(); }
   #endif

    addAndMakeVisible (roll);

    octUp.onClick    = [this] { roll.transposePattern (12);  roll.shiftOctave (1); };
    octDown.onClick  = [this] { roll.transposePattern (-12); roll.shiftOctave (-1); };
    viewUp.onClick   = [this] { roll.shiftOctave (1); };
    viewDown.onClick = [this] { roll.shiftOctave (-1); };
    octUp.setTooltip ("Ganze Sequenz eine Oktave hoch");
    octDown.setTooltip ("Ganze Sequenz eine Oktave runter");
    viewUp.setTooltip ("Nur die Ansicht verschieben (auch: Mausrad neben den Noten)");
    viewDown.setTooltip ("Nur die Ansicht verschieben (auch: Mausrad neben den Noten)");
    clearBtn.onClick = [this] { roll.clear(); };
    genBtn.onClick   = [this] { roll.generate(); };
    rotL.onClick = [this] { roll.rotate (-1); };
    rotR.onClick = [this] { roll.rotate (1); };
    trUp.onClick   = [this] { roll.transposePattern (1); };
    trDown.onClick = [this] { roll.transposePattern (-1); };
    rotL.setTooltip ("Rotate pattern one step left");
    rotR.setTooltip ("Rotate pattern one step right");
    for (auto* b : { &octUp, &octDown, &viewUp, &viewDown, &clearBtn, &genBtn, &rotL, &rotR, &trUp, &trDown })
        addAndMakeVisible (*b);

    for (int i = 0; i < cp::kNumPlayheads; ++i)
    {
        strips[i] = std::make_unique<PlayheadStrip> (proc, i);
        addAndMakeVisible (*strips[i]);
    }

    setupBtn.setTooltip ("Einstellungen: MIDI-Ausgang (intern / IAC-Treiber)");
    setupBtn.setColour (juce::TextButton::buttonOnColourId, headColours[1].darker (0.45f));
    setupBtn.onClick = [this] { settings.refresh(); settings.setVisible (true); settings.toFront (true); };
    addAndMakeVisible (setupBtn);
    addChildComponent (settings);
    settings.onClose = [this] { settings.setVisible (false); };

    setResizable (true, true);
    setResizeLimits (980, 620, 2000, 1400);
    setSize (1100, 720);
    startTimerHz (5);
}

void ContrapunktEditor::timerCallback()
{
    // Tempo comes from the DAW while Host Sync is on: show it, lock the slider
    setupBtn.setToggleState (proc.isExternalOutputActive(), juce::dontSendNotification);
    const bool hostTempo = proc.isHostTempoActive();
    bpm.slider.setEnabled (! hostTempo);
    bpm.label.setText (hostTempo ? "Host" : "Tempo", juce::dontSendNotification);
    tempoReadout = hostTempo ? juce::String (proc.getCurrentBpm(), 1) + " BPM (DAW)" : juce::String();
    repaint (getLocalBounds().removeFromTop (44));
}

ContrapunktEditor::~ContrapunktEditor() { setLookAndFeel (nullptr); }

void ContrapunktEditor::setupSlider (LabeledSlider& ls, const juce::String& name, const juce::String& id)
{
    ls.slider.setSliderStyle (juce::Slider::LinearHorizontal);
    ls.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 48, 18);
    ls.label.setText (name, juce::dontSendNotification);
    ls.label.setFont (juce::FontOptions (12.0f));
    ls.label.setColour (juce::Label::textColourId, dimText);
    addAndMakeVisible (ls.slider);
    addAndMakeVisible (ls.label);
    sliderAtts.push_back (std::make_unique<SA> (proc.apvts, id, ls.slider));
}

void ContrapunktEditor::setupCombo (juce::ComboBox& c, juce::Label& l, const juce::String& name, const juce::String& id)
{
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
        c.addItemList (param->choices, 1);
    l.setText (name, juce::dontSendNotification);
    l.setFont (juce::FontOptions (12.0f));
    l.setColour (juce::Label::textColourId, dimText);
    addAndMakeVisible (c);
    addAndMakeVisible (l);
    comboAtts.push_back (std::make_unique<CA> (proc.apvts, id, c));
}

void ContrapunktEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (text);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("CONTRAPUNKT", 14, 8, 200, 30, juce::Justification::left);
    g.setColour (dimText);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("multi-playhead sequencer", 14, 29, 200, 14, juce::Justification::left);
    if (tempoReadout.isNotEmpty())
    {
        g.setColour (headColours[1]);
        g.drawText (tempoReadout, bpm.slider.getBounds().toFloat().withY (32).withHeight (12), juce::Justification::centred);
    }

    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Klick: Note  |  Ziehen: verschieben  |  Rand: Laenge  |  Doppel-/Rechtsklick: loeschen  |  Rad auf Note: Velocity  |  MIDI -> DAW: in die Spurliste ziehen",
                roll.getX(), roll.getBottom() + 2, roll.getWidth(), 16, juce::Justification::centredLeft);
}

void ContrapunktEditor::resized()
{
    settings.setBounds (getLocalBounds());
    auto r = getLocalBounds().reduced (10);

    // --- header row 1: transport & scale
    auto top = r.removeFromTop (34);
    top.removeFromLeft (170);
    playButton.setBounds (top.removeFromLeft (60).reduced (0, 2));
    top.removeFromLeft (4);
    hostButton.setBounds (top.removeFromLeft (80).reduced (0, 2));
    top.removeFromLeft (10);
    auto put = [] (juce::Rectangle<int>& area, juce::Label& l, juce::Component& c, int lw, int cw)
    {
        l.setBounds (area.removeFromLeft (lw));
        c.setBounds (area.removeFromLeft (cw).reduced (0, 4));
        area.removeFromLeft (10);
    };
    put (top, bpm.label, bpm.slider, 40, 150);
    put (top, length.label, length.slider, 46, 130);
    put (top, lRoot, root, 34, 60);
    put (top, lScale, scale, 38, juce::jmin (140, top.getWidth() - 48));

    // --- header row 2
    auto top2 = r.removeFromTop (32).withTrimmedTop (2);
    top2.removeFromLeft (4);
    put (top2, lTmode, tmode, 78, 116);
    put (top2, master.label, master.slider, 62, 130);
    keyFollow.setBounds (top2.removeFromLeft (156));
   #if ! CONTRAPUNKT_MIDI_FX
    top2.removeFromLeft (6);
    synthOn.setBounds (top2.removeFromLeft (62));
    const int sw = juce::jmax (80, (top2.getWidth() - 3 * 10 - 46 - 34 - 50) / 3);
    put (top2, volume.label, volume.slider, 46, sw);
    put (top2, bright.label, bright.slider, 34, sw);
    put (top2, release.label, release.slider, 50, sw);
   #endif

    r.removeFromTop (6);

    // --- bottom strips
    auto bottom = r.removeFromBottom (210);
    const int w = bottom.getWidth() / cp::kNumPlayheads;
    for (int i = 0; i < cp::kNumPlayheads; ++i)
        strips[i]->setBounds (bottom.removeFromLeft (w).reduced (4, 0));

    r.removeFromBottom (24);

    // --- tool buttons + roll
    auto tools = r.removeFromTop (28);
    for (auto* b : { &octDown, &octUp, &viewDown, &viewUp, &trDown, &trUp, &rotL, &rotR })
    {
        b->setBounds (tools.removeFromLeft (b == &rotL || b == &rotR ? 32 : 66).reduced (2, 2));
    }
    tools.removeFromLeft (8);
    setupBtn.setBounds (tools.removeFromLeft (74).reduced (2, 2));
    dragAll->setBounds (tools.removeFromRight (130).reduced (2, 1));
    tools.removeFromRight (4);
    exportBars.setBounds (tools.removeFromRight (86).reduced (2, 2));
    lExport.setBounds (tools.removeFromRight (46));
    tools.removeFromRight (8);
    genBtn.setBounds (tools.removeFromRight (82).reduced (2, 2));
    clearBtn.setBounds (tools.removeFromRight (60).reduced (2, 2));
    r.removeFromTop (4);
    roll.setBounds (r);
}
