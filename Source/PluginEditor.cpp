// Shruthi XT editor. GPL v3.0.
#include "PluginEditor.h"
#include "BinaryData.h"

namespace col
{
    const juce::Colour bg (0xff111214), line (0x22ffffff), ink (0xffe8e4da), mut (0xff8f8b82), red (0xffe8432e), field (0xff232427);
}

/* ---------- drag tile ---------- */
void DragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    g.setColour (col::red.withAlpha (hover ? .30f : .16f));
    g.fillRoundedRectangle (r, r.getHeight() / 2);
    juce::Path border; border.addRoundedRectangle (r, r.getHeight() / 2);
    juce::Path dashed; const float dl[] = { 5.f, 4.f };
    juce::PathStrokeType (1.4f).createDashedStroke (dashed, border, dl, 2);
    g.setColour (col::red); g.fillPath (dashed);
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

/* ---------- export bar ---------- */
ExportBar::ExportBar (ShruthiProcessor& p) : proc (p)
{
    title.setText ("Jam als Audio", juce::dontSendNotification);
    title.setFont (juce::FontOptions (14.f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, col::ink);
    addAndMakeVisible (title);
    for (int b = 0; b <= 16; ++b) bars.addItem (juce::String (b) + (b == 1 ? " Takt" : " Takte"), b + 1);
    for (int s = 0; s <= 15; ++s) sixteenths.addItem (s == 0 ? juce::String ("+ 0/16") : "+ " + juce::String (s) + "/16", s + 1);
    bars.setSelectedId (4 + 1, juce::dontSendNotification);
    sixteenths.setSelectedId (1, juce::dontSendNotification);
    auto clampLen = [this] {
        // 1/16 .. 16 bars
        if (bars.getSelectedId() - 1 >= 16) sixteenths.setSelectedId (1, juce::dontSendNotification);
        if (lengthInSixteenths() < 1) sixteenths.setSelectedId (2, juce::dontSendNotification);
    };
    bars.onChange = clampLen; sixteenths.onChange = clampLen;
    for (auto* cb : { &bars, &sixteenths })
    {
        cb->setColour (juce::ComboBox::backgroundColourId, col::field);
        cb->setColour (juce::ComboBox::outlineColourId, col::line);
        cb->setColour (juce::ComboBox::textColourId, col::ink);
        cb->setColour (juce::ComboBox::arrowColourId, col::mut);
        addAndMakeVisible (*cb);
    }
    bars.setTooltip ("ganze Takte (4/4)");
    sixteenths.setTooltip ("zusaetzliche Sechzehntel, z. B. 5/16 oder 9 Takte + 3/16");
    folder.setColour (juce::TextButton::buttonColourId, col::field);
    folder.setColour (juce::TextButton::textColourOffId, col::ink);
    folder.onClick = [this] { auto files = prepareFiles(); if (! files.isEmpty()) files.getFirst().revealToUser(); };
    addAndMakeVisible (folder);
    status.setColour (juce::Label::textColourId, col::mut);
    status.setFont (juce::FontOptions (12.f));
    status.setText ("Ziehen rendert den laufenden Jam im Projekttempo als WAV (nahtlos loopbar)", juce::dontSendNotification);
    addAndMakeVisible (status);
    drag.prepare = [this] { return prepareFiles(); };
    drag.clicked = [this] { prepareFiles(); };
    addAndMakeVisible (drag);
}

int ExportBar::lengthInSixteenths() const
{
    return juce::jmax (0, bars.getSelectedId() - 1) * 16 + juce::jmax (0, sixteenths.getSelectedId() - 1);
}

juce::Array<juce::File> ExportBar::prepareFiles()
{
    const int b = juce::jlimit (1, 256, lengthInSixteenths());
    const auto key = proc.exportKey (b);
    bool ok = key == lastKey && ! lastFiles.isEmpty();
    for (auto& f : lastFiles) ok = ok && f.existsAsFile();
    if (ok) return lastFiles;
    status.setText ("Rendere ...", juce::dontSendNotification);
    juce::String info;
    lastFiles = proc.renderExport (b, info);
    lastKey = key;
    status.setText (lastFiles.isEmpty() ? juce::String ("Export fehlgeschlagen (Schreibrechte?)") : info + " – bereit zum Ziehen", juce::dontSendNotification);
    return lastFiles;
}

void ExportBar::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    g.setColour (col::red.withAlpha (.6f));
    g.fillRect (0, 0, getWidth(), 2);
}

void ExportBar::resized()
{
    auto r = getLocalBounds().reduced (12, 0).withTrimmedTop (2);
    const int h = 32, y = (r.getHeight() - h) / 2 + r.getY();
    auto row = juce::Rectangle<int> (r.getX(), y, r.getWidth(), h);
    title.setBounds (row.removeFromLeft (110));
    bars.setBounds (row.removeFromLeft (96)); row.removeFromLeft (6);
    sixteenths.setBounds (row.removeFromLeft (84)); row.removeFromLeft (10);
    drag.setBounds (row.removeFromLeft (220)); row.removeFromLeft (10);
    folder.setVisible (row.getWidth() > 140);
    if (folder.isVisible()) { folder.setBounds (row.removeFromLeft (130)); row.removeFromLeft (10); }
    status.setBounds (row);
    status.setVisible (row.getWidth() > 120);
}

