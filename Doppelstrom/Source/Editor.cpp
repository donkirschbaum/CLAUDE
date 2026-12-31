#include "Editor.h"
using namespace juce;

namespace
{
constexpr int W = 980, H = 600;
const Colour paper { 0xffe7e1d3 }, ink { 0xff1d2b2e }, coral { 0xffd2502a }, teal { 0xff11737a }, bandA { 0xfff0cdb9 }, bandB { 0xffbcd9d5 }, slate { 0xff56636a };
}

StreamLook::StreamLook()
{
    setColour (Label::textColourId, ink);
    setColour (Slider::textBoxTextColourId, ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, coral.withAlpha (0.4f));
    setColour (CaretComponent::caretColourId, ink);
    setColour (TextEditor::textColourId, ink);
    setColour (TextEditor::backgroundColourId, paper);
    setColour (TextEditor::focusedOutlineColourId, ink);
    setColour (ComboBox::backgroundColourId, paper);
    setColour (ComboBox::textColourId, ink);
    setColour (ComboBox::outlineColourId, ink.withAlpha (0.55f));
    setColour (ComboBox::arrowColourId, ink);
    setColour (PopupMenu::backgroundColourId, paper);
    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, ink);
    setColour (PopupMenu::highlightedTextColourId, paper);
}

void StreamLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto b = Rectangle<int> (x, y, w, h).toFloat();
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f - 4.0f;
    const auto c = b.getCentre();
    const auto colour = s.findColour (Slider::rotarySliderFillColourId);
    const float angle = start + pos * (end - start);
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() == -s.getMinimum();
    const float origin = bipolar ? 0.5f * (start + end) : start;

    Path track; track.addCentredArc (c.x, c.y, r, r, 0, start, end, true);
    g.setColour (ink.withAlpha (0.22f)); g.strokePath (track, PathStrokeType (3.0f));
    Path value; value.addCentredArc (c.x, c.y, r, r, 0, jmin (origin, angle), jmax (origin, angle), true);
    g.setColour (colour); g.strokePath (value, PathStrokeType (5.0f));
    if (bipolar)
    {
        const auto a = c.getPointOnCircumference (r + 4, origin), z = c.getPointOnCircumference (r - 4, origin);
        g.setColour (ink); g.drawLine ({ a, z }, 1.5f);
    }
    const float k = r - 7.0f;
    g.setColour (ink); g.fillEllipse (c.x - k, c.y - k, 2 * k, 2 * k);
    g.setColour (paper); g.drawLine ({ c.getPointOnCircumference (k * 0.25f, angle), c.getPointOnCircumference (k - 2, angle) }, 3.0f);
}

void StreamLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? ink : (over ? ink.withAlpha (0.08f) : Colours::transparentBlack)); g.fillRect (r);
    g.setColour (ink); g.drawRect (r, 1.2f);
    g.setColour (on ? paper : ink); g.setFont (Font (FontOptions (14.0f)));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

Knob::Knob (AudioProcessorValueTreeState& st, const String& id, const String& caption, Colour colour)
    : slider (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow), attachment (st, id, slider)
{
    slider.setColour (Slider::rotarySliderFillColourId, colour);
    slider.setTitle (caption);
    slider.setDoubleClickReturnValue (true, st.getParameter (id)->convertFrom0to1 (st.getParameter (id)->getDefaultValue()));
    label.setText (caption, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (Font (FontOptions (13.5f, Font::bold)));
    label.setMinimumHorizontalScale (0.75f);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (slider); addAndMakeVisible (label);
}

void Knob::resized()
{
    auto b = getLocalBounds();
    label.setBounds (b.removeFromTop (18));
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, b.getWidth(), 18);
    slider.setBounds (b);
}

void Scope::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const int start = proc.scopePos.load(), n = DoppelstromProcessor::scopeSize;
    for (size_t c = 0; c < 2; ++c)
    {
        Path p;
        const float mid = b.getY() + b.getHeight() * (c == 0 ? 0.36f : 0.64f);
        for (int i = 0; i < n; ++i)
        {
            const float v = jlimit (-1.0f, 1.0f, proc.scope[c][(size_t) ((start + i) % n)].load());
            const Point<float> q (b.getX() + b.getWidth() * (float) i / (float) (n - 1), mid - v * b.getHeight() * 0.33f);
            i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
        g.setColour (c == 0 ? coral : teal); g.strokePath (p, PathStrokeType (1.8f));
    }
}

