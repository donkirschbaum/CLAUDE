#include "PluginEditor.h"
using namespace stern;

namespace
{
    constexpr int kW = 960, kH = 640;
    juce::String utf (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }
}

Look::Look()
{
    setColour (juce::Label::textColourId, ui::dim);
    setColour (juce::Slider::textBoxTextColourId, ui::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, ui::night);
    setColour (juce::ComboBox::outlineColourId, ui::line);
    setColour (juce::ComboBox::textColourId, ui::text);
    setColour (juce::ComboBox::arrowColourId, ui::gold);
    setColour (juce::PopupMenu::backgroundColourId, ui::panel);
    setColour (juce::PopupMenu::textColourId, ui::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::line);
    setColour (juce::TextButton::buttonColourId, ui::night);
    setColour (juce::TextButton::buttonOnColourId, ui::gold);
    setColour (juce::TextButton::textColourOnId, ui::night);
    setColour (juce::TextButton::textColourOffId, ui::text);
    setColour (juce::AlertWindow::backgroundColourId, ui::panel);
    setColour (juce::AlertWindow::textColourId, ui::text);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto r = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f, cx = r.getCentreX(), cy = r.getCentreY();
    const float angle = a0 + pos * (a1 - a0);
    const float from = s.getMinimum() < 0 ? a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0) : a0;
    juce::Path back, value;
    back.addCentredArc (cx, cy, rad - 2, rad - 2, 0, a0, a1, true);
    value.addCentredArc (cx, cy, rad - 2, rad - 2, 0, juce::jmin (from, angle), juce::jmax (from, angle), true);
    g.setColour (ui::line);   g.strokePath (back, juce::PathStrokeType (3.0f));
    g.setColour (ui::violet); g.strokePath (value, juce::PathStrokeType (3.0f));
    g.setColour (ui::gold);
    g.fillEllipse (juce::Rectangle<float> (7, 7).withCentre ({ cx + std::sin (angle) * (rad - 2), cy - std::cos (angle) * (rad - 2) }));
}

Knob::Knob (SternProcessor& p, int id)
{
    const auto& d = params()[(size_t) id];
    label.setText (utf (d.name), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.5f));
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 15);
    addAndMakeVisible (label);
    addAndMakeVisible (slider);
    attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, d.id, slider);
    slider.setDoubleClickReturnValue (true, d.def);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

Choice::Choice (SternProcessor& p, int id)
{
    const auto& d = params()[(size_t) id];
    label.setText (utf (d.name), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.5f));
    box.addItemList (juce::StringArray::fromTokens (utf (d.choices), "|", ""), 1);
    addAndMakeVisible (label);
    addAndMakeVisible (box);
    attach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, d.id, box);
}

void Choice::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    box.setBounds (r.removeFromTop (44).withSizeKeepingCentre (getWidth() - 6, 26));
}

void SkyView::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (ui::panel); g.fillRoundedRectangle (r, 10);

    juce::Random dust (7);
    g.setColour (ui::dim.withAlpha (0.35f));
    for (int i = 0; i < 90; ++i)
        g.fillEllipse (r.getX() + dust.nextFloat() * r.getWidth(), r.getY() + dust.nextFloat() * r.getHeight(), 1.4f, 1.4f);

    std::array<Spark, kMaxVoices> sparks;
    proc.copySparks (sparks);
    const auto a = r.reduced (18, 16);
    for (const auto& s : sparks)
    {
        if (s.level <= 0.01f) continue;
        // Wurzel-Skala, damit junges Material nicht am Rand klebt
        const juce::Point<float> p (a.getRight() - std::sqrt (juce::jlimit (0.0f, 1.0f, s.time)) * a.getWidth(),
                                    a.getCentreY() + s.pan * a.getHeight() * 0.45f);
        const float d = 5.0f + 9.0f * s.level;
        const auto c = s.semis > 0.5f ? ui::gold : s.semis < -0.5f ? ui::violet : ui::text;
        g.setColour (c.withAlpha (0.18f * s.level)); g.fillEllipse (juce::Rectangle<float> (d * 2.6f, d * 2.6f).withCentre (p));
        g.setColour (c.withAlpha (0.35f + 0.65f * s.level)); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
    }
    g.setColour (ui::dim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (utf ("älter"), getLocalBounds().reduced (10, 4), juce::Justification::bottomLeft);
    g.drawText ("jetzt", getLocalBounds().reduced (10, 4), juce::Justification::bottomRight);
}

