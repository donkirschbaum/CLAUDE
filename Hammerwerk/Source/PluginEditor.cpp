#include "PluginEditor.h"
#include "BinaryData.h"
using namespace hw;
juce::File HammerwerkEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("HAMMERWERK").getChildFile ("Eigene.json");
}
// Windows zeigt die Oberflaeche mit WebView2; das braucht einen beschreibbaren Ordner
static juce::WebBrowserComponent::Options webOptions()
{
    juce::WebBrowserComponent::Options o;
   #if JUCE_WINDOWS
    o = o.withBackend (juce::WebBrowserComponent::Options::Backend::webview2).withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("HAMMERWERK").getChildFile ("WebView2")).withStatusBarDisabled().withBackgroundColour (juce::Colour (0xff5d7050)));
   #endif
    return o;
}
HammerwerkEditor::HammerwerkEditor (HammerwerkProcessor& p) : AudioProcessorEditor (p), proc (p),
    web (webOptions().withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
        {
            if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
            return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
        }))
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); setResizable (true, true); setResizeLimits (380, 480, 2400, 1600); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
HammerwerkEditor::~HammerwerkEditor() { stopTimer(); proc.engine->rec = false; for (int i = 0; i < NP; ++i) if (grabbed[(size_t) i]) proc.param (i)->endChangeGesture(); }
void HammerwerkEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }
void HammerwerkEditor::say (const juce::String& t) { auto* o = new juce::DynamicObject(); const juce::var v (o); o->setProperty ("say", t); web.emitEventIfBrowserIsVisible ("nat", v); }
void HammerwerkEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"]; const float v = (float) (double) e["v"]; const bool ok = i >= 0 && i < NP;
    auto put = [this] (int k, float x, bool gesture) { auto* q = proc.param (k); const float n = q->convertTo0to1 (x); if (std::abs (n - q->getValue()) > 1e-6f) { if (gesture) q->beginChangeGesture(); q->setValueNotifyingHost (n); if (gesture) q->endChangeGesture(); } sent[(size_t) k] = proc.value (k); };
    auto folder = [] { auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Hammerwerk"); d.createDirectory(); return d; };
    auto clean = [&] { auto n = juce::File::createLegalFileName (juce::URL::removeEscapeChars (e["n"].toString())).trim(); return n.isEmpty() ? juce::String ("HAMMERWERK") : n; };
    if (t == "set" && ok) put (i, v, ! grabbed[(size_t) i]);
    else if (t == "grab" && ok) { const bool on = (int) e["on"] != 0; auto& g = grabbed[(size_t) i]; if (on != g) { g = on; if (on) proc.param (i)->beginChangeGesture(); else proc.param (i)->endChangeGesture(); } }
    else if (t == "pat") proc.setPattern (i, e);
    else if (t == "mac") proc.setMacros (e["scene"], e["perf"]);
    else if (t == "chain") proc.setChain (e["c"]);
    else if (t == "ctl") proc.control ((int) e["run"] != 0, (int) e["rec"] != 0, (int) e["sel"], (int) e["solo"]);
    else if (t == "play") proc.play ((int) e["n"], v, (float) (double) e["p"]);
    else if (t == "info") proc.uiInfo = e["c"].toString();
    else if (t == "all") { if (auto* a = e["p"].getArray(); a && a->size() == NP) for (int k = 0; k < NP; ++k) put (k, (float) (double) (*a)[k], false); for (int k = 0; k < juce::jmin (NumPat, e["g"].size()); ++k) proc.setPattern (k, e["g"][k]); proc.setMacros (e["scene"], e["perf"]); proc.setChain (e["chain"]); proc.uiInfo = e["c"].toString(); }
    else if (t == "panic") proc.panic();
    else if (t == "user") { auto f = userFile(); f.getParentDirectory().createDirectory(); if (! f.replaceWithText (e["s"].toString())) say ("Das konnte nicht gesichert werden."); }
    else if (t == "sample") { juce::MemoryOutputStream o; if (juce::Base64::convertFromBase64 (o, e["b"].toString())) { const auto* q = static_cast<const juce::int16*> (o.getData()); std::vector<float> d (o.getDataSize() / 2); for (size_t k = 0; k < d.size(); ++k) d[k] = q[k] / 32767.f; proc.setSample (i, std::move (d), (double) e["sr"], juce::URL::removeEscapeChars (e["n"].toString())); } }
    else if (t == "midi") { juce::MemoryOutputStream o; auto f = folder().getNonexistentChildFile (clean(), ".mid"); if (juce::Base64::convertFromBase64 (o, e["b"].toString()) && f.replaceWithData (o.getData(), o.getDataSize())) { say ("Gesichert unter Musik / Hammerwerk: " + f.getFileName()); f.revealToUser(); } else say ("Die MIDI-Datei konnte nicht gesichert werden."); }
    else if (t == "export") { const bool st = (int) e["stems"] != 0; auto d = folder(); if (st) { d = d.getNonexistentChildFile (clean(), ""); d.createDirectory(); } const auto name = st ? clean() : d.getNonexistentChildFile (clean(), ".wav").getFileNameWithoutExtension(); const int n = proc.exportAudio (d, name, st); if (n == (st ? 13 : 1)) { say ("Gesichert unter Musik / Hammerwerk."); (st ? d : d.getChildFile (name + ".wav")).revealToUser(); } else say ("Der Export ist fehlgeschlagen."); }
    else if (t == "ready") { ready = true; sendAll(); }
}
void HammerwerkEditor::sendAll()
{
    version = proc.stateVersion; juce::Array<juce::var> p, g, us; for (int i = 0; i < NP; ++i) { sent[(size_t) i] = proc.value (i); p.add (sent[(size_t) i]); } for (auto& x : proc.pats) g.add (x);
    for (auto& s : proc.samples) { if (! s.data) { us.add ({}); continue; } juce::Array<juce::var> pk; const auto& d = s.data->d; for (size_t k = 0; k < 120; ++k) { float m = 0; for (size_t j = k * d.size() / 120; j < (k + 1) * d.size() / 120; ++j) m = std::max (m, std::abs (d[j])); pk.add (m); } auto* o = new juce::DynamicObject(); us.add (juce::var (o)); o->setProperty ("n", s.name); o->setProperty ("pk", pk); }
    auto* a = new juce::DynamicObject(); const juce::var av (a); a->setProperty ("p", p); a->setProperty ("g", g); a->setProperty ("scene", proc.scene); a->setProperty ("perf", proc.perf); a->setProperty ("sel", (int) proc.engine->want); a->setProperty ("run", (bool) proc.engine->run); a->setProperty ("c", proc.uiInfo); a->setProperty ("us", us); a->setProperty ("u", userFile().loadFileAsString());
    auto* o = new juce::DynamicObject(); const juce::var ov (o); o->setProperty ("all", av); web.emitEventIfBrowserIsVisible ("nat", ov);
}
void HammerwerkEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion) { sendAll(); return; }
    auto& e = *proc.engine; juce::Array<juce::var> m, p; for (auto& c : e.curStep) m.add ((int) c); for (auto l : e.level) m.add (std::round (l * 100) / 100); for (auto& h : e.hits) m.add ((int) (h & 0xffff)); m.add ((int) e.curPat); m.add (e.gr); m.add (e.peak); m.add (e.hostTempo ? e.bpm : proc.value (Base + BPM)); m.add (e.run || (e.hostPlay && proc.value (Base + HST) > .5f) ? 1 : 0);
    for (int i = 0; i < NP; ++i) if (const float v = proc.value (i); std::abs (v - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = v; p.add (juce::Array<juce::var> { i, v }); }
    auto* o = new juce::DynamicObject(); const juce::var msg (o); o->setProperty ("m", m); if (e.ringW != e.ringR) { juce::Array<juce::var> q; while (e.ringR != e.ringW) { q.add ((juce::int64) (juce::uint32) e.ring[(size_t) (e.ringR & 63)]); ++e.ringR; } o->setProperty ("r", q); } if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", msg);
}
