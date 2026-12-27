#include "PluginEditor.h"
using namespace schwarm;

namespace
{
const juce::Colour bg (0xff0f1218), panel (0xff181d27), ink (0xffe8ecf4), dim (0xff8a93a6), track (0xff2b3343);
const juce::Colour accents[] = { juce::Colour (0xffffb347), juce::Colour (0xff4fd1c5), juce::Colour (0xfff07ab0), juce::Colour (0xff9f9cff) };
// Reihen der Layer-Regler: Titel und Parameter
struct Row { const char* title; std::vector<const char*> ids; };
const std::vector<Row> rows {
    { "GRAIN", { "position", "scan", "size", "density", "spray", "detune", "shape", "reverse", "width" } },
    { "VOICE", { "coarse", "fine", "level", "pan", "fm", "cutoff", "reso", "filterenv" } },
    { "ENV", { "attack", "decay", "sustain", "release" } } };
}

Look::Look()
{
    setColour (juce::ComboBox::backgroundColourId, track); setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::textColourId, ink); setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::TextButton::buttonColourId, track); setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, bg); setColour (juce::Label::textColourId, dim);
    setColour (juce::Slider::textBoxTextColourId, ink); setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderFillColourId, accents[0]);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3);
    const float r = juce::jmin (area.getWidth(), area.getHeight()) / 2, cx = area.getCentreX(), cy = area.getCentreY(), a = a0 + pos * (a1 - a0);
    auto arc = [&] (float from, float to, juce::Colour c)
    {
        juce::Path p; p.addCentredArc (cx, cy, r - 2, r - 2, 0, from, to, true);
        g.setColour (c); g.strokePath (p, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    const bool bipolar = s.getMinimum() < 0;
    arc (a0, a1, track);
    const float zero = bipolar ? (a0 + a1) / 2 : a0;
    arc (juce::jmin (zero, a), juce::jmax (zero, a), s.findColour (juce::Slider::rotarySliderFillColourId));
    g.setColour (ink); g.drawLine ({ { cx, cy }, juce::Point<float> (cx, cy).getPointOnCircumference (r - 6, a) }, 2);
}

Control::Control (SchwarmProcessor& p, const juce::String& id, const juce::String& title)
{
    label.setText (title, juce::dontSendNotification); label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (12.0f))); addAndMakeVisible (label);
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)))
    {
        choice = true; box.addItemList (c->choices, 1); addAndMakeVisible (box);
        ca = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id, box);
    }
    else
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 15);
        addAndMakeVisible (slider);
        sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, id, slider);
        auto* param = p.apvts.getParameter (id);
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    }
}

void Control::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (15));
    if (choice) box.setBounds (r.removeFromTop (26).reduced (3, 0));
    else slider.setBounds (r);
}

void WaveView::paint (juce::Graphics& g)
{
    const auto col = accents[layer];
    g.setColour (panel); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8);
    const float w = (float) getWidth(), h = (float) getHeight(), mid = h / 2;
    if (juce::roundToInt (proc.get (lid (layer, "mode"))) == 1)
    {
        g.setColour (dim); g.drawText ("Oscillator layer - choose Granular to use samples", getLocalBounds(), juce::Justification::centred);
        return;
    }
    if (auto s = proc.sampleFor (layer))
    {
        g.setColour (col.withAlpha (0.45f));
        const int n = s->size();
        for (int x = 4; x < getWidth() - 4; ++x)
        {
            const int a = (int) ((double) x / w * n), b = juce::jmin (n, (int) ((double) (x + 1) / w * n) + 1);
            float peak = 0; for (int i = a; i < b; i += 4) peak = juce::jmax (peak, std::abs (s->l[(size_t) i]));
            g.drawVerticalLine (x, mid - peak * (mid - 12), mid + peak * (mid - 12) + 1);
        }
        g.setColour (ink);
        for (int k = 0; k < kGrains; ++k)
        {
            const float p = proc.engine.display[(size_t) layer][(size_t) k].load();
            if (p >= 0) g.fillEllipse (p * w - 3, 14 + (float) ((k * 37) % 100) / 100 * (h - 34), 6, 6);
        }
    }
    const float px = proc.get (lid (layer, "position")) * w;
    g.setColour (col); g.fillRect (px - 1, 4.0f, 2.0f, h - 8);
    g.setColour (ink); g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText (proc.sampleName (layer), getLocalBounds().reduced (10, 4), juce::Justification::topLeft);
}

void WaveView::mouseDown (const juce::MouseEvent& e)
{
    dragging = true; proc.apvts.getParameter (lid (layer, "position"))->beginChangeGesture(); mouseDrag (e);
}
void WaveView::mouseDrag (const juce::MouseEvent& e) { proc.set (lid (layer, "position"), juce::jlimit (0.0f, 1.0f, e.position.x / (float) getWidth())); }
void WaveView::mouseUp (const juce::MouseEvent&)
{
    if (dragging) proc.apvts.getParameter (lid (layer, "position"))->endChangeGesture();
    dragging = false;
}

