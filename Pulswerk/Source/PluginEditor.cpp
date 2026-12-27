#include "PluginEditor.h"
using namespace pw;

Look::Look()
{
    setColour (juce::Slider::textBoxTextColourId, ui::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, ui::dim);
    setColour (juce::ComboBox::backgroundColourId, ui::raised);
    setColour (juce::ComboBox::outlineColourId, ui::line);
    setColour (juce::ComboBox::textColourId, ui::text);
    setColour (juce::PopupMenu::backgroundColourId, ui::raised);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::line);
    setColour (juce::TextButton::buttonColourId, ui::raised);
    setColour (juce::TextButton::buttonOnColourId, ui::lane (0));
    setColour (juce::TextButton::textColourOnId, ui::bg);
    setColour (juce::TextButton::textColourOffId, ui::text);
    setColour (juce::TextEditor::backgroundColourId, ui::bg);
    setColour (juce::TextEditor::outlineColourId, ui::line);
    setColour (juce::TextEditor::textColourId, ui::text);
    setColour (juce::ListBox::backgroundColourId, ui::bg);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (c.brighter (down ? 0.2f : over ? 0.1f : 0.0f));
    g.fillRoundedRectangle (r, 7.0f);
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto r = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f, cx = r.getCentreX(), cy = r.getCentreY();
    const float angle = a0 + pos * (a1 - a0);
    const float from = s.getMinimum() < 0 ? a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0) : a0;
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    juce::Path back, val;
    back.addCentredArc (cx, cy, rad - 3, rad - 3, 0, a0, a1, true);
    val.addCentredArc (cx, cy, rad - 3, rad - 3, 0, juce::jmin (from, angle), juce::jmax (from, angle), true);
    const juce::PathStrokeType stroke (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (ui::line); g.strokePath (back, stroke);
    g.setColour (col); g.strokePath (val, stroke);
    g.setColour (ui::raised); g.fillEllipse (cx - rad + 8, cy - rad + 8, 2 * rad - 16, 2 * rad - 16);
    g.setColour (ui::text);
    g.drawLine (cx + std::sin (angle) * (rad - 17), cy - std::cos (angle) * (rad - 17),
                cx + std::sin (angle) * (rad - 9), cy - std::cos (angle) * (rad - 9), 2.5f);
}

Knob::Knob (const juce::String& caption)
{
    label.setText (caption, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.0f));
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 14);
    addAndMakeVisible (label);
    addAndMakeVisible (slider);
}

void Knob::attach (juce::AudioProcessorValueTreeState& s, int id, juce::Colour c)
{
    const auto& d = params()[(size_t) id];
    att.reset();
    slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, juce::String (d.id), slider);
    slider.setDoubleClickReturnValue (true, d.def);
    slider.updateText();
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

// ---------------------------------------------------------------- Stufenliste
void LaneRow::paint (juce::Graphics& g)
{
    const auto c = ui::lane (lane);
    const bool isOn = proc.value (laneParam (lane, On)) > 0.5f;
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (selected ? ui::raised : ui::panel); g.fillRoundedRectangle (r, 8);
    if (selected) { g.setColour (c); g.drawRoundedRectangle (r, 8, 1.5f); }
    g.setColour (isOn ? c : ui::line); g.fillEllipse (12, r.getCentreY() - 6, 12, 12);
    g.setColour (isOn ? ui::text : ui::dim);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText (U (laneName (lane)), 34, 0, 70, getHeight(), juce::Justification::centredLeft);

    const int n = juce::jmax (1, (int) proc.value (laneParam (lane, LenA)));
    const float x0 = 104, w = (float) getWidth() - x0 - 10, sw = w / (float) n, h = (float) getHeight() - 16;
    const int playing = proc.engine.playStep[(size_t) lane][0];
    for (int i = 0; i < n; ++i)
    {
        const float v = proc.engine.pat[(size_t) lane][0].v[(size_t) i];
        const float bh = juce::jmax (2.0f, v * h);
        g.setColour ((isOn ? c : ui::dim).withAlpha (i == playing && isOn ? 1.0f : 0.45f));
        g.fillRect (x0 + (float) i * sw, 8 + h - bh, juce::jmax (1.0f, sw - 1.5f), bh);
    }
}

