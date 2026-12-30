#include "PluginEditor.h"
#include "BinaryData.h"
using namespace dub;

juce::File DubkammerEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("DUBKAMMER").getChildFile ("Eigene.json");
}

static juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
static const juce::Colour ink (0xffffe9e4), well (0xff2b0711), panel (0xff651127), ice (0xffa9e4f2);

void DragTile::paint (juce::Graphics& g)
{
    g.setColour (ready ? ice : panel); g.fillRoundedRectangle (getLocalBounds().toFloat(), 3); g.setColour (ready ? well : ink); g.setFont (juce::FontOptions (15.f, juce::Font::bold));
    auto r = getLocalBounds().reduced (12, 0);
    if (ready) { const auto a = r.removeFromLeft (22).toFloat(); const float x = a.getX() + 7, y = a.getCentreY(); juce::Path p; p.addArrow ({ x, y - 8, x, y + 9 }, 3, 13, 8); g.fillPath (p); }
    g.drawFittedText (text, r, juce::Justification::centredLeft, 1, .75f);
}
void DragTile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || ! ready || e.getDistanceFromDragStart() < 5) return; dragging = true;
    if (const auto f = file(); f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

ExportBar::ExportBar (DubkammerProcessor& p) : proc (p), temp (juce::File::createTempFile ("wav"))
{
    for (int b : { 1, 2, 4, 8, 16, 32 }) bars.addItem (juce::String (b) + (b == 1 ? " Bar" : " Bars"), b); bars.setSelectedId (4, juce::dontSendNotification);
    mode.addItem ("Seamless Loop", 1); mode.addItem ("With Tail", 2); mode.setSelectedId (1, juce::dontSendNotification);
    for (auto* c : { &bars, &mode }) { c->setColour (juce::ComboBox::backgroundColourId, panel); c->setColour (juce::ComboBox::outlineColourId, panel); c->setColour (juce::ComboBox::textColourId, ink); c->setColour (juce::ComboBox::arrowColourId, ink); addAndMakeVisible (c); }
   #if JUCE_MAC
    show.setButtonText ("Show in Finder");
   #else
    show.setButtonText ("Show in Folder");
   #endif
    close.setButtonText ("Close");
    for (auto* b : { &show, &close }) { b->setColour (juce::TextButton::buttonColourId, panel); b->setColour (juce::TextButton::textColourOffId, ink); b->setColour (juce::ComboBox::outlineColourId, panel); addAndMakeVisible (b); }
    show.onClick = [this] { if (tile.ready) save().revealToUser(); }; close.onClick = [this] { if (onClose) onClose(); };
    tile.file = [this] { return save(); }; addAndMakeVisible (tile); tile.text = "Rendering ...";
}
ExportBar::~ExportBar() { stopTimer(); pool.removeAllJobs (true, 10000); temp.deleteFile(); }
void ExportBar::visibilityChanged() { if (isVisible()) startTimerHz (8); else stopTimer(); }
void ExportBar::resized() { auto r = getLocalBounds().reduced (10, 7); bars.setBounds (r.removeFromLeft (110)); r.removeFromLeft (4); mode.setBounds (r.removeFromLeft (150)); r.removeFromLeft (10); close.setBounds (r.removeFromRight (100)); r.removeFromRight (4); show.setBounds (r.removeFromRight (140)); r.removeFromRight (10); tile.setBounds (r); }
void ExportBar::timerCallback()
{
    const auto j = proc.exportJob (bars.getSelectedId(), mode.getSelectedId() == 1); const auto k = j.key(); if (k != seen) { seen = k; still = 0; } else ++still;
    if (state != 1 && k != done && still >= 3) { done = k; name = j.name; state = 1; pool.addJob ([this, j] { auto* t = juce::ThreadPoolJob::getCurrentThreadPoolJob(); state = DubkammerProcessor::render (j, temp, [t] { return t != nullptr && t->shouldExit(); }) ? 2 : 3; }); }
    const bool ok = state == 2 && k == done; const auto text = ok ? u8 ("Drag into your DAW: ") + name : state == 3 && k == done ? u8 ("The sequence is empty. Add a step first.") : juce::String ("Rendering ..."); if (ok != tile.ready || text != tile.text) { tile.ready = ok; tile.text = text; show.setEnabled (ok); tile.repaint(); }
}
juce::File ExportBar::save()                              // Dauerhafter Ort, damit das Projekt die Datei später noch findet
{
    if (savedKey == done && saved.existsAsFile()) return saved; const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("DUBKAMMER"); d.createDirectory();
    saved = d.getNonexistentChildFile (name, ".wav"); if (! temp.copyFileTo (saved)) saved = temp; savedKey = done; return saved;
}

DubkammerEditor::DubkammerEditor (DubkammerProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      web (juce::WebBrowserComponent::Options {}
              #if JUCE_WINDOWS
               .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
               .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}
                   .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("DUBKAMMER-WebView2")))
              #else
               .withBackend (juce::WebBrowserComponent::Options::Backend::defaultBackend)
              #endif
               .withNativeIntegrationEnabled()
               .withEventListener ("ui", [this] (const juce::var& v) { event (v); })
               .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
               {
                   if (path != "/" && path != "/index.html") return std::nullopt;
                   const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
                   return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
               })), bar (p)
{
    addChildComponent (bar); bar.onClose = [this] { bar.setVisible (false); resized(); };
    const int w = proc.editorW, h = proc.editorH;             // setResizeLimits verändert die Größe schon vorab
    addAndMakeVisible (web); setResizable (true, true); setResizeLimits (760, 560, 2400, 1600); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
DubkammerEditor::~DubkammerEditor()
{
    stopTimer(); proc.keys.allNotesOff (1); proc.setLearn ({});
    for (int i = 0; i < NP; ++i) if (grabbed[(size_t) i]) proc.param (i)->endChangeGesture();
    if (auto* t = proc.param (pthr); t->getValue() > .5f) t->setValueNotifyingHost (0);   // der Wurf-Knopf darf nicht hängen bleiben
}
void DubkammerEditor::resized() { auto r = getLocalBounds(); if (bar.isVisible()) bar.setBounds (r.removeFromTop (50)); web.setBounds (r); proc.editorW = getWidth(); proc.editorH = getHeight(); }

void DubkammerEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"]; const float v = (float) (double) e["v"]; const bool ok = i >= 0 && i < NP;
    auto put = [this] (int k, float x, bool gesture)
    {
        auto* q = proc.param (k); const float n = q->convertTo0to1 (x);
        if (std::abs (n - q->getValue()) > 1e-6f) { if (gesture) q->beginChangeGesture(); q->setValueNotifyingHost (n); if (gesture) q->endChangeGesture(); }
        sent[(size_t) k] = proc.value (k);
    };
    if (t == "set" && ok) put (i, v, ! grabbed[(size_t) i]);
    else if (t == "grab" && ok) { const bool on = (int) e["on"] != 0; auto& g = grabbed[(size_t) i]; if (on != g) { g = on; if (on) proc.param (i)->beginChangeGesture(); else proc.param (i)->endChangeGesture(); } }
    else if (t == "note") { const int n = juce::jlimit (0, 127, (int) e["n"]); if (v > 0) proc.keys.noteOn (1, n, juce::jmin (1.f, v)); else proc.keys.noteOff (1, n, 0); }
    else if (t == "step") { proc.setStep (i, (int) e["f"], v); }
    else if (t == "all")
    {
        if (const auto* a = e["p"].getArray(); a != nullptr && a->size() == NP) for (int k = 0; k < NP; ++k) put (k, (float) (double) (*a)[k], false);
        if (const auto* a = e["s"].getArray(); a != nullptr && a->size() == MAXSTEP * STEPF) { float s[MAXSTEP][STEPF]; for (int k = 0; k < a->size(); ++k) s[k / STEPF][k % STEPF] = (float) (double) (*a)[k]; proc.setSteps (s); }
        proc.uiInfo = e["c"].toString();
    }
    else if (t == "user") { auto f = userFile(); f.getParentDirectory().createDirectory(); f.replaceWithText (e["s"].toString()); }
    else if (t == "export") { bar.setVisible (! bar.isVisible()); resized(); }
    else if (t == "map") proc.setMap (e["m"].toString());
    else if (t == "learn") proc.setLearn (e["k"].toString());
    else if (t == "go") proc.force = true;
    else if (t == "ready") { ready = true; sendAll(); }
}

