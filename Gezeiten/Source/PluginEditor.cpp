#include "PluginEditor.h"
#include "BinaryData.h"
#include <complex>
using namespace gz;
namespace gzui
{
using Rect = juce::Rectangle<float>;
juce::Font font (float h, bool bold)
{
    static auto r = juce::Typeface::createSystemTypefaceFor (BinaryData::Familjen500_ttf, BinaryData::Familjen500_ttfSize);
    static auto b = juce::Typeface::createSystemTypefaceFor (BinaryData::Familjen700_ttf, BinaryData::Familjen700_ttfSize);
    return juce::Font (juce::FontOptions (bold ? b : r)).withHeight (h);
}
static juce::RangedAudioParameter& par (GezeitenProcessor& p, int id) { return *p.apvts.getParameter (juce::String (params()[(size_t) id].id)); }

//==============================================================================
Look::Look()
{
    setColour (juce::ComboBox::textColourId, col::ink); setColour (juce::Label::textColourId, col::ink);
    setColour (juce::PopupMenu::backgroundColourId, col::sheet); setColour (juce::PopupMenu::textColourId, col::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::ink); setColour (juce::PopupMenu::highlightedTextColourId, col::sheet); setColour (juce::PopupMenu::headerTextColourId, col::soft);
    setColour (juce::TooltipWindow::backgroundColourId, col::ink); setColour (juce::TooltipWindow::textColourId, col::sheet);
    setColour (juce::AlertWindow::backgroundColourId, col::sheet); setColour (juce::AlertWindow::textColourId, col::ink); setColour (juce::AlertWindow::outlineColourId, col::line);
    setColour (juce::TextEditor::backgroundColourId, juce::Colours::white); setColour (juce::TextEditor::textColourId, col::ink); setColour (juce::TextEditor::outlineColourId, col::soft); setColour (juce::TextEditor::focusedOutlineColourId, col::ink);
    setColour (juce::TextEditor::highlightColourId, col::land); setColour (juce::TextEditor::highlightedTextColourId, col::ink); setColour (juce::CaretComponent::caretColourId, col::ink);
}
void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float s, float e, juce::Slider& sl)
{
    const auto c = sl.findColour (juce::Slider::rotarySliderFillColourId);
    const float r = (float) juce::jmin (w, h) * 0.5f - 3, cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f, at = s + pos * (e - s), th = juce::jmax (2.5f, r * 0.13f);
    const bool bi = sl.getMinimum() < 0 && sl.getMaximum() == -sl.getMinimum();
    const float from = bi ? (s + e) * 0.5f : s;
    juce::Path track, val; const juce::PathStrokeType st (th, juce::PathStrokeType::curved, juce::PathStrokeType::butt);
    track.addCentredArc (cx, cy, r, r, 0, s, e, true); g.setColour (col::line); g.strokePath (track, st);
    val.addCentredArc (cx, cy, r, r, 0, juce::jmin (from, at), juce::jmax (from, at), true); g.setColour (c); g.strokePath (val, st);
    const float in = r - th * 1.3f; g.setColour (sl.isMouseOverOrDragging() ? juce::Colours::white : col::paper.brighter (0.25f)); g.fillEllipse (cx - in, cy - in, in * 2, in * 2);
    juce::Path n; n.addRoundedRectangle (-1.4f, -in * 0.95f, 2.8f, in * 0.6f, 1.4f); g.setColour (col::ink); g.fillPath (n, juce::AffineTransform::rotation (at).translated (cx, cy));
}
void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    Rect r ((float) x, (float) y, (float) w, (float) h); g.setColour (col::line); g.fillRect (r.withSizeKeepingCentre (r.getWidth(), 3)); g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId)); g.fillRect (r.withSizeKeepingCentre (r.getWidth(), 3).withRight (pos));
}
void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c)
{
    g.setColour (c.isMouseOver (true) ? juce::Colours::white : col::sheet); g.fillRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 3);
    g.setColour (col::soft.withAlpha (0.6f)); g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 3, 1);
    juce::Path t; const float cx = (float) w - 10, cy = (float) h * 0.5f; t.addTriangle (cx - 3.5f, cy - 2, cx + 3.5f, cy - 2, cx, cy + 3); g.setColour (col::ink); g.fillPath (t);
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f); const bool on = b.getToggleState();
    const auto c = b.findColour (juce::TextButton::buttonOnColourId);
    g.setColour (on || down ? c : over ? juce::Colours::white : col::sheet); g.fillRoundedRectangle (r, 3); if (! on) { g.setColour (col::soft.withAlpha (0.6f)); g.drawRoundedRectangle (r, 3, 1); }
}
void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    g.setFont (font (b.getComponentID() == "name" ? 17.0f : 13.0f, true)); g.setColour ((b.getToggleState() || down ? juce::Colours::white : col::ink).withAlpha (b.isEnabled() ? 1.0f : 0.35f));
    g.drawText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred);
}