void LaneRow::mouseDown (const juce::MouseEvent& e)
{
    if (e.x < 30) proc.setValue (laneParam (lane, On), proc.value (laneParam (lane, On)) > 0.5f ? 0.0f : 1.0f);
    if (onSelect) onSelect (lane);
}

// ---------------------------------------------------------------- Step-Editor
void StepGrid::paint (juce::Graphics& g)
{
    const auto c = ui::lane (lane);
    const auto r = getLocalBounds().toFloat();
    g.setColour (ui::bg); g.fillRoundedRectangle (r, 10);
    const int length = juce::jmax (1, (int) proc.value (laneParam (lane, layer == 0 ? LenA : LenB)));
    const float sw = (r.getWidth() - 12) / kSteps, h = r.getHeight() - 28, top = 8;
    const int playing = proc.engine.playStep[(size_t) lane][(size_t) layer];
    for (int q = 1; q < 4; ++q) { g.setColour (ui::line.withAlpha (0.5f)); g.drawHorizontalLine ((int) (top + h * (float) q / 4), 6, r.getRight() - 6); }

    for (int i = 0; i < kSteps; ++i)
    {
        const float x = 6 + (float) i * sw, v = proc.engine.pat[(size_t) lane][(size_t) layer].v[(size_t) i];
        const int sh = proc.engine.pat[(size_t) lane][(size_t) layer].s[(size_t) i];
        const bool used = i < length;
        g.setColour (i == playing && used ? ui::line : (i / 4) % 2 == 0 ? ui::panel : ui::panel.darker (0.2f));
        g.fillRoundedRectangle (x + 1, top, sw - 2, h, 3);
        if (v > 0.001f)
        {
            juce::Path p; p.startNewSubPath (x + 1.5f, top + h);
            for (int k = 0; k <= 12; ++k)
            {
                const float t = (float) k / 12.0f;
                p.lineTo (x + 1.5f + t * (sw - 3), top + h - h * v * shapeValue (sh, juce::jmin (t, 0.999f)));
            }
            p.lineTo (x + sw - 1.5f, top + h); p.closeSubPath();
            g.setGradientFill (juce::ColourGradient (c.withAlpha (used ? 0.95f : 0.2f), x, top, c.withAlpha (used ? 0.35f : 0.1f), x, top + h, false));
            g.fillPath (p);
            g.setColour (c.withAlpha (used ? 1.0f : 0.25f)); g.fillRect (x + 1.5f, top + h - h * v - 1, sw - 3, 2.0f);
        }
        g.setColour (used ? ui::dim : ui::line);
        g.setFont (juce::FontOptions (10.0f));
        g.drawText (juce::String (i + 1), juce::Rectangle<float> (x, top + h + 2, sw, 14), juce::Justification::centred);
    }
    const float mod = proc.engine.modOut[(size_t) lane];
    g.setColour (ui::text.withAlpha (0.55f)); g.drawHorizontalLine ((int) (top + h - h * mod), 6, r.getRight() - 6);
}

// Ziehen malt; Rechtsklick oder Alt loescht.
void StepGrid::edit (const juce::MouseEvent& e)
{
    const float sw = ((float) getWidth() - 12) / kSteps, h = (float) getHeight() - 28;
    const int i = juce::jlimit (0, kSteps - 1, (int) ((e.position.x - 6) / sw));
    const bool erase = e.mods.isRightButtonDown() || e.mods.isAltDown();
    auto& pt = proc.engine.pat[(size_t) lane][(size_t) layer];
    pt.v[(size_t) i] = erase ? 0.0f : juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - 8) / h);
    pt.s[(size_t) i] = erase ? 0 : shape;
    repaint();
}

