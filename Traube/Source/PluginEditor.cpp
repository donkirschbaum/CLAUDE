#include "PluginEditor.h"

using namespace juce;
namespace tui
{
Look::Look()
{
    setColour (TextButton::buttonColourId, panel);       setColour (TextButton::buttonOnColourId, berry);
    setColour (TextButton::textColourOffId, ink);        setColour (TextButton::textColourOnId, Colours::white);
    setColour (Label::textColourId, ink);
    setColour (Slider::textBoxTextColourId, ink);        setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (TextEditor::textColourId, ink);           setColour (TextEditor::backgroundColourId, Colours::white);
    setColour (TextEditor::highlightColourId, line);     setColour (TextEditor::highlightedTextColourId, ink);
    setColour (ComboBox::textColourId, ink);
    setColour (PopupMenu::backgroundColourId, panel);    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, berry); setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TooltipWindow::backgroundColourId, ink);  setColour (TooltipWindow::textColourId, panel);
    setColour (TooltipWindow::outlineColourId, ink);
}

void Look::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const auto r = Rectangle<int> (x, y, w, h).toFloat().reduced (4);
    const float rad = jmin (r.getWidth(), r.getHeight()) / 2, a = a0 + pos * (a1 - a0);
    const auto c = r.getCentre();
    const float alpha = s.isEnabled() ? 1.0f : 0.4f;
    Path track, val;
    track.addCentredArc (c.x, c.y, rad - 2, rad - 2, 0, a0, a1, true);
    val.addCentredArc (c.x, c.y, rad - 2, rad - 2, 0, a0, a, true);
    const PathStrokeType st (4, PathStrokeType::curved, PathStrokeType::rounded);
    g.setColour (line);  g.strokePath (track, st);
    g.setColour (leaf.withAlpha (alpha)); g.strokePath (val, st);
    const float br = rad - 8;
    g.setColour (berry.withAlpha (alpha)); g.fillEllipse (Rectangle<float> (br * 2, br * 2).withCentre (c));
    const auto tip = c.getPointOnCircumference (br * 0.62f, a);
    g.setColour (panel); g.fillEllipse (Rectangle<float> (br * 0.34f, br * 0.34f).withCentre (tip));
}

void Look::drawButtonBackground (Graphics& g, Button& b, const Colour& c, bool over, bool down)
{
    auto col = down ? c.darker (0.15f) : over ? c.brighter (0.12f) : c;
    if (! b.isEnabled()) col = col.withMultipliedAlpha (0.45f);
    const auto r = b.getLocalBounds().toFloat().reduced (1);
    const float rad = jmin (12.0f, r.getHeight() / 2);
    g.setColour (col); g.fillRoundedRectangle (r, rad);
    if (b.getProperties()["mark"]) { g.setColour (hot); g.drawRoundedRectangle (r.reduced (1), rad, 2.5f); }
    else if (b.getProperties()["beat"]) { g.setColour (leaf); g.drawRoundedRectangle (r.reduced (1), rad, 1.5f); }
}

void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& b)
{
    g.setColour (b.isMouseOver (true) ? bg.brighter (0.2f) : bg);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 10);
    Path p; const float x = (float) w - 16, y = (float) h / 2;
    p.startNewSubPath (x - 4, y - 2); p.lineTo (x, y + 3); p.lineTo (x + 4, y - 2);
    g.setColour (ink); g.strokePath (p, PathStrokeType (2));
}
void Look::positionComboBoxText (ComboBox& b, Label& l) { l.setBounds (8, 0, b.getWidth() - 30, b.getHeight()); l.setFont (getComboBoxFont (b)); }
Label* Look::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (FontOptions (13.0f));
    return l;
}

