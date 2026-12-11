#include "PluginEditor.h"

namespace
{
const juce::Colour cPanel   (0xff1d3436);  // Petrol
const juce::Colour cPanel2  (0xff16292b);
const juce::Colour cBrass   (0xffc9a45c);
const juce::Colour cCream   (0xffeee3c8);
const juce::Colour cText    (0xffd9cfb5);
const juce::Colour cDim     (0xff7d8c86);
const juce::Colour cLamp    (0xffff9a3c);
const juce::Colour cKnob    (0xff2a2622);
} // namespace

namespace beui
{
// ------------------------------------------------------------ LookAndFeel
LookAndFeel::LookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, cCream);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, cText);
    setColour (juce::ComboBox::backgroundColourId, cPanel2);
    setColour (juce::ComboBox::textColourId, cCream);
    setColour (juce::ComboBox::outlineColourId, cBrass.withAlpha (0.5f));
    setColour (juce::ComboBox::arrowColourId, cBrass);
    setColour (juce::PopupMenu::backgroundColourId, cPanel2);
    setColour (juce::PopupMenu::textColourId, cCream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, cBrass.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TooltipWindow::backgroundColourId, cPanel2);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;

    // Skala
    const float sr = r * 0.98f;
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 10.0f;
        const auto p1 = c.getPointOnCircumference (sr, a), p2 = c.getPointOnCircumference (sr - (i % 5 == 0 ? 5.0f : 3.0f), a);
        g.setColour (cBrass.withAlpha (i % 5 == 0 ? 0.9f : 0.5f));
        g.drawLine ({ p1, p2 }, 1.2f);
    }
    // Wertebogen
    {
        juce::Path arc;
        const float from = bipolar ? (a0 + a1) * 0.5f : a0;
        arc.addCentredArc (c.x, c.y, sr - 8, sr - 8, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (cLamp.withAlpha (0.85f));
        g.strokePath (arc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // Knopf (Bakelit mit Messingring)
    const float kr = r * 0.66f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - kr + 2, c.y - kr + 3, kr * 2, kr * 2);
    g.setGradientFill (juce::ColourGradient (cKnob.brighter (0.5f), c.x - kr, c.y - kr, cKnob.darker (0.6f), c.x + kr, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (cBrass.withAlpha (0.8f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.4f);
    // Zeiger
    const auto p1 = c.getPointOnCircumference (kr * 0.25f, ang), p2 = c.getPointOnCircumference (kr * 0.92f, ang);
    g.setColour (cCream);
    g.drawLine ({ p1, p2 }, 2.6f);
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2);
    const bool on = b.getToggleState();
    g.setColour (on ? cLamp.withAlpha (0.25f) : cPanel2);
    g.fillRoundedRectangle (r, 4);
    g.setColour (on ? cLamp : cBrass.withAlpha (over ? 0.8f : 0.5f));
    g.drawRoundedRectangle (r, 4, 1.2f);
    auto lamp = r.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.3f);
    g.setColour (on ? cLamp : cDim.withAlpha (0.4f));
    g.fillEllipse (lamp);
    g.setColour (on ? juce::Colours::white : cText);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 4);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 4, 1);
    juce::Path tri;
    const float ax = (float) w - 14, ay = (float) h * 0.5f;
    tri.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (cBrass);
    g.fillPath (tri);
}

juce::Label* LookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (juce::FontOptions (11.0f));
    l->setColour (juce::Label::textColourId, cCream.withAlpha (0.85f));
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return l;
}

// ------------------------------------------------------------------ Knob
Knob::Knob (juce::AudioProcessorValueTreeState& st, const juce::String& id, const juce::String& text, bool isBig) : big (isBig)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    addAndMakeVisible (slider);
    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (big ? 12.5f : 11.0f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, cText);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, slider);
    if (auto* p = st.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

// --------------------------------------------------------- ModeSelector
ModeSelector::ModeSelector (juce::AudioProcessorValueTreeState& st)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (210.0f), juce::degreesToRadians (480.0f), true);
    slider.setMouseDragSensitivity (180);
    addAndMakeVisible (slider);
    label.setText ("MODE", juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, "mode", slider);
}

