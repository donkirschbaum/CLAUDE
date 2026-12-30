#include "PluginEditor.h"
#include "BinaryData.h"

static const juce::Colour ink (0xff0e181f), key (0xff2a3d4a), light (0xffece6d6), mint (0xff5fd6b4);
static juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

void DragTile::paint (juce::Graphics& g)
{
    g.setColour (ready ? (main ? mint : light) : key); g.fillRoundedRectangle (getLocalBounds().toFloat(), 3); g.setColour (ready ? ink : light.withAlpha (.6f)); g.setFont (juce::FontOptions (14.f, juce::Font::bold));
    g.drawFittedText (text, getLocalBounds().reduced (6, 0), juce::Justification::centred, 1, .7f);
}
void DragTile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || ! ready || e.getDistanceFromDragStart() < 5) return; dragging = true;
    if (const auto f = file(); f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

ExportBar::ExportBar (KreuzProcessor& p) : proc (p)
{
    for (auto& t : temp) t = juce::File::createTempFile ("wav");
    for (int b : { 1, 2, 4, 8 }) bars.addItem (juce::String (b) + (b == 1 ? " Takt" : " Takte"), b); bars.setSelectedId (4, juce::dontSendNotification);
    bars.setColour (juce::ComboBox::backgroundColourId, key); bars.setColour (juce::ComboBox::outlineColourId, key); bars.setColour (juce::ComboBox::textColourId, light); addAndMakeVisible (bars);
    show.setButtonText (
       #if JUCE_WINDOWS
        "Im Explorer zeigen"
       #else
        "Im Finder zeigen"
       #endif
        ); show.setColour (juce::TextButton::buttonColourId, key); show.setColour (juce::TextButton::textColourOffId, light); addAndMakeVisible (show);
    show.onClick = [this] { if (state == 2) { juce::File f; for (size_t i = 0; i < 9; ++i) if (used[i]) f = save (i); f.revealToUser(); } };
    for (size_t i = 0; i < 9; ++i) { tile[i].main = i == 0; tile[i].file = [this, i] { return save (i); }; addAndMakeVisible (tile[i]); }
}
ExportBar::~ExportBar() { stopTimer(); pool.removeAllJobs (true, 10000); for (auto& t : temp) t.deleteFile(); }
void ExportBar::resized()
{
    auto r = getLocalBounds().reduced (12, 8); bars.setBounds (r.removeFromLeft (100)); r.removeFromLeft (8); show.setBounds (r.removeFromRight (130)); r.removeFromRight (8); const int w = r.getWidth() / 10;
    tile[0].setBounds (r.removeFromLeft (w * 2).withTrimmedRight (5)); for (size_t i = 1; i < 9; ++i) tile[i].setBounds (r.removeFromLeft (w).withTrimmedRight (5));
}
void ExportBar::timerCallback()
{
    const auto j = proc.job (bars.getSelectedId()); if (j.key != seen) { seen = j.key; still = 0; } else ++still;
    if (state != 1 && j.key != done && still >= 3) { done = j.key; name = j.name; bpm = j.bpm; state = 1; pool.addJob ([this, j] { auto* t = juce::ThreadPoolJob::getCurrentThreadPoolJob(); state = KreuzProcessor::render (j, temp, used, [t] { return t != nullptr && t->shouldExit(); }) ? 2 : 3; }); }
    const bool ok = state == 2 && j.key == done;
    for (size_t i = 0; i < 9; ++i) { auto& t = tile[i]; const bool r = ok && used[i]; const auto text = i == 0 ? (ok ? juce::String ("Mix in die DAW ziehen") : u8 ("Rechnet …")) : "Spur " + juce::String ((int) i); if (r != t.ready || text != t.text) { t.ready = r; t.text = text; t.repaint(); } }
    show.setEnabled (ok);
}
juce::File ExportBar::save (size_t i)                       // fester Ort, damit die DAW die Datei spaeter wiederfindet
{
    if (savedKey[i] == done && saved[i].existsAsFile()) return saved[i]; const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("KREUZBLENDE"); d.createDirectory();
    saved[i] = d.getNonexistentChildFile (juce::File::createLegalFileName (name + " " + juce::String (bpm, 1) + " BPM " + (i == 0 ? "Mix" : "Spur " + juce::String ((int) i))), ".wav"); if (! temp[i].copyFileTo (saved[i])) saved[i] = temp[i]; savedKey[i] = done; return saved[i];
}

juce::File KreuzEditor::folder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    d = d.getChildFile ("KREUZBLENDE").getChildFile ("Projekte"); d.createDirectory(); return d;
}

// Windows zeigt die Oberflaeche mit WebView2, das einen beschreibbaren Ordner braucht
static juce::WebBrowserComponent::Options webOptions()
{
    juce::WebBrowserComponent::Options o;
   #if JUCE_WINDOWS
    o = o.withBackend (juce::WebBrowserComponent::Options::Backend::webview2).withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("KREUZBLENDE").getChildFile ("WebView2")).withStatusBarDisabled().withBackgroundColour (juce::Colour (0xff14212a)));
   #endif
    return o;
}

