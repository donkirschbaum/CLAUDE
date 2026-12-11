// TROMMEL-8 – Oberfläche.
#include "PluginEditor.h"

using namespace t8;

namespace t8ui
{
namespace col
{
    const juce::Colour bg (0xff141518), panel (0xff1d1f24), panel2 (0xff23262c), line (0x22ffffff),
                       ink (0xffeef0f4), mut (0xff8b93a1), accent (0xffff7a1a), field (0xff2a2d34),
                       mute (0xffe5484d), solo (0xfff5c542);
}

juce::Colour voiceColour (int v)
{
    static const juce::uint32 c[kVoices] = { 0xffff5a4e, 0xffff8a3d, 0xfff5b83d, 0xffb7d84b,
                                             0xff45d0c1, 0xff4ea8ff, 0xff9b7bff, 0xffff6fb5 };
    return juce::Colour (c[v]);
}

/* ---------- LookAndFeel ---------- */
LookAndFeel::LookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, col::ink);
    setColour (juce::Slider::textBoxBackgroundColourId, col::field);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::BubbleComponent::backgroundColourId, col::panel2);
    setColour (juce::BubbleComponent::outlineColourId, col::line);
    setColour (juce::TooltipWindow::backgroundColourId, col::panel2);
    setColour (juce::TooltipWindow::textColourId, col::ink);
    setColour (juce::ToggleButton::textColourId, col::ink);
    setColour (juce::ToggleButton::tickColourId, col::accent);
    setColour (juce::ToggleButton::tickDisabledColourId, col::mut);
    setColour (juce::ComboBox::backgroundColourId, col::field);
    setColour (juce::ComboBox::outlineColourId, col::line);
    setColour (juce::ComboBox::textColourId, col::ink);
    setColour (juce::ComboBox::arrowColourId, col::mut);
    setColour (juce::PopupMenu::backgroundColourId, col::panel2);
    setColour (juce::PopupMenu::textColourId, col::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent);
    setColour (juce::Label::textColourId, col::ink);
    setColour (juce::TextButton::buttonColourId, col::field);
    setColour (juce::TextButton::textColourOffId, col::ink);
    setColour (juce::TextButton::textColourOnId, juce::Colours::black);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto c = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float size = (float) juce::jmin (w, h) - 4.0f;
    const auto r = juce::Rectangle<float> (size, size).withCentre ({ x + w * 0.5f, y + h * 0.5f });
    const float rad = size * 0.5f, cx = r.getCentreX(), cy = r.getCentreY();
    const float ang = a0 + pos * (a1 - a0);
    const float thick = juce::jmax (2.5f, size * 0.09f);

    juce::Path track; track.addCentredArc (cx, cy, rad - thick * 0.5f, rad - thick * 0.5f, 0, a0, a1, true);
    g.setColour (col::field); g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const bool bip = (bool) s.getProperties()["bipolar"];
    const float from = bip ? (a0 + a1) * 0.5f : a0;
    juce::Path val; val.addCentredArc (cx, cy, rad - thick * 0.5f, rad - thick * 0.5f, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
    g.setColour (c); g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = rad - thick * 1.7f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3e47), cx, cy - kr, juce::Colour (0xff1a1c21), cx, cy + kr, false));
    g.fillEllipse (cx - kr, cy - kr, kr * 2, kr * 2);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawEllipse (cx - kr, cy - kr, kr * 2, kr * 2, 1.0f);

    if (s.getProperties()["showValue"])
    {
        g.setColour (col::ink);
        g.setFont (juce::FontOptions (kr * 0.95f, juce::Font::bold));
        g.drawText (juce::String ((int) std::lround (s.getValue())), r, juce::Justification::centred);
        return;
    }
    juce::Path p; p.addRoundedRectangle (-1.2f, -kr + 2.0f, 2.4f, kr * 0.55f, 1.2f);
    g.setColour (col::ink); g.fillPath (p, juce::AffineTransform::rotation (ang).translated (cx, cy));
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bgc, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    auto c = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : bgc;
    if (over) c = c.brighter (0.12f);
    if (down) c = c.darker (0.15f);
    g.setColour (c); g.fillRoundedRectangle (r, 5.0f);
    g.setColour (col::line); g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.findColour (b.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 1), juce::Justification::centred, 1);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return juce::FontOptions (juce::jmin (14.0f, h * 0.5f), juce::Font::bold);
}

juce::Label* LookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (juce::FontOptions (13.0f, juce::Font::bold));
    return l;
}