DoppelstromEditor::DoppelstromEditor (DoppelstromProcessor& p) : AudioProcessorEditor (p), proc (p), scope (p)
{
    setLookAndFeel (&look);
    canvas.owner = this; addAndMakeVisible (canvas); canvas.setSize (W, H);

    // Outer columns: input/modulation on the left, output on the right.
    add ("gain", "Drive", slate, 24, 100, 92); add ("lfo", "Env < LFO", slate, 24, 262, 92); add ("rate", "LFO Rate", slate, 24, 424, 92);
    add ("mix", "Mix", slate, 864, 182, 92);   add ("out", "Output", slate, 864, 342, 92);

    const int xs[] { 158, 276, 394, 512, 630, 736 };
    const char* cap[] { "Cutoff", "Howl < Res", "Mod Depth", "Delay In", "Delay Fb" };
    const char* idA[] { "cutA", "resA", "envA", "dinA", "dfbA" }; const char* idB[] { "cutB", "resB", "envB", "dinB", "dfbB" };
    for (int i = 0; i < 5; ++i) { add (idA[i], cap[i], coral, xs[i], 92, 96); add (idB[i], cap[i], teal, xs[i], 454, 96); }
    para1 = &add ("p1", "Para 1", coral, xs[5], 92, 96); para2 = &add ("p2", "Para 2", teal, xs[5], 454, 96);

    // Exchange between the two streams.
    add ("crossAB", "Cross A > B", coral, 158, 262, 82); add ("crossBA", "Cross B > A", teal, 250, 262, 82);
    add ("fmAB", "FM A > B", coral, 342, 262, 82);       add ("fmBA", "FM B > A", teal, 434, 262, 82);

    canvas.addAndMakeVisible (scope); scope.setBounds (546, 252, 286, 72);
    program.addItemList (proc.state.getParameter ("prog")->getAllValueStrings(), 1);
    program.setTitle ("Delay Program"); canvas.addAndMakeVisible (program); program.setBounds (546, 332, 286, 30);
    programLink = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.state, "prog", program);

    preset.addItemList (DoppelstromProcessor::presetNames(), 1);
    preset.setTextWhenNothingSelected ("Presets"); preset.setTitle ("Presets");
    preset.onChange = [this] { proc.applyPreset (preset.getSelectedItemIndex()); };
    canvas.addAndMakeVisible (preset); preset.setBounds (546, 22, 200, 30);
    for (auto* b : { &safe, &bypass }) { b->setClickingTogglesState (true); canvas.addAndMakeVisible (*b); }
    safe.setBounds (762, 22, 92, 30); bypass.setBounds (864, 22, 92, 30);
    safeLink = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.state, "safe", safe);
    bypassLink = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.state, "bypass", bypass);

    timerCallback(); startTimerHz (10);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setResizeLimits (W * 7 / 10, H * 7 / 10, W * 2, H * 2);
    setSize (W, H);
}

DoppelstromEditor::~DoppelstromEditor() { setLookAndFeel (nullptr); }

Knob& DoppelstromEditor::add (const char* id, const char* caption, Colour colour, int x, int y, int size)
{
    knobs.push_back (std::make_unique<Knob> (proc.state, id, caption, colour));
    canvas.addAndMakeVisible (*knobs.back());
    knobs.back()->setBounds (x, y, size, size + 26);
    return *knobs.back();
}

void DoppelstromEditor::timerCallback()
{
    const int now = roundToInt (proc.state.getRawParameterValue ("prog")->load());
    if (now == shownProgram) return;
    shownProgram = now;
    static const char* names[8][2] { { "Chorus Rate", "Reverb Mix" }, { "Flange Rate", "Reverb Mix" }, { "Pipe A", "Pipe B" }, { "Pipe A", "Pipe B" },
                                     { "Time A", "Time B" }, { "Long Time", "Short Time" }, { "Low Cut", "Decay" }, { "Low Cut", "Decay" } };
    para1->label.setText (names[now][0], dontSendNotification); para2->label.setText (names[now][1], dontSendNotification);
}

void DoppelstromEditor::paint (Graphics& g) { g.fillAll (paper); }
void DoppelstromEditor::resized() { canvas.setTransform (AffineTransform::scale ((float) getWidth() / (float) W)); }

void DoppelstromEditor::paintCanvas (Graphics& g)
{
    // Two currents that lean toward each other where they exchange signal.
    auto current = [&g] (float y1, float y2, float lean, Colour c)
    {
        Path p; const float inner = lean > 0 ? y2 : y1;
        if (lean > 0) { p.startNewSubPath (140, y1); p.lineTo (848, y1); p.lineTo (848, inner); }
        else          { p.startNewSubPath (140, y2); p.lineTo (848, y2); p.lineTo (848, inner); }
        p.cubicTo (690, inner, 640, inner + lean, 494, inner + lean);
        p.cubicTo (348, inner + lean, 298, inner, 140, inner);
        p.closeSubPath(); g.setColour (c); g.fillPath (p);
    };
    current (76, 226, 22, bandA); current (440, 588, -22, bandB);
    g.setColour (ink); g.setFont (Font (FontOptions (30.0f, Font::bold)));
    g.drawText ("Doppelstrom", 24, 16, 300, 42, Justification::centredLeft);
    g.setFont (Font (FontOptions (15.0f, Font::bold)));
    g.setColour (coral.darker (0.35f)); g.drawText ("A", 146, 80, 20, 18, Justification::centredLeft);
    g.setColour (teal.darker (0.35f));  g.drawText ("B", 146, 444, 20, 18, Justification::centredLeft);
}
