#include "PluginEditor.h"
#include "BinaryData.h"

using Web = juce::WebBrowserComponent;

static Web::Options webOptions()                           // Windows: WebView2 braucht einen beschreibbaren Ordner
{
    Web::Options o;
   #if JUCE_WINDOWS
    o = o.withBackend (Web::Options::Backend::webview2).withWinWebView2Options (Web::Options::WinWebView2 {}
            .withUserDataFolder (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("STREUGUT").getChildFile ("WebView2"))
            .withStatusBarDisabled().withBackgroundColour (juce::Colour (0xffd3dce0)));
   #endif
    return o;
}
static std::vector<std::byte> toBytes (const void* d, size_t n) { const auto* b = static_cast<const std::byte*> (d); return { b, b + n }; }

StreugutEditor::StreugutEditor (StreugutProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      web (webOptions().withNativeIntegrationEnabled()
               .withEventListener ("ui", [this] (const juce::var& v) { event (v); })
               .withResourceProvider ([this] (const juce::String& path) { return resource (path); }))
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); setResizable (true, true); setResizeLimits (900, 562, 2560, 1600); setSize (w, h);
    loads = proc.loads; web.goToURL (Web::getResourceProviderRoot()); startTimerHz (30);
}
StreugutEditor::~StreugutEditor() { stopTimer(); for (size_t i = 0; i < held.size(); ++i) if (held[i]) proc.params[i]->endChangeGesture(); }
void StreugutEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }

std::optional<Web::Resource> StreugutEditor::resource (const juce::String& path)
{
    const auto file = path.upToFirstOccurrenceOf ("?", false, false);
    if (file == "/" || file == "/index.html") return Web::Resource { toBytes (BinaryData::index_html, (size_t) BinaryData::index_htmlSize), "text/html" };
    if (file == "/user.raw") { const juce::ScopedLock l (proc.dataLock); return Web::Resource { toBytes (proc.user.pcm.data(), proc.user.pcm.size() * 2), "application/octet-stream" }; }
    return std::nullopt;
}
juce::File StreugutEditor::folder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    d = d.getChildFile ("STREUGUT").getChildFile ("Presets"); d.createDirectory(); return d;
}
static juce::var object (std::initializer_list<std::pair<const char*, juce::var>> l) { auto* o = new juce::DynamicObject(); for (const auto& [k, v] : l) o->setProperty (k, v); return juce::var (o); }

void StreugutEditor::sendState()
{
    juce::Array<juce::var> v; for (size_t i = 0; i < shown.size(); ++i) { shown[i] = proc.params[i]->getValue(); v.add (shown[i]); }
    const juce::ScopedLock l (proc.dataLock); const bool own = proc.source == StreugutProcessor::kUser;
    web.emitEventIfBrowserIsVisible ("nat", object ({ { "st", object ({ { "v", v }, { "smp", proc.source.load() }, { "host", proc.hostSync.load() }, { "ui", proc.ui }, { "user", own ? juce::var (proc.user.name) : juce::var() }, { "rate", proc.user.rate } }) } }));
}
void StreugutEditor::sendList()
{
    juce::StringArray n; for (const auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.json")) if (! f.getFileName().startsWithChar ('_')) n.add (f.getFileNameWithoutExtension());
    n.sortNatural(); juce::Array<juce::var> a; for (const auto& s : n) a.add (s); web.emitEventIfBrowserIsVisible ("nat", object ({ { "list", a } }));
}

void StreugutEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = e["i"]; const float v = (float) (double) e["v"]; const bool valid = i >= 0 && i < sg::kNumParams;
    auto set = [this] (size_t k, float x) { shown[k] = x; if (std::abs (proc.params[k]->getValue() - x) > 1e-6f) proc.params[k]->setValueNotifyingHost (x); };
    if (t == "p" && valid) set ((size_t) i, juce::jlimit (0.f, 1.f, v));
    else if (t == "grab" && valid) { const bool on = (int) e["on"] != 0; if (on != held[(size_t) i]) { held[(size_t) i] = on; if (on) proc.params[(size_t) i]->beginChangeGesture(); else proc.params[(size_t) i]->endChangeGesture(); } }
    else if (t == "all") { if (const auto* a = e["v"].getArray()) for (int k = 0; k < juce::jmin (a->size(), (int) sg::kNumParams); ++k) set ((size_t) k, juce::jlimit (0.f, 1.f, (float) (double) (*a)[k])); }
    else if (t == "n") proc.play (e["k"], v);
    else if (t == "src") proc.selectSource (i);
    else if (t == "bend") proc.control (StreugutProcessor::Bend, v);
    else if (t == "wheel") proc.control (StreugutProcessor::Wheel, v);
    else if (t == "panic") proc.control (StreugutProcessor::Panic, 0);
    else if (t == "host") proc.hostSync = (int) e["on"] != 0;
    else if (t == "ui") { const juce::ScopedLock l (proc.dataLock); proc.ui = e["s"].toString(); }
    else if (t == "ub") { upload.reset(); uploadRate = e["rate"]; uploadName = e["name"].toString(); }
    else if (t == "uc") { if (upload.getDataSize() < 16000000) juce::Base64::convertFromBase64 (upload, e["d"].toString()); }
    else if (t == "ue") { std::vector<int16_t> pcm (upload.getDataSize() / 2); if (! pcm.empty()) std::memcpy (pcm.data(), upload.getData(), pcm.size() * 2); upload.reset(); proc.setUserSample (std::move (pcm), uploadRate, uploadName); }
    else if (t == "put") { presetFile (e["n"].toString()).replaceWithText (e["d"].toString()); sendList(); }
    else if (t == "del") { presetFile (e["n"].toString()).moveToTrash(); sendList(); }
    else if (t == "list") sendList();
    else if (t == "get") { const auto f = presetFile (e["n"].toString()); web.emitEventIfBrowserIsVisible ("nat", object ({ { "got", e["n"] }, { "data", f.existsAsFile() ? f.loadFileAsString() : juce::String() } })); }
    else if (t == "ready") { ready = true; sendState(); sendList(); }
}

void StreugutEditor::timerCallback()
{
    if (! ready) return; if (loads != proc.loads) { loads = proc.loads; sendState(); }
    float p[sg::Engine::kPack]; const int n = proc.packView (p); juce::Array<juce::var> s; s.ensureStorageAllocated (n); for (int i = 0; i < n; ++i) s.add (std::round (p[i] * 10000.f) / 10000.f);
    auto m = object ({ { "s", s }, { "h", proc.haveHost.load() } });
    bool changed = false; for (size_t i = 0; i < shown.size(); ++i) if (std::abs (proc.params[i]->getValue() - shown[i]) > 1e-4f) changed = true;
    if (changed) { juce::Array<juce::var> v; for (size_t i = 0; i < shown.size(); ++i) { shown[i] = proc.params[i]->getValue(); v.add (shown[i]); } m.getDynamicObject()->setProperty ("v", v); }
    web.emitEventIfBrowserIsVisible ("nat", m);
}