//==============================================================================
void Vine::paint (Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), cw = w / traube::kLoop;
    int lo = 127, hi = 0;
    for (auto& c : pattern.chords) for (int i = 0; i < c.count; ++i) { lo = jmin (lo, c.note[(size_t) i]); hi = jmax (hi, c.note[(size_t) i]); }
    auto y = [&] (int n) { return h - 14 - (float) (n - lo) / (float) jmax (1, hi - lo) * (h - 62); };

    for (int b = 1; b < 4; ++b) { g.setColour (line); g.fillRect ((float) b * w / 4 - 0.75f, 30.0f, 1.5f, h - 30); }
    if (playStep >= 0) { g.setColour (panel.withAlpha (0.7f)); g.fillRect ((float) playStep * cw, 22.0f, cw, h - 22); }

    Path vine; vine.startNewSubPath (0, 18);
    for (int i = 0; i < 16; ++i) vine.quadraticTo (((float) i + 0.5f) * w / 16, i % 2 ? 28.0f : 8.0f, (float) (i + 1) * w / 16, 18);
    g.setColour (leaf); g.strokePath (vine, PathStrokeType (5));
    for (int b = 0; b < 4; ++b)
    {
        const float x = (float) b * w / 4 + 10;
        Path l; l.startNewSubPath (x, 16); l.cubicTo (x - 4, -2, x + 10, -2, x + 18, 1); l.cubicTo (x + 34, 2, x + 40, 10, x + 42, 14); l.cubicTo (x + 28, 24, x + 14, 24, x, 16);
        g.fillPath (l);
    }
    for (int i = 0; i < pattern.count; ++i)
    {
        const auto& e = pattern.events[(size_t) i];
        const auto& c = pattern.chords[(size_t) e.chord];
        const float x = ((float) e.at + 0.5f) * cw, r = e.accent ? 8.0f : 5.8f;
        const bool sounding = playStep >= e.step && playStep < e.at + e.dur;
        g.setColour (leaf); g.drawLine (x, 20, x, y (c.note[0]), 1.5f);
        for (int v = 0; v < c.count; ++v)
        {
            const float Y = y (c.note[(size_t) v]);
            const auto col = sounding ? hot : berry;
            g.setColour (col.withAlpha (0.32f)); g.fillRoundedRectangle (x, Y - 2.5f, jmin ((float) e.dur * cw, w - x), 5, 2.5f);
            g.setColour (col); g.fillEllipse (x - r, Y - r, 2 * r, 2 * r);
            g.setColour (panel.withAlpha (0.85f)); g.fillEllipse (x - r * 0.5f, Y - r * 0.6f, r * 0.42f, r * 0.42f);
        }
    }
}

//==============================================================================
void DragChip::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1);
    g.setColour (isMouseOver() ? hot.brighter (0.15f) : hot); g.fillRoundedRectangle (r, 12);
    g.setColour (Colours::white); g.setFont (FontOptions (14.0f, Font::bold));
    g.drawText (text, r, Justification::centred);
}
void DragChip::mouseDrag (const MouseEvent& e)
{
    if (started || e.getDistanceFromDragStart() < 5) return;
    started = true;
    const auto f = proc.exportMidi (part);
    if (f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
void DragChip::mouseUp (const MouseEvent&)
{
    if (started) return;
    const auto f = proc.exportMidi (part);
    if (f.existsAsFile()) f.revealToUser();
}

//==============================================================================
Knob::Knob (TraubeProcessor& p, const char* id, const char* name, std::function<String (double)> text)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 84, 18);
    addAndMakeVisible (slider); addAndMakeVisible (label);
    label.setText (name, dontSendNotification); label.setJustificationType (Justification::centred);
    label.setFont (FontOptions (14.0f, Font::bold)); label.setInterceptsMouseClicks (false, false);
    auto* param = p.apvts.getParameter (id);
    attach = std::make_unique<SliderParameterAttachment> (*param, slider);
    slider.textFromValueFunction = std::move (text);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.updateText();
}
void Knob::resized() { auto r = getLocalBounds(); label.setBounds (r.removeFromTop (18)); slider.setBounds (r); }