//==============================================================================
Knob::Knob (GezeitenProcessor& p, int id, const juce::String& l, juce::Colour c) : label (l)
{
    auto& pr = par (p, id);
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag); slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); slider.setMouseDragSensitivity (200);
    slider.setColour (juce::Slider::rotarySliderFillColourId, c); slider.setVelocityModeParameters (1, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
    slider.setTitle (pr.getName (64));
    att = std::make_unique<juce::SliderParameterAttachment> (pr, slider);
    slider.setDoubleClickReturnValue (true, pr.convertFrom0to1 (pr.getDefaultValue()));
    text = [&pr] { return pr.getCurrentValueAsText(); };
    slider.onDragStart = [this] { lastProp = (float) slider.valueToProportionOfLength (slider.getValue()); };
    slider.onValueChange = [this]
    {
        const float v = (float) slider.valueToProportionOfLength (slider.getValue());
        if (onDelta && slider.isMouseButtonDown()) onDelta (v - lastProp);
        lastProp = v; repaint();
    };
    addAndMakeVisible (slider);
}
Knob::Knob (juce::RangedAudioParameter& pr, const juce::String& l, juce::Colour c) : label (l), showAlways (true)
{
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag); slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); slider.setMouseDragSensitivity (200);
    slider.setColour (juce::Slider::rotarySliderFillColourId, c); slider.setRange (1, pr.getNumSteps() - 1, 1); slider.setTitle (pr.getName (64)); slider.setDoubleClickReturnValue (true, 3);
    choiceAtt = std::make_unique<juce::ParameterAttachment> (pr, [this] (float v) { if (v >= 1) slider.setValue (v, juce::dontSendNotification); repaint(); });
    text = [&pr] { return pr.getCurrentValueAsText(); };
    slider.onDragStart = [this] { choiceAtt->beginGesture(); }; slider.onDragEnd = [this] { choiceAtt->endGesture(); };
    slider.onValueChange = [this] { const float v = (float) slider.getValue(); if (slider.isMouseButtonDown()) choiceAtt->setValueAsPartOfGesture (v); else choiceAtt->setValueAsCompleteGesture (v); if (onDelta) onDelta (v); repaint(); };
    choiceAtt->sendInitialUpdate(); addAndMakeVisible (slider);
}
void Knob::resized() { slider.setBounds (getLocalBounds().withTrimmedBottom (15)); }
void Knob::paint (juce::Graphics& g)
{
    const bool on = slider.isMouseOverOrDragging(); g.setFont (font (12.5f, on)); g.setColour (on ? col::ink : col::soft);
    g.drawFittedText (on || showAlways ? text() : label, getLocalBounds().removeFromBottom (15).expanded (3, 0), juce::Justification::centred, 1, 0.75f);
}
Combo::Combo (GezeitenProcessor& p, int id)
{
    auto& pr = par (p, id); addItemList (dynamic_cast<juce::AudioParameterChoice&> (pr).choices, 1); att = std::make_unique<juce::ComboBoxParameterAttachment> (pr, *this); setTitle (pr.getName (64)); setTooltip (pr.getName (64));
}
Segments::Segments (GezeitenProcessor& p, int id, juce::Colour cc, std::function<void (juce::Graphics&, int, Rect, juce::Colour)> d)
    : draw (std::move (d)), param (par (p, id)), count (param.getNumSteps()), c (cc), att (param, [this] (float v) { value = (int) v; repaint(); })
{ att.sendInitialUpdate(); setTitle (param.getName (64)); }
void Segments::paint (juce::Graphics& g)
{
    const float w = ((float) getWidth() + 4) / (float) count;
    for (int i = 0; i < count; ++i)
    {
        const Rect r ((float) i * w, 0, w - 4, (float) getHeight()); const bool on = i == value;
        g.setColour (on ? c : col::sheet); g.fillRoundedRectangle (r.reduced (0.5f), 3); if (! on) { g.setColour (col::soft.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1); }
        draw (g, i, r, on ? juce::Colours::white : col::ink);
    }
}
void Segments::mouseDown (const juce::MouseEvent& e) { const int i = juce::jlimit (0, count - 1, e.x * count / juce::jmax (1, getWidth())); att.setValueAsCompleteGesture ((float) i); if (onPick) onPick (i); }

WaveView::WaveView (GezeitenProcessor& p, int f, juce::Colour cc) : param (par (p, fp (f, fLfoWave))), c (cc), att (param, [this] (float v) { value = (int) v; repaint(); })
{ att.sendInitialUpdate(); setTooltip (U ("LFO shape: click for the list, scroll to browse")); setTitle (param.getName (64)); }
void WaveView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (isMouseOver() ? juce::Colours::white : col::sheet); g.fillRoundedRectangle (r, 3); g.setColour (col::soft.withAlpha (0.6f)); g.drawRoundedRectangle (r, 3, 1);
    r = r.reduced (6, 7); juce::Path w; for (int i = 0; i <= 120; ++i) { const float t = (float) i / 120 * 1.999f, y = lfoWave (value, t - std::floor (t), (uint32_t) t + 3); const juce::Point<float> q (r.getX() + r.getWidth() * (float) i / 120, r.getCentreY() - y * r.getHeight() * 0.48f); i ? w.lineTo (q) : w.startNewSubPath (q); }
    g.setColour (c); g.strokePath (w, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved));
}
void WaveView::mouseDown (const juce::MouseEvent&)
{
    juce::PopupMenu m; const auto names = dynamic_cast<juce::AudioParameterChoice&> (param).choices; const char* grp[4] = { "Pure", "Stepped", "Skewed", "Folded" };
    for (int v = 0; v < 4; ++v) { juce::PopupMenu s; for (int i = 0; i < 16; ++i) s.addItem (1 + v * 16 + i, names[v * 16 + i], true, value == v * 16 + i); m.addSubMenu (grp[v], s, true, nullptr, value / 16 == v); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe = juce::Component::SafePointer<WaveView> (this)] (int i) { if (safe && i > 0) safe->att.setValueAsCompleteGesture ((float) (i - 1)); });
}
void WaveView::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& d) { wheel += d.deltaY * 6; if (std::abs (wheel) >= 1) { att.setValueAsCompleteGesture ((float) ((value + (wheel > 0 ? 63 : 1)) % 64)); wheel = 0; } }

