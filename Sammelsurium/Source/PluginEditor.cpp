#include "PluginEditor.h"
#include "BinaryData.h"
static constexpr int Strip = 42;
static juce::Font font (float s) { return juce::Font (juce::FontOptions (s, juce::Font::bold)); }
int Tile::width() const { return juce::jlimit (54, 150, juce::roundToInt (juce::GlyphArrangement::getStringWidth (font (14.f), name)) + 26); }
void Tile::paint (juce::Graphics& g) { g.setColour (juce::Colour (hot ? 0xffff6a3d : 0xffebe6da)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 6); g.setColour (juce::Colour (0xff241f29)); g.setFont (font (14.f)); g.drawText (name, getLocalBounds().reduced (6, 0), juce::Justification::centred); }
void Tile::mouseDrag (const juce::MouseEvent& e) { if (busy || e.getDistanceFromDragStart() < 6) return; busy = true; juce::Component::SafePointer<Tile> me (this); juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this, [me] { if (me) me->busy = false; }); }
juce::File SamEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("SAMMELSURIUM").getChildFile ("My racks.json");
}
SamEditor::SamEditor (SamProcessor& p) : AudioProcessorEditor (p), proc (p), web (juce::WebBrowserComponent::Options {}
       #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("SAMMELSURIUM")))
       #endif
        .withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource> { if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::plugin_html); return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::plugin_htmlSize), "text/html" }; }))
{
    const int w = proc.editorW, h = proc.editorH; if (proc.api.ok) addAndMakeVisible (web); setResizable (true, true); setResizeLimits (640, 480, 3000, 2000); setSize (w, h); if (! proc.api.ok) return; showFiles (proc.lastExport); web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
SamEditor::~SamEditor() { stopTimer(); }
void SamEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff1f1c23)); g.setColour (juce::Colour (0xffb3aab8)); g.setFont (font (14.f)); if (! proc.api.ok) { g.drawFittedText (proc.api.why, getLocalBounds().reduced (30), juce::Justification::centred, 5); return; } auto r = getLocalBounds().removeFromBottom (Strip).reduced (12, 0); g.drawText (tiles.isEmpty() ? "Render audio, then drag the mix or single channels from here into your DAW." : "Drag to DAW", r, juce::Justification::centredLeft); }
void SamEditor::resized() { auto r = getLocalBounds(); auto s = r.removeFromBottom (Strip).reduced (0, 5); web.setBounds (r); s.removeFromLeft (100); int total = 0; for (auto* t : tiles) total += t->width() + 5; const float k = total > s.getWidth() - 10 ? (float) (s.getWidth() - 10) / (float) total : 1.f; for (auto* t : tiles) { t->setBounds (s.removeFromLeft (juce::roundToInt ((float) (t->width() + 5) * k)).withTrimmedRight (5)); } proc.editorW = getWidth(); proc.editorH = getHeight(); }
void SamEditor::showFiles (const juce::Array<juce::File>& f) { tiles.clear(); juce::StringArray a; for (int i = 0; i < f.size(); ++i) { if (! f[i].existsAsFile()) continue; const auto p = f[i].getFullPathName(); if (i) a.add (p); addAndMakeVisible (tiles.add (new Tile (f[i].getFileNameWithoutExtension().fromLastOccurrenceOf (" - ", false, false), { p }, i == 0))); } if (a.size() > 1) addAndMakeVisible (tiles.add (new Tile ("All channels", a, true))); resized(); repaint(); }
void SamEditor::send (juce::DynamicObject* o) { const juce::var v (o); web.emitEventIfBrowserIsVisible ("nat", v); }
void SamEditor::say (const juce::String& t) { auto* o = new juce::DynamicObject(); o->setProperty ("say", t); send (o); }
void SamEditor::sendAll() { version = proc.version; auto* o = new juce::DynamicObject(); o->setProperty ("s", proc.patchNow()); if (const auto f = userFile(); f.existsAsFile()) o->setProperty ("user", f.loadFileAsString()); send (o); }
void SamEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const auto a = e["a"].toString(); auto ints = [] (const juce::var& v) { juce::Array<int> r; if (auto* q = v.getArray()) for (auto& x : *q) r.add ((int) x); return r; };
    if (t == "ops") { const auto v = juce::JSON::parse (a); if (auto* q = v.getArray()) for (auto& o : *q) if (o[0].toString() == "watch") watch = ints (o[1]); proc.ops (v); }
    else if (t == "all") all = ints (juce::JSON::parse (a)); else if (t == "run") proc.inner = a == "1"; else if (t == "ready") { ready = true; sendAll(); }
    else if (t == "keep") proc.keep (a);
    else if (t == "state") { const auto now = juce::JSON::parse (proc.patchNow()); juce::DynamicObject::Ptr s = new juce::DynamicObject(); const auto want = ints (juce::JSON::parse (a)); juce::StringArray parts; if (auto* q = now["modules"].getArray()) for (auto& m : *q) if (want.contains ((int) m["id"]) && m.hasProperty ("s")) s->setProperty (m["id"].toString(), juce::JSON::toString (m["s"], true)); juce::DynamicObject::Ptr r = new juce::DynamicObject(); r->setProperty ("state", juce::var (s.get())); r->setProperty ("k", e["k"]); auto* o = new juce::DynamicObject(); o->setProperty ("m", juce::JSON::toString (juce::var (r.get()), true)); send (o); }
    else if (t == "user") { const auto f = userFile(); f.getParentDirectory().createDirectory(); if (! f.replaceWithText (a)) say ("The rack could not be saved."); }
    else if (t == "macro") { const auto v = juce::JSON::parse (a); say (proc.assign (v[0], v[1], (float) (double) v[2], (float) (double) v[3]) ? "Assigned to the next free macro." : "All 16 macros are in use."); }
    else if (t == "file") { pending = a; chooser = std::make_unique<juce::FileChooser> ("Save rack", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::File::createLegalFileName (e["n"].toString()) + ".sam.json"), "*.json"); juce::Component::SafePointer<SamEditor> me (this); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [me] (const juce::FileChooser& c) { if (me && c.getResult() != juce::File()) me->say (c.getResult().replaceWithText (me->pending) ? "Rack saved." : "The rack could not be saved."); }); }
    else if (t == "render")
    {
        SamProcessor::Job j; const auto cur = juce::JSON::parse (a); if (auto* o = cur.getDynamicObject()) o->setProperty ("bpm", proc.bpm.load()); j.patch = juce::JSON::toString (cur, true); j.base = e["base"].toString(); j.bars = juce::jlimit (1, 64, (int) e["bars"]); j.ch = ints (juce::JSON::parse (e["ch"].toString())); const auto nn = juce::JSON::parse (e["names"].toString()); if (auto* q = nn.getArray()) for (auto& x : *q) j.names.add (x.toString()); const double sr = proc.getSampleRate() > 8000 ? proc.getSampleRate() : 48000; juce::Component::SafePointer<SamEditor> me (this);
        juce::Thread::launch ([=] { juce::String err; const auto f = SamProcessor::render (j, sr, err); juce::MessageManager::callAsync ([=] { if (! me) return; if (err.isNotEmpty()) { me->say (err); return; } me->proc.lastExport = f; me->showFiles (f); me->say ("Drag the tiles below into your DAW. Files: Music / SAMMELSURIUM."); }); });
    }
}
void SamEditor::timerCallback() { if (! ready) return; if (version != proc.version) { sendAll(); return; } auto* o = new juce::DynamicObject(); o->setProperty ("m", proc.tick (watch, all, ++ticks % 4 == 0)); o->setProperty ("run", proc.playing ? 1 : 0); if (proc.hasHost) o->setProperty ("bpm", proc.bpm.load()); send (o); }