//==============================================================================
Body::Body (TraubeProcessor& p)
    : proc (p), all (p, TraubeProcessor::Part::All, "Drag MIDI"), chords (p, TraubeProcessor::Part::Chords, "Chords"), bassChip (p, TraubeProcessor::Part::Bass, "Bass"),
      standalone (p.wrapperType == AudioProcessor::wrapperType_Standalone)
{
    setLookAndFeel (&look);
    addAndMakeVisible (vine);
    auto add = [this] (Button& b, std::function<void()> f) { addAndMakeVisible (b); b.setWantsKeyboardFocus (false); b.onClick = std::move (f); };

    add (play, nullptr); play.setClickingTogglesState (true);
    buttonAttach.push_back (std::make_unique<ButtonParameterAttachment> (*proc.apvts.getParameter ("play"), play));
    play.setTooltip ("Plays without the DAW transport. While the DAW runs, Traube follows it.");
    add (undo, [this]
    {
        const auto now = proc.takeSnapshot();       // Einträge ohne Unterschied überspringen
        while (! history.empty() && history.back().sameAs (now)) history.pop_back();
        if (! history.empty()) { proc.applySnapshot (history.back()); history.pop_back(); }
        refresh();
    });
    add (rollH, [this] { change ([this] { proc.rollHarmony(); }); });
    add (rollR, [this] { change ([this] { proc.rollRhythm(); }); });
    add (randomAll, [this] { change ([this] { proc.randomAll(); }); });
    randomAll.setTooltip ("New harmony, rhythm, settings and sound. Tempo and volume stay.");
    for (auto* b : { &rollH, &rollR, &randomAll }) { b->setColour (TextButton::buttonColourId, berry); b->setColour (TextButton::textColourOffId, Colours::white); }
    for (auto* c : { &all, &chords, &bassChip }) { addAndMakeVisible (*c); c->setTooltip ("Drag onto a MIDI track. Click shows the file."); }

    for (size_t i = 0; i < 4; ++i)
    {
        const auto id = "deg" + String (i + 1);
        auto step = [this, id] (int d) { change ([this, id, d] { const int v = roundToInt (proc.apvts.getRawParameterValue (id)->load()) - 1; proc.set (id, (float) ((v + d + 7) % 7 + 1)); }); };
        add (chord[i], [this, i] { proc.preview ((int) i); });
        chord[i].setTooltip ("Click to hear this chord");
        add (down[i], [step] { step (-1); }); down[i].setButtonText ("-");
        add (up[i], [step] { step (1); });    up[i].setButtonText ("+");
    }
    static const char* laneNames[] = { "Hit", "Accent", "Hold" };
    for (size_t i = 0; i < 3; ++i) { add (laneBtn[i], [this, i] { lane = (int) i; refresh(); }); laneBtn[i].setButtonText (laneNames[i]); }
    for (size_t i = 0; i < 16; ++i)
    {
        add (pad[i], [this, i] { change ([this, i] { proc.toggleStep (lane, (int) i); }); });
        pad[i].setButtonText (String (i + 1)); pad[i].getProperties().set ("beat", i % 4 == 0);
    }
    for (size_t i = 0; i < 8; ++i)
    {
        add (slot[i], [this, i] { currentSlot = (int) i; const auto s = proc.getSlot ((int) i); if (s.valid) change ([this, s] { proc.applySnapshot (s); }); else refresh(); });
        slot[i].setButtonText (String (i + 1)); slot[i].setTooltip ("Outlined slots are filled. Click to load.");
    }
    add (store, [this] { proc.storeSlot (currentSlot); refresh(); });

    static const char* tog[4][3] = { { "bass", "Bass", "Adds the root below the chord" }, { "anticipate", "Anticipate", "Hits on steps 15 and 16 already play the next chord" },
                                     { "keys", "Keys transpose", "Incoming MIDI notes transpose everything (C3 = original)" }, { "synth", "Synth on", "Switch off when Traube only drives other instruments" } };
    for (size_t i = 0; i < 4; ++i)
    {
        add (toggle[i], nullptr); toggle[i].setButtonText (tog[i][1]); toggle[i].setTooltip (tog[i][2]); toggle[i].setClickingTogglesState (true);
        toggle[i].setColour (TextButton::buttonColourId, bg);
        buttonAttach.push_back (std::make_unique<ButtonParameterAttachment> (*proc.apvts.getParameter (tog[i][0]), toggle[i]));
        if (i < 2) toggle[i].addMouseListener (this, false);
    }
    static const char* boxes[] = { "root", "scale", "voicing", "sound" };
    for (size_t i = 0; i < 4; ++i)
    {
        addAndMakeVisible (combo[i]);
        auto* param = proc.apvts.getParameter (boxes[i]);
        combo[i].addItemList (dynamic_cast<AudioParameterChoice*> (param)->choices, 1);
        comboAttach.push_back (std::make_unique<ComboBoxParameterAttachment> (*param, combo[i]));
        combo[i].addMouseListener (this, true);
    }
    auto pct = [] (double v) { return String (roundToInt (v)) + " %"; };
    auto unit = [] (double v) { return String (roundToInt (v * 100)) + " %"; };
    auto knob = [this] (const char* id, const char* n, std::function<String (double)> t)
    {
        knobs.push_back (std::make_unique<Knob> (proc, id, n, std::move (t)));
        addAndMakeVisible (*knobs.back());
        if (String (id) != "volume") knobs.back()->slider.onDragStart = [this] { mark(); };
    };
    knob ("density", "Density", [] (double v) { return String (roundToInt (v)) + (v < 1.5 ? " hit" : " hits"); });
    knob ("sync", "Syncopation", pct);
    knob ("notes", "Colour", [] (double v) { static const char* n[] = { "Triad", "Seventh", "Ninth", "Eleventh" }; return String (n[jlimit (0, 3, roundToInt (v) - 3)]); });
    knob ("length", "Length", pct);
    knob ("swing", "Swing", pct);
    knob ("accent", "Accent", pct);
    knob ("strum", "Strum", [] (double v) { return String (roundToInt (v)) + " ms"; });
    knob ("octave", "Octave", [] (double v) { const int o = roundToInt (v); return (o > 0 ? "+" : "") + String (o); });
    knob ("cutoff", "Cutoff", unit); knob ("decay", "Decay", unit); knob ("release", "Release", unit);
    knob ("chorus", "Chorus", unit); knob ("reverb", "Reverb", unit); knob ("volume", "Volume", unit);
    if (standalone)
    {
        tempo.setSliderStyle (Slider::LinearBar);
        tempo.setColour (Slider::trackColourId, line);
        tempo.setColour (Slider::backgroundColourId, panel);
        tempo.setTooltip ("Drag, or double-click to type");
        addAndMakeVisible (tempo);
        tempoAttach = std::make_unique<SliderParameterAttachment> (*proc.apvts.getParameter ("bpm"), tempo);
        tempo.textFromValueFunction = [] (double v) { return String (v, 1) + " BPM"; };
        tempo.valueFromTextFunction = [] (const String& t) { return t.getDoubleValue(); };
        tempo.updateText();
    }
    setSize (W, H);   // erst jetzt: resized() braucht alle Regler
    sendLookAndFeelChange();   // Wertefelder der Regler mit unserem Look neu anlegen
    refresh(); startTimerHz (30);
}

