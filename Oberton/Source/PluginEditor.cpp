#include "PluginEditor.h"
#include "BinaryData.h"
using namespace ob;
// Windows zeigt die Oberfläche mit WebView2, das einen beschreibbaren Ordner braucht
static juce::WebBrowserComponent::Options webOptions()
{
    juce::WebBrowserComponent::Options o;
   #if JUCE_WINDOWS
    o = o.withBackend (juce::WebBrowserComponent::Options::Backend::webview2).withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("OBERTON").getChildFile ("WebView2")).withStatusBarDisabled().withBackgroundColour (juce::Colour (0xff0f3a3c)));
   #endif
    return o;
}
juce::File ObertonEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("OBERTON").getChildFile ("Eigene.json");
}
void DragTile::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); g.setColour (juce::Colour (ready ? (over ? 0xffb6f2e4 : 0xff8fe3d0) : 0xff174b4c)); g.fillRoundedRectangle (r, 5); g.setColour (juce::Colour (ready ? 0xff06302b : 0xffa9cbc2)); g.setFont (juce::FontOptions (15.f, juce::Font::bold)); const float x = r.getCentreX(), y = r.getCentreY();
    g.drawText ("A", juce::Rectangle<float> (x - 17, y - 10, 16, 20), juce::Justification::centred); juce::Path p; p.addArrow ({ x + 8, y - 6, x + 8, y + 7 }, 2.2f, 9, 6); g.fillPath (p);
}
void DragTile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged || ! ready || e.getDistanceFromDragStart() < 4) return; dragged = true; juce::MouseCursor::showWaitCursor(); const auto f = proc.exportTrack (track); juce::MouseCursor::hideWaitCursor(); if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
void DragTile::mouseUp (const juce::MouseEvent& e) { if (! dragged && ready && e.getDistanceFromDragStart() < 4) if (const auto f = proc.exportTrack (track); f.existsAsFile()) f.revealToUser(); }