Dice::Dice (std::function<void()> f, const juce::String& tip) : juce::Button (tip) { onClick = std::move (f); setTooltip (tip); }
void Dice::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (2); g.setColour (down ? col::land : over ? col::ink : col::soft); g.drawRoundedRectangle (r, 3, 1.4f);
    for (auto q : { juce::Point<float> (0.28f, 0.28f), { 0.72f, 0.28f }, { 0.5f, 0.5f }, { 0.28f, 0.72f }, { 0.72f, 0.72f } }) g.fillEllipse (r.getX() + q.x * r.getWidth() - 1.5f, r.getY() + q.y * r.getHeight() - 1.5f, 3, 3);
}

//==============================================================================
static float magnitude (int mode, float f, float cut, float q, float res)
{
    using C = std::complex<double>; const C s (0, f / cut); const double k = Engine::damping (q), r = Engine::resGain (res); const C den = s * s + k * s + 1.0;
    if (mode == mNotch) { const C n = (s * s + 1.0) / den, bp = k * s / den; return (float) std::abs (n * n / (1.0 - std::min (r, 0.97) * bp)); }
    const C h = mode == mLP ? 1.0 / den : mode == mBP ? k * s / den : s * s / den, hh = h * h; const double g = std::min (r, 0.97) * (mode == mBP ? -1 : k * k);
    return (float) std::abs (hh / (1.0 + g * hh));
}
void Curves::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(); g.setColour (col::deep); g.fillRect (getLocalBounds());
    g.setFont (font (12)); const float fr[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    for (float f : fr) { const float x = xOf (f); g.setColour (juce::Colours::white.withAlpha (0.09f)); g.fillRect (x, 0.0f, 1.0f, h); g.setColour (juce::Colours::white.withAlpha (0.5f)); g.drawText (f >= 1000 ? juce::String (f / 1000, 0) + "k" : juce::String (f, 0), Rect (x + 4, h - 18, 36, 14), juce::Justification::left); }
    auto yDb = [h] (float m) { const float d = 20 * std::log10 (m + 1e-6f); return h * (0.42f - d / 72.0f); };
    for (int d : { 24, 0, -24 }) { const float y = h * (0.42f - (float) d / 72.0f); g.setColour (juce::Colours::white.withAlpha (d == 0 ? 0.2f : 0.09f)); g.fillRect (0.0f, y, w, 1.0f); }
    for (int f = 1; f >= 0; --f)
    {
        const auto c = (f ? col::b.brighter (0.75f) : col::a.brighter (0.25f)); const int mode = (int) p.value (fp (f, fMode)); juce::Path live, fill;
        for (int i = 0; i <= (int) w; i += 2) { const float hz = 20 * std::pow (1000.0f, (float) i / w), y = juce::jlimit (-4.0f, h + 4, yDb (magnitude (mode, hz, p.engine.liveCut[f], p.engine.liveQ[f], p.engine.liveRes[f]))); i ? live.lineTo ((float) i, y) : live.startNewSubPath ((float) i, y); }
        fill = live; fill.lineTo (w, h + 4); fill.lineTo (0, h + 4); fill.closeSubPath(); g.setColour (c.withAlpha (0.16f)); g.fillPath (fill); g.setColour (c); g.strokePath (live, juce::PathStrokeType (2.2f));
    }
    for (int f = 0; f < 2; ++f)
    {
        const auto c = (f ? col::b.brighter (0.75f) : col::a.brighter (0.25f)); const float x = juce::jlimit (11.0f, w - 11, xOf (p.value (fp (f, fCut)))) + (f ? 0.0f : 0.0f), y = yOfRes (p.value (fp (f, fRes)));
        g.setColour (grab == f ? juce::Colours::white : c); g.fillEllipse (x - 10, y - 10, 20, 20); g.setColour (col::deep); g.setFont (font (14, true)); g.drawText (f ? "B" : "A", Rect (x - 10, y - 10, 20, 20), juce::Justification::centred);
    }
}
void Curves::mouseDown (const juce::MouseEvent& e)
{
    float d[2]; for (int f = 0; f < 2; ++f) d[f] = e.position.getDistanceFrom ({ xOf (p.value (fp (f, fCut))), yOfRes (p.value (fp (f, fRes))) });
    grab = d[0] <= d[1] ? 0 : 1; for (int k : { fCut, fRes }) par (p, fp (grab, k)).beginChangeGesture(); if (juce::jmin (d[0], d[1]) > 14) set (e.position); repaint();
}
void Curves::mouseDrag (const juce::MouseEvent& e) { set (e.position); }
void Curves::mouseUp (const juce::MouseEvent&) { if (grab >= 0) for (int k : { fCut, fRes }) par (p, fp (grab, k)).endChangeGesture(); grab = -1; repaint(); }
void Curves::set (juce::Point<float> q) { if (grab < 0) return; p.setValue (fp (grab, fCut), juce::jlimit (20.0f, 18000.0f, 20 * std::pow (1000.0f, q.x / (float) getWidth()))); p.setValue (fp (grab, fRes), juce::jlimit (0.0f, 1.0f, (0.86f - q.y / (float) getHeight()) / 0.72f)); }

