#include "PluginEditor.h"
#include "BinaryData.h"
using namespace wucht;

juce::File WuchtEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("WUCHT").getChildFile ("Eigene.json");
}

static const juce::Colour ink (0xff14171b), panel (0xff2b3137), light (0xffedf1f2);
static const char* const kPart[3] = { "Mix", "Kick", "Bass" };   // Reihenfolge der Dateien aus render()

void DragTile::paint (juce::Graphics& g)
{
    g.setColour (ready ? back : panel); g.fillRoundedRectangle (getLocalBounds().toFloat(), 3); g.setColour (ready ? fore : light.withAlpha (.7f)); g.setFont (juce::FontOptions (15.f, juce::Font::bold));
    auto r = getLocalBounds().reduced (12, 0);
    if (ready) { const auto a = r.removeFromLeft (22).toFloat(); const float x = a.getX() + 7, y = a.getCentreY(); juce::Path p; p.addArrow ({ x, y + 8, x, y - 9 }, 3, 13, 8); g.fillPath (p); }
    g.drawFittedText (text, r, juce::Justification::centredLeft, 1, .75f);
}
void DragTile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || ! ready || e.getDistanceFromDragStart() < 5) return; dragging = true;
    if (const auto f = file(); f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

ExportBar::ExportBar (WuchtProcessor& p) : proc (p)
{
    for (auto& t : temp) t = juce::File::createTempFile ("wav");
    bars.addItem ("Pattern Length", 100); for (int b : { 1, 2, 4, 8, 16, 32 }) bars.addItem (juce::String (b) + (b == 1 ? " Bar" : " Bars"), b); bars.setSelectedId (100, juce::dontSendNotification);
    mode.addItem ("Seamless Loop", 1); mode.addItem ("With Tail", 2); mode.setSelectedId (1, juce::dontSendNotification);
    for (auto* c : { &bars, &mode }) { c->setColour (juce::ComboBox::backgroundColourId, panel); c->setColour (juce::ComboBox::outlineColourId, panel); c->setColour (juce::ComboBox::textColourId, light); c->setColour (juce::ComboBox::arrowColourId, light); addAndMakeVisible (c); }
   #if JUCE_MAC
    show.setButtonText ("Show in Finder");
   #else
    show.setButtonText ("Show in Folder");
   #endif
    show.setColour (juce::TextButton::buttonColourId, panel); show.setColour (juce::TextButton::textColourOffId, light); show.setColour (juce::ComboBox::outlineColourId, panel); addAndMakeVisible (show);
    show.onClick = [this] { if (tile[0].ready) { juce::File f; for (size_t i = 0; i < 3; ++i) f = save (i); f.revealToUser(); } };
    const juce::Colour b[3] = { light, juce::Colour (0xfff2452d), juce::Colour (0xff1f49e0) }, f[3] = { ink, ink, juce::Colours::white };
    for (size_t i = 0; i < 3; ++i) { tile[i].back = b[i]; tile[i].fore = f[i]; tile[i].text = kPart[i]; tile[i].file = [this, i] { return save (i); }; addAndMakeVisible (tile[i]); }
}
ExportBar::~ExportBar() { stopTimer(); pool.removeAllJobs (true, 10000); for (auto& t : temp) t.deleteFile(); }
void ExportBar::visibilityChanged() { if (isVisible()) startTimerHz (6); else stopTimer(); }
void ExportBar::resized()
{
    auto r = getLocalBounds().reduced (10, 7); bars.setBounds (r.removeFromLeft (140)); r.removeFromLeft (4); mode.setBounds (r.removeFromLeft (140)); r.removeFromLeft (10); show.setBounds (r.removeFromRight (130)); r.removeFromRight (10);
    const int w = (r.getWidth() - 8) / 3; for (size_t i : { (size_t) 1, (size_t) 2, (size_t) 0 }) { tile[i].setBounds (r.removeFromLeft (w)); r.removeFromLeft (4); }
}
void ExportBar::timerCallback()
{
    const int b = bars.getSelectedId(); const auto j = proc.exportJob (b == 100 ? 0 : b, mode.getSelectedId() == 1); const auto k = j.key(); if (k != seen) { seen = k; still = 0; } else ++still;
    if (state != 1 && k != done && still >= 3) { done = k; name = j.name; state = 1; pool.addJob ([this, j] { auto* t = juce::ThreadPoolJob::getCurrentThreadPoolJob(); state = WuchtProcessor::render (j, temp, [t] { return t != nullptr && t->shouldExit(); }) ? 2 : 3; }); }
    const bool ok = state == 2 && k == done;
    for (size_t i = 0; i < 3; ++i) { const auto text = ok ? "Drag " + juce::String (kPart[i]) + " to a track" : state == 3 && k == done ? juce::String ("No steps") : juce::String (kPart[i]) + " ..."; auto& t = tile[i]; if (ok != t.ready || text != t.text) { t.ready = ok; t.text = text; t.repaint(); } }
    show.setEnabled (ok);
}
juce::File ExportBar::save (size_t i)                     // Dauerhafter Ort, damit das Projekt die Datei später noch findet
{
    if (savedKey[i] == done && saved[i].existsAsFile()) return saved[i]; const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("WUCHT"); d.createDirectory();
    saved[i] = d.getNonexistentChildFile (name.replace ("@", kPart[i]), ".wav"); if (! temp[i].copyFileTo (saved[i])) saved[i] = temp[i]; savedKey[i] = done; return saved[i];
}

WuchtEditor::WuchtEditor (WuchtProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      web (juce::WebBrowserComponent::Options {}
               .withBackend (juce::WebBrowserComponent::Options::Backend::defaultBackend)
               .withNativeIntegrationEnabled()
               .withEventListener ("ui", [this] (const juce::var& v) { event (v); })
               .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
               {
                   if (path != "/" && path != "/index.html") return std::nullopt;
                   const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
                   return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
               })), bar (p)
{
    const int w = proc.editorW, h = proc.editorH;             // setResizeLimits verändert die Größe schon vorab
    addAndMakeVisible (web); addChildComponent (bar); bar.setVisible (proc.exportBar); setResizable (true, true); setResizeLimits (760, 560, 2400, 1600); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
WuchtEditor::~WuchtEditor() { stopTimer(); proc.trigger (true, 0, 0); for (int i = 0; i < NP; ++i) if (grabbed[(size_t) i]) proc.param (i)->endChangeGesture(); }
void WuchtEditor::resized() { auto r = getLocalBounds(); if (bar.isVisible()) bar.setBounds (r.removeFromBottom (50)); web.setBounds (r); proc.editorW = getWidth(); proc.editorH = getHeight(); }

void WuchtEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"]; const float v = (float) (double) e["v"]; const bool ok = i >= 0 && i < NP;
    auto put = [this] (int k, float x, bool gesture)
    {
        auto* q = proc.param (k); const float n = q->convertTo0to1 (x);
        if (std::abs (n - q->getValue()) > 1e-6f) { if (gesture) q->beginChangeGesture(); q->setValueNotifyingHost (n); if (gesture) q->endChangeGesture(); }
        sent[(size_t) k] = proc.value (k);
    };
    auto pattern = [this] (int slot, int at, const juce::var& d) { if (const auto* a = d.getArray()) { std::vector<float> f; f.reserve ((size_t) a->size()); for (const auto& x : *a) f.push_back ((float) (double) x); proc.setPattern (slot, at, f.data(), (int) f.size()); } };
    if (t == "set" && ok) put (i, v, ! grabbed[(size_t) i]);
    else if (t == "grab" && ok) { const bool on = (int) e["on"] != 0; auto& g = grabbed[(size_t) i]; if (on != g) { g = on; if (on) proc.param (i)->beginChangeGesture(); else proc.param (i)->endChangeGesture(); } }
    else if (t == "pat") pattern ((int) e["s"], (int) e["o"], e["d"]);
    else if (t == "trig") proc.trigger ((int) e["b"] != 0, (float) (double) e["n"], v);
    else if (t == "play") proc.playReq = v > .5f ? 1 : 0;
    else if (t == "info") proc.uiInfo = e["c"].toString();
    else if (t == "all")
    {
        if (const auto* a = e["p"].getArray(); a != nullptr && a->size() == NP) for (int k = 0; k < NP; ++k) put (k, (float) (double) (*a)[k], false);
        if (const auto* a = e["a"].getArray(); a != nullptr && a->size() == NSLOT) for (int s = 0; s < NSLOT; ++s) pattern (s, 0, (*a)[s]);
        proc.uiInfo = e["c"].toString();
    }
    else if (t == "user") { auto f = userFile(); f.getParentDirectory().createDirectory(); f.replaceWithText (e["s"].toString()); }
    else if (t == "export") { proc.exportBar = ! bar.isVisible(); bar.setVisible (proc.exportBar); resized(); }
    else if (t == "ready") { ready = true; sendAll(); }
}

void WuchtEditor::sendAll()
{
    version = proc.stateVersion.load(); juce::Array<juce::var> p, a; for (int i = 0; i < NP; ++i) { sent[(size_t) i] = proc.value (i); p.add (sent[(size_t) i]); }
    const auto pats = std::make_unique<WuchtProcessor::Patterns> (proc.getPatterns()); for (const auto& s : *pats) { juce::Array<juce::var> x; x.ensureStorageAllocated (PATN); for (float v : s) x.add (v); a.add (juce::var (x)); }
    auto* all = new juce::DynamicObject(); all->setProperty ("p", p); all->setProperty ("a", a); all->setProperty ("c", proc.uiInfo); all->setProperty ("u", userFile().loadFileAsString());
    auto* o = new juce::DynamicObject(); o->setProperty ("all", juce::var (all)); web.emitEventIfBrowserIsVisible ("nat", juce::var (o));
}

void WuchtEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion.load()) { sendAll(); return; }
    auto* o = new juce::DynamicObject(); const juce::var msg (o); juce::Array<juce::var> m, p; for (auto& x : proc.meter) m.add (x.load());
    for (int i = 0; i < NP; ++i) if (const float v = proc.value (i); std::abs (v - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = v; juce::Array<juce::var> q; q.add (i); q.add (v); p.add (juce::var (q)); }
    o->setProperty ("m", m); if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", msg);
}
