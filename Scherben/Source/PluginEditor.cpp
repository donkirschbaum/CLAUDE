#include "PluginEditor.h"
using namespace scherben;

Look::Look()
{
    setColour (juce::Slider::textBoxTextColourId, ui::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, ui::dim);
    setColour (juce::ComboBox::backgroundColourId, ui::bg);
    setColour (juce::ComboBox::outlineColourId, ui::line);
    setColour (juce::ComboBox::textColourId, ui::text);
    setColour (juce::PopupMenu::backgroundColourId, ui::panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::line);
    setColour (juce::TextButton::buttonColourId, ui::bg);
    setColour (juce::TextButton::buttonOnColourId, ui::amber);
    setColour (juce::TextButton::textColourOnId, ui::bg);
    setColour (juce::TextButton::textColourOffId, ui::text);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto r = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f, cx = r.getCentreX(), cy = r.getCentreY();
    const float angle = a0 + pos * (a1 - a0);
    const float from = s.getMinimum() < 0 ? a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0) : a0;
    juce::Path back, val;
    back.addCentredArc (cx, cy, rad - 2, rad - 2, 0, a0, a1, true);
    val.addCentredArc (cx, cy, rad - 2, rad - 2, 0, juce::jmin (from, angle), juce::jmax (from, angle), true);
    g.setColour (ui::line); g.strokePath (back, juce::PathStrokeType (3.5f));
    g.setColour (ui::mint); g.strokePath (val, juce::PathStrokeType (3.5f));
    g.setColour (ui::text);
    g.drawLine (cx, cy, cx + std::sin (angle) * (rad - 6), cy - std::cos (angle) * (rad - 6), 2.0f);
}

Control::Control (ScherbenProcessor& p, int id, const juce::String& caption)
{
    const auto& d = params()[(size_t) id];
    label.setText (caption, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.0f));
    addAndMakeVisible (label);
    if (d.choices != nullptr)
    {
        box = std::make_unique<juce::ComboBox>();
        box->addItemList (juce::StringArray::fromTokens (d.choices, "|", ""), 1);
        addAndMakeVisible (*box);
        ba = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, d.id, *box);
    }
    else
    {
        slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
        slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 14);
        addAndMakeVisible (*slider);
        sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, d.id, *slider);
        slider->setDoubleClickReturnValue (true, d.def);
    }
}

void Control::resized()
{
    auto r = getLocalBounds();
    if (label.getText().isNotEmpty()) label.setBounds (r.removeFromTop (16));
    if (slider != nullptr) slider->setBounds (r);
    else box->setBounds (r.removeFromTop (24).reduced (2, 0));
}

void PitchPad::paint (juce::Graphics& g)
{
    const auto a = area();
    const juce::Point<float> va (a.getX(), a.getBottom()), vb (a.getRight(), a.getBottom()), vc (a.getCentreX(), a.getY());
    juce::Path tri; tri.addTriangle (va, vb, vc);
    g.setColour (ui::bg); g.fillPath (tri);
    g.setColour (ui::line); g.strokePath (tri, juce::PathStrokeType (1.5f));

    const float x = proc.apvts.getRawParameterValue ("padx")->load(), y = proc.apvts.getRawParameterValue ("pady")->load();
    const juce::Point<float> h (a.getX() + x * a.getWidth(), a.getBottom() - y * a.getHeight());
    const auto w = padWeights (x, y);
    const juce::Point<float> v[3] = { va, vb, vc };
    const char* ids[3] = { "pa", "pb", "pc" };
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    for (int i = 0; i < 3; ++i)
    {
        g.setColour (ui::mint.withAlpha (0.15f + 0.85f * w[(size_t) i]));
        g.drawLine ({ h, v[i] }, 1.0f + 3.0f * w[(size_t) i]);
        const float semis = proc.apvts.getRawParameterValue (ids[i])->load();
        const auto t = juce::String (juce::CharPointer_UTF8 (i == 0 ? "A " : i == 1 ? "B " : "C "))
                       + (semis > 0 ? "+" : "") + juce::String (juce::roundToInt (semis));
        const float tx = v[i].x - 25, ty = i == 2 ? v[i].y - 17 : v[i].y + 2;
        g.setColour (ui::text);
        g.drawText (t, juce::Rectangle<float> (tx, ty, 50, 15), juce::Justification::centred);
    }
    g.setColour (ui::amber); g.fillEllipse (juce::Rectangle<float> (14, 14).withCentre (h));
}

void PitchPad::mouseDown (const juce::MouseEvent& e)
{
    proc.apvts.getParameter ("padx")->beginChangeGesture();
    proc.apvts.getParameter ("pady")->beginChangeGesture();
    mouseDrag (e);
}