// ---------------------------------------------------------------- Bibliothek
Browser::Browser (PulswerkProcessor& p) : proc (p)
{
    categories = { "Alle", "Favoriten" };
    for (int i = 0; i < kCategories; ++i) categories.add (categoryName (i));
    categories.add ("Eigene");
    for (int i = 0; i < categories.size(); ++i)
    {
        auto* b = catButtons.add (new juce::TextButton (categories[i]));
        b->setClickingTogglesState (true); b->setRadioGroupId (1);
        b->onClick = [this, i] { category = i; refresh(); };
        addAndMakeVisible (b);
    }
    catButtons[0]->setToggleState (true, juce::dontSendNotification);
    search.setTextToShowWhenEmpty ("Suchen ...", ui::dim);
    nameBox.setTextToShowWhenEmpty ("Name deines Presets", ui::dim);
    catBox.setTextToShowWhenEmpty ("Ordner (optional)", ui::dim);
    search.onTextChange = [this] { refresh(); };
    list.setModel (this); list.setRowHeight (30);
    status.setFont (juce::FontOptions (13.0f));
    for (auto* c : std::initializer_list<juce::Component*> { &search, &nameBox, &catBox, &list, &saveBtn, &deleteBtn, &importBtn, &exportBtn, &folderBtn, &closeBtn, &status })
        addAndMakeVisible (c);

    saveBtn.onClick = [this] { save (false); };
    closeBtn.onClick = [this] { setVisible (false); };
    folderBtn.onClick = [] { Library::root().createDirectory(); Library::root().revealToUser(); };
    deleteBtn.onClick = [this]
    {
        const int row = list.getSelectedRow();
        if (row < 0 || row >= getNumRows() || items[(size_t) row].factory >= 0) { status.setText (U ("Nur eigene Presets lassen sich löschen."), juce::dontSendNotification); return; }
        const auto f = items[(size_t) row].file;
        if (armedDelete != f) { armedDelete = f; status.setText ("Noch einmal klicken: " + f.getFileNameWithoutExtension() + U (" löschen"), juce::dontSendNotification); return; }
        armedDelete = juce::File();
        status.setText (f.moveToTrash() || f.deleteFile() ? U ("Gelöscht.") : U ("Löschen fehlgeschlagen."), juce::dontSendNotification);
        refresh();
    };
    importBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Presets importieren", juce::File(), "*.pwpreset");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                              [this] (const juce::FileChooser& fc)
        {
            int n = 0;
            Library::root().createDirectory();
            for (auto& f : fc.getResults()) n += f.copyFileTo (Library::root().getChildFile (f.getFileName()).getNonexistentSibling()) ? 1 : 0;
            status.setText (juce::String (n) + " Preset(s) importiert.", juce::dontSendNotification);
            refresh();
        });
    };
    exportBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Aktuellen Klang exportieren", juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                                                       .getChildFile (juce::File::createLegalFileName (proc.currentName()) + Library::ext), "*.pwpreset");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f != juce::File()) status.setText (proc.saveFile (f.withFileExtension (Library::ext)) ? "Exportiert." : "Export fehlgeschlagen.", juce::dontSendNotification);
        });
    };
    refresh();
}

void Browser::save (bool overwrite)
{
    if (nameBox.getText().trim().isEmpty()) { status.setText ("Bitte zuerst einen Namen eingeben.", juce::dontSendNotification); return; }
    const auto f = Library::fileFor (nameBox.getText(), catBox.getText());
    if (f.existsAsFile() && ! overwrite && armedSave != f) { armedSave = f; status.setText (U ("Gibt es schon. Noch einmal klicken zum Überschreiben."), juce::dontSendNotification); return; }
    armedSave = juce::File();
    status.setText (proc.saveFile (f) ? "Gespeichert." : "Speichern fehlgeschlagen.", juce::dontSendNotification);
    refresh();
}

void Browser::refresh()
{
    items.clear();
    const auto q = search.getText().trim();
    const auto fav = Library::favourites();
    const int userCat = categories.size() - 1;
    auto add = [&] (Item it)
    {
        if (q.isNotEmpty() && ! it.name.containsIgnoreCase (q)) return;
        if (category == 1 && ! fav.contains (it.key())) return;
        items.push_back (std::move (it));
    };
    if (category != userCat)
        for (int i = 0; i < kPresets; ++i)
            if (category < 2 || i / kPerCategory == category - 2) add ({ U (presetName (i)), categoryName (i / kPerCategory), i, {} });
    if (category < 2 || category == userCat)
        for (auto& f : Library::files())
            add ({ f.getFileNameWithoutExtension(), Library::categoryOf (f).isEmpty() ? juce::String ("Eigene") : "Eigene / " + Library::categoryOf (f), -1, f });
    list.updateContent(); list.repaint();
}

