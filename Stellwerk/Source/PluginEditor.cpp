#include "PluginEditor.h"
#include "BinaryData.h"
using namespace sw;
juce::File StellwerkEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("STELLWERK").getChildFile ("Mine.json");
}
StellwerkEditor::StellwerkEditor (StellwerkProcessor& p) : AudioProcessorEditor (p), proc (p), sent ((size_t) NP, 0.f), grabbed ((size_t) NP, false),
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
StellwerkEditor::~StellwerkEditor() { stopTimer(); for (int i = 0; i < NP; ++i) if (grabbed[(size_t) i]) proc.param (i)->endChangeGesture(); }
void StellwerkEditor::resized() { web.setBounds (getLocalBounds()); proc.editorW = getWidth(); proc.editorH = getHeight(); }
void StellwerkEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); auto num = [&] (const char* k) { return (int) e[k]; }; const int i = num ("i"); const float v = (float) (double) e["v"]; const bool ok = i >= 0 && i < NP && proc.param (i); auto& pr = *proc.project; const int a = num ("a") & 7, l = juce::jlimit (0, NLANE - 1, num ("l"));
    if (t == "set") { if (ok) { auto* q = proc.param (i); const bool g = ! grabbed[(size_t) i]; if (g) q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); if (g) q->endChangeGesture(); sent[(size_t) i] = proc.value (i); } }
    else if (t == "grab") { if (ok) { const bool on = num ("on") != 0; if (on != grabbed[(size_t) i]) { grabbed[(size_t) i] = on; if (on) proc.param (i)->beginChangeGesture(); else proc.param (i)->endChangeGesture(); } } }
    else if (t == "sp") { if (i >= 0 && i < NSP) pr.sp[num ("k") & 7][num ("s") & 7][i] = juce::jlimit (sdefs[i].lo, sdefs[i].hi, v); }
    else if (t == "step") { if (auto* d = e["d"].getArray(); d && d->size() == 32) { Step s; auto* b = reinterpret_cast<uint8_t*> (&s); for (int k = 0; k < 32; ++k) b[k] = (uint8_t) (int) (*d)[k]; Project::fix (s); pr.st[a][l][i & 255] = s; } }
    else if (t == "lane") { auto& q = pr.lane[a][l]; q.len = (uint16_t) juce::jlimit (1, NSTEP, num ("len")); q.rate = (uint8_t) (num ("rate") & 7); q.dir = (uint8_t) (num ("dir") & 3); }
    else if (t == "plen") pr.plen[a] = (uint16_t) juce::jlimit (1, NSTEP, num ("n"));
    else if (t == "song") { if (auto* d = e["d"].getArray(); d && d->size() == 66) { for (int k = 2; k < 66; ++k) pr.song[k] = (uint8_t) (k & 1 ? juce::jlimit (1, 255, (int) (*d)[k]) : (int) (*d)[k] & 7); pr.song[0] = (uint8_t) juce::jlimit (1, 32, (int) (*d)[0]); } }
    else if (t == "ctl") proc.control (num ("run") != 0, num ("rec") != 0, num ("fill") != 0, num ("want"), num ("sel"));
    else if (t == "note") proc.note (num ("k"), num ("n"), juce::jlimit (0.f, 1.f, v));
    else if (t == "gen") { proc.generate (num ("kind"), num ("id"), num ("k")); sendSet (false); }
    else if (t == "load") { juce::MemoryOutputStream o; if (juce::Base64::convertFromBase64 (o, e["b"].toString())) { proc.load (o.getData(), (int) o.getDataSize()); for (int k = 0; k < NP; ++k) sent[(size_t) k] = proc.value (k); } }
    else if (t == "smp") { juce::MemoryOutputStream o; const int ch = num ("ch"); if ((ch == 1 || ch == 2) && juce::Base64::convertFromBase64 (o, e["b"].toString()) && o.getDataSize() > 64) { const auto* q = static_cast<const juce::int16*> (o.getData()); auto s = std::make_unique<Smp>(); Zone z; z.ch = ch; z.sr = (float) (double) e["sr"]; z.root = num ("root"); z.d.resize (o.getDataSize() / 2 / (size_t) ch * (size_t) ch); for (size_t k = 0; k < z.d.size(); ++k) z.d[k] = (float) q[k] / 32767.f; s->z.push_back (std::move (z)); s->nz = 1; proc.setSample (num ("id") - NFMAX, std::move (s), e["n"].toString()); } }
    else if (t == "user") { auto f = userFile(); f.getParentDirectory().createDirectory(); if (! f.replaceWithText (e["s"].toString())) { auto* o = new juce::DynamicObject(); o->setProperty ("say", "The set could not be saved."); web.emitEventIfBrowserIsVisible ("nat", juce::var (o)); } }
    else if (t == "panic") proc.panic();
    else if (t == "ready") { ready = true; sendSet (true); }
}
void StellwerkEditor::sendSet (bool whole)
{
    for (int i = 0; i < NP; ++i) sent[(size_t) i] = proc.value (i); const auto m = proc.pack(); auto* o = new juce::DynamicObject(); const juce::var msg (o); o->setProperty ("blob", juce::Base64::toBase64 (m.getData(), m.getSize())); o->setProperty ("no", proc.setNo);
    if (whole) { version = proc.stateVersion; o->setProperty ("st", 1); o->setProperty ("run", (bool) proc.engine.run ? 1 : 0); o->setProperty ("sel", (int) proc.engine.want); o->setProperty ("u", userFile().loadFileAsString()); juce::Array<juce::var> n; for (auto& s : proc.names) n.add (s); o->setProperty ("names", n); } web.emitEventIfBrowserIsVisible ("nat", msg);
}
void StellwerkEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion) { sendSet (true); return; } auto& en = proc.engine; juce::Array<juce::var> m, p;
    for (int i = 0; i < 16; ++i) m.add (std::round (en.t[i].meter * 1000) / 1000); m.add (en.pos - en.patStart); m.add (en.pat); m.add ((bool) en.run ? 1 : 0); m.add (en.songRow); m.add (en.cx.bpm); for (int i = 0; i < 3; ++i) m.add (0); for (int i = 0; i < NLANE; ++i) m.add (en.stepNow[i]);
    for (int i = 0; i < NP; ++i) if (const float v = proc.value (i); std::abs (v - sent[(size_t) i]) > 1e-6f) { sent[(size_t) i] = v; p.add (juce::Array<juce::var> { i, v }); }
    auto* o = new juce::DynamicObject(); const juce::var msg (o); o->setProperty ("m", m); if (en.rr != en.rw) { juce::Array<juce::var> q; while (en.rr != en.rw) { const auto& r = en.ring[en.rr & 63]; q.add (juce::Array<juce::var> { r.lane, r.step, r.note, r.vel, r.len }); ++en.rr; } o->setProperty ("r", q); } if (! p.isEmpty()) o->setProperty ("p", p); web.emitEventIfBrowserIsVisible ("nat", msg);
}