ShruthiEditor::ShruthiEditor (ShruthiProcessor& p)
    : AudioProcessorEditor (&p), proc (p), exportBar (p)
{
    addChildComponent (exportBar);
    auto options = juce::WebBrowserComponent::Options {}
       #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}
            .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ShruthiXT-WebView2"))
            .withStatusBarDisabled()
            .withBackgroundColour (juce::Colour (0xff18191b)))
       #else
        .withBackend (juce::WebBrowserComponent::Options::Backend::defaultBackend)
       #endif
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const juce::String& url) { return getResource (url); })
        .withEventListener ("shruthi", [this] (const juce::var& m) { onUIEvent (m); });

    web = std::make_unique<juce::WebBrowserComponent> (options);
    addAndMakeVisible (*web);
    web->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable (true, true);
    setResizeLimits (420, 500, 1600, 1400);
    setSize (1000, 780);
    proc.readParamValues (lastParams); proc.readMtxValues (lastMtx);
    startTimerHz (30);
}

ShruthiEditor::~ShruthiEditor() { stopTimer(); }

void ShruthiEditor::resized()
{
    auto r = getLocalBounds();
    if (exportBar.isVisible()) exportBar.setBounds (r.removeFromBottom (54));
    if (web) web->setBounds (r);
}

std::optional<juce::WebBrowserComponent::Resource> ShruthiEditor::getResource (const juce::String& url)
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

void ShruthiEditor::emit (const juce::var& m)
{
    if (web) web->emitEventIfBrowserIsVisible ("native", m);
}

void ShruthiEditor::onUIEvent (const juce::var& m)
{
    const juce::String t = m["t"].toString();
    if (t == "ready")
    {
        ready = true;
        auto st = proc.stateAsVar();
        st.getDynamicObject()->setProperty ("t", "state");
        emit (st);
        proc.readParamValues (lastParams); proc.readMtxValues (lastMtx);
        lastVersion = proc.stateVersion.load();
        lastMapVersion = -1;
    }
    else if (t == "patch")
    {
        proc.applyPatchFromUI (m["p"]);
        proc.readParamValues (lastParams); proc.readMtxValues (lastMtx);
    }
    else if (t == "sys") proc.applySysFromUI (m["g"]);
    else if (t == "store") proc.saveStore (m["data"]);
    else if (t == "importSyx")
    {
        chooser = std::make_unique<juce::FileChooser> ("SysEx-Datei wählen", juce::File(), "*.syx;*.SYX");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (! f.existsAsFile()) return;
                juce::MemoryBlock mb; f.loadFileAsData (mb);
                juce::Array<juce::var> bytes;
                const auto* d = static_cast<const uint8_t*> (mb.getData());
                for (size_t i = 0; i < mb.getSize(); ++i) bytes.add ((int) d[i]);
                auto* o = new juce::DynamicObject(); o->setProperty ("t", "syxData"); o->setProperty ("bytes", bytes);
                emit (juce::var (o));
            });
    }
    else if (t == "learn") proc.setLearn (m["id"].toString());
    else if (t == "unmap") proc.unmap ((int) m["cc"]);
    else if (t == "mapmode") proc.setMapMode ((int) m["cc"], (int) m["mode"]);
    else if (t == "mapreset") proc.resetMap (true);
    else if (t == "mapclear") proc.resetMap (false);
    else if (t == "data") {}
    else proc.postUIEvent (m);
}

void ShruthiEditor::timerCallback()
{
    if (! ready) return;
    if (proc.stateVersion.load() != lastVersion)
    {
        lastVersion = proc.stateVersion.load();
        auto st = proc.stateAsVar(); st.getDynamicObject()->setProperty ("t", "state"); emit (st);
        proc.readParamValues (lastParams); proc.readMtxValues (lastMtx);
        return;
    }
    int now[shruthi::kNumParams]; proc.readParamValues (now);
    auto* changed = new juce::DynamicObject(); bool any = false;
    for (int i = 0; i < shruthi::kNumParams; ++i)
        if (now[i] != lastParams[i]) { changed->setProperty (shruthi::kParamInfo[i].id, now[i]); lastParams[i] = now[i]; any = true; }
    int mnow[36]; proc.readMtxValues (mnow);
    for (int i = 0; i < 36; ++i)
        if (mnow[i] != lastMtx[i]) { changed->setProperty ("m" + juce::String (i / 3 + 1) + "sda"[i % 3], mnow[i]); lastMtx[i] = mnow[i]; any = true; }
    if (any) { auto* o = new juce::DynamicObject(); o->setProperty ("t", "params"); o->setProperty ("v", juce::var (changed)); emit (juce::var (o)); }
    else delete changed;

    if (proc.mapVersion.load() != lastMapVersion)
    {
        lastMapVersion = proc.mapVersion.load();
        auto* o = new juce::DynamicObject(); o->setProperty ("t", "map"); o->setProperty ("list", proc.mapAsVar());
        emit (juce::var (o));
    }
    const int s = proc.currentStep();
    if (s != lastStep) { lastStep = s; auto* o = new juce::DynamicObject(); o->setProperty ("t", "step"); o->setProperty ("s", s); emit (juce::var (o)); }
    const bool j = proc.jamState();
    if (j != lastJam) { exportBar.setVisible (j); resized(); }
    if (j != lastJam) { lastJam = j; auto* o = new juce::DynamicObject(); o->setProperty ("t", "jam"); o->setProperty ("on", j); emit (juce::var (o)); }
}