//==============================================================================
void Steps::paint (juce::Graphics& g)
{
    const float w = (float) getWidth() / kSteps, h = (float) getHeight() - 16; const int len = (int) p.value (pSteps) + 1, now = p.engine.step; auto& v = p.engine.pat[(size_t) p.value (pPattern)].v[(size_t) lane];
    const auto c = lane == lGate ? col::ink : lane < 3 ? col::a : col::b;
    for (int i = 0; i < kSteps; ++i)
    {
        const Rect r ((float) i * w + 1, 0, w - 2, h); const bool in = i < len; const float al = in ? 1.0f : 0.25f;
        g.setColour ((i / 4 % 2 ? col::paper : col::paper.darker (0.06f)).withMultipliedAlpha (in ? 1.0f : 0.5f)); g.fillRect (r); if (i == now) { g.setColour (col::land.withAlpha (0.55f)); g.fillRect (r); }
        const float x = v[(size_t) i];
        if (lane == lGate) { if (x > 0.5f) { g.setColour (c.withAlpha (al)); g.fillRoundedRectangle (r.reduced (3, h * 0.2f), 3); } }
        else { const float m = h * 0.5f, y = m - x * (m - 3); g.setColour (c.withAlpha (0.28f * al)); g.fillRect (r.getX(), juce::jmin (m, y), r.getWidth(), std::abs (y - m)); g.setColour (c.withAlpha (al)); g.fillRect (r.getX(), y - 1.5f, r.getWidth(), 3.0f); }
        g.setColour (i == now ? col::ink : col::soft.withAlpha (al)); g.setFont (font (11.5f, i % 4 == 0)); g.drawText (juce::String (i + 1), Rect ((float) i * w, h + 2, w, 13), juce::Justification::centred);
    }
}
void Steps::mouseDown (const juce::MouseEvent& e)
{
    p.remember(); last = -1; const int i = juce::jlimit (0, kSteps - 1, (int) (e.position.x * kSteps / (float) getWidth()));
    gateTo = p.engine.pat[(size_t) p.value (pPattern)].v[lGate][(size_t) i] > 0.5f ? 0.0f : 1.0f; edit (e);
}
void Steps::mouseDrag (const juce::MouseEvent& e) { edit (e); }
void Steps::edit (const juce::MouseEvent& e)
{
    const int i = juce::jlimit (0, kSteps - 1, (int) (e.position.x * kSteps / (float) getWidth())); auto& v = p.engine.pat[(size_t) p.value (pPattern)].v[(size_t) lane];
    float x = juce::jlimit (-1.0f, 1.0f, 1 - 2 * e.position.y / ((float) getHeight() - 16)); if (std::abs (x) < 0.05f || e.mods.isRightButtonDown() || e.mods.isAltDown()) x = 0; if (lane == lGate) x = gateTo;
    const int a = last < 0 ? i : last; for (int k = juce::jmin (a, i); k <= juce::jmax (a, i); ++k) if (k != a || a == i) v[(size_t) k] = x; last = i; repaint();
}

void Pad::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); g.setColour (col::deep); g.fillRect (r); const float x = p.value (pPadX) * r.getWidth(), y = (1 - p.value (pPadY)) * r.getHeight();
    // Wellenringe um den Finger
    g.saveState(); g.reduceClipRegion (getLocalBounds()); for (int i = 1; i < 9; ++i) { const float d = (float) (i * i) * 5.0f + 14; g.setColour (juce::Colours::white.withAlpha (0.24f - 0.024f * (float) i)); g.drawEllipse (x - d, y - d * 0.8f, 2 * d, 1.6f * d, 1.2f); } g.restoreState();
    g.setColour (p.engine.rec ? col::a : col::land); g.fillEllipse (x - 7, y - 7, 14, 14);
}
void Pad::mouseDown (const juce::MouseEvent& e) { par (p, pPadX).beginChangeGesture(); par (p, pPadY).beginChangeGesture(); if (p.engine.rec) p.remember(); set (e.position); p.engine.padHeld = true; }
void Pad::mouseDrag (const juce::MouseEvent& e) { set (e.position); }
void Pad::mouseUp (const juce::MouseEvent&)
{
    p.engine.padHeld = false; if (p.engine.rec) set (getLocalBounds().toFloat().getCentre()); // Bewegung steckt jetzt in den Steps
    par (p, pPadX).endChangeGesture(); par (p, pPadY).endChangeGesture();
}
void Pad::mouseDoubleClick (const juce::MouseEvent&) { p.setValue (pPadX, 0.5f); p.setValue (pPadY, 0.5f); repaint(); }
void Pad::set (juce::Point<float> q) { p.setValue (pPadX, juce::jlimit (0.0f, 1.0f, q.x / (float) getWidth())); p.setValue (pPadY, juce::jlimit (0.0f, 1.0f, 1 - q.y / (float) getHeight())); repaint(); }

void Meter::paint (juce::Graphics& g)
{
    for (int c = 0; c < 2; ++c) { const Rect r (0, (float) (c * 9), (float) getWidth(), 6); g.setColour (col::line); g.fillRect (r); const float v = juce::jlimit (0.0f, 1.0f, (20 * std::log10 (p.engine.level[c].load() + 1e-5f) + 48) / 48); g.setColour (v > 0.96f ? col::a : col::ink); g.fillRect (r.withWidth (r.getWidth() * v)); }
}

//==============================================================================
static const char* laneNames[kLanes] = { "A Cutoff", "A Q", "A Resonance", "B Cutoff", "B Q", "B Resonance", "Gate" };
Knob& Main::knob (int id, const juce::String& l, juce::Colour c) { auto* x = knobs.add (new Knob (p, id, l, c)); addAndMakeVisible (x); return *x; }
Combo& Main::combo (int id) { auto* x = combos.add (new Combo (p, id)); addAndMakeVisible (x); return *x; }