void DubkammerEditor::sendAll()
{
    version = proc.stateVersion.load(); mapSeen = proc.mapVersion.load(); stepSeen = proc.stepVersion.load(); juce::Array<juce::var> p, s; for (int i = 0; i < NP; ++i) { sent[(size_t) i] = proc.value (i); p.add (sent[(size_t) i]); }
    float a[MAXSTEP][STEPF]; proc.getSteps (a); for (auto& r : a) for (float v : r) s.add (v);
    auto* all = new juce::DynamicObject(); all->setProperty ("p", p); all->setProperty ("s", s); all->setProperty ("c", proc.uiInfo); all->setProperty ("map", proc.getMap()); all->setProperty ("u", userFile().loadFileAsString());
    auto* o = new juce::DynamicObject(); o->setProperty ("all", juce::var (all)); web.emitEventIfBrowserIsVisible ("nat", juce::var (o));
}

void DubkammerEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion.load()) { sendAll(); return; }
    auto* o = new juce::DynamicObject(); const juce::var msg (o); juce::Array<juce::var> m, l, p;
    for (auto& x : proc.meter) m.add (x.load()); for (int i = 0; i < 128; ++i) if (proc.lit[(size_t) (i / 32)].load() >> (i % 32) & 1u) l.add (i);
    for (int i = 0; i < NP; ++i) if (const float v = proc.value (i); std::abs (v - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = v; juce::Array<juce::var> q; q.add (i); q.add (v); p.add (juce::var (q)); }
    if (const int v = proc.mapVersion.load(); v != mapSeen) { mapSeen = v; o->setProperty ("map", proc.getMap()); }
    if (const int v = proc.stepVersion.load(); v != stepSeen) { stepSeen = v; float a[MAXSTEP][STEPF]; proc.getSteps (a); juce::Array<juce::var> s; for (auto& r : a) for (float x : r) s.add (x); o->setProperty ("s", s); }
    o->setProperty ("m", m); o->setProperty ("l", l); if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", msg);
}