void PitchPad::mouseDrag (const juce::MouseEvent& e)
{
    const auto a = area();
    const float y = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
    const float x = juce::jlimit (y * 0.5f, 1.0f - y * 0.5f, (e.position.x - a.getX()) / a.getWidth());
    proc.setValue (padx, x);
    proc.setValue (pady, y);
}

void PitchPad::mouseUp (const juce::MouseEvent&)
{
    proc.apvts.getParameter ("padx")->endChangeGesture();
    proc.apvts.getParameter ("pady")->endChangeGesture();
}

void GrainView::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (ui::panel); g.fillRoundedRectangle (r, 8);
    g.setColour (ui::line);
    for (int s = 1; s < 8; ++s) g.drawVerticalLine ((int) (r.getWidth() * (float) s / 8), 6, r.getHeight() - 6);
    for (int i = 0; i < kGrains; ++i)
    {
        const float a = proc.engine.vizAmp[(size_t) i].load (std::memory_order_relaxed);
        if (a <= 0.01f) continue;
        // Quadratwurzel spreizt die juengsten Sekunden
        const float x = r.getRight() - 14 - std::sqrt (proc.engine.vizPos[(size_t) i].load (std::memory_order_relaxed)) * (r.getWidth() - 28);
        const float y = 12 + (float) ((i * 37) % kGrains) / kGrains * (r.getHeight() - 24);
        const float s = 4 + 9 * a;
        juce::Path shard; // "Scherbe"
        shard.addTriangle (x - s * 0.6f, y + s * 0.4f, x + s * 0.7f, y + s * 0.1f, x - s * 0.1f, y - s * 0.7f);
        g.setColour ((i % 3 == 0 ? ui::amber : ui::mint).withAlpha (0.25f + 0.75f * a));
        g.fillPath (shard);
    }
    g.setColour (ui::dim); g.setFont (juce::FontOptions (11.0f));
    g.drawText (juce::String::fromUTF8 ("Puffer: 8 s zur\xc3\xbc" "ck"), r.reduced (8, 3), juce::Justification::topLeft);
    g.drawText ("jetzt", r.reduced (8, 3), juce::Justification::topRight);
}

Control* Content::add (int id, const juce::String& caption, int x, int y, int w, int h)
{
    auto* c = controls.add (new Control (proc, id, caption));
    addAndMakeVisible (c);
    c->setBounds (x, y, w, h);
    return c;
}

Content::Content (ScherbenProcessor& p) : proc (p), view (p), pad (p)
{
    addAndMakeVisible (presetBox);
    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    presetBox.setBounds (300, 12, 280, 28);
    addAndMakeVisible (diceButton);
    diceButton.onClick = [this] { proc.randomise(); };
    diceButton.setBounds (592, 12, 90, 28);
    addAndMakeVisible (freezeButton);
    freezeButton.setClickingTogglesState (true);
    freezeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "freeze", freezeButton);
    freezeButton.setBounds (692, 12, 110, 28);

    addAndMakeVisible (view); view.setBounds (10, 52, 1100, 92);

    // KORN
    const int kw = 90, kh = 82;
    auto knob = [&] (int id, const juce::String& t, int col, int row) { add (id, t, 20 + col * kw, 178 + row * kh, kw, kh); };
    knob (size, juce::String::fromUTF8 ("Gr\xc3\xb6\xc3\x9f""e ms"), 0, 0); knob (rate, "Rate Hz", 1, 0); knob (offset, "Offset s", 2, 0); knob (spray, "Spray", 3, 0); knob (jitter, "Jitter", 4, 0);
    knob (stereo, "Stereo", 0, 2); knob (reverse, "Reverse", 1, 2); knob (shape, "Form", 2, 2); knob (tilt, "Neigung", 3, 2); knob (feedback, "Feedback", 4, 2);
    add (sizesync, juce::String::fromUTF8 ("Gr\xc3\xb6\xc3\x9f""e"), 20, 266, 90, 38); add (sizediv, "Teiler", 20, 303, 90, 38);
    add (ratesync, "Rate", 110, 266, 90, 38);   add (ratediv, "Teiler", 110, 303, 90, 38);

    // TONFELD
    addAndMakeVisible (pad); pad.setBounds (490, 174, 250, 180);
    add (pa, "Ton A", 490, 356, 62, 72); add (pb, "Ton B", 552, 356, 62, 72); add (pc, "Ton C", 614, 356, 62, 72);
    add (quant, "Stimmung", 674, 356, 78, 40); add (chord, "Akkord", 674, 394, 78, 40);

    // RAUM + AUSGANG
    const int rx = 768, rw = 67;
    add (dsend, "Delay", rx, 178, rw, 82); add (dtime, "Zeit s", rx + rw, 178, rw, 82);
    add (dfb, "FB", rx + 2 * rw, 178, rw, 82); add (dtone, "Ton", rx + 3 * rw, 178, rw, 82);
    add (dsync, "Delay-Zeit", rx + rw, 262, 90, 40); add (ddiv, "Teiler", rx + rw + 100, 262, 80, 40);
    add (rsend, "Hall", rx, 318, rw, 82); add (rsize, "Raum", rx + rw, 318, rw, 82);
    add (rdamp, juce::String::fromUTF8 ("D\xc3\xa4mpfung"), rx + 2 * rw, 318, rw, 82); add (rpre, "Vorlauf", rx + 3 * rw, 318, rw, 82);

    // FX
    for (int s = 0; s < 2; ++s)
    {
        const int x = 20 + s * 450, base = s == 0 ? fx1type : fx2type;
        add (base, s == 0 ? "FX 1" : "FX 2", x, 470, 100, 40);
        for (int k = 0; k < 3; ++k) fxKnobs[s][k] = add (base + 1 + k, "", x + 108 + k * 78, 462, 78, 82);
        add (base + 4, "Mix", x + 108 + 3 * 78, 462, 78, 82);
    }
    add (routing, "Routing", 920, 456, 90, 40); add (chain, "FX-Anteil", 1014, 462, 88, 82);

    // LFOs
    for (int l = 0; l < 4; ++l)
    {
        const int x = 16 + l * 277, base = l1shape + l * (l2shape - l1shape);
        add (base,     "Form",   x,       580, 90, 40);
        add (base + 2, "Sync",   x,       620, 90, 40);
        add (base + 3, "Teiler", x,       660, 90, 40);
        add (base + 1, "Tempo Hz", x + 92, 580, 70, 82);
        add (base + 4, "Ziel A", x + 166, 580, 96, 40);
        add (base + 5, "Tiefe A", x + 179, 620, 70, 66);
        add (base + 6, "Ziel B", x + 166, 690, 96, 40);
        add (base + 7, "Tiefe B", x + 92, 668, 70, 76);
    }

    // Mix und Ausgang oben rechts
    add (mix, "", 944, 1, 70, 50);
    add (gain, "", 1036, 1, 70, 50);
    startTimerHz (30);
}