Main::Main (GezeitenProcessor& pr) : p (pr), curves (pr), steps (pr), pad (pr), meter (pr)
{
    setLookAndFeel (&look);
    auto modeIcon = [] (juce::Graphics& g, int i, Rect r, juce::Colour c)
    {
        auto q = r.reduced (r.getWidth() * 0.2f, 7); const float x = q.getX(), y = q.getY(), w = q.getWidth(), h = q.getHeight(); juce::Path s;
        if (i == mLP) { s.startNewSubPath (x, y + 2); s.lineTo (x + w * 0.5f, y + 2); s.quadraticTo (x + w * 0.75f, y + 2, x + w, y + h); }
        if (i == mHP) { s.startNewSubPath (x, y + h); s.quadraticTo (x + w * 0.25f, y + 2, x + w * 0.5f, y + 2); s.lineTo (x + w, y + 2); }
        if (i == mBP) { s.startNewSubPath (x, y + h); s.quadraticTo (x + w * 0.35f, y + h * 0.7f, x + w * 0.5f, y); s.quadraticTo (x + w * 0.65f, y + h * 0.7f, x + w, y + h); }
        if (i == mNotch) { s.startNewSubPath (x, y + 1); s.quadraticTo (x + w * 0.42f, y + 1, x + w * 0.5f, y + h); s.quadraticTo (x + w * 0.58f, y + 1, x + w, y + 1); }
        g.setColour (c); g.strokePath (s, juce::PathStrokeType (2, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    const char* names[10] = { "Cutoff", "Q", "Resonance", "Rate", "Depth", "Envelope", "Follower", "Seq Cutoff", "Seq Q", "Seq Reso" }; const int ids[10] = { fCut, fQ, fRes, fLfoRate, fLfoAmt, fEnvAmt, fFolAmt, fSeqCut, fSeqQ, fSeqRes };
    for (int f = 0; f < 2; ++f)
    {
        const auto c = f ? col::b : col::a; for (int i = 0; i < 10; ++i) k[f][i] = &knob (fp (f, ids[i]), U (names[i]), c);
        (f ? modeB : modeA) = std::make_unique<Segments> (p, fp (f, fMode), c, modeIcon); addAndMakeVisible (*(f ? modeB : modeA)); (f ? waveB : waveA) = std::make_unique<WaveView> (p, f, c); addAndMakeVisible (*(f ? waveB : waveA)); combo (fp (f, fLfoSync));
        div[f] = new Knob (par (p, fp (f, fLfoSync)), "Rate", c); misc.add (div[f]); addChildComponent (div[f]);
        div[f]->onDelta = [this, f] (float v) { if (link.getToggleState() && p.value (fp (1 - f, fLfoSync)) > 0.5f) p.setValue (fp (1 - f, fLfoSync), v); };
    }
    // Koppeln: der andere Filter bewegt sich um denselben Betrag mit
    for (int f = 0; f < 2; ++f) for (int i = 0; i < 10; ++i) k[f][i]->onDelta = [this, f, i, ids0 = ids[i]] (float d) { if (! link.getToggleState()) return; auto& o = par (p, fp (1 - f, ids0)); o.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, o.getValue() + d)); juce::ignoreUnused (i); };
    modeA->onPick = [this] (int i) { if (link.getToggleState()) p.setValue (fp (1, fMode), (float) i); }; modeB->onPick = [this] (int i) { if (link.getToggleState()) p.setValue (fp (0, fMode), (float) i); };

    route = std::make_unique<Segments> (p, pRoute, col::ink, [] (juce::Graphics& g, int i, Rect r, juce::Colour c)
    {
        const float cx = r.getCentreX(), cy = r.getY() + 23; g.setColour (c);
        auto box = [&] (float x, float y, const char* t) { g.drawRoundedRectangle (x - 7, y - 7, 14, 14, 2, 1.4f); g.setFont (font (11, true)); g.drawText (t, Rect (x - 7, y - 7, 14, 14), juce::Justification::centred); };
        auto ln = [&] (float x0, float y0, float x1, float y1) { g.drawLine (x0, y0, x1, y1, 1.4f); };
        if (i == rSerial || i == rFeedback) { box (cx - 13, cy, "A"); box (cx + 13, cy, "B"); ln (cx - 30, cy, cx - 20, cy); ln (cx - 6, cy, cx + 6, cy); ln (cx + 20, cy, cx + 30, cy); }
        else { box (cx, cy - 9, "A"); box (cx, cy + 9, "B"); for (float s : { -1.0f, 1.0f }) { ln (cx + s * 7, cy - 9, cx + s * 18, cy - 9); ln (cx + s * 7, cy + 9, cx + s * 18, cy + 9); if (i != rStereo) { ln (cx + s * 18, cy - 9, cx + s * 18, cy + 9); ln (cx + s * 18, cy, cx + s * 27, cy); } } }
        if (i >= rFeedback) { const float x = i == rFeedback ? 27.0f : 24.0f, y = cy - 19; ln (cx + x, cy, cx + x, y); ln (cx + x, y, cx - x, y); juce::Path a; a.addTriangle (cx - x - 3.5f, cy - 6, cx - x + 3.5f, cy - 6, cx - x, cy - 1); ln (cx - x, y, cx - x, cy - 5); g.fillPath (a); }
        const char* n[] = { "Stereo", "Serial", "Parallel", "Feedback", "Par. + Feedb." }; g.setFont (font (12)); g.drawFittedText (U (n[i]), r.removeFromBottom (17).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    });
    addAndMakeVisible (*route); addAndMakeVisible (curves); addAndMakeVisible (steps); addAndMakeVisible (pad); addAndMakeVisible (meter);
    pad.setTooltip (U ("Drag to modulate both targets, double-click to center"));
    pattern = std::make_unique<Segments> (p, pPattern, col::ink, [] (juce::Graphics& g, int i, Rect r, juce::Colour c) { g.setColour (c); g.setFont (font (13, true)); g.drawText (juce::String::charToString ((juce::juce_wchar) ('A' + i)), r, juce::Justification::centred); }); addAndMakeVisible (*pattern);

    const auto ink = col::ink;
    for (auto& x : std::initializer_list<std::pair<int, const char*>> { { pLoop, "Feedback" }, { pDrive, "Gain" }, { pNoise, "Noise" }, { pMetal, "Metal" }, { pFolAtk, "Follow Atk" }, { pFolRel, "Follow Rel" }, { pFA, "A" }, { pFD, "D" }, { pFS, "S" }, { pFR, "R" }, { pVA, "A" }, { pVD, "D" }, { pVS, "S" }, { pVR, "R" }, { pVcaAmt, "Amount" }, { pKeyTrack, "Key Track" } }) knob (x.first, U (x.second), ink);
    for (int i = 0; i < 5; ++i) fx[i] = &knob (pFx1 + i, i == 3 ? "Feedback" : i == 4 ? "Amount" : "", ink);
    for (int i = 0; i < 3; ++i) fx[i]->text = [this, i] { auto& q = par (p, pFx1 + i); if (i == 0 && fxInfo ((int) p.value (pFxType)).timed) { const float v = p.value (pFx1); if (p.value (pFxSync) > 0.5f) return juce::String (delayName (v)); return juce::String (juce::roundToInt (2 * std::pow (750.0f, v))) + " ms"; }
        const int t = (int) p.value (pFxType); if (fxInfo (t).rate == i && p.value (pFxSync) > 0.5f) return juce::String (modName (p.value (pFx1 + i))); if ((t == 9 && i == 0) || (t == 10 && i == 1)) { const int s = juce::roundToInt ((q.getValue() - 0.5f) * 48); return (s > 0 ? "+" : "") + juce::String (s) + " st"; } return q.getCurrentValueAsText(); };
    for (auto& x : std::initializer_list<std::pair<int, const char*>> { { pVcaDrive, "Drive" }, { pMix, "Mix" }, { pOut, "Output" }, { pSwing, "Swing" }, { pGlide, "Glide" } }) knob (x.first, U (x.second), ink);
    for (int id : { (int) pTrig, (int) pFxType, (int) pFxPos, (int) pFxSync, (int) pRun, (int) pRate, (int) pSteps, (int) pPadXTo, (int) pPadYTo }) combo (id);

    auto btn = [this] (juce::TextButton& b, const char* t, const char* tip, std::function<void()> f) { if (*t) b.setButtonText (U (t)); b.setTooltip (U (tip)); b.onClick = std::move (f); b.setColour (juce::TextButton::buttonOnColourId, col::ink); addAndMakeVisible (b); };
    btn (prev, "", "Previous preset", [this] { p.remember(); p.step (-1); refresh(); }); btn (next, "", "Next preset", [this] { p.remember(); p.step (1); refresh(); });
    btn (name, "", "Presets by style", [this] { presetMenu(); }); name.setComponentID ("name");
    btn (random, "Random", "New sound with its own sequence", [this] { p.randomise (GezeitenProcessor::All); refresh(); }); btn (undo, "Undo", "Take back the last step", [this] { p.undo(); refresh(); }); btn (save, "Save", "Save your own preset", [this] { saveDialog(); });
    btn (link, "Link A + B", "Move both filters together", [] {}); link.setClickingTogglesState (true);
    btn (rec, "Record", "Write pad movement into the steps", [this] { p.engine.rec = rec.getToggleState(); }); rec.setClickingTogglesState (true); rec.setColour (juce::TextButton::buttonOnColourId, col::a); rec.setToggleState (p.engine.rec, juce::dontSendNotification);
    btn (clear, "Clear", "Clear the selected lane", [this] { p.remember(); p.engine.pat[(size_t) p.value (pPattern)].clearLane (steps.lane); });
    auto shift = [this] (int d) { p.remember(); auto& v = p.engine.pat[(size_t) p.value (pPattern)].v[(size_t) steps.lane]; const int n = (int) p.value (pSteps) + 1; float o[kSteps]; for (int i = 0; i < n; ++i) o[i] = v[(size_t) i]; for (int i = 0; i < n; ++i) v[(size_t) ((i + d + n) % n)] = o[i]; };
    btn (left, "", "Shift lane left", [shift] { shift (-1); }); btn (right, "", "Shift lane right", [shift] { shift (1); });
    for (int i = 0; i < kLanes; ++i)
    {
        auto* b = lanes.add (new juce::TextButton (U (laneNames[i]))); b->setColour (juce::TextButton::buttonOnColourId, i == lGate ? col::ink : i < 3 ? col::a : col::b); b->setRadioGroupId (7); b->setClickingTogglesState (true); b->setToggleState (i == 0, juce::dontSendNotification); b->onClick = [this, i] { steps.lane = i; steps.repaint(); }; addAndMakeVisible (b);
    }
    using S = GezeitenProcessor; for (auto s : { S::FilterA, S::FilterB, S::Source, S::Envelopes, S::Effect, S::Sequence }) addAndMakeVisible (dice.add (new Dice ([this, s] { p.randomise (s); refresh(); }, U ("Randomize this section only"))));
    setSize (GezeitenEditor::W, GezeitenEditor::H); refresh(); startTimerHz (30); tips = std::make_unique<juce::TooltipWindow> (this, 700);
}
Main::~Main() { stopTimer(); tips.reset(); dialog.reset(); setLookAndFeel (nullptr); }

void Main::refresh() { name.setButtonText (p.currentName()); undo.setEnabled (p.canUndo()); }
void Main::timerCallback()
{
    curves.repaint(); steps.repaint(); meter.repaint(); pad.repaint(); refresh();
    const int t = (int) p.value (pFxType), s = (int) p.value (pFxSync);
    if (t != fxShown || s != fxSyncShown) { fxShown = t; fxSyncShown = s; for (int i = 0; i < 3; ++i) { fx[i]->label = U (fxInfo (t).p[i]); fx[i]->repaint(); } for (auto* c : combos) if (c->getTitle() == "Effect Sync") { const bool can = fxInfo (t).timed || fxInfo (t).rate >= 0; c->setEnabled (can); c->setAlpha (can ? 1.0f : 0.35f); } }
    for (int f = 0; f < 2; ++f) if (const int y = p.value (fp (f, fLfoSync)) > 0.5f; y != lfoSyncShown[f]) { lfoSyncShown[f] = y; k[f][3]->setVisible (! y); div[f]->setVisible (y != 0); }
    repaint (906, 14, 100, 36);
}
void Main::presetMenu()
{
    juce::PopupMenu m; const bool own = p.currentName() != p.getProgramName (p.getCurrentProgram());
    for (int c = 0; c < kCats; ++c) { juce::PopupMenu s; for (int i = c * kPerCat; i < (c + 1) * kPerCat; ++i) s.addItem (i + 1, U (presetName (i)), true, ! own && i == p.getCurrentProgram()); m.addSubMenu (U (catName (c)), s, true, nullptr, ! own && c == p.getCurrentProgram() / kPerCat); }
    const auto f = GezeitenProcessor::files(); juce::PopupMenu mine; for (int i = 0; i < f.size(); ++i) mine.addItem (1000 + i, f[i].getFileNameWithoutExtension(), true, f[i].getFileNameWithoutExtension() == p.currentName());
    m.addSeparator(); m.addSubMenu ("User", mine, ! f.isEmpty());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (name), [safe = juce::Component::SafePointer<Main> (this), f] (int i) { if (! safe || i <= 0) return; safe->p.remember(); if (i >= 1000) safe->p.loadFile (f[i - 1000]); else safe->p.setCurrentProgram (i - 1); safe->refresh(); });
}
void Main::saveDialog()
{
    dialog = std::make_unique<juce::AlertWindow> ("Save preset", U ("Name of your preset"), juce::MessageBoxIconType::NoIcon, this); dialog->setLookAndFeel (&look); dialog->addTextEditor ("n", p.currentName()); dialog->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<Main> (this)] (int r)
    {
        if (! safe) return; const auto n = juce::File::createLegalFileName (safe->dialog->getTextEditorContents ("n").trim()); safe->dialog->setVisible (false);
        if (r == 1 && n.isNotEmpty()) { if (! safe->p.saveFile (GezeitenProcessor::folder().getChildFile (n + ".gezeiten"))) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, U ("Not saved"), U ("The folder \"GEZEITEN Presets\" in your Documents is not writable.")); safe->refresh(); }
    }), false);
}

