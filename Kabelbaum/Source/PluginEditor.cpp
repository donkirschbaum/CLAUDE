#include "PluginEditor.h"
#include "BinaryData.h"
using namespace kb;
juce::File KabelbaumEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("KABELBAUM").getChildFile ("Eigene.json");
}
KabelbaumEditor::KabelbaumEditor (KabelbaumProcessor& p) : AudioProcessorEditor (p), proc (p),
    web (juce::WebBrowserComponent::Options {}
       #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("KABELBAUM")))
       #endif
        .withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
        {
            if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
            return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
        }))
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); setResizable (true, true); setResizeLimits (480, 420, 2600, 1700); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
KabelbaumEditor::~KabelbaumEditor() { stopTimer(); if (held[0] >= 0) proc.gesture (held[0], held[1], false); }
void KabelbaumEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }
void KabelbaumEditor::say (const juce::String& t) { auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("say", t); web.emitEventIfBrowserIsVisible ("nat", v); }
void KabelbaumEditor::sendAll()
{
    version = proc.stateVersion; auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("all", true); o->setProperty ("s", proc.patch()); o->setProperty ("i", proc.uiInfo); if (auto f = userFile(); f.existsAsFile()) o->setProperty ("user", juce::URL::addEscapeChars (f.loadFileAsString(), true));
    for (int i = 0; i < NumSlots; ++i) sent[(size_t) i] = proc.slots[(size_t) i]->get(); web.emitEventIfBrowserIsVisible ("nat", v);
}
void KabelbaumEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int m = (int) e["m"], i = (int) e["p"]; const float v = (float) (double) e["v"];
    if (t == "set") { proc.setKnob (m, i, v); if (const int s = proc.slotOf (m, i); s >= 0) sent[(size_t) s] = proc.slots[(size_t) s]->get(); }
    else if (t == "grab") { if (held[0] >= 0) { proc.gesture (held[0], held[1], false); held[0] = -1; } if (v > .5f) { proc.gesture (m, i, true); held[0] = m; held[1] = i; } }
    else if (t == "load") { if (held[0] >= 0) { proc.gesture (held[0], held[1], false); held[0] = -1; } if (proc.loadPatch (e["s"].toString(), (int) e["keep"] != 0)) { proc.uiInfo = e["i"].toString(); for (int k = 0; k < NumSlots; ++k) sent[(size_t) k] = proc.slots[(size_t) k]->get(); } else say ("This rack could not be loaded."); }
    else if (t == "run") proc.play (v > .5f);
    else if (t == "bpm") proc.setTempo (v);
    else if (t == "note") proc.note ((int) e["n"], v);
    else if (t == "user") { const auto f = userFile(); f.getParentDirectory().createDirectory(); if (! f.replaceWithText (juce::URL::removeEscapeChars (e["s"].toString()))) say ("The rack could not be saved."); }
    else if (t == "wav")
    {
        auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Kabelbaum"); d.createDirectory(); auto n = juce::File::createLegalFileName (juce::URL::removeEscapeChars (e["n"].toString())).trim(); if (n.isEmpty()) n = "Rack";
        const float bpm = (float) proc.engine->c.bpm; const auto f = d.getNonexistentChildFile (n + " " + juce::String (juce::roundToInt (bpm)) + " BPM", ".wav"); const auto s = e["s"].toString(); juce::Component::SafePointer<KabelbaumEditor> me (this);
        juce::Thread::launch ([=] { const bool ok = KabelbaumProcessor::exportWav (s, bpm, f); juce::MessageManager::callAsync ([=] { if (ok) f.revealToUser(); if (me != nullptr) me->say (ok ? "Saved to Music / Kabelbaum: " + f.getFileName() : juce::String ("The WAV file could not be saved.")); }); });
    }
    else if (t == "ready") { ready = true; sendAll(); }
}
void KabelbaumEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion) { sendAll(); return; }
    juce::Array<juce::var> m, p; m.add (0); m.add (proc.engine->peak); auto r = [] (float x) { return std::round (x * 100) / 100; };
    for (auto& q : proc.engine->live) { m.add (q->id); for (float x : q->view) m.add (r (x)); }
    for (int i = 0; i < NumSlots; ++i) if (const float x = proc.slots[(size_t) i]->get(); std::abs (x - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = x; if (const auto& a = proc.engine->assign[i]; a.mid >= 0) p.add (juce::Array<juce::var> { a.mid, a.pid, a.at (x) }); }
    auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("m", m); o->setProperty ("run", proc.running() ? 1 : 0); if (proc.hostTempo()) o->setProperty ("bpm", proc.engine->c.bpm); if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", v);
}
