#include "PluginEditor.h"
#include "BinaryData.h"
using namespace fw;
juce::File FernwehEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("FERNWEH").getChildFile ("Sounds.json");
}
FernwehEditor::FernwehEditor (FernwehProcessor& p) : AudioProcessorEditor (p), proc (p),
    web (juce::WebBrowserComponent::Options {}.withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
        {
            if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
            return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
        }))
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); setResizable (true, true); setResizeLimits (420, 480, 2400, 1600); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
FernwehEditor::~FernwehEditor() { stopTimer(); for (int i = 0; i < NP; ++i) if (grabbed[(size_t) i]) proc.param (i)->endChangeGesture(); }
void FernwehEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }
void FernwehEditor::say (const juce::String& t) { auto* o = new juce::DynamicObject(); o->setProperty ("say", t); web.emitEventIfBrowserIsVisible ("nat", juce::var (o)); }
void FernwehEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"]; const float v = (float) (double) e["v"]; const bool ok = i >= 0 && i < NP;
    auto put = [this] (int k, float x, bool gesture) { auto* q = proc.param (k); const float n = q->convertTo0to1 (x); if (std::abs (n - q->getValue()) > 1e-6f) { if (gesture) q->beginChangeGesture(); q->setValueNotifyingHost (n); if (gesture) q->endChangeGesture(); } sent[(size_t) k] = proc.value (k); };
    auto steps = [this] (const juce::var& d) { if (auto* a = d.getArray(); a && a->size() == 16) { std::array<int, 16> s; for (int k = 0; k < 16; ++k) s[(size_t) k] = (int) (*a)[k]; proc.setSteps (s); } };
    if (t == "set" && ok) put (i, v, ! grabbed[(size_t) i]);
    else if (t == "grab" && ok) { const bool on = (int) e["on"] != 0; auto& g = grabbed[(size_t) i]; if (on != g) { g = on; if (on) proc.param (i)->beginChangeGesture(); else proc.param (i)->endChangeGesture(); } }
    else if (t == "steps") steps (e["d"]);
    else if (t == "all") { if (auto* a = e["p"].getArray(); a && a->size() == NP) for (int k = 0; k < NP; ++k) put (k, (float) (double) (*a)[k], false); steps (e["s"]); proc.uiInfo = e["c"].toString(); }
    else if (t == "note") proc.note (juce::jlimit (0, 127, (int) e["n"]), juce::jlimit (0.f, 1.f, v));
    else if (t == "panic") proc.panic();
    else if (t == "tape") proc.tape ((int) e["play"] != 0, (int) e["rec"] != 0, (int) e["arm"]);
    else if (t == "clear" && i >= 0 && i < 4) proc.engine.tape.wantClear[i] = true;
    else if (t == "user") { auto f = userFile(); f.getParentDirectory().createDirectory(); if (! f.replaceWithText (e["s"].toString())) say ("The sound could not be saved."); }
    else if (t == "sample") { juce::MemoryOutputStream o; if (juce::Base64::convertFromBase64 (o, e["b"].toString())) { const auto* q = static_cast<const juce::int16*> (o.getData()); std::vector<float> d (o.getDataSize() / 2); for (size_t k = 0; k < d.size(); ++k) d[k] = q[k] / 32767.f; proc.setSample (std::move (d), (double) e["sr"], e["n"].toString()); } }
    else if (t == "export") { auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Fernweh"); d.createDirectory(); auto f = d.getNonexistentChildFile ("Fernweh Tape", ".wav"); if (proc.exportTape (f)) { say ("Saved " + f.getFileName() + " in Music / Fernweh."); f.revealToUser(); } else { f.deleteFile(); say ("The tape is empty. Record a track first."); } }
    else if (t == "ready") { ready = true; sendAll(); }
}
void FernwehEditor::sendAll()
{
    version = proc.stateVersion; juce::Array<juce::var> p, s; for (int i = 0; i < NP; ++i) { sent[(size_t) i] = proc.value (i); p.add (sent[(size_t) i]); } for (int x : proc.getSteps()) s.add (x);
    auto* a = new juce::DynamicObject(); a->setProperty ("p", p); a->setProperty ("s", s); a->setProperty ("c", proc.uiInfo); a->setProperty ("u", userFile().loadFileAsString());
    auto* o = new juce::DynamicObject(); o->setProperty ("all", juce::var (a)); web.emitEventIfBrowserIsVisible ("nat", juce::var (o));
}
void FernwehEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion) { sendAll(); return; }
    auto& t = proc.engine.tape; int f = 0; for (int i = 0; i < 4; ++i) if (t.filled[i]) f |= 1 << i;
    juce::Array<juce::var> m { (int) proc.engine.curStep, (int) proc.engine.active, (float) t.shown, (bool) t.play ? 1 : 0, (bool) t.rec ? 1 : 0, (int) t.arm, f, (float) proc.bpm, 0, (float) proc.beat }, w, p; for (auto& x : proc.scope) w.add (std::round (x.load() * 1000) / 1000);
    for (int i = 0; i < NP; ++i) if (const float v = proc.value (i); std::abs (v - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = v; p.add (juce::Array<juce::var> { i, v }); }
    auto* o = new juce::DynamicObject(); const juce::var msg (o); o->setProperty ("m", m); o->setProperty ("w", w); if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", msg);
}