/* ---------- Knob ---------- */
Knob::Knob (juce::AudioProcessorValueTreeState& st, const juce::String& id, const juce::String& text, juce::Colour c, bool showValue, bool bipolar)
{
    slider.getProperties().set ("bipolar", bipolar);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setPopupDisplayEnabled (! showValue, true, nullptr);
    slider.setDoubleClickReturnValue (true, 0.0);
    slider.getProperties().set ("showValue", showValue);
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, slider);
    if (auto* p = st.getParameter (id))
        slider.setDoubleClickReturnValue (true, slider.proportionOfLengthToValue (p->getDefaultValue()));

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (11.0f));
    label.setMinimumHorizontalScale (0.7f);
    label.setColour (juce::Label::textColourId, col::mut);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    if (label.getText().isEmpty()) { slider.setBounds (r); return; }
    label.setBounds (r.removeFromBottom (15));
    slider.setBounds (r);
}

/* ---------- Kanalzug ---------- */
VoiceStrip::VoiceStrip (Trommel8Processor& p, int voice) : proc (p), v (voice)
{
    const auto c = voiceColour (v);
    for (int k = 0; k < kKnobs; ++k)
    {
        knobs.push_back (std::make_unique<Knob> (proc.apvts, Trommel8Processor::knobId (v, k), knobName (v, k), c, false, knobBipolar (v, k)));
        knobs.back()->slider.setTooltip (juce::String (voiceName (v)) + " " + knobLongName (v, k));
        addAndMakeVisible (*knobs.back());
    }
    pan = std::make_unique<Knob> (proc.apvts, Trommel8Processor::panId (v), "Pan", c.withAlpha (0.7f), false, true);
    level = std::make_unique<Knob> (proc.apvts, Trommel8Processor::levelId (v), "Volume", c.withAlpha (0.7f));
    addAndMakeVisible (*pan);
    addAndMakeVisible (*level);

    hit.setTooltip (juce::String ("Anspielen (MIDI-Note ") + juce::MidiMessage::getMidiNoteName (36 + v, true, true, 3) + ")");
    hit.onClick = [this] { proc.audition (v); };
    rnd.setTooltip (juce::String::fromUTF8 ("Zufälliger Klang für diesen Kanal (7 Klangregler)"));
    rnd.onClick = [this] { proc.randomizeSound (v); };
    for (auto* b : { &hit, &rnd }) addAndMakeVisible (*b);

    if (isHat (v))
    {
        open.setClickingTogglesState (true);
        open.setColour (juce::TextButton::buttonOnColourId, c);
        open.setTooltip (juce::String::fromUTF8 ("An: Sequencer und Note spielen die offene Hi-Hat (Decay-Regler). Aus: geschlossen (kurz). "
                                                 "Die Note drei Halbtöne höher spielt immer offen."));
        openAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, Trommel8Processor::openId (v), open);
        addAndMakeVisible (open);
    }
}

void VoiceStrip::decay()
{
    if (led > 0.0f) { led = juce::jmax (0.0f, led - 0.12f); repaint (getLocalBounds().removeFromTop (30)); }
}

void VoiceStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    g.setColour (col::panel); g.fillRoundedRectangle (r, 8.0f);
    const auto c = voiceColour (v);
    g.setColour (c); g.fillRoundedRectangle (r.withHeight (3.0f).reduced (10.0f, 0.0f), 1.5f);

    auto head = getLocalBounds().reduced (10, 0).withTrimmedTop (9).withHeight (20);
    g.setColour (c.withAlpha (0.25f + 0.75f * led));
    g.fillEllipse (head.removeFromLeft (10).withSizeKeepingCentre (9, 9).toFloat());
    head.removeFromLeft (6);
    g.setColour (col::ink);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (juce::String (v + 1) + "  " + voiceName (v), head, juce::Justification::centredLeft);
}

void VoiceStrip::resized()
{
    auto r = getLocalBounds().reduced (8, 6);
    r.removeFromTop (24);
    auto btns = r.removeFromTop (22);
    const int bw = (btns.getWidth() - 8) / 3;
    hit.setBounds (btns.removeFromLeft (bw)); btns.removeFromLeft (4);
    rnd.setBounds (btns.removeFromLeft (bw)); btns.removeFromLeft (4);
    if (isHat (v)) open.setBounds (btns.removeFromLeft (bw));
    r.removeFromTop (4);

    // 3 x 3: sieben Klangregler, dann Pan und Volume
    std::vector<Knob*> all;
    for (auto& k : knobs) all.push_back (k.get());
    all.push_back (pan.get());
    all.push_back (level.get());
    const int rowH = r.getHeight() / 3, colW = r.getWidth() / 3;
    for (size_t i = 0; i < all.size(); ++i)
        all[i]->setBounds (r.getX() + (int) (i % 3) * colW, r.getY() + (int) (i / 3) * rowH, colW, rowH);
}