void Browser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= getNumRows()) return;
    const auto& it = items[(size_t) row];
    const bool current = proc.currentName() == it.name;
    if (selected || current) { g.setColour (ui::raised); g.fillRoundedRectangle (2, 1, (float) w - 4, (float) h - 2, 6); }
    g.setFont (juce::FontOptions (16.0f));
    g.setColour (Library::favourites().contains (it.key()) ? ui::lane (2) : ui::line);
    g.drawText (juce::String::charToString (0x2605), 8, 0, 24, h, juce::Justification::centred);
    g.setColour (current ? ui::lane (0) : ui::text);
    g.drawText (it.name, 40, 0, w / 2, h, juce::Justification::centredLeft);
    g.setColour (ui::dim); g.setFont (juce::FontOptions (13.0f));
    g.drawText (it.category, w / 2, 0, w / 2 - 14, h, juce::Justification::centredRight);
}

void Browser::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= getNumRows()) return;
    const auto it = items[(size_t) row];
    armedDelete = armedSave = juce::File();
    if (e.x < 36) { Library::toggleFavourite (it.key()); refresh(); return; }
    if (it.factory >= 0) proc.setCurrentProgram (it.factory);
    else if (proc.loadFile (it.file)) { nameBox.setText (it.name, false); catBox.setText (Library::categoryOf (it.file), false); }
    else status.setText ("Datei nicht lesbar.", juce::dontSendNotification);
    list.repaint();
}

void Browser::paint (juce::Graphics& g)
{
    g.fillAll (ui::bg.withAlpha (0.97f));
    g.setColour (ui::panel); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (8), 14);
    g.setColour (ui::text); g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("Bibliothek", 28, 22, 200, 30, juce::Justification::centredLeft);
}

void Browser::resized()
{
    auto r = getLocalBounds().reduced (24);
    auto head = r.removeFromTop (36);
    closeBtn.setBounds (head.removeFromRight (110));
    head.removeFromLeft (200); head.removeFromRight (12);
    search.setBounds (head.removeFromRight (320).reduced (0, 3));
    r.removeFromTop (12);
    auto foot = r.removeFromBottom (68);
    auto side = r.removeFromLeft (180);
    for (auto* b : catButtons) { b->setBounds (side.removeFromTop (32)); side.removeFromTop (5); }
    r.removeFromLeft (12);
    list.setBounds (r);
    status.setBounds (foot.removeFromBottom (24));
    foot.removeFromTop (8);
    nameBox.setBounds (foot.removeFromLeft (260)); foot.removeFromLeft (8);
    catBox.setBounds (foot.removeFromLeft (170)); foot.removeFromLeft (8);
    for (auto* b : { &saveBtn, &deleteBtn, &importBtn, &exportBtn, &folderBtn }) { b->setBounds (foot.removeFromLeft (110)); foot.removeFromLeft (8); }
}