void Body::mark()
{
    auto s = proc.takeSnapshot();
    if (! history.empty() && history.back().sameAs (s)) return;
    history.push_back (std::move (s));
    if (history.size() > 60) history.erase (history.begin());
}

void Body::refresh()
{
    const auto s = proc.getSettings();
    const int step = proc.getPlayStep();
    vine.pattern = traube::build (s); vine.playStep = step; vine.repaint();
    for (size_t i = 0; i < 4; ++i)
    {
        chord[i].setButtonText (traube::chordName (s, s.deg[i]));
        chord[i].setToggleState (step >= 0 && step / 16 == (int) i, dontSendNotification);
    }
    for (size_t i = 0; i < 3; ++i) laneBtn[i].setToggleState (lane == (int) i, dontSendNotification);
    for (size_t i = 0; i < 16; ++i)
    {
        const bool hit = vine.pattern.lanes[traube::Hit][i], now = step >= 0 && step % 16 == (int) i;
        pad[i].setToggleState (hit && vine.pattern.lanes[(size_t) lane][i], dontSendNotification);
        pad[i].setEnabled (lane == 0 || hit);
        if ((bool) pad[i].getProperties()["mark"] != now) { pad[i].getProperties().set ("mark", now); pad[i].repaint(); }
    }
    for (size_t i = 0; i < 8; ++i)
    {
        const bool full = proc.getSlot ((int) i).valid;
        slot[i].setColour (TextButton::buttonColourId, bg);
        if ((bool) slot[i].getProperties()["beat"] != full) { slot[i].getProperties().set ("beat", full); slot[i].repaint(); }
        slot[i].setToggleState (currentSlot == (int) i, dontSendNotification);
    }
    undo.setEnabled (! history.empty());
    const auto t = proc.hasHostTempo() ? String (proc.getBpm(), 1) : String ("--");
    if (t != tempoText) { tempoText = t; repaint (0, 0, W, 60); }
}