/* ---------- Spur-Steuerung ---------- */
TrackControls::TrackControls (Trommel8Processor& p, int voice) : proc (p), v (voice)
{
    mute.setClickingTogglesState (true);
    solo.setClickingTogglesState (true);
    mute.setColour (juce::TextButton::buttonOnColourId, col::mute);
    solo.setColour (juce::TextButton::buttonOnColourId, col::solo);
    mute.setTooltip ("Mute");
    solo.setTooltip ("Solo");
    rnd.setTooltip (juce::String::fromUTF8 ("Zufälliges Muster für diese Spur"));
    clr.setTooltip (juce::String::fromUTF8 ("Spur löschen"));
    muteAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, Trommel8Processor::muteId (v), mute);
    soloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, Trommel8Processor::soloId (v), solo);
    rnd.onClick = [this] { proc.randomize (v); };
    clr.onClick = [this] { proc.clear (v); };
    len = std::make_unique<Knob> (proc.apvts, Trommel8Processor::lenId (v), "", voiceColour (v), true);
    len->slider.setTooltip (juce::String::fromUTF8 ("Steplänge dieser Spur (1–16)"));
    for (auto* b : { &mute, &solo, &rnd, &clr }) addAndMakeVisible (*b);
    addAndMakeVisible (*len);
}

void TrackControls::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (voiceColour (v));
    g.fillRoundedRectangle (r.removeFromLeft (4).reduced (0, 6).toFloat(), 2.0f);
    g.setColour (col::ink);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (voiceName (v), r.withTrimmedLeft (8).withWidth (74), juce::Justification::centredLeft);
}

void TrackControls::resized()
{
    auto r = getLocalBounds().reduced (0, 3);
    r.removeFromLeft (84);
    const int b = 30;
    mute.setBounds (r.removeFromLeft (b)); r.removeFromLeft (3);
    solo.setBounds (r.removeFromLeft (b)); r.removeFromLeft (6);
    rnd.setBounds (r.removeFromLeft (44)); r.removeFromLeft (3);
    clr.setBounds (r.removeFromLeft (40)); r.removeFromLeft (6);
    len->setBounds (r.removeFromLeft (juce::jmax (26, r.getHeight() + 4)));
}

/* ---------- Step-Raster ---------- */
bool StepGrid::cellAt (juce::Point<int> p, int& row, int& col) const
{
    if (! getLocalBounds().contains (p)) return false;
    row = juce::jlimit (0, kVoices - 1, p.y / juce::jmax (1, rowHeight()));
    col = juce::jlimit (0, kSteps - 1, (int) ((float) p.x / ((float) getWidth() / kSteps)));
    return true;
}

void StepGrid::apply (int row, int col)
{
    uint32_t b = proc.getBits (row);
    const uint32_t on = 1u << col, acc = 1u << (16 + col);
    switch (dragMode)
    {
        case 1: b |= on; break;
        case 2: b &= ~(on | acc); break;
        case 3: b |= on | acc; break;
        case 4: b &= ~acc; break;
        default: break;
    }
    proc.setBits (row, b);
    repaint();
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    int row, c;
    if (! cellAt (e.getPosition(), row, c)) return;
    const uint32_t b = proc.getBits (row);
    const bool accentMode = e.mods.isPopupMenu() || e.mods.isShiftDown() || e.mods.isAltDown();
    if (accentMode) dragMode = stepAcc (b, c) ? 4 : 3;
    else            dragMode = stepOn (b, c) ? 2 : 1;
    dragRow = row;
    apply (row, c);
}

void StepGrid::mouseDrag (const juce::MouseEvent& e)
{
    int row, c;
    if (dragRow < 0 || ! cellAt (e.getPosition(), row, c)) return;
    apply (dragRow, c);
}

