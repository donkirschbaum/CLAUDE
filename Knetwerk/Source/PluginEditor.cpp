#include "PluginEditor.h"
#include "BinaryData.h"

juce::File KnetEditor::folder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    d = d.getChildFile ("KNETWERK").getChildFile ("Sounds"); d.createDirectory(); return d;
}
// Windows uses WebView2, which needs a writable folder
static juce::WebBrowserComponent::Options webOptions()
{
    juce::WebBrowserComponent::Options o;
   #if JUCE_WINDOWS
    o = o.withBackend (juce::WebBrowserComponent::Options::Backend::webview2).withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("KNETWERK").getChildFile ("WebView2")).withStatusBarDisabled().withBackgroundColour (juce::Colour (0xff1d4d45)));
   #endif
    return o;
}
KnetEditor::KnetEditor (KnetProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      web (webOptions().withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
               .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
               {
                   if (path != "/" && path != "/index.html") return std::nullopt;
                   const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
                   return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
               }))
{
    const int w = proc.editorW; addAndMakeVisible (web); constexpr double ratio = 1280. / KW_HEIGHT; setResizable (true, true); setResizeLimits (900, (int) (900 / ratio), 2400, (int) (2400 / ratio)); getConstrainer()->setFixedAspectRatio (ratio); setSize (w, (int) (w / ratio));
    loads = proc.loads; web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
KnetEditor::~KnetEditor() { stopTimer(); for (size_t i = 0; i < grab.size(); ++i) if (grab[i] > 0) proc.params[i]->endChangeGesture(); }
void KnetEditor::reply (const std::string& s, const char* k) { if (s.empty()) return; auto* o = new juce::DynamicObject(); o->setProperty (k, juce::String::fromUTF8 (s.c_str())); web.emitEventIfBrowserIsVisible ("nat", juce::var (o)); }
void KnetEditor::sendUser() { juce::Array<juce::var> a; auto f = folder().findChildFiles (juce::File::findFiles, false, "*.knet"); f.sort(); for (const auto& x : f) a.add (x.getFileNameWithoutExtension()); reply (juce::JSON::toString (juce::var (a), true).toStdString(), "u"); }
void KnetEditor::event (const juce::var& e)
{
    if (const auto u = e["u"].toString(); u.isNotEmpty())
    {
        const auto n = juce::File::createLegalFileName (e["n"].toString()).trim(); const auto f = folder().getChildFile (n + ".knet");
        if (u == "save" && n.isNotEmpty()) { reply (proc.exec ("N" + n.toStdString())); std::string s; { s = proc.exec ("X"); } const auto j = juce::JSON::parse (juce::String::fromUTF8 (s.c_str())); if (! f.replaceWithText (j["proj"].toString(), false, false, "\n")) reply ("{\"err\":\"Saving failed\"}"); }
        else if (u == "load" && f.existsAsFile()) reply (proc.exec ("L" + f.loadFileAsString().toStdString()));
        else if (u == "del" && n.isNotEmpty()) f.moveToTrash();
        return sendUser();
    }
    const auto c = e["c"].toString().toStdString(); if (c.empty()) return; if (c[0] == 'd' && ! ready) { ready = true; sendHost(); }
    if (c[0] == 's') { int i = 0; float v = 0; if (std::sscanf (c.c_str() + 1, "%d %f", &i, &v) == 2 && i >= 0 && i < kw::kParams) { auto* p = proc.params[(size_t) i]; auto& g = grab[(size_t) i]; if (g == 0) p->beginChangeGesture(); g = 12; proc.exec (c); } }
    else if (c[0] == 'c') { if (c.back() == '1' && ! proc.haveHost) reply ("{\"err\":\"No DAW with a tempo found. Host sync works inside a DAW.\"}"); else { proc.playWanted = false; proc.hostSync = c.back() == '1'; } sendHost(); }
    else if (c[0] == 'p') { if (proc.hostSync && proc.haveHost) reply ("{\"err\":\"Host is on: start and stop in your DAW, or switch Host off\"}"); else proc.playWanted = c.back() == '1'; }
    else if (c[0] != 'k') { if (c[0] == 'w') drawn = true; reply (proc.exec (c)); }
}
void KnetEditor::timerCallback()
{
    for (size_t i = 0; i < grab.size(); ++i) if (grab[i] > 0 && --grab[i] == 0) proc.params[i]->endChangeGesture();
    if (! ready) return; if (loads != proc.loads) { loads = proc.loads; reply (proc.exec ("d")); sendHost(); } reply (proc.status());
}
