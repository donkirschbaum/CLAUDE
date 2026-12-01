// Ritmo – Editor.
#include "PluginEditor.h"
#include "BinaryData.h"

namespace col
{
    const juce::Colour bg (0xff0f131a), line (0x1affffff), ink (0xfff3f5f9), mut (0xff8c96a8), coral (0xffff5b4a), field (0xff151a23);
}

/* ---------- Drag-Fläche ---------- */
void DragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    g.setColour (col::coral.withAlpha (hover ? .28f : .16f));
    g.fillRoundedRectangle (r, r.getHeight() / 2);
    juce::Path border; border.addRoundedRectangle (r, r.getHeight() / 2);
    juce::Path dashed; const float dl[] = { 5.f, 4.f };
    juce::PathStrokeType (1.4f).createDashedStroke (dashed, border, dl, 2);
    g.setColour (col::coral); g.fillPath (dashed);
    // Pfeil-Symbol
    const float cx = r.getX() + 22, cy = r.getCentreY();
    juce::Path a; a.startNewSubPath (cx, cy - 7); a.lineTo (cx, cy + 6);
    a.startNewSubPath (cx - 5, cy + 1); a.lineTo (cx, cy + 6); a.lineTo (cx + 5, cy + 1);
    g.strokePath (a, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col::ink);
    g.setFont (juce::FontOptions (14.f, juce::Font::bold));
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

/* ---------- Export-Leiste ---------- */
ExportBar::ExportBar (RitmoProcessor& p) : proc (p)
{
    title.setText ("Audio-Export", juce::dontSendNotification);
    title.setFont (juce::FontOptions (14.f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, col::ink);
    addAndMakeVisible (title);

    const int opts[] = { 1, 2, 4, 8, 16, 32 };
    for (int i = 0; i < 6; ++i) bars.addItem (juce::String (opts[i]) + (opts[i] == 1 ? " Takt" : " Takte"), opts[i]);
    bars.setSelectedId (4, juce::dontSendNotification);
    bars.setColour (juce::ComboBox::backgroundColourId, col::field);
    bars.setColour (juce::ComboBox::outlineColourId, col::line);
    bars.setColour (juce::ComboBox::textColourId, col::ink);
    bars.setColour (juce::ComboBox::arrowColourId, col::mut);
    addAndMakeVisible (bars);

    for (auto* t : { &fill, &stems })
    {
        t->setColour (juce::ToggleButton::textColourId, col::ink);
        t->setColour (juce::ToggleButton::tickColourId, col::coral);
        t->setColour (juce::ToggleButton::tickDisabledColourId, col::mut);
        addAndMakeVisible (*t);
    }
    stems.setTooltip ("Jedes Instrument als eigene WAV-Datei, plus Hall");

    folder.setColour (juce::TextButton::buttonColourId, col::field);
    folder.setColour (juce::TextButton::textColourOffId, col::ink);
    folder.onClick = [this]
    {
        auto files = prepareFiles();
        if (! files.isEmpty()) files.getFirst().revealToUser();
    };
    addAndMakeVisible (folder);

    status.setColour (juce::Label::textColourId, col::mut);
    status.setFont (juce::FontOptions (12.f));
    status.setText ("Ziehen rendert den aktuellen Groove als WAV (nahtlos loopbar)", juce::dontSendNotification);
    addAndMakeVisible (status);

    drag.prepare = [this] { return prepareFiles(); };
    drag.clicked = [this] { prepareFiles(); };
    addAndMakeVisible (drag);
}

RitmoProcessor::ExportOptions ExportBar::options() const
{
    RitmoProcessor::ExportOptions o;
    o.bars = juce::jmax (1, bars.getSelectedId());
    o.fill = fill.getToggleState();
    o.stems = stems.getToggleState();
    return o;
}

juce::Array<juce::File> ExportBar::prepareFiles()
{
    const auto o = options();
    const auto key = proc.exportKey (o);
    bool ok = key == lastKey && ! lastFiles.isEmpty();
    for (auto& f : lastFiles) ok = ok && f.existsAsFile();
    if (ok) return lastFiles;

    status.setText ("Rendere ...", juce::dontSendNotification);
    juce::String info;
    lastFiles = proc.renderExport (o, info);
    lastKey = key;
    status.setText (lastFiles.isEmpty() ? juce::String ("Export fehlgeschlagen (Schreibrechte?)")
                                        : info + " – bereit, in die DAW ziehen", juce::dontSendNotification);
    return lastFiles;
}

void ExportBar::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    g.setColour (col::line);
    g.fillRect (0, 0, getWidth(), 1);
}