void ModeSelector::resized()
{
    auto r = getLocalBounds().withTrimmedBottom (12);
    label.setBounds (r.removeFromTop (16));
    const int s = juce::jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre ((int) (s * 0.62f), (int) (s * 0.62f)).translated (0, 2));
}

void ModeSelector::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().withTrimmedTop (16).withTrimmedBottom (12).toFloat();
    const auto c = r.getCentre().translated (0, 2);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 6;
    const int cur = (int) slider.getValue() + 1;
    const auto rp = slider.getRotaryParameters();
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    for (int m = 1; m <= be::kNumModes; ++m)
    {
        const float a = rp.startAngleRadians + (rp.endAngleRadians - rp.startAngleRadians) * (float) (m - 1) / (float) (be::kNumModes - 1);
        const auto p = c.getPointOnCircumference (rad - 4, a);
        const bool on = m == cur;
        const bool rev = be::kModes[m - 1].reverb;
        g.setColour (on ? cLamp : (rev ? cCream.withAlpha (0.75f) : cBrass));
        g.drawText (juce::String (m), juce::Rectangle<float> (20, 14).withCentre (p), juce::Justification::centred);
    }
    // Infozeile: aktive Köpfe
    const auto info = be::kModes[cur - 1];
    juce::String s;
    for (int h = 0; h < be::kNumHeads; ++h)
        if ((info.heads >> h) & 1) s << (s.isEmpty() ? "" : "+") << (h + 1);
    s = s.isEmpty() ? "nur Hall" : "Kopf " + s + (info.reverb ? " + Hall" : "");
    g.setColour (cCream.withAlpha (0.8f));
    g.setFont (juce::FontOptions (10.5f));
    g.drawText (s, getLocalBounds().removeFromBottom (14), juce::Justification::centred);
}

// ------------------------------------------------------------ TapeWindow
void TapeWindow::update (float ms, int m, float dt)
{
    delayMs = ms > 1 ? ms : delayMs;
    mode = m;
    // Bandgeschwindigkeit ~ 1/Verzögerung
    phase += dt * (175.0f / delayMs) * 0.35f;
    phase -= std::floor (phase);
    repaint();
}