void StepGrid::paint (juce::Graphics& g)
{
    const float cw = (float) getWidth() / kSteps;
    const int rh = rowHeight();
    const long long tick = proc.lastTick.load();
    const bool running = proc.transportRunning.load() && tick >= 0;

    for (int v = 0; v < kVoices; ++v)
    {
        const auto c = voiceColour (v);
        const uint32_t b = proc.getBits (v);
        const int len = proc.trackLength (v);
        const int cur = running ? stepFor (tick, len) : -1;
        for (int s = 0; s < kSteps; ++s)
        {
            auto r = juce::Rectangle<float> (s * cw, (float) (v * rh), cw, (float) rh).reduced (2.5f, 3.0f);
            if (s % 4 == 0 && s > 0) r = r.withTrimmedLeft (2.0f);
            const bool inLen = s < len;
            juce::Colour fill = (s / 4) % 2 == 0 ? col::field : col::panel2;
            if (stepOn (b, s)) fill = c;   // jeder Step voll farbig; Akzent = weißer Punkt + Rahmen
            if (! inLen) fill = fill.withMultipliedAlpha (0.28f);
            g.setColour (fill);
            g.fillRoundedRectangle (r, 4.0f);
            if (stepOn (b, s) && stepAcc (b, s) && inLen)
            {
                g.setColour (juce::Colours::white.withAlpha (0.9f));
                g.fillEllipse (r.withSizeKeepingCentre (6.0f, 6.0f).translated (0, r.getHeight() * 0.22f));
                g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 1.2f);
            }
            if (s == cur)
            {
                g.setColour (juce::Colours::white.withAlpha (stepOn (b, s) ? 0.55f : 0.22f));
                g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 2.0f);
            }
        }
    }
}

/* ---------- Presets ---------- */
PresetBar::PresetBar (Trommel8Processor& p) : proc (p)
{
    prev.setTooltip ("Vorheriges Preset");
    next.setTooltip (juce::String::fromUTF8 ("Nächstes Preset"));
    name.setTooltip (juce::String::fromUTF8 ("Preset wählen: 200 Werks-Presets in 10 Genres und deine eigenen"));
    save.setTooltip (juce::String::fromUTF8 ("Aktuellen Klang und alle Muster als eigenes Preset speichern"));
    del.setTooltip (juce::String::fromUTF8 ("Eigenes Preset löschen"));
    init.setTooltip ("Grundeinstellung laden");
    prev.onClick = [this] { rebuild(); const int i = currentIndex(); load (i <= 0 ? (int) entries.size() - 1 : i - 1); };
    next.onClick = [this] { rebuild(); const int i = currentIndex(); load (i < 0 || i + 1 >= (int) entries.size() ? 0 : i + 1); };
    name.onClick = [this] { showMenu(); };
    save.onClick = [this] { askSave(); };
    del.onClick = [this] { deleteCurrent(); };
    init.onClick = [this] { proc.applyPreset (t8::initPreset()); refreshLabel(); };
    name.setColour (juce::TextButton::buttonColourId, col::panel2);
    for (auto* b : { &prev, &next, &name, &save, &del, &init }) addAndMakeVisible (*b);
    rebuild();
    refreshLabel();
}

void PresetBar::rebuild()
{
    entries.clear();
    const auto& f = t8::factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i)
        entries.push_back ({ juce::String::fromUTF8 (f[(size_t) i].genre.c_str()), juce::String::fromUTF8 (f[(size_t) i].name.c_str()), i, {} });
    for (auto& file : proc.userPresetFiles())
        entries.push_back ({ "Eigene", file.getFileNameWithoutExtension(), -1, file });
}

int PresetBar::currentIndex() const
{
    for (int i = 0; i < (int) entries.size(); ++i)
        if (entries[(size_t) i].genre == proc.presetGenre && entries[(size_t) i].name == proc.presetName) return i;
    return -1;
}

void PresetBar::load (int index)
{
    if (index < 0 || index >= (int) entries.size()) return;
    const auto& e = entries[(size_t) index];
    if (e.factory >= 0) proc.applyPreset (t8::factoryPresets()[(size_t) e.factory]);
    else
    {
        t8::PresetData p;
        if (! Trommel8Processor::readPresetFile (e.file, p)) return;
        p.name = e.name.toStdString();
        proc.applyPreset (p);
    }
    refreshLabel();
}

void PresetBar::refreshLabel()
{
    const auto g = proc.presetGenre, n = proc.presetName;
    name.setButtonText (g == "Init" ? n : g + "  /  " + n);
    del.setEnabled (g == "Eigene");
}