ObertonEditor::ObertonEditor (ObertonProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      web (webOptions()
               .withNativeIntegrationEnabled()
               .withEventListener ("ui", [this] (const juce::var& v) { event (v); })
               .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
               {
                   if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
                   return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
               }))
{
    const int w = proc.editorW, h = proc.editorH; for (int k = 0; k < NT; ++k) addAndMakeVisible (tiles.add (new DragTile (p, k))); addAndMakeVisible (web); setResizable (true, true); setResizeLimits (1000, 560, 2400, 1600); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
ObertonEditor::~ObertonEditor() { stopTimer(); proc.rec = false; if (held) held->endChangeGesture(); if (proc.g[g_fil].load() > .5f) proc.put (-1, g_fil, 0, true); }
void ObertonEditor::resized() { web.setBounds (getLocalBounds().withTrimmedTop (strip)); placeTiles(); proc.editorW = getWidth(); proc.editorH = getHeight(); }

// Die Seite meldet, wo ihre 16 Spuren liegen; bis dahin gilt eine Schätzung nach demselben Raster
void ObertonEditor::placeTiles()
{
    const float w = juce::jmin (1360.f, (float) getWidth()) - 20, col = (w - 60) / 16, x0 = ((float) getWidth() - w) / 2;
    for (int k = 0; k < NT; ++k) { const float x = tw > 0 ? tx[(size_t) k] : x0 + (float) k * (col + 4); tiles[k]->setBounds (juce::Rectangle<float> (x, 4, tw > 0 ? tw : col, strip - 5).toNearestInt()); }
}
void ObertonEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"], k = (int) e["k"], p = (int) e["p"]; const float v = (float) (double) e["v"];
    if (t == "g" && i >= 0 && i < NGP) { proc.put (-1, i, v, held == nullptr || held != proc.gp[(size_t) i]); gs[(size_t) i] = proc.g[(size_t) i].load(); }
    else if (t == "p" && k >= 0 && k < NT && i >= 0 && i < NTP) { auto* q = proc.tp[(size_t) k][(size_t) i]; proc.put (k, i, v, held == nullptr || held != q); ts[(size_t) k][(size_t) i] = proc.t[(size_t) k][(size_t) i].load(); }
    else if (t == "grab") { if (held) { held->endChangeGesture(); held = nullptr; } if ((int) e["on"]) { auto* q = k < 0 ? (i >= 0 && i < NGP ? proc.gp[(size_t) i] : nullptr) : (k < NT && i >= 0 && i < NTP ? proc.tp[(size_t) k][(size_t) i] : nullptr); if (q) { q->beginChangeGesture(); held = q; } } }
    else if (t == "trk" && k >= 0 && k < NT) { if (const auto* a = e["a"].getArray(); a && a->size() == NTP) for (int j = 0; j < NTP; ++j) { proc.put (k, j, (float) (double) (*a)[j], false); ts[(size_t) k][(size_t) j] = proc.t[(size_t) k][(size_t) j].load(); } }
    else if (t == "st") { if (const auto* a = e["a"].getArray(); a && a->size() == SF) { float f[SF]; for (int j = 0; j < SF; ++j) f[j] = (float) (double) (*a)[j]; proc.setStep (p, k, (int) e["s"], f); } }
    else if (t == "l") proc.setLen (p, k, (float) (double) e["l"], (float) (double) e["s"]);
    else if (t == "ch") { std::vector<int> c; if (const auto* a = e["a"].getArray()) for (auto& x : *a) c.push_back ((int) x); proc.setChain (c); }
    else if (t == "n") proc.uiNote (k, (int) e["n"], v);
    else if (t == "sel") proc.sel = juce::jlimit (0, NT - 1, k);
    else if (t == "rec") proc.rec = (int) e["on"] != 0;
    else if (t == "lay") { if (const auto* a = e["x"].getArray(); a && a->size() == NT) { for (int j = 0; j < NT; ++j) tx[(size_t) j] = (float) (double) (*a)[j]; tw = (float) (double) e["w"]; placeTiles(); } }
    else if (t == "go") proc.go = true;
    else if (t == "all") { proc.load (e["a"], true); proc.meta = e["m"].toString(); for (size_t j = 0; j < NGP; ++j) gs[j] = proc.g[j].load(); for (size_t a = 0; a < NT; ++a) for (size_t j = 0; j < NTP; ++j) ts[a][j] = proc.t[a][j].load(); }
    else if (t == "meta") proc.meta = e["m"].toString();
    else if (t == "user") { auto f = userFile(); f.getParentDirectory().createDirectory(); f.replaceWithText (e["s"].toString()); }
    else if (t == "ready") { ready = true; proc.sel = 0; sendAll (false); }
}
void ObertonEditor::sendAll (bool keep)
{
    version = proc.version.load(); for (size_t j = 0; j < NGP; ++j) gs[j] = proc.g[j].load(); for (size_t a = 0; a < NT; ++a) for (size_t j = 0; j < NTP; ++j) ts[a][j] = proc.t[a][j].load();
    auto* o = new juce::DynamicObject(); const juce::var m (o); o->setProperty ("all", proc.project()); o->setProperty ("meta", proc.meta); o->setProperty ("keep", keep); o->setProperty ("user", userFile().loadFileAsString()); web.emitEventIfBrowserIsVisible ("nat", m);
}
void ObertonEditor::timerCallback()
{
    if (++tick % 8 == 0) for (int k = 0; k < NT; ++k) tiles[k]->setReady (proc.hasSteps (k));
    if (! ready) return; if (version != proc.version.load()) { sendAll (true); return; }
    auto* o = new juce::DynamicObject(); const juce::var msg (o); juce::Array<juce::var> m, s, g, t, r; for (auto& x : proc.meter) m.add (x.load()); for (auto& x : proc.scope) s.add (juce::roundToInt (x.load() * 1000) * .001);
    for (int i = 0; i < NGP; ++i) if (const float v = proc.g[(size_t) i].load(); ! juce::approximatelyEqual (v, gs[(size_t) i])) { gs[(size_t) i] = v; juce::Array<juce::var> q; q.add (i); q.add (v); g.add (juce::var (q)); }
    for (int k = 0; k < NT; ++k) for (int i = 0; i < NTP; ++i) if (const float v = proc.t[(size_t) k][(size_t) i].load(); ! juce::approximatelyEqual (v, ts[(size_t) k][(size_t) i])) { ts[(size_t) k][(size_t) i] = v; juce::Array<juce::var> q; q.add (k); q.add (i); q.add (v); t.add (juce::var (q)); }
    for (auto& x : proc.takeRec()) { juce::Array<juce::var> q; q.add (x.pat); q.add (x.tr); q.add (x.step); q.add (x.note); q.add (x.vel); q.add (x.len); r.add (juce::var (q)); }
    o->setProperty ("m", m); o->setProperty ("sc", s); if (! g.isEmpty()) o->setProperty ("g", g); if (! t.isEmpty()) o->setProperty ("p", t); if (! r.isEmpty()) o->setProperty ("r", r); web.emitEventIfBrowserIsVisible ("nat", msg);
}