void TapeWindow::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    // Fenster
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r, 8);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0d1516), r.getX(), r.getY(), juce::Colour (0xff1a2626), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r.reduced (3), 7);
    g.setColour (cBrass.withAlpha (0.6f));
    g.drawRoundedRectangle (r.reduced (1), 8, 1.5f);

    // Bandschleife als Stadion-Form
    auto loop = r.reduced (28, 30);
    juce::Path tapePath;
    tapePath.addRoundedRectangle (loop, loop.getHeight() * 0.5f);
    g.setColour (juce::Colour (0xff3b2a1c));
    g.strokePath (tapePath, juce::PathStrokeType (9.0f));
    g.setColour (juce::Colour (0xff6b4a2c));
    g.strokePath (tapePath, juce::PathStrokeType (6.0f));

    // laufende Markierungen auf dem Band
    const float len = tapePath.getLength();
    g.setColour (juce::Colour (0xffa57a48));
    for (int i = 0; i < 24; ++i)
    {
        const float d = std::fmod ((phase + (float) i / 24.0f) * len, len);
        const auto p = tapePath.getPointAlongPath (d);
        g.fillEllipse (p.x - 1.5f, p.y - 1.5f, 3, 3);
    }

    // Rollen
    const float rr = loop.getHeight() * 0.5f;
    for (auto cx : { loop.getX() + rr, loop.getRight() - rr })
    {
        g.setColour (juce::Colour (0xff2a2a2a));
        g.fillEllipse (cx - rr * 0.55f, loop.getCentreY() - rr * 0.55f, rr * 1.1f, rr * 1.1f);
        g.setColour (cBrass.withAlpha (0.7f));
        g.drawEllipse (cx - rr * 0.55f, loop.getCentreY() - rr * 0.55f, rr * 1.1f, rr * 1.1f, 1.2f);
        const float a = phase * juce::MathConstants<float>::twoPi * 3.0f;
        for (int k = 0; k < 3; ++k)
        {
            const float aa = a + (float) k * 2.094f;
            g.drawLine (cx, loop.getCentreY(), cx + std::cos (aa) * rr * 0.5f, loop.getCentreY() + std::sin (aa) * rr * 0.5f, 1.2f);
        }
    }

    // Köpfe am unteren Bandlauf: Löschkopf, Aufnahmekopf, Wiedergabe 1–3
    const auto info = be::kModes[juce::jlimit (1, be::kNumModes, mode) - 1];
    const float y = loop.getBottom();
    const float x0 = loop.getX() + rr * 1.3f, span = loop.getWidth() - rr * 2.6f;
    struct H { const char* name; float pos; int idx; };
    const H heads[] = { { "E", 0.0f, -2 }, { "R", 0.16f, -1 }, { "1", 0.38f, 0 }, { "2", 0.62f, 1 }, { "3", 0.86f, 2 } };
    for (auto& h : heads)
    {
        const float x = x0 + span * h.pos;
        const bool active = h.idx >= 0 ? ((info.heads >> h.idx) & 1) != 0 : h.idx == -1;
        auto box = juce::Rectangle<float> (22, 18).withCentre ({ x, y + 9 });
        g.setColour (juce::Colour (0xff8c8c88));
        g.fillRoundedRectangle (box, 3);
        g.setColour (juce::Colour (0xff3a3a38));
        g.drawRoundedRectangle (box, 3, 1);
        auto lamp = juce::Rectangle<float> (8, 8).withCentre ({ x, y + 25 });
        g.setColour (active ? (h.idx == -1 ? juce::Colour (0xffe04a3a) : cLamp) : juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (lamp);
        if (active)
        {
            g.setColour ((h.idx == -1 ? juce::Colour (0xffe04a3a) : cLamp).withAlpha (0.25f));
            g.fillEllipse (lamp.expanded (4));
        }
        g.setColour (juce::Colour (0xff1a1a1a));
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (h.name, box, juce::Justification::centred);
    }

    // Laufzeiten
    g.setColour (cCream.withAlpha (0.85f));
    g.setFont (juce::FontOptions (11.0f));
    juce::String t;
    for (int h = 0; h < be::kNumHeads; ++h)
        t << (h ? "   " : "") << (h + 1) << ": " << juce::roundToInt (delayMs * be::kHeadRatio[h]) << " ms";
    g.drawText (t, r.removeFromTop (22).reduced (12, 0), juce::Justification::centredLeft);
    g.setColour (info.reverb ? cLamp : cDim);
    g.drawText (info.reverb ? "HALL AN" : "HALL AUS", getLocalBounds().toFloat().removeFromTop (22).reduced (12, 0), juce::Justification::centredRight);
}