KreuzEditor::KreuzEditor (KreuzProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      web (webOptions()
               .withNativeIntegrationEnabled()
               .withEventListener ("ui", [this] (const juce::var& v) { event (v); })
               .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
               {
                   if (path != "/" && path != "/index.html") return std::nullopt;
                   const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
                   return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
               })), bar (p)
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); addChildComponent (bar); setResizable (true, true); setResizeLimits (1100, 720, 2400, 1600); setSize (w, h);
    loads = proc.loads; web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
KreuzEditor::~KreuzEditor() { stopTimer(); for (size_t i = 0; i < grab.size(); ++i) if (grab[i] > 0) proc.params[i]->endChangeGesture(); proc.exec ("v -1"); proc.exec ("f 0"); }
void KreuzEditor::resized() { auto r = getLocalBounds(); if (bar.isVisible()) bar.setBounds (r.removeFromBottom (48)); web.setBounds (r); proc.editorW = getWidth(); proc.editorH = getHeight(); }

// Umlaute als Unicode-Folge, damit die Nachricht reines ASCII ist
static juce::String ascii (const std::string& s)
{
    std::string o; o.reserve (s.size() + 64); char b[8];
    for (size_t i = 0; i < s.size();) { const auto c = (unsigned char) s[i]; if (c < 128) { o += (char) c; ++i; continue; } const int n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2; uint32_t v = c & (0xFFu >> (n + 1)); for (int k = 1; k < n && i + (size_t) k < s.size(); ++k) v = v << 6 | ((unsigned char) s[i + (size_t) k] & 63u); i += (size_t) n;
        if (v > 0xFFFF) { v -= 0x10000; std::snprintf (b, sizeof b, "\\u%04x", 0xD800 + (v >> 10)); o += b; v = 0xDC00 + (v & 1023); } std::snprintf (b, sizeof b, "\\u%04x", v & 0xFFFF); o += b; }
    return juce::String (o.c_str());
}
void KreuzEditor::reply (const std::string& s, const char* k) { if (s.empty()) return; auto* o = new juce::DynamicObject(); o->setProperty (k, ascii (s)); web.emitEventIfBrowserIsVisible ("nat", juce::var (o)); }
void KreuzEditor::sendUser() { juce::Array<juce::var> a; for (const auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.kreuz")) a.add (f.getFileNameWithoutExtension()); reply (juce::JSON::toString (juce::var (a), true).toStdString(), "u"); }
void KreuzEditor::setHost (int i, float v)
{
    auto* p = proc.params[(size_t) i]; auto& g = grab[(size_t) i]; if (g == 0) p->beginChangeGesture(); g = 12; p->setValueNotifyingHost (p->convertTo0to1 (v));
}
void KreuzEditor::event (const juce::var& e)
{
    if (const auto u = e["u"].toString(); u.isNotEmpty())
    {
        const auto n = juce::File::createLegalFileName (e["n"].toString()); const auto f = folder().getChildFile (n + ".kreuz");
        if (u == "export") { bar.setVisible (! bar.isVisible()); resized(); }
        else if (u == "save" || u == "file") { if (! f.replaceWithText (juce::String::fromUTF8 (proc.exec ("z").c_str()))) reply ("{\"err\":\"Speichern hat nicht geklappt\"}"); else if (u == "file") f.revealToUser(); sendUser(); }
        else if (u == "load" && f.existsAsFile()) reply (proc.exec ("y" + f.loadFileAsString().toStdString()));
        else if (u == "del" && n.isNotEmpty()) { f.moveToTrash(); sendUser(); }
        else sendUser();
        return;
    }
    const auto c = e["c"].toString().toStdString(); if (c.empty()) return; ready = true;
    if (c[0] == 'h') { const auto t = juce::StringArray::fromTokens (juce::String (c), " ", ""); const int i = t[1].getIntValue(); if (i >= 0 && i < KreuzProcessor::kHost) setHost (i, t[2].getFloatValue()); }
    else if (c[0] == 'c') { if (c.back() == '1' && ! proc.haveHost) reply ("{\"err\":\"Keine DAW mit Tempo gefunden\"}"); else proc.hostSync = c.back() == '1'; }
    else if (c[0] == 'p') { if (proc.hostSync && proc.haveHost) reply ("{\"err\":\"Host ist an: Start und Stop kommen aus der DAW\"}"); else proc.playWanted = c.back() == '1'; }
    else { if (c[0] == 'w') drawn = true; reply (proc.exec (c)); }
}
void KreuzEditor::timerCallback()
{
    for (size_t i = 0; i < grab.size(); ++i) if (grab[i] > 0 && --grab[i] == 0) proc.params[i]->endChangeGesture();
    if (! ready) return; if (loads != proc.loads) { loads = proc.loads; reply (proc.exec ("d")); } reply (proc.status());
}
