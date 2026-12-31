#include "PluginEditor.h"
#include "BinaryData.h"
using namespace r1;
bool DragTile::dark = true;
namespace { juce::Colour pick (juce::uint32 d, juce::uint32 l) { return juce::Colour (DragTile::dark ? d : l); } juce::Colour face() { return pick (0xff1f1b2d, 0xffeceaf2); } juce::Colour ink() { return pick (0xffece9f7, 0xff1b1630); } juce::Colour vio() { return pick (0xff6a4bf0, 0xff5636ea); } juce::Colour line() { return pick (0xff443d5e, 0xffbdb8cd); } juce::Colour ctl() { return pick (0xff2b263d, 0xffffffff); } }
void DragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (.5f); g.setColour (strong ? vio() : ctl()); g.fillRoundedRectangle (r, 5); g.setColour (strong ? vio() : line()); g.drawRoundedRectangle (r, 5, 1); g.setColour (strong ? juce::Colours::white : ink()); g.setFont (juce::FontOptions (15.f, juce::Font::bold)); g.drawFittedText (text, getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, .7f);
}
void DragTile::mouseDrag (const juce::MouseEvent& e) { if (dragging || e.getDistanceFromDragStart() < 6 || ! files) return; dragging = true; juce::MouseCursor::showWaitCursor(); const auto f = files(); juce::MouseCursor::hideWaitCursor(); if (! f.isEmpty()) juce::DragAndDropContainer::performExternalDragDropOfFiles (f, false, this); }