void PresetBar::showMenu()
{
    rebuild();
    juce::PopupMenu menu;
    const int cur = currentIndex();
    juce::StringArray genresOrder;
    for (auto& g : t8::genreNames()) genresOrder.add (juce::String::fromUTF8 (g.c_str()));
    genresOrder.add ("Eigene");
    for (auto& g : genresOrder)
    {
        juce::PopupMenu sub;
        bool ticked = false;
        for (int i = 0; i < (int) entries.size(); ++i)
            if (entries[(size_t) i].genre == g)
            {
                sub.addItem (i + 1, entries[(size_t) i].name, true, i == cur);
                ticked = ticked || i == cur;
            }
        if (g == "Eigene" && sub.getNumItems() == 0) sub.addItem (-1, "(noch keine – mit \"Speichern\" anlegen)", false);
        menu.addSubMenu (g == "Eigene" ? juce::String ("Eigene Presets") : g, sub, true, nullptr, ticked);
    }
    menu.addSeparator();
    menu.addItem (100000, juce::String::fromUTF8 ("Ordner mit eigenen Presets öffnen"));
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&name),
                        [safe = juce::Component::SafePointer<PresetBar> (this)] (int r)
                        {
                            if (! safe || r == 0) return;
                            if (r == 100000)
                            {
                                auto d = Trommel8Processor::userPresetDir();
                                d.createDirectory();
                                d.revealToUser();
                                return;
                            }
                            safe->load (r - 1);
                        });
}

void PresetBar::askSave()
{
    auto* w = new juce::AlertWindow ("Preset speichern", juce::String::fromUTF8 ("Name für dein Preset (gleicher Name überschreibt):"),
                                     juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.presetGenre == "Eigene" ? proc.presetName : juce::String(), "Name:");
    w->addButton ("Speichern", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Abbrechen", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<PresetBar> (this), w] (int result)
        {
            if (! safe || result != 1) return;
            const auto n = w->getTextEditorContents ("name");
            const auto f = safe->proc.saveUserPreset (n);
            if (f == juce::File())
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Preset speichern",
                                                        juce::String::fromUTF8 ("Konnte nicht gespeichert werden (Name leer oder keine Schreibrechte)."));
            safe->rebuild();
            safe->refreshLabel();
        }), true);
}

void PresetBar::deleteCurrent()
{
    rebuild();
    const int i = currentIndex();
    if (i < 0 || entries[(size_t) i].factory >= 0) return;
    const auto file = entries[(size_t) i].file;
    juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, juce::String::fromUTF8 ("Preset löschen"),
        juce::String::fromUTF8 ("\"") + entries[(size_t) i].name + juce::String::fromUTF8 ("\" wirklich löschen?"),
        juce::String::fromUTF8 ("Löschen"), "Abbrechen", this,
        juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<PresetBar> (this), file] (int r)
        {
            if (! safe || r != 1) return;
            file.deleteFile();
            safe->proc.presetName = safe->proc.presetName + juce::String::fromUTF8 (" (gelöscht)");
            safe->rebuild();
            safe->refreshLabel();
        }));
}

void PresetBar::paint (juce::Graphics& g)
{
    g.setColour (col::mut);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("PRESET", getLocalBounds().removeFromLeft (64), juce::Justification::centredLeft);
}

void PresetBar::resized()
{
    auto r = getLocalBounds().reduced (0, 4);
    r.removeFromLeft (64);
    prev.setBounds (r.removeFromLeft (34)); r.removeFromLeft (4);
    name.setBounds (r.removeFromLeft (360)); r.removeFromLeft (4);
    next.setBounds (r.removeFromLeft (34)); r.removeFromLeft (14);
    save.setBounds (r.removeFromLeft (100)); r.removeFromLeft (6);
    del.setBounds (r.removeFromLeft (90)); r.removeFromLeft (6);
    init.setBounds (r.removeFromLeft (60));
}

/* ---------- Export ---------- */
void DragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (col::accent.withAlpha (hover ? 0.32f : 0.18f));
    g.fillRoundedRectangle (r, r.getHeight() / 2);
    juce::Path border; border.addRoundedRectangle (r, r.getHeight() / 2);
    juce::Path dashed; const float dl[] = { 5.0f, 4.0f };
    juce::PathStrokeType (1.4f).createDashedStroke (dashed, border, dl, 2);
    g.setColour (col::accent); g.fillPath (dashed);
    const float cx = r.getX() + 22, cy = r.getCentreY();
    juce::Path a; a.startNewSubPath (cx, cy - 7); a.lineTo (cx, cy + 6);
    a.startNewSubPath (cx - 5, cy + 1); a.lineTo (cx, cy + 6); a.lineTo (cx + 5, cy + 1);
    g.strokePath (a, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col::ink);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawFittedText (text, getLocalBounds().withTrimmedLeft (38).withTrimmedRight (10), juce::Justification::centredLeft, 1);
}

