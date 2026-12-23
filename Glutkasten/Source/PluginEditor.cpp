#include "PluginEditor.h"
#include "BinaryData.h"
using namespace glut;

static juce::File userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("GLUTKASTEN").getChildFile ("MyPresets.json");
}

static juce::var floats (const float* d, int n) { juce::Array<juce::var> a; a.ensureStorageAllocated (n); for (int i = 0; i < n; ++i) a.add (d[i]); return a; }

GlutEditor::GlutEditor (GlutProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      web (juce::WebBrowserComponent::Options {}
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
    addAndMakeVisible (web); setResizable (true, true); setResizeLimits (720, 500, 2000, 1400); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
GlutEditor::~GlutEditor() { stopTimer(); for (int i = 0; i < NP; ++i) if (grabbed[(size_t) i]) proc.param (i)->endChangeGesture(); }
void GlutEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }

void GlutEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"];
    if (t == "cmd")
    {
        const int op = (int) e["op"]; const float v = (float) (double) e["v"];
        if (op == opSET && i >= 0 && i < NP)
        {
            auto* q = proc.param (i); const bool g = ! grabbed[(size_t) i];
            if (g) q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (clampP (i, v))); if (g) q->endChangeGesture(); sent[(size_t) i] = proc.value (i);
        }
        else
        {
            proc.command (op, i, (int) e["j"], (int) e["k"], v, (juce::uint32) (juce::int64) e["seed"]);
            if (op != opSTEP) sendAll();
        }
    }
    else if (t == "grab" && i >= 0 && i < NP) { const bool on = (int) e["on"] != 0; auto& g = grabbed[(size_t) i]; if (on != g) { g = on; if (on) proc.param (i)->beginChangeGesture(); else proc.param (i)->endChangeGesture(); } }
    else if (t == "user") { auto f = userFile(); f.getParentDirectory().createDirectory(); f.replaceWithText (e["s"].toString()); }
    else if (t == "play") proc.playReq = (int) e["v"] != 0 ? 1 : 0;
    else if (t == "trig") proc.trigReq = (int) e["part"];
    else if (t == "info") { proc.kit = (int) e["kit"]; proc.seq = (int) e["seq"]; }
    else if (t == "all")
    {
        const auto* p = e["p"].getArray(); const auto* s = e["s"].getArray();
        if (p != nullptr && s != nullptr && p->size() == NP && s->size() == NS)
        {
            auto st = std::make_unique<State>(); for (int k = 0; k < NP; ++k) st->P[k] = (float) (double) (*p)[k]; for (int k = 0; k < NS; ++k) st->S[k] = (float) (double) (*s)[k];
            proc.setAll (st->P, st->S); sendAll();
        }
    }
    else if (t == "sample")
    {
        juce::MemoryOutputStream m; if (! juce::Base64::convertFromBase64 (m, e["d"].toString())) return;
        const auto* d = static_cast<const juce::int16*> (m.getData()); std::vector<float> f (m.getDataSize() / 2);
        for (size_t k = 0; k < f.size(); ++k) f[k] = d[k] / 32768.f;
        proc.setSample ((int) e["part"], std::move (f), (float) (double) e["rate"]);
    }
    else if (t == "ready")
    {
        auto* o = new juce::DynamicObject(); o->setProperty ("meta", juce::String (metaJson())); web.emitEventIfBrowserIsVisible ("nat", juce::var (o));
        ready = true; sendAll();
    }
}

void GlutEditor::sendAll()
{
    version = proc.stateVersion.load(); const auto s = proc.snapshot(); std::copy (s->P, s->P + NP, sent.begin());
    juce::Array<juce::var> sm; for (int i = 0; i < NPART; ++i) if (proc.hasSample (i)) sm.add (i);
    auto* all = new juce::DynamicObject(); all->setProperty ("p", floats (s->P, NP)); all->setProperty ("s", floats (s->S, NS)); all->setProperty ("kit", proc.kit); all->setProperty ("seq", proc.seq); all->setProperty ("sm", sm); all->setProperty ("u", userFile().loadFileAsString());
    auto* o = new juce::DynamicObject(); o->setProperty ("all", juce::var (all)); web.emitEventIfBrowserIsVisible ("nat", juce::var (o));
}

void GlutEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion.load()) { sendAll(); return; }
    juce::Array<juce::var> m, p; m.add (proc.uiStep.load()); m.add (proc.uiLevel.load()); m.add (proc.uiPlaying.load()); m.add (proc.uiBpm.load());
    for (int i = 0; i < NP; ++i) if (const float v = proc.value (i); std::abs (v - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = v; juce::Array<juce::var> q; q.add (i); q.add (v); p.add (juce::var (q)); }
    auto* o = new juce::DynamicObject(); o->setProperty ("m", m); if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", juce::var (o));
}