ExportBar::ExportBar (R1000Processor& p) : proc (p)
{
    auto add = [this] (const juce::String& n, bool strong, const juce::String& tip, std::function<juce::Array<int>()> what) { auto* t = tiles.add (new DragTile (n, strong)); t->setTooltip (tip); t->files = [this, what] { juce::StringArray s; for (auto& f : make (what())) s.add (f.getFullPathName()); return s; }; t->click = [this, what] { juce::MouseCursor::showWaitCursor(); const auto f = make (what()); juce::MouseCursor::hideWaitCursor(); if (! f.isEmpty() && say) say (f.size() == 1 ? "Saved: " + f[0].getFileName() : juce::String (f.size()) + " files saved in Music/R1000."); }; addAndMakeVisible (t); };
    add ("Mix", true, "Drag the full mix onto a DAW track, or click to save it", [] { return juce::Array<int> { -1 }; }); add ("All Stems", true, "Drag all tracks as separate files, or click to save them", [this] { return stems(); });
    for (int i = 0; i < NT; ++i) add (trackName[i], false, juce::String ("Drag the ") + trackName[i] + " stem, or click to save it", [i] { return juce::Array<int> { i }; }); add ("MIDI", false, "Drag the pattern as a MIDI clip, or click to save it", [] { return juce::Array<int> { -2 }; });
    for (int n : { 1, 2, 4, 8, 16, 32 }) len.addItem (juce::String (n) + (n == 1 ? " bar" : " bars"), n); len.addItem ("Whole chain", 99); sync(); len.onChange = [this] { proc.opt.bars = len.getSelectedId() == 99 ? 0 : len.getSelectedId(); };
   #if JUCE_MAC
    show.setButtonText ("Show in Finder");
   #else
    show.setButtonText ("Show in Folder");
   #endif
    show.onClick = [this] { if (last.exists()) last.revealToUser(); else if (say) say ("Nothing exported yet."); }; look (DragTile::dark); hint.setText ("Drag to DAW", juce::dontSendNotification); hint.setFont (juce::FontOptions (15.f, juce::Font::bold)); addAndMakeVisible (hint); addAndMakeVisible (len); addAndMakeVisible (show);
}
void ExportBar::look (bool d)
{
    DragTile::dark = d; show.setColour (juce::TextButton::buttonColourId, ctl()); show.setColour (juce::TextButton::textColourOffId, ink()); for (auto* c : { static_cast<juce::Component*> (&show), static_cast<juce::Component*> (&len) }) c->setColour (juce::ComboBox::outlineColourId, line());
    len.setColour (juce::ComboBox::backgroundColourId, ctl()); len.setColour (juce::ComboBox::textColourId, ink()); len.setColour (juce::ComboBox::arrowColourId, ink()); hint.setColour (juce::Label::textColourId, ink()); repaint(); for (auto* t : tiles) t->repaint();
}
void ExportBar::paint (juce::Graphics& g) { g.fillAll (face()); g.setColour (line()); g.fillRect (0, 0, getWidth(), 1); }
void ExportBar::resized()
{
    auto r = getLocalBounds().withTrimmedTop (1).reduced (12, 7); const bool wide = r.getWidth() > 860; hint.setVisible (wide); if (wide) hint.setBounds (r.removeFromLeft (100)); show.setVisible (wide); if (wide) { show.setBounds (r.removeFromRight (122)); r.removeFromRight (6); } len.setBounds (r.removeFromRight (wide ? 116 : 92)); r.removeFromRight (8); const float u = (float) r.getWidth() / (2.f + 2.4f + 11); float x = (float) r.getX(); for (int i = 0; i < tiles.size(); ++i) { const float w = u * (i == 0 ? 2.f : i == 1 ? 2.4f : 1.f); tiles[i]->setBounds (juce::Rectangle<float> (x, (float) r.getY(), w - 4, (float) r.getHeight()).toNearestInt()); x += w; }
}
juce::Array<int> ExportBar::stems() const { juce::Array<int> a; const auto j = proc.job (proc.opt); for (int i = 0; i < NT; ++i) if (R1000Processor::audible (j, i)) a.add (i); return a; }
juce::Array<juce::File> ExportBar::make (const juce::Array<int>& tracks)
{
    if (tracks.isEmpty()) { if (say) say ("The pattern is empty."); return {}; } const auto j = proc.job (proc.opt); for (auto& c : cache) if (c.key == j.key && c.tracks == tracks && c.files[0].existsAsFile()) return c.files;
    const auto f = R1000Processor::render (j, tracks); if (f.isEmpty()) { if (say) say ("The files could not be written to Music/R1000."); return f; } last = f[0]; cache.add ({ j.key, tracks, f }); if (cache.size() > 24) cache.remove (0); return f;
}
// ---------------------------------------------------------------- window
R1000Editor::R1000Editor (R1000Processor& p) : AudioProcessorEditor (p), proc (p),
    web (juce::WebBrowserComponent::Options {}
       #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("R1000")))
       #endif
        .withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
        {
            if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html); return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
        })), bar (p)
{
    bar.look (lookFile().loadFileAsString().trim() != "light"); const int w = proc.editorW, h = proc.editorH; bar.say = [this] (juce::String s) { say (s); }; addAndMakeVisible (web); addAndMakeVisible (bar); setResizable (true, true); setResizeLimits (480, 420, 2600, 1800); setSize (w, h); web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
R1000Editor::~R1000Editor() { stopTimer(); pool.removeAllJobs (true, 20000); grab (-1); }
void R1000Editor::resized() { auto r = getLocalBounds(); bar.setBounds (r.removeFromBottom (50)); web.setBounds (r); proc.editorW = getWidth(); proc.editorH = getHeight(); }
void R1000Editor::emit (juce::DynamicObject* o) { const juce::var v (o); web.emitEventIfBrowserIsVisible ("nat", v); }
void R1000Editor::say (const juce::String& s) { said.add (s); auto* o = new juce::DynamicObject(); o->setProperty ("say", s); emit (o); }
void R1000Editor::grab (int i) { if (held >= 0) proc.gesture (held, false); held = i; if (i >= 0) proc.gesture (i, true); }
void R1000Editor::sendLib (const juce::String& put) { auto* o = new juce::DynamicObject(); o->setProperty ("lib", Library::list()); if (put.isNotEmpty()) o->setProperty ("put", put); emit (o); }
void R1000Editor::sendAll()
{
    version = proc.stateVersion; bar.sync(); auto* o = new juce::DynamicObject(); juce::Array<juce::var> a; for (int i = 0; i < NumPar; ++i) { sent[(size_t) i] = proc.value (i); a.add (sent[(size_t) i]); } o->setProperty ("all", a); o->setProperty ("mem", juce::Base64::toBase64 (proc.engine->mem, (size_t) MemSize)); o->setProperty ("i", proc.uiInfo); { const bool d = lookFile().loadFileAsString().trim() != "light"; bar.look (d); o->setProperty ("look", d ? "dark" : "light"); } o->setProperty ("lib", Library::list()); if (auto f = Library::userPresets(); f.existsAsFile()) o->setProperty ("user", f.loadFileAsString()); emit (o);
}
void R1000Editor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"], k = (int) e["k"]; const float v = (float) (double) e["v"];
    if (t == "p") { if (juce::isPositiveAndBelow (i, (int) NumPar)) { proc.setValue (i, v); sent[(size_t) i] = proc.value (i); } }
    else if (t == "b") { const int o = (int) e["o"]; if (auto* a = e["v"].getArray()) if (o >= 0 && o + a->size() <= MemSize) for (int q = 0; q < a->size(); ++q) proc.engine->mem[o + q] = (uint8_t) (int) a->getReference (q); }
    else if (t == "all") { grab (-1); juce::MemoryOutputStream m; if (juce::Base64::convertFromBase64 (m, e["m"].toString()) && m.getDataSize() == (size_t) MemSize) std::memcpy (proc.engine->mem, m.getData(), (size_t) MemSize); if (auto* a = e["p"].getArray(); a != nullptr && a->size() == NumPar) for (int q = 0; q < NumPar; ++q) { proc.setValue (q, (float) (double) a->getReference (q)); sent[(size_t) q] = proc.value (q); } }
    else if (t == "smp") proc.setSample (k, e["ref"].toString());
    else if (t == "tgt") { std::vector<float> x; if (auto* a = e["v"].getArray()) for (auto& q : *a) x.push_back ((float) (double) q); proc.setTarget (x); }
    else if (t == "grab") grab (juce::isPositiveAndBelow (i, (int) NumPar) && v > .5f ? i : -1);
    else if (t == "run") proc.play (v > .5f);
    else if (t == "trig") proc.trig (k, v, (float) (double) e["s"]);
    else if (t == "info") { proc.uiInfo = e["s"].toString(); proc.selected = juce::jlimit (0, NT - 1, (int) juce::JSON::parse (proc.uiInfo)["sel"]); }
    else if (t == "user") { if (! Library::userPresets().replaceWithText (e["s"].toString())) say ("The preset could not be saved."); }
    else if (t == "preview") proc.preview (e["ref"].toString());
    else if (t == "import") { juce::MemoryOutputStream m; juce::String id; if (juce::Base64::convertFromBase64 (m, e["b"].toString())) id = Library::import (std::make_unique<juce::MemoryInputStream> (m.getMemoryBlock(), true), (e["name"].toString().containsChar ('.') ? e["name"].toString().upToLastOccurrenceOf (".", false, false) : e["name"].toString()), e["folder"].toString()); if (id.isEmpty()) say ("Could not read " + e["name"].toString() + "."); else { sendLib ("u:" + id); say ("Saved in My Samples."); } }
    else if (t == "choose") { const auto sub = e["folder"].toString(); chooser = std::make_unique<juce::FileChooser> ("Import samples", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3;*.m4a"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this, sub] (const juce::FileChooser& c) { juce::String id; int n = 0, bad = 0; for (auto& f : c.getResults()) { const auto x = Library::import (f.createInputStream(), f.getFileNameWithoutExtension(), sub); if (x.isEmpty()) ++bad; else { id = x; ++n; } } if (n) sendLib ("u:" + id); if (n + bad) say (juce::String (n) + (n == 1 ? " sample" : " samples") + " saved in My Samples" + (bad ? ", " + juce::String (bad) + " could not be read." : juce::String ("."))); }); }
    else if (t == "look") { const bool d = e["v"].toString() != "light"; lookFile().replaceWithText (d ? "dark" : "light"); bar.look (d); }
    else if (t == "libdel") Library::remove (e["id"].toString());
    else if (t == "libmeta") Library::edit (e["id"].toString(), e["name"].toString(), e["folder"].toString());
    else if (t == "file") { juce::MemoryOutputStream m; if (juce::Base64::convertFromBase64 (m, e["b"].toString())) { const auto data = m.getMemoryBlock(); chooser = std::make_unique<juce::FileChooser> ("Save", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::File::createLegalFileName (e["name"].toString())), "*.json"); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, data] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f != juce::File()) say (f.replaceWithData (data.getData(), data.getSize()) ? "Presets exported." : "The file could not be written."); }); } }
    else if (t == "export") { auto o = proc.opt; o.bars = (int) e["bars"]; o.tail = (bool) e["tail"]; o.fx = (bool) e["fx"]; o.sr = (int) e["sr"] == 48000 ? 48000 : 44100; o.bits = (int) e["bits"] == 16 ? 16 : (int) e["bits"] == 32 ? 32 : 24; proc.opt = o; bar.sync(); juce::Array<int> tr; const auto src = e["src"].toString(); if (src == "mix") tr.add (-1); else if (src == "midi") tr.add (-2); else if (src == "stems") tr = bar.stems(); else if (auto* a = e["tr"].getArray()) for (auto& q : *a) tr.add (juce::jlimit (0, NT - 1, (int) q)); if (tr.isEmpty()) { say ("The pattern is empty."); return; } const auto j = proc.job (o); say ("Rendering ..."); juce::Component::SafePointer<R1000Editor> me (this); pool.addJob ([j, tr, me] { const auto f = R1000Processor::render (j, tr); juce::MessageManager::callAsync ([f, me] { if (me == nullptr) return; me->say (f.isEmpty() ? juce::String ("The export failed.") : f.size() == 1 ? "Saved: " + f[0].getFileName() : juce::String (f.size()) + " files saved in Music/R1000."); if (! f.isEmpty() && me->isShowing()) f[0].revealToUser(); }); }); }
    else if (t == "ready") { ready = true; sendAll(); }
}
void R1000Editor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion) { sendAll(); return; } float M[NumMeters] {}; meters (*proc.engine, M); juce::Array<juce::var> m, p; for (float x : M) m.add (std::round (x * 1000) / 1000); for (int i = 0; i < NumPar; ++i) if (const float x = proc.value (i); std::abs (x - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = x; p.add (juce::Array<juce::var> { i, x }); }
    auto* o = new juce::DynamicObject(); o->setProperty ("m", m); o->setProperty ("bpm", proc.synced() ? proc.tempo.load() : 0.f); if (! p.isEmpty()) o->setProperty ("p", p); emit (o);
}