void DragTile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 5 || ! prepare) return;
    dragging = true;
    const auto files = prepare();
    if (files.isEmpty()) return;
    juce::StringArray paths;
    for (auto& f : files) paths.add (f.getFullPathName());
    juce::DragAndDropContainer::performExternalDragDropOfFiles (paths, false, this);
}

void DragTile::mouseUp (const juce::MouseEvent&)
{
    if (! dragging && clicked) clicked();
    dragging = false;
}

ExportBar::ExportBar (Trommel8Processor& p) : proc (p)
{
    const int opts[] = { 1, 2, 4, 8, 16, 32 };
    for (int o : opts) bars.addItem (juce::String (o) + (o == 1 ? " Takt" : " Takte"), o);
    bars.setSelectedId (4, juce::dontSendNotification);
    addAndMakeVisible (bars);

    mix.setToggleState (true, juce::dontSendNotification);
    mix.setTooltip (juce::String::fromUTF8 ("Zusätzlich die Summe aller Spuren als eigene Datei"));
    respect.setTooltip (juce::String::fromUTF8 ("Aus: alle Spuren mit Noten werden exportiert. An: nur hörbare Spuren."));
    addAndMakeVisible (mix);
    addAndMakeVisible (respect);

    folder.onClick = [this] { auto f = prepareFiles(); if (! f.isEmpty()) f.getFirst().revealToUser(); };
    addAndMakeVisible (folder);

    status.setFont (juce::FontOptions (12.0f));
    status.setColour (juce::Label::textColourId, col::mut);
    status.setText (juce::String::fromUTF8 ("Fläche auf Ableton ziehen: jede Spur wird eine eigene WAV (nahtlos loopbar)"), juce::dontSendNotification);
    addAndMakeVisible (status);

    drag.prepare = [this] { return prepareFiles(); };
    drag.clicked = [this] { prepareFiles(); };
    drag.setTooltip ("In Ableton ziehen. In der Arrangement-Ansicht beim Loslassen Cmd halten, "
                     "damit jede Datei auf eine eigene Spur kommt.");
    addAndMakeVisible (drag);
}

juce::Array<juce::File> ExportBar::prepareFiles()
{
    Trommel8Processor::ExportOptions o;
    o.bars = juce::jmax (1, bars.getSelectedId());
    o.includeMix = mix.getToggleState();
    o.respectMuteSolo = respect.getToggleState();
    const auto key = proc.exportKey (o);
    bool ok = key == lastKey && ! lastFiles.isEmpty();
    for (auto& f : lastFiles) ok = ok && f.existsAsFile();
    if (ok) return lastFiles;

    status.setText (juce::String::fromUTF8 ("Rendere …"), juce::dontSendNotification);
    juce::String info;
    lastFiles = proc.renderExport (o, info);
    lastKey = key;
    status.setText (lastFiles.isEmpty() ? juce::String (juce::String::fromUTF8 ("Nichts exportiert – keine Spur mit Noten?"))
                                        : info + juce::String::fromUTF8 (" – bereit zum Ziehen"), juce::dontSendNotification);
    return lastFiles;
}

void ExportBar::paint (juce::Graphics& g)
{
    g.fillAll (col::panel);
    g.setColour (col::line); g.fillRect (0, 0, getWidth(), 1);
}

void ExportBar::resized()
{
    auto r = getLocalBounds().reduced (14, 0);
    const int h = 34;
    auto row = r.withSizeKeepingCentre (r.getWidth(), h);
    drag.setBounds (row.removeFromLeft (330)); row.removeFromLeft (12);
    bars.setBounds (row.removeFromLeft (100).reduced (0, 3)); row.removeFromLeft (10);
    mix.setBounds (row.removeFromLeft (110));
    respect.setBounds (row.removeFromLeft (160)); row.removeFromLeft (6);
    folder.setBounds (row.removeFromLeft (130).reduced (0, 2)); row.removeFromLeft (12);
    status.setBounds (row);
    status.setVisible (row.getWidth() > 120);
}
} // namespace t8ui