// --------------------------------------------------------------- VuMeter
void VuMeter::setLevel (float lin)
{
    const float db = juce::Decibels::gainToDecibels (lin, -40.0f);
    const float target = juce::jlimit (0.0f, 1.0f, (db + 30.0f) / 36.0f); // -30 .. +6 dB
    needle += (target - needle) * (target > needle ? 0.45f : 0.12f);
    peakHold = juce::jmax (peakHold * 0.97f, db > 0.0f ? 1.0f : 0.0f);
    repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r, 8);
    auto face = r.reduced (6);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff3e6c2), face.getCentreX(), face.getY(), juce::Colour (0xffd6c494), face.getCentreX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, 6);
    g.setColour (cBrass.withAlpha (0.7f));
    g.drawRoundedRectangle (r.reduced (1), 8, 1.5f);

    const juce::Point<float> pivot (face.getCentreX(), face.getBottom() + face.getHeight() * 0.25f);
    const float len = face.getHeight() * 1.0f;
    const float aMin = -0.85f, aMax = 0.85f;
    auto angFor = [&] (float db) { return aMin + (aMax - aMin) * juce::jlimit (0.0f, 1.0f, (db + 30.0f) / 36.0f); };
    // Skala
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    for (int db : { -30, -20, -10, -6, -3, 0, 3, 6 })
    {
        const float a = angFor ((float) db);
        const auto p1 = pivot + juce::Point<float> (std::sin (a), -std::cos (a)) * (len * 0.86f);
        const auto p2 = pivot + juce::Point<float> (std::sin (a), -std::cos (a)) * (len * 0.94f);
        g.setColour (db > 0 ? juce::Colour (0xffb8321f) : juce::Colour (0xff2b2318));
        g.drawLine ({ p1, p2 }, 1.4f);
        const auto pt = pivot + juce::Point<float> (std::sin (a), -std::cos (a)) * (len * 1.03f);
        g.drawText (juce::String (db), juce::Rectangle<float> (24, 12).withCentre (pt), juce::Justification::centred);
    }
    juce::Path redArc;
    redArc.addCentredArc (pivot.x, pivot.y, len * 0.9f, len * 0.9f, 0, angFor (0), angFor (6), true);
    g.setColour (juce::Colour (0xffb8321f));
    g.strokePath (redArc, juce::PathStrokeType (3.0f));

    g.setColour (juce::Colour (0xff2b2318));
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("INPUT VU", face.removeFromBottom (18), juce::Justification::centred);

    // Nadel
    g.saveState();
    g.reduceClipRegion (r.reduced (6).toNearestInt());
    const float a = aMin + (aMax - aMin) * needle;
    const auto tip = pivot + juce::Point<float> (std::sin (a), -std::cos (a)) * (len * 0.95f);
    g.setColour (juce::Colour (0xff1a1a1a));
    g.drawLine ({ pivot, tip }, 1.6f);
    g.restoreState();

    // Peak-Lampe
    auto lamp = juce::Rectangle<float> (9, 9).withPosition (r.getRight() - 20, r.getY() + 12);
    g.setColour (peakHold > 0.1f ? juce::Colour (0xffff3a24) : juce::Colour (0xff5a1a14));
    g.fillEllipse (lamp);
}
} // namespace beui

// ================================================================ Editor
BandechoEditor::BandechoEditor (BandechoProcessor& p) : AudioProcessorEditor (&p), proc (p), mode (p.apvts)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (tape);
    addAndMakeVisible (vu);
    addAndMakeVisible (mode);

    const std::pair<const char*, const char*> mains[] = {
        { "input", "INPUT" }, { "rate", "REPEAT RATE" }, { "intensity", "INTENSITY" },
        { "echo", "ECHO" }, { "reverb", "REVERB" }, { "bass", "BASS" }, { "treble", "TREBLE" } };
    for (auto& m : mains)
    {
        mainKnobs.push_back (std::make_unique<beui::Knob> (p.apvts, m.first, m.second, true));
        addAndMakeVisible (*mainKnobs.back());
    }
    const std::pair<const char*, const char*> smalls[] = {
        { "wow", "WOW/FLUTTER" }, { "age", "TAPE AGE" }, { "spread", "SPREAD" }, { "dry", "DRY" }, { "output", "OUTPUT" } };
    for (auto& m : smalls)
    {
        smallKnobs.push_back (std::make_unique<beui::Knob> (p.apvts, m.first, m.second, false));
        addAndMakeVisible (*smallKnobs.back());
    }

    mainKnobs[2]->slider.setTooltip (juce::String::fromUTF8 ("Rückkopplung. Ab etwa 80 % beginnt das Band selbst zu schwingen."));
    mainKnobs[1]->slider.setTooltip (juce::String::fromUTF8 ("Bandgeschwindigkeit. Beim Drehen gleitet die Tonhöhe der Echos – wie beim echten Motor."));

    addAndMakeVisible (sync);
    sync.setTooltip (juce::String::fromUTF8 ("Kopf 1 auf Notenwert des Song-Tempos setzen (Kopf 2 und 3 folgen im Verhältnis 1:2:3)."));
    syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "sync", sync);
    syncDiv.addItemList (BandechoProcessor::syncDivNames, 1);
    addAndMakeVisible (syncDiv);
    divAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "syncdiv", syncDiv);

    refreshPresetBox();
    presetBox.onChange = [this] {
        const int i = presetBox.getSelectedItemIndex();
        if (i >= 0 && i != proc.getCurrentProgram()) proc.setCurrentProgram (i);
        else if (i >= 0) proc.setCurrentProgram (i);
    };
    addAndMakeVisible (presetBox);

    setSize (880, 470);
    lastTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (30);
}

