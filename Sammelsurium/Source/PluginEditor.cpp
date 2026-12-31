#include "PluginEditor.h"
#include "BinaryData.h"
static constexpr int Strip = 42;
static juce::Font font (float s) { return juce::Font (juce::FontOptions (s, juce::Font::bold)); }
int Tile::width() const { return juce::jlimit (54, 150, juce::roundToInt (juce::GlyphArrangement::getStringWidth (font (14.f), name)) + 26); }
void Tile::paint (juce::Graphics& g)
{
    auto* e = findParentComponentOfClass<SamEditor>(); const bool l = e != nullptr && e->light; const float a = ready ? 1.f : .45f; auto r = getLocalBounds().toFloat().reduced (1);
    g.setColour (juce::Colour (hot ? 0xffff5a2e : l ? 0xffd8dade : 0xff303137).withAlpha (a)); g.fillRoundedRectangle (r, 6); if (picked) { g.setColour (juce::Colour (l ? 0xffc97a00 : 0xffffb224)); g.drawRoundedRectangle (r, 6, 2); }
    g.setColour (juce::Colour (hot ? 0xff190500 : l ? 0xff141416 : 0xfff1efeb).withAlpha (a)); g.setFont (font (14.f)); g.drawFittedText (name, getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
}
void Tile::mouseUp (const juce::MouseEvent& e) { if (! e.mouseWasDraggedSinceMouseDown()) { picked = ! picked; repaint(); } }
void Tile::mouseDrag (const juce::MouseEvent& e)
{
    auto* ed = findParentComponentOfClass<SamEditor>(); if (busy || ed == nullptr || e.getDistanceFromDragStart() < 6) return; if (! ready) { ed->say ("Not ready yet. Wait a moment or press Render."); return; }
    juce::Array<juce::File> src; if (picked) { for (auto* t : ed->tiles) if (t->picked && t->ready) src.add (t->file); } else src.add (file);
    const auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("SAMMELSURIUM"); dir.createDirectory(); juce::StringArray out; // was in die DAW geht, bleibt dauerhaft im Musikordner
    for (auto& f : src) { auto to = dir.getChildFile (f.getFileName()); if (! to.hasIdenticalContentTo (f)) { to = to.getNonexistentSibling (true); if (! f.copyFileTo (to)) to = f; } out.add (to.getFullPathName()); }
    busy = true; juce::Component::SafePointer<Tile> me (this); if (! juce::DragAndDropContainer::performExternalDragDropOfFiles (out, false, this, [me] { if (me) me->busy = false; })) busy = false;
}
juce::File SamEditor::userFile (const char* name)
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("SAMMELSURIUM").getChildFile (name);
}
SamEditor::SamEditor (SamProcessor& p) : AudioProcessorEditor (p), proc (p), web (juce::WebBrowserComponent::Options {}
       #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("SAMMELSURIUM")))
       #endif
        .withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource> { if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::plugin_html); return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::plugin_htmlSize), "text/html" }; }))
{
    const int w = proc.editorW, h = proc.editorH; if (proc.api.ok) addAndMakeVisible (web); setResizable (true, true); setResizeLimits (640, 480, 3000, 2000); setSize (w, h); if (! proc.api.ok) return; web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
SamEditor::~SamEditor() { stopTimer(); }
void SamEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (light ? 0xffffffff : 0xff0d0d0f)); g.setColour (juce::Colour (light ? 0xff5d5f66 : 0xffa09ea4)); g.setFont (font (14.f)); if (! proc.api.ok) { g.drawFittedText (proc.api.why, getLocalBounds().reduced (30), juce::Justification::centred, 5); return; } g.drawText (tiles.isEmpty() ? "Plug something into the Mixer 16. The mix and every channel then show up here for dragging into your DAW." : "Drag to DAW", getLocalBounds().removeFromBottom (Strip).reduced (12, 0), juce::Justification::centredLeft); }
void SamEditor::resized() { auto r = getLocalBounds(); auto s = r.removeFromBottom (Strip).reduced (0, 5); web.setBounds (r); s.removeFromLeft (100); int total = 0; for (auto* t : tiles) total += t->width() + 5; const float k = total > s.getWidth() - 10 ? (float) (s.getWidth() - 10) / (float) total : 1.f; for (auto* t : tiles) { t->setBounds (s.removeFromLeft (juce::roundToInt ((float) (t->width() + 5) * k)).withTrimmedRight (5)); } proc.editorW = getWidth(); proc.editorH = getHeight(); }
void SamEditor::showNames (const juce::StringArray& n) { tiles.clear(); for (int i = 0; i < n.size(); ++i) addAndMakeVisible (tiles.add (new Tile (n[i], i == 0))); resized(); repaint(); }
void SamEditor::stale() { for (auto* t : tiles) { t->ready = false; t->repaint(); } }
void SamEditor::showFiles (const juce::Array<juce::File>& f) { if (tiles.size() != f.size()) return; for (int i = 0; i < f.size(); ++i) { tiles[i]->file = f[i]; tiles[i]->ready = f[i].existsAsFile(); tiles[i]->repaint(); } }
void SamEditor::send (juce::DynamicObject* o) { const juce::var v (o); web.emitEventIfBrowserIsVisible ("nat", v); }
void SamEditor::say (const juce::String& t) { auto* o = new juce::DynamicObject(); o->setProperty ("say", t); send (o); }
void SamEditor::sendAll() { version = proc.version; auto* o = new juce::DynamicObject(); o->setProperty ("s", proc.patchNow()); if (const auto f = userFile(); f.existsAsFile()) o->setProperty ("user", f.loadFileAsString()); if (const auto f = userFile ("Settings.json"); f.existsAsFile()) o->setProperty ("prefs", f.loadFileAsString()); send (o); }
void SamEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const auto a = e["a"].toString(); auto ints = [] (const juce::var& v) { juce::Array<int> r; if (auto* q = v.getArray()) for (auto& x : *q) r.add ((int) x); return r; };
    if (t == "ops") { const auto v = juce::JSON::parse (a); if (auto* q = v.getArray()) for (auto& o : *q) if (o[0].toString() == "watch") watch = ints (o[1]); proc.ops (v); }
    else if (t == "all") all = ints (juce::JSON::parse (a)); else if (t == "run") proc.inner = a == "1"; else if (t == "ready") { ready = true; sendAll(); }
    else if (t == "keep") proc.keep (a);
    else if (t == "state") { const auto now = juce::JSON::parse (proc.patchNow()); juce::DynamicObject::Ptr s = new juce::DynamicObject(); const auto want = ints (juce::JSON::parse (a)); juce::StringArray parts; if (auto* q = now["modules"].getArray()) for (auto& m : *q) if (want.contains ((int) m["id"]) && m.hasProperty ("s")) s->setProperty (m["id"].toString(), juce::JSON::toString (m["s"], true)); juce::DynamicObject::Ptr r = new juce::DynamicObject(); r->setProperty ("state", juce::var (s.get())); r->setProperty ("k", e["k"]); auto* o = new juce::DynamicObject(); o->setProperty ("m", juce::JSON::toString (juce::var (r.get()), true)); send (o); }
    else if (t == "user") { const auto f = userFile(); f.getParentDirectory().createDirectory(); if (! f.replaceWithText (a)) say ("The rack could not be saved."); }
    else if (t == "prefs") { const auto f = userFile ("Settings.json"); f.getParentDirectory().createDirectory(); f.replaceWithText (a); }
    else if (t == "theme") { light = a == "white"; repaint(); for (auto* x : tiles) x->repaint(); }
    else if (t == "stale") stale();
    else if (t == "strip") { juce::StringArray n; const auto v = juce::JSON::parse (e["names"].toString()); if (auto* q = v.getArray()) for (auto& x : *q) n.add (x.toString()); showNames (n); }
    else if (t == "macro") { const auto v = juce::JSON::parse (a); say (proc.assign (v[0], v[1], (float) (double) v[2], (float) (double) v[3]) ? "Assigned to the next free macro." : "All 16 macros are in use."); }
    else if (t == "file") { pending = a; chooser = std::make_unique<juce::FileChooser> ("Save rack", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::File::createLegalFileName (e["n"].toString()) + ".sam.json"), "*.json"); juce::Component::SafePointer<SamEditor> me (this); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [me] (const juce::FileChooser& c) { if (me && c.getResult() != juce::File()) me->say (c.getResult().replaceWithText (me->pending) ? "Rack saved." : "The rack could not be saved."); }); }
    else if (t == "render")
    {
        SamProcessor::Job j; const auto cur = juce::JSON::parse (a); if (auto* o = cur.getDynamicObject()) o->setProperty ("bpm", proc.bpm.load()); j.patch = juce::JSON::toString (cur, true); j.base = e["base"].toString(); j.steps = juce::jlimit (1, 1024, (int) e["steps"]); j.ch = ints (juce::JSON::parse (e["ch"].toString())); const auto nn = juce::JSON::parse (e["names"].toString()); if (auto* q = nn.getArray()) for (auto& x : *q) j.names.add (x.toString()); const double sr = proc.getSampleRate() > 8000 ? proc.getSampleRate() : 48000; juce::Component::SafePointer<SamEditor> me (this);
        juce::Thread::launch ([=] { juce::String err; const auto f = SamProcessor::render (j, sr, err); juce::MessageManager::callAsync ([=] { if (! me) { if (f.size()) f[0].getParentDirectory().deleteRecursively(); return; } if (me->proc.lastExport.size()) me->proc.lastExport[0].getParentDirectory().deleteRecursively(); me->proc.lastExport = f; if (err.isNotEmpty()) me->say (err); else me->showFiles (f); auto* o = new juce::DynamicObject(); o->setProperty ("ren", err.isEmpty() ? 1 : 0); me->send (o); }); });
    }
}
void SamEditor::timerCallback() { if (! ready) return; if (version != proc.version) { sendAll(); return; } auto* o = new juce::DynamicObject(); o->setProperty ("m", proc.tick (watch, all, ++ticks % 4 == 0)); o->setProperty ("run", proc.playing ? 1 : 0); if (proc.hasHost) o->setProperty ("bpm", proc.bpm.load()); send (o); }