void ExportBar::resized()
{
    auto r = getLocalBounds().reduced (14, 0).withTrimmedTop (1);
    const int h = 32, y = (r.getHeight() - h) / 2 + r.getY();
    auto row = juce::Rectangle<int> (r.getX(), y, r.getWidth(), h);
    title.setBounds (row.removeFromLeft (98));
    bars.setBounds (row.removeFromLeft (104)); row.removeFromLeft (10);
    fill.setBounds (row.removeFromLeft (118));
    stems.setBounds (row.removeFromLeft (118)); row.removeFromLeft (8);
    drag.setBounds (row.removeFromLeft (232)); row.removeFromLeft (10);
    folder.setBounds (row.removeFromLeft (128)); row.removeFromLeft (12);
    status.setBounds (row);
    status.setVisible (row.getWidth() > 120);
}

/* ---------- Editor ---------- */
RitmoEditor::RitmoEditor (RitmoProcessor& p)
    : AudioProcessorEditor (&p), proc (p), exportBar (p)
{
    auto options = juce::WebBrowserComponent::Options {}
        .withBackend (juce::WebBrowserComponent::Options::Backend::defaultBackend)
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const juce::String& url) { return getResource (url); })
        .withEventListener ("ritmo", [this] (const juce::var& m)
        {
            if (m["t"].toString() == "ready") { ready = true; emit (proc.restoreState()); return; }
            proc.handleUI (m);
        });

    web = std::make_unique<juce::WebBrowserComponent> (options);
    addAndMakeVisible (*web);
    addAndMakeVisible (exportBar);
    web->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable (true, true);
    setResizeLimits (900, 560, 1900, 1600);
    setSize (1180, 900);
    startTimerHz (30);
}

RitmoEditor::~RitmoEditor() { stopTimer(); }

void RitmoEditor::resized()
{
    auto r = getLocalBounds();
    exportBar.setBounds (r.removeFromBottom (56));
    if (web) web->setBounds (r);
}

std::optional<juce::WebBrowserComponent::Resource> RitmoEditor::getResource (const juce::String& url)
{
    const auto path = url.fromFirstOccurrenceOf (juce::WebBrowserComponent::getResourceProviderRoot(), false, false);
    if (path.isEmpty() || path == "/" || path.startsWith ("index"))
    {
        juce::WebBrowserComponent::Resource r;
        r.data.resize ((size_t) BinaryData::index_htmlSize);
        std::memcpy (r.data.data(), BinaryData::index_html, r.data.size());
        r.mimeType = "text/html";
        return r;
    }
    return std::nullopt;
}

void RitmoEditor::emit (const juce::var& m)
{
    if (web) web->emitEventIfBrowserIsVisible ("native", m);
}

void RitmoEditor::timerCallback()
{
    if (! ready) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("t", "tick");
    o->setProperty ("s", proc.currentStep());
    o->setProperty ("lit", (int) proc.takeLit());
    o->setProperty ("playing", proc.transportPlaying.load());
    o->setProperty ("hb", proc.hostBpm.load());
    o->setProperty ("host", proc.host.load());
    o->setProperty ("sw", proc.swapCount());
    o->setProperty ("fa", proc.fillPending());
    emit (juce::var (o));
}
