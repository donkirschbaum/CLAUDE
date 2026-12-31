#include "PluginEditor.h"
#include "BinaryData.h"
using namespace dr;

juce::File DoppelrunglerEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("DOPPELRUNGLER").getChildFile ("User.json");
}

DoppelrunglerEditor::DoppelrunglerEditor (DoppelrunglerProcessor& p) : AudioProcessorEditor (p), proc (p),
    web (juce::WebBrowserComponent::Options {}
       #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("DOPPELRUNGLER")))
       #endif
        .withNativeIntegrationEnabled()
        .withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
        {
            if (path != "/" && path != "/index.html") return std::nullopt;
            const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
            return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
        }))
{
    const int w = proc.editorW, h = proc.editorH;
    addAndMakeVisible (web); setResizable (true, true); setResizeLimits (480, 420, 2600, 1700); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}

DoppelrunglerEditor::~DoppelrunglerEditor() { stopTimer(); grab (-1); }
void DoppelrunglerEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }
void DoppelrunglerEditor::emit (juce::DynamicObject* o) { const juce::var v (o); web.emitEventIfBrowserIsVisible ("nat", v); }
void DoppelrunglerEditor::grab (int i) { if (held >= 0) proc.gesture (held, false); held = i; if (i >= 0) proc.gesture (i, true); }

void DoppelrunglerEditor::sendAll()
{
    version = proc.stateVersion; auto* o = new juce::DynamicObject(); juce::Array<juce::var> a, c;
    for (int i = 0; i < NumPar; ++i) { sent[(size_t) i] = proc.value (i); a.add (sent[(size_t) i]); }
    for (auto& m : proc.engine.cable) c.add ((juce::int64) m.load());
    o->setProperty ("all", a); o->setProperty ("c", c); o->setProperty ("name", proc.patchName);
    if (auto f = userFile(); f.existsAsFile()) o->setProperty ("user", f.loadFileAsString());
    emit (o);
}

void DoppelrunglerEditor::setCables (const juce::var& v)
{
    if (auto* a = v.getArray(); a != nullptr && a->size() == NumIn)
        for (int k = 0; k < NumIn; ++k) proc.engine.patch (k, (uint32_t) (juce::int64) a->getReference (k));
}

void DoppelrunglerEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"]; const auto v = [&e] { return (float) (double) e["v"]; };
    if (t == "set") { if (i >= 0 && i < NumPar) { proc.setValue (i, v()); sent[(size_t) i] = proc.value (i); } }
    else if (t == "all")
    {
        grab (-1);
        if (auto* a = e["v"].getArray(); a != nullptr && a->size() == NumPar)
            for (int k = 0; k < NumPar; ++k) { proc.setValue (k, (float) (double) a->getReference (k)); sent[(size_t) k] = proc.value (k); }
        setCables (e["c"]);
    }
    else if (t == "patch") { setCables (e["c"]); proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails {}.withNonParameterStateChanged (true)); }
    else if (t == "grab") grab (juce::isPositiveAndBelow (i, (int) NumPar) && v() > .5f ? i : -1);
    else if (t == "note") proc.note ((int) e["n"], v());
    else if (t == "info") proc.patchName = e["s"].toString();
    else if (t == "user")
    {
        const auto f = userFile(); f.getParentDirectory().createDirectory();
        if (! f.replaceWithText (e["s"].toString())) { auto* o = new juce::DynamicObject(); o->setProperty ("say", "The patch could not be saved."); emit (o); }
    }
    else if (t == "ready") { ready = true; sendAll(); }
}

void DoppelrunglerEditor::timerCallback()
{
    if (! ready) return;
    if (version != proc.stateVersion) { sendAll(); return; }
    const auto& e = proc.engine; juce::Array<juce::var> m, p; const auto r = [] (float x) { return std::round (x * 1000) / 1000; };
    m.add (r (e.peak)); m.add ((int) e.u[0].reg); m.add ((int) e.u[1].reg);
    for (auto& u : e.u) { m.add (r (u.out[TRI1])); m.add (r (u.out[TRI2])); }
    m.add (0); for (int i = 0; i < 128; ++i) m.add (r (e.scope[(e.scopeW + 128 + i) & 255]));
    for (int i = 0; i < NumPar; ++i) if (const float x = proc.value (i); std::abs (x - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = x; p.add (juce::Array<juce::var> { i, x }); }
    auto* o = new juce::DynamicObject(); o->setProperty ("m", m); if (! p.isEmpty()) o->setProperty ("p", p); emit (o);
}
