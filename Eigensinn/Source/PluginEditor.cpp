#include "PluginEditor.h"
#include "BinaryData.h"
using namespace es;
namespace { const juce::Colour panel (0xffa9cfc4), light (0xffbcdcd3), ink (0xff0f2a2b), blue (0xff2446c8); }
void DragTile::paint (juce::Graphics& g)
{
    g.setColour (ready ? blue : ink.withAlpha (.45f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 7); g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (16.f, juce::Font::bold)); auto r = getLocalBounds().reduced (14, 0);
    if (ready) { const auto a = r.removeFromLeft (24).toFloat(); const float x = a.getX() + 7, y = a.getCentreY(); juce::Path p; p.addArrow ({ x, y + 8, x, y - 9 }, 3, 13, 8); g.fillPath (p); }
    g.drawFittedText (text, r, juce::Justification::centredLeft, 1, .75f);
}
void DragTile::mouseDrag (const juce::MouseEvent& e) { if (dragging || ! ready || e.getDistanceFromDragStart() < 5) return; dragging = true; if (const auto f = file(); f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); }

ExportBar::ExportBar (EigensinnProcessor& p) : proc (p), tmp (juce::File::createTempFile ("wav"))
{
    wav.file = [this] { return save(); };
    for (int n : { 1, 2, 4, 8, 16 }) len.addItem (juce::String (n) + (n == 1 ? " bar" : " bars"), n); len.setSelectedId (proc.bars, juce::dontSendNotification); len.onChange = [this] { proc.bars = len.getSelectedId(); };
   #if JUCE_MAC
    show.setButtonText ("Show in Finder");
   #else
    show.setButtonText ("Show in Folder");
   #endif
    show.setColour (juce::TextButton::buttonColourId, light); show.setColour (juce::TextButton::textColourOffId, ink); for (auto c : { juce::ComboBox::outlineColourId }) { show.setColour (c, ink); len.setColour (c, ink); }
    len.setColour (juce::ComboBox::backgroundColourId, light); len.setColour (juce::ComboBox::textColourId, ink); len.setColour (juce::ComboBox::arrowColourId, ink);
    show.onClick = [this] { if (state == 2) save().revealToUser(); }; addAndMakeVisible (wav); addAndMakeVisible (len); addAndMakeVisible (show); startTimerHz (6);
}
ExportBar::~ExportBar() { stopTimer(); pool.removeAllJobs (true, 10000); tmp.deleteFile(); }
void ExportBar::paint (juce::Graphics& g) { g.fillAll (panel); g.setColour (ink); g.fillRect (0, 0, getWidth(), 2); }
void ExportBar::resized() { auto r = getLocalBounds().withTrimmedTop (2).reduced (14, 7); show.setBounds (r.removeFromRight (126)); r.removeFromRight (8); len.setBounds (r.removeFromRight (92)); r.removeFromRight (8); wav.setBounds (r); }
void ExportBar::timerCallback() // rechnet im Hintergrund, sobald kurz nichts mehr veraendert wurde
{
    if (len.getSelectedId() != proc.bars) len.setSelectedId (proc.bars, juce::dontSendNotification);
    const auto j = proc.job(); if (! (j == seen)) { seen = j; still = 0; } else ++still;
    if (state != 1 && ! (j == ready) && still >= 4) { ready = j; state = 1; pool.addJob ([this, j] { auto* t = juce::ThreadPoolJob::getCurrentThreadPoolJob(); state = EigensinnProcessor::render (j, tmp, [t] { return t != nullptr && t->shouldExit(); }) ? 2 : 3; }); }
    const bool same = j == ready, ok = state == 2 && same; const juce::String s = ok ? "Audio to DAW: drag onto a track" : state == 3 && same ? juce::String ("The audio could not be written.") : juce::String ("Preparing audio ...");
    if (wav.ready != ok || wav.text != s) { wav.ready = ok; wav.text = s; wav.repaint(); } show.setEnabled (ok);
}
juce::File ExportBar::save() // fester Ort, damit das DAW-Projekt die Datei auch spaeter findet
{
    if (savedJob == ready && savedFile.existsAsFile()) return savedFile; const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("EIGENSINN"); d.createDirectory();
    const auto f = d.getNonexistentChildFile (ready.name + " " + juce::String (juce::roundToInt (ready.tempo)) + " BPM", ".wav"); if (! tmp.copyFileTo (f)) return {}; savedJob = ready; savedFile = f; return f;
}
juce::File EigensinnEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("EIGENSINN").getChildFile ("User.json");
}
EigensinnEditor::EigensinnEditor (EigensinnProcessor& p) : AudioProcessorEditor (p), proc (p),
    web (juce::WebBrowserComponent::Options {}
       #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("EIGENSINN")))
       #endif
        .withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
        {
            if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
            return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
        })), bar (p)
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); addAndMakeVisible (bar); setResizable (true, true); setResizeLimits (480, 420, 2600, 1700); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
EigensinnEditor::~EigensinnEditor() { stopTimer(); grab (-1); }
void EigensinnEditor::resized() { auto r = getLocalBounds(); bar.setBounds (r.removeFromBottom (50)); web.setBounds (r); proc.editorW = getWidth(); proc.editorH = getHeight(); }
void EigensinnEditor::emit (juce::DynamicObject* o) { const juce::var v (o); web.emitEventIfBrowserIsVisible ("nat", v); }
void EigensinnEditor::grab (int i) { if (held >= 0) proc.gesture (held, false); held = i; if (i >= 0) proc.gesture (i, true); }
void EigensinnEditor::sendAll()
{
    version = proc.stateVersion; auto* o = new juce::DynamicObject(); juce::Array<juce::var> a; for (int i = 0; i < NumPar; ++i) { sent[(size_t) i] = proc.value (i); a.add (sent[(size_t) i]); }
    o->setProperty ("all", a); o->setProperty ("i", proc.uiInfo); if (auto f = userFile(); f.existsAsFile()) o->setProperty ("user", f.loadFileAsString()); emit (o);
}
void EigensinnEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"]; const float v = (float) (double) e["v"];
    if (t == "set") { if (i >= 0 && i < NumPar) { proc.setValue (i, v); sent[(size_t) i] = proc.value (i); } }
    else if (t == "all") { grab (-1); if (auto* a = e["v"].getArray(); a != nullptr && a->size() == NumPar) for (int k = 0; k < NumPar; ++k) { proc.setValue (k, (float) (double) a->getReference (k)); sent[(size_t) k] = proc.value (k); } }
    else if (t == "grab") { const int k = juce::isPositiveAndBelow (i, NumPar) && v > .5f ? i : -1; grab (k); }
    else if (t == "run") proc.play (v > .5f);
    else if (t == "note") proc.note ((int) e["n"], v);
    else if (t == "info") proc.uiInfo = e["s"].toString();
    else if (t == "user") { const auto f = userFile(); f.getParentDirectory().createDirectory(); if (! f.replaceWithText (e["s"].toString())) { auto* o = new juce::DynamicObject(); o->setProperty ("say", "The preset could not be saved."); emit (o); } }
    else if (t == "ready") { ready = true; sendAll(); }
}
void EigensinnEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion) { sendAll(); return; }
    const auto& e = *proc.engine; juce::Array<juce::var> m, p; const auto r = [] (float x) { return std::round (x * 1000) / 1000; };
    for (float x : { e.peak, e.cp, e.cyc, e.xl, e.un, e.v[0].ev, (float) e.step, e.run ? 1.f : 0.f }) m.add (r (x)); for (int i = 0; i < 128; ++i) m.add (r (e.scope[(e.scopeW + 128 + i) & 255]));
    for (int i = 0; i < NumPar; ++i) if (const float x = proc.value (i); std::abs (x - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = x; p.add (juce::Array<juce::var> { i, x }); }
    auto* o = new juce::DynamicObject(); o->setProperty ("m", m); if (proc.synced()) o->setProperty ("bpm", proc.tempo.load()); if (! p.isEmpty()) o->setProperty ("p", p); emit (o);
}