// ---------------------------------------------------------------- Editor
PulswerkEditor::PulswerkEditor (PulswerkProcessor& p) : AudioProcessorEditor (p), proc (p), grid (p), browser (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (root);
    for (int i = 0; i < kLanes; ++i)
    {
        auto* r = rows.add (new LaneRow (p, i));
        r->onSelect = [this] (int l) { select (l); };
        root.addAndMakeVisible (r);
    }
    for (auto* c : std::initializer_list<juce::Component*> { &grid, &prev, &next, &name, &browse, &dice, &init, &in, &out, &drywet, &swing, &bpm,
              &sync, &limit, &type, &rate, &power, &layerA, &layerB, &up, &down, &rnd, &clear, &left, &right, &invert, &copy,
              &base, &k1, &k2, &mix, &smoothK, &len, &depth })
        root.addAndMakeVisible (c);
    root.addChildComponent (browser);

    static const char* shapeNames[] = { "Flach", "Fallend", "Steigend", "Dreieck", "Zupf", "Puls" };
    for (int i = 0; i < kShapes; ++i)
    {
        auto* b = shapes.add (new juce::TextButton (shapeNames[i]));
        b->setClickingTogglesState (true); b->setRadioGroupId (2);
        b->onClick = [this, i] { grid.shape = i; };
        root.addAndMakeVisible (b);
    }
    shapes[0]->setToggleState (true, juce::dontSendNotification);

    prev.onClick = [this] { proc.step (-1); };
    next.onClick = [this] { proc.step (1); };
    name.onClick = browse.onClick = [this] { showBrowser (! browser.isVisible()); };
    dice.onClick = [this] { proc.randomise(); };
    init.onClick = [this] { proc.resetToInit(); };
    up.onClick = [this] { proc.moveLane (sel, -1); layout(); };
    down.onClick = [this] { proc.moveLane (sel, 1); layout(); };
    for (auto* b : { &layerA, &layerB }) { b->setClickingTogglesState (true); b->setRadioGroupId (3); }
    layerA.setToggleState (true, juce::dontSendNotification);
    layerA.onClick = [this] { grid.layer = 0; select (sel); };
    layerB.onClick = [this] { grid.layer = 1; select (sel); };
    power.setClickingTogglesState (true);

    auto pattern = [this]() -> Pattern& { return proc.engine.pat[(size_t) sel][(size_t) grid.layer]; };
    rnd.onClick = [pattern]
    {
        auto& r = juce::Random::getSystemRandom(); auto& pt = pattern();
        for (int i = 0; i < kSteps; ++i) { pt.v[(size_t) i] = r.nextFloat() < 0.55f ? 0.35f + 0.65f * r.nextFloat() : 0.0f; pt.s[(size_t) i] = r.nextInt (kShapes); }
    };
    clear.onClick = [pattern] { pattern().clear(); };
    invert.onClick = [pattern] { auto& pt = pattern(); for (int i = 0; i < kSteps; ++i) pt.v[(size_t) i] = 1.0f - pt.v[(size_t) i].load(); };
    auto shift = [this, pattern] (int d)
    {
        auto& pt = pattern();
        const int n = juce::jmax (1, (int) proc.value (laneParam (sel, grid.layer == 0 ? LenA : LenB)));
        float v[kSteps]; int s[kSteps];
        for (int i = 0; i < n; ++i) { v[i] = pt.v[(size_t) i]; s[i] = pt.s[(size_t) i]; }
        for (int i = 0; i < n; ++i) { pt.v[(size_t) ((i + d + n) % n)] = v[i]; pt.s[(size_t) ((i + d + n) % n)] = s[i]; }
    };
    left.onClick = [shift] { shift (-1); };
    right.onClick = [shift] { shift (1); };
    copy.onClick = [this]
    {
        auto& from = proc.engine.pat[(size_t) sel][(size_t) grid.layer];
        auto& to = proc.engine.pat[(size_t) sel][(size_t) (1 - grid.layer)];
        for (int i = 0; i < kSteps; ++i) { to.v[(size_t) i] = from.v[(size_t) i].load(); to.s[(size_t) i] = from.s[(size_t) i].load(); }
    };

    in.attach (p.apvts, InGain, ui::dim); out.attach (p.apvts, OutGain, ui::dim); drywet.attach (p.apvts, DryWet, ui::lane (0));
    swing.attach (p.apvts, Swing, ui::dim); bpm.attach (p.apvts, FreeBpm, ui::dim);
    sync.addItemList ({ "Host-Tempo", "Freies Tempo" }, 1); limit.addItemList ({ "Limiter aus", "Limiter an" }, 1);
    syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "sync", sync);
    limitAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "limit", limit);

    setResizable (true, true);
    setResizeLimits (W * 3 / 4, H * 3 / 4, W * 3 / 2, H * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    select (0);
    setSize (W, H);
    startTimerHz (30);
}

void PulswerkEditor::select (int l)
{
    sel = l; grid.lane = l;
    const auto c = ui::lane (l);
    const juce::String pre = "l" + juce::String (l) + "_";
    typeAtt.reset(); rateAtt.reset(); powerAtt.reset();
    type.clear (juce::dontSendNotification); type.addItemList (juce::StringArray::fromTokens (U (typeChoices (l)), "|", ""), 1);
    rate.clear (juce::dontSendNotification); rate.addItemList (juce::StringArray::fromTokens (kRates, "|", ""), 1);
    const bool b = grid.layer == 1;
    typeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, pre + "type", type);
    rateAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, pre + (b ? "rateb" : "ratea"), rate);
    powerAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pre + "on", power);
    k1.label.setText (U (p1Name (l)), juce::dontSendNotification);
    k2.label.setText (U (p2Name (l)), juce::dontSendNotification);
    base.attach (proc.apvts, laneParam (l, Base), c); k1.attach (proc.apvts, laneParam (l, P1), c);
    k2.attach (proc.apvts, laneParam (l, P2), c); mix.attach (proc.apvts, laneParam (l, Mix), c);
    smoothK.attach (proc.apvts, laneParam (l, Smooth), c);
    len.attach (proc.apvts, laneParam (l, b ? LenB : LenA), c);
    depth.attach (proc.apvts, laneParam (l, b ? DepthB : DepthA), c);
    for (auto* btn : { &power, &layerA, &layerB }) btn->setColour (juce::TextButton::buttonOnColourId, c);
    for (auto* btn : shapes) btn->setColour (juce::TextButton::buttonOnColourId, c);
    for (int i = 0; i < rows.size(); ++i) { rows[i]->selected = i == l; rows[i]->repaint(); }
    grid.repaint(); root.repaint();
}

