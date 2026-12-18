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

DubkammerEditor::DubkammerEditor (DubkammerProcessor& p)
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
               }))
{
    const int w = proc.editorW, h = proc.editorH;             // setResizeLimits verändert die Größe schon vorab
    addAndMakeVisible (web); setResizable (true, true); setResizeLimits (760, 560, 2400, 1600); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
DubkammerEditor::~DubkammerEditor()
{
    stopTimer(); proc.keys.allNotesOff (1);
    for (int i = 0; i < NP; ++i) if (grabbed[(size_t) i]) proc.param (i)->endChangeGesture();
    if (auto* t = proc.param (pthr); t->getValue() > .5f) t->setValueNotifyingHost (0);   // der Wurf-Knopf darf nicht hängen bleiben
}
void DubkammerEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }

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
    else if (t == "ready") { ready = true; sendAll(); }
}

void DubkammerEditor::sendAll()
{
    version = proc.stateVersion.load(); juce::Array<juce::var> p, s; for (int i = 0; i < NP; ++i) { sent[(size_t) i] = proc.value (i); p.add (sent[(size_t) i]); }
    float a[MAXSTEP][STEPF]; proc.getSteps (a); for (auto& r : a) for (float v : r) s.add (v);
    auto* all = new juce::DynamicObject(); all->setProperty ("p", p); all->setProperty ("s", s); all->setProperty ("c", proc.uiInfo); all->setProperty ("u", userFile().loadFileAsString());
    auto* o = new juce::DynamicObject(); o->setProperty ("all", juce::var (all)); web.emitEventIfBrowserIsVisible ("nat", juce::var (o));
}

void DubkammerEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion.load()) { sendAll(); return; }
    auto* o = new juce::DynamicObject(); const juce::var msg (o); juce::Array<juce::var> m, l, p;
    for (auto& x : proc.meter) m.add (x.load()); for (int i = 0; i < 128; ++i) if (proc.lit[(size_t) (i / 32)].load() >> (i % 32) & 1u) l.add (i);
    for (int i = 0; i < NP; ++i) if (const float v = proc.value (i); std::abs (v - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = v; juce::Array<juce::var> q; q.add (i); q.add (v); p.add (juce::var (q)); }
    o->setProperty ("m", m); o->setProperty ("l", l); if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", msg);
}