void XYPad::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (ui::panel); g.fillRoundedRectangle (r, 10);
    g.setColour (ui::line);
    for (int i = 1; i < 4; ++i)
    {
        g.drawVerticalLine ((int) (r.getWidth() * (float) i / 4), 8, r.getHeight() - 8);
        g.drawHorizontalLine ((int) (r.getHeight() * (float) i / 4), 8, r.getWidth() - 8);
    }
    g.setColour (ui::dim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Lesepunkt >", getLocalBounds().reduced (8, 4), juce::Justification::bottomRight);
    g.drawText ("Dichte ^", getLocalBounds().reduced (8, 4), juce::Justification::topLeft);

    const bool active = proc.value (padHold) > 0.5f || proc.value (padTouch) > 0.5f;
    const auto a = r.reduced (12);
    const juce::Point<float> p (a.getX() + proc.value (padX) * a.getWidth(), a.getBottom() - proc.value (padY) * a.getHeight());
    g.setColour (ui::gold.withAlpha (active ? 0.25f : 0.08f));
    g.fillEllipse (juce::Rectangle<float> (34, 34).withCentre (p));
    g.setColour (active ? ui::gold : ui::dim);
    g.fillEllipse (juce::Rectangle<float> (13, 13).withCentre (p));
}

void XYPad::mouseDown (const juce::MouseEvent& e)
{
    for (auto id : { "padx", "pady", "padtouch" }) proc.apvts.getParameter (id)->beginChangeGesture();
    proc.setValue (padTouch, 1.0f);
    mouseDrag (e);
}

void XYPad::mouseDrag (const juce::MouseEvent& e)
{
    const auto a = getLocalBounds().toFloat().reduced (12);
    proc.setValue (padX, juce::jlimit (0.0f, 1.0f, (e.position.x - a.getX()) / a.getWidth()));
    proc.setValue (padY, juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight()));
}

void XYPad::mouseUp (const juce::MouseEvent&)
{
    proc.setValue (padTouch, 0.0f);
    for (auto id : { "padx", "pady", "padtouch" }) proc.apvts.getParameter (id)->endChangeGesture();
}

SternEditor::SternEditor (SternProcessor& p) : AudioProcessorEditor (p), proc (p), sky (p), pad (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);

    for (auto* c : std::initializer_list<juce::Component*> { &presets, &prev, &next, &saveButton, &saveAsButton,
                                                             &hold, &sync, &freeze, &sky, &pad })
        content.addAndMakeVisible (c);

    const auto names = juce::StringArray::fromTokens (utf (params()[engineSel].choices), "|", "");
    for (int i = 0; i < 8; ++i)
    {
        modes[(size_t) i].setButtonText (names[i]);
        modes[(size_t) i].onClick = [this, i] { proc.setValue (engineSel, (float) i); };
        content.addAndMakeVisible (modes[(size_t) i]);
    }

    auto toggle = [this] (juce::TextButton& b, const char* id, auto& attach)
    {
        b.setClickingTogglesState (true);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, b);
    };
    toggle (hold, "padhold", holdAttach);
    toggle (sync, "sync", syncAttach);
    toggle (freeze, "freeze", freezeAttach);

    // Reihenfolge = Position im Raster (siehe layout)
    for (int id : { size, density, pitch, motion, tone, space, spread,
                    reverse, width, scatter, timing, scrub,
                    fold, crush, reverb, magicAmt, mix, output })
        content.addAndMakeVisible (knobs.add (new Knob (proc, id)));
    divisionChoice = std::make_unique<Choice> (proc, division);
    magicChoice = std::make_unique<Choice> (proc, magicType);
    content.addAndMakeVisible (*divisionChoice);
    content.addAndMakeVisible (*magicChoice);

    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
    saveButton.onClick = [this] { save(); };
    saveAsButton.onClick = [this] { saveAs(); };
    presets.onChange = [this] { choosePreset (presets.getSelectedId()); };
    refreshPresetList();

    layout();
    sendLookAndFeelChange();
    setResizable (true, true);
    setResizeLimits (kW * 3 / 4, kH * 3 / 4, kW * 3 / 2, kH * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) kW / kH);
    setSize (kW, kH);
    timerCallback();
    startTimerHz (30);
}

SternEditor::~SternEditor()
{
    stopTimer();
    dialog.reset();
    setLookAndFeel (nullptr);
}

void SternEditor::paint (juce::Graphics& g) { g.fillAll (ui::night); }

void SternEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / kW));
}