static const Rectangle<int> pRhythm { 16, 446, 400, 238 }, pHarm { 428, 446, 236, 238 }, pSound { 676, 446, 308, 238 }, pTempo { 478, 12, 178, 36 };

void Body::paint (Graphics& g)
{
    g.fillAll (bg);
    g.setColour (ink);
    g.setFont (FontOptions (34.0f, Font::bold)); g.drawText ("Traube", 16, 8, 140, 42, Justification::centredLeft);
    g.setColour (panel);
    if (! standalone)
    {
        g.fillRoundedRectangle (pTempo.toFloat().reduced (1), 12);
        auto r = pTempo.reduced (12, 0);
        g.setColour (leaf); g.setFont (FontOptions (13.0f, Font::bold)); g.drawText ("HOST", r.removeFromLeft (44), Justification::centredLeft);
        g.setColour (ink);  g.drawText ("BPM", r.removeFromRight (32), Justification::centredRight);
        g.setFont (FontOptions (22.0f, Font::bold)); g.drawText (tempoText, r, Justification::centred);
        g.setColour (panel);
    }
    for (auto& r : { pRhythm, pHarm, pSound }) g.fillRoundedRectangle (r.toFloat(), 18);
}

void Body::resized()
{
    play.setBounds (156, 12, 92, 36); undo.setBounds (256, 12, 80, 36); randomAll.setBounds (344, 12, 126, 36);
    tempo.setBounds (pTempo);
    all.setBounds (718, 12, 106, 36); chords.setBounds (830, 12, 78, 36); bassChip.setBounds (914, 12, 70, 36);
    vine.setBounds (16, 58, 968, 250);
    for (int i = 0; i < 4; ++i)
    {
        auto r = Rectangle<int> (16 + i * 242, 314, 242, 44).reduced (3, 0);
        down[(size_t) i].setBounds (r.removeFromLeft (38)); up[(size_t) i].setBounds (r.removeFromRight (38));
        chord[(size_t) i].setBounds (r.reduced (4, 0));
    }
    rollH.setBounds (16, 372, 124, 28); rollR.setBounds (16, 404, 124, 28);
    for (int i = 0; i < 3; ++i) laneBtn[(size_t) i].setBounds (152, 370 + i * 21, 70, 20);
    for (int i = 0; i < 16; ++i) pad[(size_t) i].setBounds (232 + i * 47, 372, 45, 60);

    auto place = [this] (size_t k, int x, int y, int w, int h) { knobs[k]->setBounds (x, y, w, h); };
    for (int i = 0; i < 8; ++i) place ((size_t) i, pRhythm.getX() + 10 + i % 4 * 95, pRhythm.getY() + 12 + i / 4 * 110, 95, 106);

    int x = pHarm.getX() + 14, y = pHarm.getY() + 14;
    combo[0].setBounds (x, y, 66, 32); combo[1].setBounds (x + 72, y, 136, 32);
    combo[2].setBounds (x, y + 38, 100, 32); toggle[0].setBounds (x + 106, y + 38, 102, 32);
    toggle[1].setBounds (x, y + 76, 92, 32); toggle[2].setBounds (x + 96, y + 76, 112, 32);
    for (int i = 0; i < 8; ++i) slot[(size_t) i].setBounds (x + i % 4 * 38, y + 130 + i / 4 * 40, 34, 36);
    store.setBounds (x + 154, y + 130, 54, 76); store.setColour (TextButton::buttonColourId, bg);

    combo[3].setBounds (pSound.getX() + 14, pSound.getY() + 14, 170, 32); toggle[3].setBounds (pSound.getX() + 192, pSound.getY() + 14, 102, 32);
    for (int i = 0; i < 6; ++i) place ((size_t) (8 + i), pSound.getX() + 10 + i % 3 * 96, pSound.getY() + 52 + i / 3 * 92, 96, 90);
}
}

TraubeEditor::TraubeEditor (TraubeProcessor& p) : AudioProcessorEditor (p), body (p)
{
    addAndMakeVisible (body);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) tui::Body::W / tui::Body::H);
    setResizeLimits (700, 490, 2000, 1400);
    setSize (tui::Body::W, tui::Body::H);
}
void TraubeEditor::resized() { body.setTransform (AffineTransform::scale ((float) getWidth() / tui::Body::W)); }