void PulswerkEditor::showBrowser (bool show)
{
    browser.setVisible (show);
    if (show) { browser.refresh(); browser.toFront (false); }
}

void PulswerkEditor::timerCallback()
{
    name.setButtonText (proc.currentName());
    for (auto* r : rows) r->repaint();
    grid.repaint();
}

void PulswerkEditor::paint (juce::Graphics& g) { g.fillAll (ui::bg); }

void PulswerkEditor::resized()
{
    root.setTransform (juce::AffineTransform::scale ((float) getWidth() / W));
    root.setBounds (0, 0, W, H);
    layout();
}

void PulswerkEditor::layout()
{
    browser.setBounds (0, 76, W, H - 76);
    // Kopf
    name.setButtonText (proc.currentName());
    prev.setBounds (190, 22, 34, 34); name.setBounds (228, 22, 270, 34); next.setBounds (502, 22, 34, 34);
    browse.setBounds (546, 22, 100, 34); dice.setBounds (652, 22, 70, 34); init.setBounds (728, 22, 50, 34);
    in.setBounds (870, 4, 76, 72); drywet.setBounds (950, 4, 76, 72); out.setBounds (1030, 4, 76, 72);
    // Stufen in Signalreihenfolge
    for (int i = 0; i < kLanes; ++i) rows[proc.engine.order[(size_t) i]]->setBounds (12, 84 + i * 62, 280, 58);
    up.setBounds (12, 584, 138, 26); down.setBounds (154, 584, 138, 26);
    // Editor
    power.setBounds (316, 94, 54, 30); type.setBounds (378, 94, 160, 30);
    layerA.setBounds (556, 94, 90, 30); layerB.setBounds (650, 94, 90, 30);
    rate.setBounds (996, 94, 100, 30);
    for (int i = 0; i < shapes.size(); ++i) shapes[i]->setBounds (316 + i * 80, 134, 76, 26);
    grid.setBounds (316, 168, 780, 270);
    int x = 316;
    for (auto* b : { &rnd, &clear, &left, &right, &invert, &copy }) { b->setBounds (x, 446, 126, 28); x += 130; }
    // Regler
    int kx = 322;
    for (auto* k : { &base, &k1, &k2, &mix, &smoothK, &len, &depth }) { k->setBounds (kx, 500, 100, 108); kx += 111; }
    // Fuss
    swing.setBounds (20, 626, 80, 84); bpm.setBounds (108, 626, 80, 84);
    sync.setBounds (204, 652, 150, 30); limit.setBounds (366, 652, 130, 30);
    // Hintergrund
    struct Bg : juce::Component
    {
        void paint (juce::Graphics& g) override
        {
            g.fillAll (ui::bg);
            g.setColour (ui::panel);
            g.fillRoundedRectangle (304, 84, 804, 534, 12);
            g.fillRoundedRectangle (12, 622, 1096, 90, 12);
            g.setColour (ui::text); g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
            g.drawText ("PULSWERK", 18, 16, 170, 34, juce::Justification::centredLeft);
            g.setColour (ui::dim); g.setFont (juce::FontOptions (11.0f));
            g.drawText ("Rhythmus-Multieffekt", 19, 48, 170, 14, juce::Justification::centredLeft);
            g.setFont (juce::FontOptions (12.0f));
            g.drawText (U ("Ziehen: Schritte malen  -  Rechtsklick: löschen  -  Punkt links: Stufe an/aus  -  Signal läuft von oben nach unten"),
                        516, 622, 580, 90, juce::Justification::centredRight);
        }
    };
    if (root.findChildWithID ("bg") == nullptr)
    {
        auto* bgc = new Bg(); bgc->setComponentID ("bg"); bgc->setInterceptsMouseClicks (false, false);
        bgc->setBounds (0, 0, W, H); root.addAndMakeVisible (bgc, 0);
        backdrop.reset (bgc);
    }
}
