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
    for (int i = 0; i < pattern.count; ++i)
        pattern.notes[(size_t) i].pitch = juce::jlimit (0, 127, pattern.notes[(size_t) i].pitch + semis);
    commit();
}

//==============================================================================
// PlayheadStrip
//==============================================================================
PlayheadStrip::PlayheadStrip (ContrapunktProcessor& p, int i) : index (i), colour (headColours[i])
{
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
    onButton.setBounds (r.removeFromTop (24));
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
// Editor
//==============================================================================
ContrapunktEditor::ContrapunktEditor (ContrapunktProcessor& p)
    : AudioProcessorEditor (&p), proc (p), roll (p)
{
    lnf.setColourScheme ({ bg, panel, panelHi, juce::Colour (0xff5a6070), text, juce::Colour (0xff3fd0c9),
                           juce::Colours::white, panelHi, text });
    setLookAndFeel (&lnf);

    auto& s = proc.apvts;

    playButton.setClickingTogglesState (true);
    playButton.setColour (juce::TextButton::buttonOnColourId, headColours[0].darker (0.3f));
    addAndMakeVisible (playButton);
    playAtt = std::make_unique<BA> (s, "play", playButton);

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
    for (auto* s2 : { &volume.slider, &bright.slider, &release.slider }) s2->setNumDecimalPlacesToDisplay (2);
   #endif

    addAndMakeVisible (roll);

    octUp.onClick   = [this] { roll.shiftOctave (1); };
    octDown.onClick = [this] { roll.shiftOctave (-1); };
    clearBtn.onClick = [this] { roll.clear(); };
    genBtn.onClick   = [this] { roll.generate(); };
    rotL.onClick = [this] { roll.rotate (-1); };
    rotR.onClick = [this] { roll.rotate (1); };
    trUp.onClick   = [this] { roll.transposePattern (1); };
    trDown.onClick = [this] { roll.transposePattern (-1); };
    rotL.setTooltip ("Rotate pattern one step left");
    rotR.setTooltip ("Rotate pattern one step right");
    for (auto* b : { &octUp, &octDown, &clearBtn, &genBtn, &rotL, &rotR, &trUp, &trDown })
        addAndMakeVisible (*b);

    for (int i = 0; i < cp::kNumPlayheads; ++i)
    {
        strips[i] = std::make_unique<PlayheadStrip> (proc, i);
        addAndMakeVisible (*strips[i]);
    }

    setResizable (true, true);
    setResizeLimits (900, 620, 2000, 1400);
    setSize (1100, 720);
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

    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Click: add  |  Drag: move  |  Drag edge: length  |  Double-click / right-click: delete  |  Wheel on note: velocity",
                roll.getX(), roll.getBottom() + 2, roll.getWidth(), 16, juce::Justification::centredLeft);
}

void ContrapunktEditor::resized()
{
    auto r = getLocalBounds().reduced (10);

    // --- header row 1: transport & scale
    auto top = r.removeFromTop (34);
    top.removeFromLeft (200);
    playButton.setBounds (top.removeFromLeft (70).reduced (0, 2));
    top.removeFromLeft (10);
    auto put = [] (juce::Rectangle<int>& area, juce::Label& l, juce::Component& c, int lw, int cw)
    {
        l.setBounds (area.removeFromLeft (lw));
        c.setBounds (area.removeFromLeft (cw).reduced (0, 4));
        area.removeFromLeft (10);
    };
    put (top, bpm.label, bpm.slider, 44, 170);
    put (top, length.label, length.slider, 46, 150);
    put (top, lRoot, root, 34, 60);
    put (top, lScale, scale, 38, 140);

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
    for (auto* b : { &octDown, &octUp, &trDown, &trUp, &rotL, &rotR })
    {
        b->setBounds (tools.removeFromLeft (b == &rotL || b == &rotR ? 34 : 74).reduced (2, 2));
    }
    genBtn.setBounds (tools.removeFromRight (90).reduced (2, 2));
    clearBtn.setBounds (tools.removeFromRight (70).reduced (2, 2));
    r.removeFromTop (4);
    roll.setBounds (r);
}