BandechoEditor::~BandechoEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BandechoEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
}

void BandechoEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.2, (now - lastTime) * 0.001);
    lastTime = now;
    tape.update (proc.delayMs.load(), proc.activeMode.load(), dt);
    vu.setLevel (proc.vu.load());
    mode.repaint();
    const bool s = sync.getToggleState();
    syncDiv.setEnabled (s);
    mainKnobs[1]->setAlpha (s ? 0.4f : 1.0f);
}

void BandechoEditor::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (cPanel.brighter (0.08f), 0, 0, cPanel2, 0, r.getBottom(), false));
    g.fillAll();
    // feine gebürstete Linien
    g.setColour (juce::Colours::white.withAlpha (0.018f));
    for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine (y, 0, r.getRight());

    // Kopfzeile
    auto head = r.removeFromTop (46);
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRect (head);
    g.setColour (cBrass);
    g.fillRect (head.removeFromBottom (2));
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("BANDECHO", juce::Rectangle<float> (22, 4, 200, 38), juce::Justification::centredLeft);
    g.setColour (cText.withAlpha (0.8f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (juce::String::fromUTF8 ("TAPE ECHO  ·  3 HEADS  ·  SPRING REVERB"), juce::Rectangle<float> (182, 4, 320, 38), juce::Justification::centredLeft);

    // Trennlinien der Reglerbereiche
    g.setColour (cBrass.withAlpha (0.35f));
    g.drawHorizontalLine (210, 16, (float) getWidth() - 16);
    g.drawHorizontalLine (360, 16, (float) getWidth() - 16);

    g.setColour (cDim);
    g.setFont (juce::FontOptions (10.0f));
    g.drawText ("Doppelklick = Grundwert", getLocalBounds().removeFromBottom (16).reduced (16, 0), juce::Justification::centredRight);
}

void BandechoEditor::resized()
{
    presetBox.setBounds (getWidth() - 236, 10, 220, 26);
    tape.setBounds (16, 56, 600, 144);
    vu.setBounds (632, 56, 232, 144);

    // Hauptreihe: INPUT | MODE | RATE | INTENSITY | ECHO | REVERB | BASS | TREBLE
    auto row = juce::Rectangle<int> (16, 216, getWidth() - 32, 140);
    const int modeW = 150;
    const int kw = (row.getWidth() - modeW) / 7;
    mainKnobs[0]->setBounds (row.removeFromLeft (kw).reduced (4, 0));
    mode.setBounds (row.removeFromLeft (modeW));
    for (size_t i = 1; i < mainKnobs.size(); ++i) mainKnobs[i]->setBounds (row.removeFromLeft (kw).reduced (4, 0));

    // untere Reihe
    auto low = juce::Rectangle<int> (16, 366, getWidth() - 32, 90);
    const int sw = 104;
    for (auto& k : smallKnobs) k->setBounds (low.removeFromLeft (sw).reduced (6, 0));
    low.removeFromLeft (30);
    auto syncArea = low.removeFromLeft (200).withSizeKeepingCentre (200, 64);
    sync.setBounds (syncArea.removeFromTop (28).removeFromLeft (90));
    syncArea.removeFromTop (8);
    syncDiv.setBounds (syncArea.removeFromLeft (90));
}