// Raster -----------------------------------------------------------------------
static const juce::Rectangle<int> rA { 16, 68, 292, 344 }, rC { 320, 68, 560, 344 }, rB { 892, 68, 292, 344 }, rSrc { 16, 424, 292, 128 }, rEnv { 320, 424, 560, 128 }, rFx { 892, 424, 292, 128 }, rSeq { 16, 564, 864, 204 }, rPad { 892, 564, 292, 204 };
void Main::paint (juce::Graphics& g)
{
    g.fillAll (col::paper); g.setColour (col::ink); g.setFont (font (30, true)); g.drawText ("GEZEITEN", 16, 12, 170, 40, juce::Justification::centredLeft);
    // Takt der DAW
    if (p.wrapperType != juce::AudioProcessor::wrapperType_Standalone)
    {
        const bool on = p.engine.hostPlaying; const float cy = 32; juce::Path m; if (on) m.addTriangle (916, cy - 5, 916, cy + 5, 924, cy); else m.addRectangle (916.0f, cy - 4, 8.0f, 8.0f);
        g.setColour (on ? col::a : col::soft); g.fillPath (m); g.setColour (on ? col::ink : col::soft); g.setFont (font (13, true)); g.drawText (juce::String (p.engine.hostBpm.load(), 1) + " BPM", 929, 22, 78, 20, juce::Justification::centredLeft);
    }
    auto sheet = [&] (juce::Rectangle<int> r, const char* t, juce::Colour c) { g.setColour (col::sheet); g.fillRect (r); g.setColour (c); g.setFont (font (16, true)); g.drawText (U (t), r.getX() + 12, r.getY() + 8, 160, 20, juce::Justification::centredLeft); };
    sheet (rA, "Filter A", col::a); sheet (rB, "Filter B", col::b); sheet (rSrc, "Input", col::ink); sheet (rEnv, "Envelopes", col::ink); sheet (rFx, "Effect", col::ink); sheet (rSeq, "Sequencer", col::ink); sheet (rPad, "Pad", col::ink); g.setColour (col::sheet); g.fillRect (rC);
    g.setFont (font (12.5f)); g.setColour (col::soft);
    for (auto r : { rA, rB }) { g.drawText ("LFO", r.getX() + 12, r.getY() + 170, 60, 14, juce::Justification::left); g.setColour (col::line); g.fillRect (r.getX() + 12, r.getY() + 164, r.getWidth() - 24, 1); g.fillRect (r.getX() + 12, r.getY() + 262, r.getWidth() - 24, 1); g.setColour (col::soft); }
    g.drawText ("Filter", rEnv.getX() + 14, rEnv.getY() + 34, 60, 14, juce::Justification::left); g.drawText ("VCA", rEnv.getX() + 232, rEnv.getY() + 34, 60, 14, juce::Justification::left);
    g.drawText (U ("Trigger"), rEnv.getX() + 330, rEnv.getY() + 9, 66, 18, juce::Justification::right); g.setColour (col::line); g.fillRect (rEnv.getX() + 222, rEnv.getY() + 40, 1, 76);
    g.setColour (col::soft); g.drawText ("X", rPad.getX() + 172, rPad.getY() + 36, 12, 22, juce::Justification::centred); g.drawText ("Y", rPad.getX() + 172, rPad.getY() + 62, 12, 22, juce::Justification::centred);
}
void Main::resized()
{
    int ki = 0, ci = 0; auto at = [] (juce::Component* c, int x, int y, int w, int h) { c->setBounds (x, y, w, h); };
    prev.setBounds (330, 17, 28, 30); name.setBounds (362, 17, 250, 30); next.setBounds (616, 17, 28, 30); random.setBounds (660, 17, 76, 30); undo.setBounds (742, 17, 72, 30); save.setBounds (820, 17, 84, 30); meter.setBounds (1010, 24, 174, 16);
    for (int f = 0; f < 2; ++f)
    {
        const auto r = f ? rB : rA; const int x = r.getX(), y = r.getY(); (f ? modeB : modeA)->setBounds (x + 12, y + 36, 268, 28); dice[f]->setBounds (x + 262, y + 8, 20, 20);
        at (knobs[ki++], x + 14, y + 72, 96, 88); at (knobs[ki++], x + 122, y + 84, 70, 74); at (knobs[ki++], x + 206, y + 84, 70, 74);
        (f ? waveB : waveA)->setBounds (x + 12, y + 188, 104, 40); combos[ci++]->setBounds (x + 12, y + 233, 104, 22); at (knobs[ki++], x + 128, y + 180, 66, 74); div[f]->setBounds (x + 128, y + 180, 66, 74); at (knobs[ki++], x + 208, y + 180, 66, 74);
        for (int i = 0; i < 5; ++i) at (knobs[ki++], x + 8 + i * 56, y + 272, 52, 62);
    }
    curves.setBounds (rC.getX(), rC.getY(), rC.getWidth(), 262); route->setBounds (rC.getX() + 10, rC.getY() + 272, 384, 62); at (knobs[ki++], rC.getX() + 398, rC.getY() + 268, 72, 68); link.setBounds (rC.getX() + 474, rC.getY() + 290, 80, 26); link.setButtonText ("Link A+B");
    for (int i = 0; i < 5; ++i) at (knobs[ki++], rSrc.getX() + 8 + i * 56, rSrc.getY() + 44, 52, 68); dice[2]->setBounds (rSrc.getX() + 262, rSrc.getY() + 8, 20, 20);
    for (int i = 0; i < 4; ++i) at (knobs[ki++], rEnv.getX() + 10 + i * 52, rEnv.getY() + 52, 48, 62); for (int i = 0; i < 6; ++i) at (knobs[ki++], rEnv.getX() + 230 + i * 53 + (i > 3 ? 4 : 0), rEnv.getY() + 52, 50, 62); dice[3]->setBounds (rEnv.getX() + 530, rEnv.getY() + 8, 20, 20);
    for (int i = 0; i < 5; ++i) at (knobs[ki++], rFx.getX() + 8 + i * 56, rFx.getY() + 58, 52, 62); dice[4]->setBounds (rFx.getX() + 262, rFx.getY() + 8, 20, 20);
    for (int i = 0; i < 3; ++i) at (knobs[ki++], rPad.getX() + 172 + i * 38, rPad.getY() + 126, 38, 56);
    for (int i = 0; i < 2; ++i) at (knobs[ki++], rSeq.getX() + 318 + i * 42, rSeq.getY() + 1, 40, 42);
    combos[ci++]->setBounds (rEnv.getX() + 402, rEnv.getY() + 7, 118, 22);
    combos[ci++]->setBounds (rFx.getX() + 66, rFx.getY() + 7, 188, 22); combos[ci++]->setBounds (rFx.getX() + 66, rFx.getY() + 33, 114, 21); combos[ci++]->setBounds (rFx.getX() + 186, rFx.getY() + 33, 68, 21);
    combos[ci++]->setBounds (rSeq.getX() + 98, rSeq.getY() + 9, 88, 24); combos[ci++]->setBounds (rSeq.getX() + 192, rSeq.getY() + 9, 62, 24); combos[ci++]->setBounds (rSeq.getX() + 260, rSeq.getY() + 9, 50, 24);
    combos[ci++]->setBounds (rPad.getX() + 186, rPad.getY() + 36, 98, 22); combos[ci++]->setBounds (rPad.getX() + 186, rPad.getY() + 62, 98, 22);
    pattern->setBounds (rSeq.getX() + 416, rSeq.getY() + 9, 236, 24); left.setBounds (rSeq.getX() + 668, rSeq.getY() + 9, 28, 24); right.setBounds (rSeq.getX() + 700, rSeq.getY() + 9, 28, 24); clear.setBounds (rSeq.getX() + 736, rSeq.getY() + 9, 62, 24); dice[5]->setBounds (rSeq.getX() + 832, rSeq.getY() + 11, 20, 20);
    for (int i = 0; i < kLanes; ++i) lanes[i]->setBounds (rSeq.getX() + 12, rSeq.getY() + 46 + i * 21, 92, 19); steps.setBounds (rSeq.getX() + 112, rSeq.getY() + 46, 740, 150);
    pad.setBounds (rPad.getX() + 12, rPad.getY() + 36, 152, 156); rec.setBounds (rPad.getX() + 172, rPad.getY() + 92, 112, 24);
}
} // namespace gzui

GezeitenEditor::GezeitenEditor (GezeitenProcessor& p) : AudioProcessorEditor (p), main (p)
{
    addAndMakeVisible (main); setResizable (true, true); setResizeLimits (W * 2 / 3, H * 2 / 3, W * 2, H * 2); getConstrainer()->setFixedAspectRatio ((double) W / H); setSize (W, H);
}
void GezeitenEditor::resized() { main.setBounds (0, 0, W, H); main.setTransform (juce::AffineTransform::scale ((float) getWidth() / W)); }