/* ---------- Editor ---------- */
Trommel8Editor::Trommel8Editor (Trommel8Processor& p)
    : AudioProcessorEditor (&p), proc (p), grid (p), presetBar (p), exportBar (p)
{
    setLookAndFeel (&lnf);

    play.setClickingTogglesState (true);
    play.setColour (juce::TextButton::buttonOnColourId, t8ui::col::accent);
    play.setToggleState (proc.playInternal.load(), juce::dontSendNotification);
    play.onClick = [this] { proc.playInternal.store (play.getToggleState()); };
    play.setTooltip (juce::String::fromUTF8 ("Interner Start/Stopp. Mit Host Sync läuft der Sequencer automatisch mit Ableton."));
    addAndMakeVisible (play);

    syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "hostsync", sync);
    sync.setTooltip ("An: folgt Tempo, Start/Stopp und Taktposition der DAW");
    addAndMakeVisible (sync);

    tempo.setSliderStyle (juce::Slider::LinearBar);
    tempo.setTextValueSuffix (" BPM");
    tempo.setColour (juce::Slider::trackColourId, t8ui::col::accent.withAlpha (0.35f));
    tempo.setColour (juce::Slider::backgroundColourId, t8ui::col::field);
    tempoAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "bpm", tempo);
    tempo.setNumDecimalPlacesToDisplay (1);
    tempo.setTooltip ("Internes Tempo (Standalone oder Host Sync aus)");
    addAndMakeVisible (tempo);

    swing  = std::make_unique<t8ui::Knob> (proc.apvts, "swing", "Swing", t8ui::col::accent);
    accent = std::make_unique<t8ui::Knob> (proc.apvts, "accent", "Accent", t8ui::col::accent);
    accent->slider.setTooltip (juce::String::fromUTF8 ("Wie viel lauter Akzent-Steps sind (normale Steps spielen immer voll)"));
    master = std::make_unique<t8ui::Knob> (proc.apvts, "master", "Master", t8ui::col::accent);
    for (auto* k : { swing.get(), accent.get(), master.get() }) addAndMakeVisible (*k);

    rndAll.onClick = [this] { proc.randomizeAll(); };
    rndAll.setTooltip (juce::String::fromUTF8 ("Würfelt alle Muster und alle Klangregler neu (Volume, Pan, Mute/Solo und Längen bleiben)"));
    clrAll.setTooltip (juce::String::fromUTF8 ("Löscht alle Muster"));
    chokeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "hatchoke", choke);
    choke.setTooltip (juce::String::fromUTF8 ("Hi-Hat 1 würgt eine klingende offene Hi-Hat 2 ab"));
    addAndMakeVisible (choke);
    clrAll.onClick = [this] { for (int v = 0; v < kVoices; ++v) proc.clear (v); };
    addAndMakeVisible (rndAll);
    addAndMakeVisible (clrAll);

    clockInfo.setFont (juce::FontOptions (12.0f));
    clockInfo.setColour (juce::Label::textColourId, t8ui::col::mut);
    addAndMakeVisible (clockInfo);

    for (int v = 0; v < kVoices; ++v)
    {
        strips.push_back (std::make_unique<t8ui::VoiceStrip> (proc, v));
        addAndMakeVisible (*strips.back());
        tracks.push_back (std::make_unique<t8ui::TrackControls> (proc, v));
        addAndMakeVisible (*tracks.back());
    }
    grid.setTooltip (juce::String::fromUTF8 ("Klick: Step an/aus · Shift-, Alt- oder Rechtsklick: Akzent · Ziehen malt"));
    addAndMakeVisible (grid);
    addAndMakeVisible (presetBar);
    addAndMakeVisible (exportBar);

    setResizable (true, true);
    setResizeLimits (1200, 840, 2100, 1440);
    setSize (1320, 920);
    startTimerHz (30);
}