SchwarmEditor::SchwarmEditor (SchwarmProcessor& p)
    : AudioProcessorEditor (p), proc (p), wave (p), keys (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look);
    for (int i = 0; i < (int) presets().size(); ++i) preset.addItem (presets()[(size_t) i].name, i + 1);
    preset.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    preset.onChange = [this] { proc.loadPreset (preset.getSelectedId() - 1); };
    random.onClick = [this] { proc.randomize(); preset.setSelectedId (0, juce::dontSendNotification); };
    load.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) proc.loadFile (current, c.getResult()); });
    };
    for (auto* c : std::initializer_list<juce::Component*> { &preset, &random, &load, &wave, &keys }) addAndMakeVisible (c);

    for (int l = 0; l < kLayers; ++l)
    {
        auto& t = tabs[(size_t) l];
        t.setButtonText ("LAYER " + juce::String (l + 1)); t.setColour (juce::TextButton::buttonOnColourId, accents[l]);
        t.onClick = [this, l] { showLayer (l); };
        addAndMakeVisible (t);
        auto add = [&] (const char* id)
        {
            juce::String title; for (auto& d : layerParams()) if (juce::String (d.id) == id) title = d.name;
            auto c = std::make_unique<Control> (proc, lid (l, id), title);
            c->slider.setColour (juce::Slider::rotarySliderFillColourId, accents[l]);
            addChildComponent (*c); layers[(size_t) l].push_back (std::move (c));
        };
        for (auto* id : { "on", "mode", "source", "wave", "filter" }) add (id);
        for (auto& row : rows) for (auto* id : row.ids) add (id);
    }
    for (auto& d : globalParams())
    {
        auto c = std::make_unique<Control> (proc, d.id, d.name);
        addAndMakeVisible (*c); globals.push_back (std::move (c));
    }
    keys.setLowestVisibleKey (36); keys.setKeyWidth (22);
    setSize (1040, 780);
    showLayer (0);
    startTimerHz (30);
}

SchwarmEditor::~SchwarmEditor() { setLookAndFeel (nullptr); }

void SchwarmEditor::showLayer (int l)
{
    current = wave.layer = l;
    for (int i = 0; i < kLayers; ++i)
    {
        tabs[(size_t) i].setToggleState (i == l, juce::dontSendNotification);
        for (auto& c : layers[(size_t) i]) c->setVisible (i == l);
    }
    resized(); repaint();
}

void SchwarmEditor::timerCallback()
{
    wave.repaint();
    for (int i = 0; i < kLayers; ++i)
        tabs[(size_t) i].setAlpha (proc.get (lid (i, "on")) > 0.5f ? 1.0f : 0.45f);
}

void SchwarmEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (ink); g.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
    g.drawText ("SCHWARM", 16, 8, 170, 34, juce::Justification::centredLeft);
    g.setColour (panel);
    for (auto r : { juce::Rectangle<int> (10, 254, 1020, 282), { 10, 542, 1020, 160 } }) g.fillRoundedRectangle (r.toFloat(), 8);
    g.setColour (dim); g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    const char* names[] = { "GRAIN", "VOICE", "ENV" };
    for (int i = 0; i < 3; ++i) g.drawText (names[i], 18, 310 + i * 76, 50, 70, juce::Justification::centredLeft);
}

void SchwarmEditor::resized()
{
    preset.setBounds (200, 12, 220, 28); random.setBounds (428, 12, 90, 28);
    for (int i = 0; i < kLayers; ++i) tabs[(size_t) i].setBounds (10 + i * 110, 50, 104, 28);
    load.setBounds (900, 50, 130, 28);
    wave.setBounds (10, 84, 1020, 164);

    auto& list = layers[(size_t) current];
    if (list.empty() || globals.size() < 17) return;
    size_t i = 0;
    for (int k = 0; k < 5; ++k) list[i++]->setBounds (70 + k * 150, 260, 140, 44);
    for (size_t r = 0; r < rows.size(); ++r)
        for (size_t k = 0; k < rows[r].ids.size(); ++k)
            list[i++]->setBounds (70 + (int) k * 105, 308 + (int) r * 76, 96, 74);

    // global: algo, 2 x (rate depth shape target layer), dtime dfeedback dmix rsize rmix volume
    globals[0]->setBounds (530, 0, 190, 44);
    globals[16]->slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 18);
    globals[16]->setBounds (920, 0, 110, 48);
    for (int l = 0; l < 2; ++l)
    {
        const int o = 1 + l * 5, y = 548 + l * 76;
        globals[(size_t) o]->setBounds (16, y, 80, 72); globals[(size_t) o + 1]->setBounds (96, y, 80, 72);
        for (int k = 0; k < 3; ++k) globals[(size_t) (o + 2 + k)]->setBounds (184 + k * 118, y + 14, 112, 44);
    }
    for (int k = 0; k < 3; ++k) globals[(size_t) (11 + k)]->setBounds (620 + k * 100, 548, 90, 72);
    for (int k = 0; k < 2; ++k) globals[(size_t) (14 + k)]->setBounds (620 + k * 100, 624, 90, 72);
    keys.setBounds (10, 708, 1020, 64);
}