void Content::timerCallback()
{
    static const char* names[9][3] = {
        { "-", "-", "-" }, { "Cutoff", "Reso", "LP/BP/HP" }, { "Drive", "Ton", "Bias" }, { "Zeit", "Feedback", "Ton" },
        { "Freq 1", "Freq 2", "Gain" }, { "Rate", "Tiefe", "Feedback" }, { "Rate", "Tiefe", "Feedback" },
        { "Bits", "Downsample", "Ton" }, { "Raum", "D\xc3\xa4mpfung", "Breite" } };
    for (int s = 0; s < 2; ++s)
    {
        const int t = (int) proc.apvts.getRawParameterValue (s == 0 ? "fx1type" : "fx2type")->load();
        if (t == shownType[s]) continue;
        shownType[s] = t;
        for (int k = 0; k < 3; ++k) fxKnobs[s][k]->setCaption (juce::String::fromUTF8 (names[t][k]));
    }
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    view.repaint();
    pad.repaint();
}

void Content::paint (juce::Graphics& g)
{
    g.fillAll (ui::bg);
    g.setColour (ui::mint); g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("SCHERBEN", 14, 10, 180, 32, juce::Justification::centredLeft);
    g.setColour (ui::dim); g.setFont (juce::FontOptions (11.0f));
    g.drawText ("GRANULAR-EFFEKT", 170, 20, 120, 16, juce::Justification::centredLeft);
    g.drawText ("MIX", 900, 18, 40, 16, juce::Justification::centredRight);
    g.drawText ("dB", 1016, 34, 20, 14, juce::Justification::centredLeft);

    auto box = [&] (int x, int y, int w, int h, const char* title)
    {
        g.setColour (ui::panel); g.fillRoundedRectangle ((float) x, (float) y, (float) w, (float) h, 8);
        g.setColour (ui::text); g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (title, x + 10, y + 5, w - 20, 16, juce::Justification::centredLeft);
    };
    box (10, 152, 470, 286, "KORN");
    box (486, 152, 268, 286, "TONFELD");
    box (760, 152, 350, 286, "DELAY + HALL");
    box (10, 446, 1100, 108, "EFFEKTKETTE");
    for (int l = 0; l < 4; ++l)
    {
        const juce::String t = "LFO " + juce::String (l + 1);
        box (10 + l * 277, 562, 269, 188, t.toRawUTF8());
    }
}

ScherbenEditor::ScherbenEditor (ScherbenProcessor& p) : AudioProcessorEditor (p), content (p)
{
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.setBounds (0, 0, W, H);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setResizeLimits (W * 2 / 3, H * 2 / 3, W * 3 / 2, H * 3 / 2);
    setSize (W, H);
}

void ScherbenEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / W));
}