Trommel8Editor::~Trommel8Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Trommel8Editor::paint (juce::Graphics& g)
{
    g.fillAll (t8ui::col::bg);
    auto h = headerArea.reduced (16, 0);
    g.setColour (t8ui::col::ink);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("TROMMEL-8", h.removeFromLeft (170), juce::Justification::centredLeft);
    g.setColour (t8ui::col::mut);
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("8-Kanal Analog-Drumsynth", h.removeFromLeft (170), juce::Justification::centredLeft);

    g.setColour (t8ui::col::panel);
    g.fillRoundedRectangle (seqArea.toFloat().reduced (3.0f, 0.0f), 8.0f);

    // Step-Nummern über dem Raster
    const auto gb = grid.getBounds();
    const float cw = (float) gb.getWidth() / kSteps;
    g.setFont (juce::FontOptions (11.0f));
    for (int s = 0; s < kSteps; ++s)
    {
        g.setColour (s % 4 == 0 ? t8ui::col::ink : t8ui::col::mut);
        g.drawText (juce::String (s + 1), juce::Rectangle<float> (gb.getX() + s * cw, (float) gb.getY() - 18.0f, cw, 16.0f),
                    juce::Justification::centred);
    }
    g.setColour (t8ui::col::mut);
    g.drawText (juce::String::fromUTF8 ("SPUR   MUTE SOLO   RANDOM   LÄNGE"), seqArea.getX() + 14, gb.getY() - 18, 300, 16, juce::Justification::centredLeft);
}

void Trommel8Editor::resized()
{
    auto r = getLocalBounds();
    exportBar.setBounds (r.removeFromBottom (58));
    headerArea = r.removeFromTop (64);
    presetArea = r.removeFromTop (40);
    presetBar.setBounds (presetArea.reduced (26, 0));
    r.reduce (10, 0);
    stripArea = r.removeFromTop ((int) (r.getHeight() * 0.52f));
    r.removeFromTop (8);
    seqArea = r.withTrimmedBottom (8);

    // Kopfzeile
    {
        auto h = headerArea.reduced (16, 10);
        h.removeFromLeft (350);
        auto rightSide = h.removeFromRight (250);
        clrAll.setBounds (rightSide.removeFromRight (120).reduced (0, 6));
        rightSide.removeFromRight (8);
        rndAll.setBounds (rightSide.removeFromRight (120).reduced (0, 6));
        play.setBounds (h.removeFromLeft (80).reduced (0, 4)); h.removeFromLeft (10);
        tempo.setBounds (h.removeFromLeft (120).reduced (0, 8)); h.removeFromLeft (10);
        sync.setBounds (h.removeFromLeft (100));
        choke.setBounds (h.removeFromLeft (104)); h.removeFromLeft (4);
        for (auto* k : { swing.get(), accent.get(), master.get() }) k->setBounds (h.removeFromLeft (56));
        h.removeFromLeft (8);
        clockInfo.setBounds (h);
    }

    // Kanalzüge
    const int sw = stripArea.getWidth() / kVoices;
    for (int v = 0; v < kVoices; ++v)
        strips[(size_t) v]->setBounds (stripArea.getX() + v * sw, stripArea.getY(), sw, stripArea.getHeight());

    // Sequencer
    auto s = seqArea.reduced (12, 8);
    s.removeFromTop (20);
    auto left = s.removeFromLeft (290);
    s.removeFromLeft (8);
    const int rh = s.getHeight() / kVoices;
    grid.setBounds (s.withHeight (rh * kVoices));
    for (int v = 0; v < kVoices; ++v)
        tracks[(size_t) v]->setBounds (left.getX(), left.getY() + v * rh, left.getWidth(), rh);
}

void Trommel8Editor::timerCallback()
{
    const uint32_t hits = proc.hitFlags.exchange (0);
    for (int v = 0; v < kVoices; ++v)
    {
        if ((hits >> v) & 1u) strips[(size_t) v]->flash();
        strips[(size_t) v]->decay();
    }
    grid.repaint();

    if (++labelTick % 15 == 0) presetBar.refreshLabel();
    if (play.getToggleState() != proc.playInternal.load())
        play.setToggleState (proc.playInternal.load(), juce::dontSendNotification);

    juce::String info;
    const bool syncOn = sync.getToggleState() && ! proc.isStandalone();
    if (proc.transportRunning.load() && syncOn && ! proc.playInternal.load())
        info = juce::String::fromUTF8 ("läuft mit Host · ") + juce::String (proc.hostBpm.load(), 1) + " BPM";
    else if (proc.transportRunning.load())
        info = juce::String::fromUTF8 ("läuft · ") + juce::String (syncOn && proc.hostBpm.load() > 0 && ! proc.playInternal.load() ? proc.hostBpm.load() : (double) tempo.getValue(), 1) + " BPM";
    else
        info = syncOn ? "wartet auf Host-Start" : "gestoppt";
    if (clockInfo.getText() != info) clockInfo.setText (info, juce::dontSendNotification);
}
