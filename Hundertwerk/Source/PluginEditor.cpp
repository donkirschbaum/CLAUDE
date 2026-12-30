#include "PluginEditor.h"
#include "BinaryData.h"
using namespace hw;
// Windows shows the interface with WebView2, which needs a folder it may write to
static juce::WebBrowserComponent::Options webOptions()
{
    juce::WebBrowserComponent::Options o;
   #if JUCE_WINDOWS
    o = o.withBackend (juce::WebBrowserComponent::Options::Backend::webview2).withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("HUNDERTWERK").getChildFile ("WebView2")).withStatusBarDisabled().withBackgroundColour (juce::Colour (0xff14100c)));
   #endif
    return o;
}
namespace { const juce::Colour ivory (0xfff4ead4), ink (0xff1d1813), red (0xffd8431f), teal (0xff1c5759), line (0xffc9b98f); }

void DragTile::paint (juce::Graphics& g)
{
    g.setColour (ready ? back : back.withAlpha (.35f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4); g.setColour (juce::Colours::white.withAlpha (ready ? 1.f : .8f)); g.setFont (juce::FontOptions (16.f, juce::Font::bold)); auto r = getLocalBounds().reduced (14, 0);
    if (ready) { const auto a = r.removeFromLeft (24).toFloat(); const float x = a.getX() + 7, y = a.getCentreY(); juce::Path p; p.addArrow ({ x, y + 8, x, y - 9 }, 3, 13, 8); g.fillPath (p); }
    g.drawFittedText (text, r, juce::Justification::centredLeft, 1, .75f);
}
void DragTile::mouseDrag (const juce::MouseEvent& e) { if (dragging || ! ready || e.getDistanceFromDragStart() < 5) return; dragging = true; if (const auto f = file(); f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); }

ExportBar::ExportBar (HundertwerkProcessor& p) : proc (p), tmpWav (juce::File::createTempFile ("wav")), tmpMid (juce::File::createTempFile ("mid"))
{
    midi.back = teal; wav.back = red; midi.file = [this] { return save (false); }; wav.file = [this] { return save (true); };
   #if JUCE_MAC
    show.setButtonText ("Show in Finder");
   #else
    show.setButtonText ("Show in Folder");
   #endif
    show.setColour (juce::TextButton::buttonColourId, ivory); show.setColour (juce::TextButton::textColourOffId, ink); show.setColour (juce::ComboBox::outlineColourId, line);
    show.onClick = [this] { if (state == 2) { save (false); save (true).revealToUser(); } }; addAndMakeVisible (midi); addAndMakeVisible (wav); addAndMakeVisible (show); startTimerHz (6);
}
ExportBar::~ExportBar() { stopTimer(); pool.removeAllJobs (true, 10000); tmpWav.deleteFile(); tmpMid.deleteFile(); }
void ExportBar::paint (juce::Graphics& g) { g.fillAll (ivory); g.setColour (line); g.fillRect (0, 0, getWidth(), 1); }
void ExportBar::resized() { auto r = getLocalBounds().reduced (14, 7); show.setBounds (r.removeFromRight (130)); r.removeFromRight (8); midi.setBounds (r.removeFromLeft (r.getWidth() / 2 - 4)); r.removeFromLeft (8); wav.setBounds (r); }
void ExportBar::timerCallback() // renders in the background once the rack has been left alone for a moment
{
    const auto j = proc.job(); if (! (j == seen)) { seen = j; still = 0; } else ++still;
    if (state != 1 && ! (j == ready) && still >= 5) { ready = j; state = 1; pool.addJob ([this, j] { auto* t = juce::ThreadPoolJob::getCurrentThreadPoolJob(); state = HundertwerkProcessor::render (j, tmpWav, tmpMid, [t] { return t != nullptr && t->shouldExit(); }) ? 2 : 3; }); }
    const bool ok = state == 2 && j == ready; auto set = [ok] (DragTile& t, const juce::String& s) { if (t.ready != ok || t.text != s) { t.ready = ok; t.text = s; t.repaint(); } }; const juce::String n (j.bars);
    set (midi, ok ? "Drag MIDI into your DAW (" + n + " bars)" : "Preparing MIDI ..."); set (wav, ok ? "Drag audio into your DAW (" + n + " bars)" : "Preparing audio ..."); show.setEnabled (ok);
}
juce::File ExportBar::save (bool w) // a lasting place, so the DAW project still finds the file later
{
    const auto key = juce::String (ready.patch.hashCode64()) + ready.name + (w ? "w" : "m"); if (const auto i = saved.find (key); i != saved.end() && i->second.existsAsFile()) return i->second;
    const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("HUNDERTWERK"); d.createDirectory(); const auto f = d.getNonexistentChildFile (ready.name, w ? ".wav" : ".mid"); if (! (w ? tmpWav : tmpMid).copyFileTo (f)) return {}; saved[key] = f; return f;
}

juce::File HundertwerkEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("HUNDERTWERK").getChildFile ("Racks.json");
}
HundertwerkEditor::HundertwerkEditor (HundertwerkProcessor& p) : AudioProcessorEditor (p), proc (p),
    web (webOptions().withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
        {
            if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
            return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
        })), bar (p)
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); addAndMakeVisible (bar); setResizable (true, true); setResizeLimits (480, 420, 2600, 1700); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
HundertwerkEditor::~HundertwerkEditor() { stopTimer(); if (held[0] >= 0) proc.gesture (held[0], held[1], false); }
void HundertwerkEditor::resized() { auto r = getLocalBounds(); bar.setBounds (r.removeFromBottom (48)); web.setBounds (r); proc.editorW = getWidth(); proc.editorH = getHeight(); }
void HundertwerkEditor::say (const juce::String& t) { auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("say", t); web.emitEventIfBrowserIsVisible ("nat", v); }
void HundertwerkEditor::sendAll()
{
    version = proc.stateVersion; auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("all", true); o->setProperty ("s", proc.patch()); o->setProperty ("i", proc.uiInfo); if (auto f = userFile(); f.existsAsFile()) o->setProperty ("user", juce::URL::addEscapeChars (f.loadFileAsString(), true));
    for (int i = 0; i < NumSlots; ++i) sent[(size_t) i] = proc.slots[(size_t) i]->get(); web.emitEventIfBrowserIsVisible ("nat", v);
}
void HundertwerkEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int m = (int) e["m"], i = (int) e["p"]; const float v = (float) (double) e["v"];
    if (t == "set") { proc.setKnob (m, i, v); if (const int s = proc.slotOf (m, i); s >= 0) sent[(size_t) s] = proc.slots[(size_t) s]->get(); }
    else if (t == "grab") { if (held[0] >= 0) { proc.gesture (held[0], held[1], false); held[0] = -1; } if (v > .5f) { proc.gesture (m, i, true); held[0] = m; held[1] = i; } }
    else if (t == "load") { if (held[0] >= 0) { proc.gesture (held[0], held[1], false); held[0] = -1; } if (proc.loadPatch (e["s"].toString(), (int) e["keep"] != 0)) { proc.uiInfo = e["i"].toString(); for (int k = 0; k < NumSlots; ++k) sent[(size_t) k] = proc.slots[(size_t) k]->get(); } else say ("This rack could not be loaded."); }
    else if (t == "run") proc.play (v > .5f);
    else if (t == "bpm") proc.setTempo (v);
    else if (t == "note") proc.note ((int) e["n"], v);
    else if (t == "user") { const auto f = userFile(); f.getParentDirectory().createDirectory(); if (! f.replaceWithText (juce::URL::removeEscapeChars (e["s"].toString()))) say ("The rack could not be saved."); }
    else if (t == "host") proc.setHostSync (v > .5f);
    else if (t == "bars") proc.bars = juce::jlimit (1, 32, (int) v);
    else if (t == "ready") { ready = true; sendAll(); }
}
void HundertwerkEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion) { sendAll(); return; }
    juce::Array<juce::var> m, p; m.add (0); m.add (proc.engine->peak); auto r = [] (float x) { return std::round (x * 100) / 100; };
    for (auto& q : proc.engine->live) { m.add (q->id); for (float x : q->view) m.add (r (x)); }
    for (int i = 0; i < NumSlots; ++i) if (const float x = proc.slots[(size_t) i]->get(); std::abs (x - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = x; if (const auto& a = proc.engine->assign[i]; a.mid >= 0) p.add (juce::Array<juce::var> { a.mid, a.pid, a.at (x) }); }
    auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("m", m); o->setProperty ("run", proc.running() ? 1 : 0); o->setProperty ("host", proc.hostSync() ? 1 : 0); o->setProperty ("daw", proc.inDaw() ? 1 : 0); if (proc.inDaw() && proc.hostSync()) o->setProperty ("bpm", proc.engine->c.bpm); if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", v);
}