void SternEditor::layout()
{
    content.setBounds (0, 0, kW, kH);

    title.setBounds (16, 10, 240, 34);
    content.addAndMakeVisible (title);

    prev.setBounds (300, 13, 30, 28);
    presets.setBounds (334, 13, 300, 28);
    next.setBounds (638, 13, 30, 28);
    saveButton.setBounds (690, 13, 100, 28);
    saveAsButton.setBounds (796, 13, 148, 28);

    for (int i = 0; i < 8; ++i) modes[(size_t) i].setBounds (16 + i * 116, 54, 112, 30);

    pad.setBounds (16, 96, 250, 214);
    hold.setBounds (16, 316, 250, 30);
    sky.setBounds (278, 96, 666, 214);
    sync.setBounds (278, 316, 150, 30);
    freeze.setBounds (434, 316, 150, 30);

    auto row = [this] (int first, int count, int x, int y, int w)
    {
        for (int i = 0; i < count; ++i) knobs[first + i]->setBounds (x + i * w, y, w, 86);
    };
    row (0, 7, 16, 358, 132);                                  // Zeit ... Spreizung
    row (7, 5, 16, 452, 132);                                  // Rückwärts ... Lesepunkt
    divisionChoice->setBounds (16 + 5 * 132, 452, 132, 86);
    row (12, 3, 16, 546, 118);                                 // Wavefold, Bitcrush, Hall
    magicChoice->setBounds (16 + 3 * 118, 546, 140, 86);
    row (15, 3, 16 + 3 * 118 + 140, 546, 144);                 // Stärke, Mix, Ausgang
}

void Title::paint (juce::Graphics& g)
{
    g.setColour (ui::gold);
    g.setFont (juce::FontOptions (25.0f, juce::Font::bold));
    g.drawText ("STERNENSTAUB", getLocalBounds(), juce::Justification::centredLeft);
}

void SternEditor::refreshPresetList()
{
    presets.clear (juce::dontSendNotification);
    const auto names = juce::StringArray::fromTokens (utf (params()[engineSel].choices), "|", "");
    for (int i = 0; i < kNumPresets; ++i)
    {
        if (i % 5 == 0) presets.addSectionHeading (names[kPresets[i].modus]);
        presets.addItem (proc.getProgramName (i), i + 1);
    }
    userFiles = SternProcessor::userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.sternpreset");
    userFiles.sort();
    if (! userFiles.isEmpty()) presets.addSectionHeading ("Eigene");
    int selected = proc.getCurrentProgram() + 1;
    for (int i = 0; i < userFiles.size(); ++i)
    {
        const auto name = userFiles[i].getFileNameWithoutExtension();
        presets.addItem (name, 1000 + i);
        if (name == proc.userPreset) selected = 1000 + i;
    }
    presets.setSelectedId (selected, juce::dontSendNotification);
}

void SternEditor::choosePreset (int menuId)
{
    if (menuId >= 1000 && menuId - 1000 < userFiles.size()) proc.loadUserPreset (userFiles[menuId - 1000]);
    else if (menuId >= 1) proc.setCurrentProgram (menuId - 1);
}

void SternEditor::step (int delta)
{
    const int total = kNumPresets + userFiles.size();
    const int id = presets.getSelectedId();
    int index = id >= 1000 ? kNumPresets + id - 1000 : id - 1;
    index = ((index + delta) % total + total) % total;
    presets.setSelectedId (index < kNumPresets ? index + 1 : 1000 + index - kNumPresets, juce::sendNotificationSync);
}

void SternEditor::save()
{
    // Werks-Presets werden nie überschrieben
    if (proc.userPreset.isEmpty()) { saveAs(); return; }
    proc.saveUserPreset (proc.userPreset);
    refreshPresetList();
}

void SternEditor::saveAs()
{
    dialog = std::make_unique<juce::AlertWindow> ("Preset speichern", "Name:", juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor ("name", proc.userPreset.isNotEmpty() ? proc.userPreset : "Mein Preset");
    dialog->addButton ("Speichern", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Abbrechen", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    addAndMakeVisible (*dialog);
    dialog->centreAroundComponent (this, dialog->getWidth(), dialog->getHeight());
    dialog->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<SternEditor> (this)] (int result)
        {
            if (safe == nullptr || safe->dialog == nullptr) return;
            if (result == 1) safe->proc.saveUserPreset (safe->dialog->getTextEditorContents ("name"));
            safe->dialog->setVisible (false);
            safe->refreshPresetList();
        }), false);
}

void SternEditor::timerCallback()
{
    const int mode = (int) std::lround (proc.value (engineSel));
    for (int i = 0; i < 8; ++i) modes[(size_t) i].setToggleState (i == mode, juce::dontSendNotification);
    if (proc.userPreset.isEmpty() && presets.getSelectedId() != proc.getCurrentProgram() + 1)
        presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    sky.repaint();
    pad.repaint();
}
