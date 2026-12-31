#include "PluginEditor.h"
#include "BinaryData.h"
using namespace es;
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
        }))
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); setResizable (true, true); setResizeLimits (480, 420, 2600, 1700); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
EigensinnEditor::~EigensinnEditor() { stopTimer(); grab (-1); }
void EigensinnEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }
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
    auto* o = new juce::DynamicObject(); o->setProperty ("m", m); if (! p.isEmpty()) o->setProperty ("p", p); emit (o);
}
