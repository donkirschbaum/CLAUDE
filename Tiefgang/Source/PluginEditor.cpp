#include "PluginEditor.h"
#include "BinaryData.h"
using namespace tiefgang;
static const juce::Colour ink (0xff14233a), panel (0xff2a3c58), light (0xfffdf6dd), magenta (0xffb3126b), sea (0xff9fd0e6);

void DragTile::paint (juce::Graphics& g)
{
    g.setColour (ready ? back : panel); g.fillRoundedRectangle (getLocalBounds().toFloat(), 4); g.setColour (ready ? fore : light.withAlpha (.7f)); g.setFont (juce::FontOptions (16.f, juce::Font::bold)); auto r = getLocalBounds().reduced (14, 0);
    if (ready) { const auto a = r.removeFromLeft (24).toFloat(); const float x = a.getX() + 7, y = a.getCentreY(); juce::Path p; p.addArrow ({ x, y + 8, x, y - 9 }, 3, 13, 8); g.fillPath (p); }
    g.drawFittedText (text, r, juce::Justification::centredLeft, 1, .75f);
}
void DragTile::mouseDrag (const juce::MouseEvent& e) { if (dragging || ! ready || e.getDistanceFromDragStart() < 5) return; dragging = true; if (const auto f = file(); f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); }

ExportBar::ExportBar (TiefgangProcessor& p) : proc (p), temp (juce::File::createTempFile ("wav"))
{
    midi.back = magenta; midi.fore = juce::Colours::white; wav.back = sea; wav.fore = ink; midi.file = [this] { return save (false); }; wav.file = [this] { return save (true); };
   #if JUCE_MAC
    show.setButtonText ("Show in Finder");
   #else
    show.setButtonText ("Show in Folder");
   #endif
    show.setColour (juce::TextButton::buttonColourId, panel); show.setColour (juce::TextButton::textColourOffId, light); show.setColour (juce::ComboBox::outlineColourId, panel);
    show.onClick = [this] { if (state == 2) { save (false); save (true).revealToUser(); } };
    addAndMakeVisible (midi); addAndMakeVisible (wav); addAndMakeVisible (show); startTimerHz (6);
}
ExportBar::~ExportBar() { stopTimer(); pool.removeAllJobs (true, 10000); temp.deleteFile(); }
void ExportBar::paint (juce::Graphics& g) { g.fillAll (ink); }
void ExportBar::resized() { auto r = getLocalBounds().reduced (12, 8); show.setBounds (r.removeFromRight (140)); r.removeFromRight (8); midi.setBounds (r.removeFromLeft (r.getWidth() / 2 - 4)); r.removeFromLeft (8); wav.setBounds (r); }
void ExportBar::timerCallback()
{
    const auto j = proc.job(); const auto k = j.hash(); if (k != seen) { seen = k; still = 0; } else ++still;
    if (state != 1 && k != done && still >= 2) { done = k; ready = j; state = 1; pool.addJob ([this, j] { auto* t = juce::ThreadPoolJob::getCurrentThreadPoolJob(); state = TiefgangProcessor::writeWav (j, temp, [t] { return t != nullptr && t->shouldExit(); }) ? 2 : 3; }); }
    const bool ok = state == 2 && k == done; auto set = [ok] (DragTile& t, const juce::String& s) { if (t.ready != ok || t.text != s) { t.ready = ok; t.text = s; t.repaint(); } };
    set (midi, ok ? "Drag MIDI to a track" : "MIDI ..."); set (wav, ok ? "Drag audio to a track" : "Audio ..."); show.setEnabled (ok);
}
juce::File ExportBar::save (bool w)                       // dauerhafter Ort, damit das Projekt die Datei später noch findet
{
    const auto k = done + (w ? "w" : "m"); if (const auto i = saved.find (k); i != saved.end() && i->second.existsAsFile()) return i->second;
    const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("TIEFGANG"); d.createDirectory(); const auto f = d.getNonexistentChildFile (ready.name, w ? ".wav" : ".mid");
    if (! (w ? temp.copyFileTo (f) : TiefgangProcessor::writeMidi (ready, f))) return {}; saved[k] = f; return f;
}

TiefgangEditor::TiefgangEditor (TiefgangProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      web (juce::WebBrowserComponent::Options {}
               .withNativeIntegrationEnabled()
               .withEventListener ("ui", [this] (const juce::var& v) { event (v); })
               .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
               {
                   if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
                   return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
               })), bar (p)
{
    const int w = proc.editorW, h = proc.editorH; addAndMakeVisible (web); addAndMakeVisible (bar); setResizable (true, true); setResizeLimits (760, 560, 2400, 1600); setSize (w, h);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
TiefgangEditor::~TiefgangEditor() { stopTimer(); for (int i = 0; i < NP; ++i) if (grabbed[(size_t) i]) proc.param (i)->endChangeGesture(); }
void TiefgangEditor::resized() { auto r = getLocalBounds(); bar.setBounds (r.removeFromBottom (54)); web.setBounds (r); proc.editorW = getWidth(); proc.editorH = getHeight(); }

void TiefgangEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"]; const float v = (float) (double) e["v"]; const bool ok = i >= 0 && i < NP;
    if (t == "set" && ok)
    {
        auto* q = proc.param (i); const float n = q->convertTo0to1 (v); if (std::abs (n - q->getValue()) > 1e-6f) { const bool g = ! grabbed[(size_t) i]; if (g) q->beginChangeGesture(); q->setValueNotifyingHost (n); if (g) q->endChangeGesture(); } sent[(size_t) i] = proc.value (i);
    }
    else if (t == "grab" && ok) { const bool on = (int) e["on"] != 0; auto& g = grabbed[(size_t) i]; if (on != g) { g = on; if (on) proc.param (i)->beginChangeGesture(); else proc.param (i)->endChangeGesture(); } }
    else if (t == "pat") { if (const auto* a = e["d"].getArray()) { std::vector<float> f; for (const auto& x : *a) f.push_back ((float) (double) x); proc.setTake ((int) e["s"], f.data(), (int) f.size()); } }
    else if (t == "key") proc.key (juce::jlimit (0, 127, (int) e["n"]), v);
    else if (t == "play") proc.playReq = v > .5f ? 1 : 0;
    else if (t == "info") proc.uiInfo = e["c"].toString();
    else if (t == "ready") { ready = true; sendAll(); }
}
void TiefgangEditor::sendAll()
{
    version = proc.stateVersion.load(); juce::Array<juce::var> p, a; for (int i = 0; i < NP; ++i) { sent[(size_t) i] = proc.value (i); p.add (sent[(size_t) i]); }
    for (const auto& s : proc.getTakes()) { juce::Array<juce::var> x; for (float v : s) x.add (v); a.add (juce::var (x)); }
    auto* all = new juce::DynamicObject(); all->setProperty ("p", p); all->setProperty ("a", a); all->setProperty ("c", proc.uiInfo); auto* o = new juce::DynamicObject(); o->setProperty ("all", juce::var (all)); web.emitEventIfBrowserIsVisible ("nat", juce::var (o));
}
void TiefgangEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion.load()) { sendAll(); return; }
    auto* o = new juce::DynamicObject(); const juce::var msg (o); juce::Array<juce::var> m, p; for (auto& x : proc.meter) m.add (x.load());
    for (int i = 0; i < NP; ++i) if (const float v = proc.value (i); std::abs (v - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = v; juce::Array<juce::var> q; q.add (i); q.add (v); p.add (juce::var (q)); }
    o->setProperty ("m", m); if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", msg);
}
