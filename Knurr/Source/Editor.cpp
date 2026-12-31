#include "Editor.h"
#include "BinaryData.h"
using namespace knurr;
namespace { const juce::Colour body (0xfff26b4e), lift (0xfff98f75), ink (0xff2a0f1e), lemon (0xffffe14a); }

void DragTile::paint (juce::Graphics& g)
{
    g.setColour (ink); g.fillRoundedRectangle (getLocalBounds().toFloat(), 7); auto r = getLocalBounds().reduced (12, 0); const auto a = r.removeFromLeft (24).toFloat();
    juce::Path p; p.addArrow ({ a.getX() + 7, a.getCentreY() + 8, a.getX() + 7, a.getCentreY() - 9 }, 3, 13, 8); g.setColour (lemon); g.fillPath (p);
    g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (15.f, juce::Font::bold)); g.drawFittedText (text, r, juce::Justification::centredLeft, 1, .75f);
}
void DragTile::mouseDrag (const juce::MouseEvent& e) { if (dragging || e.getDistanceFromDragStart() < 5) return; dragging = true; if (const auto f = make(); f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); }

juce::File KnurrEditor::exportFile (bool midi) // a fixed place, so the DAW project still finds the file later
{
    const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("KNURR"); d.createDirectory();
    const auto f = d.getNonexistentChildFile (juce::File::createLegalFileName (proc.info.upToFirstOccurrenceOf ("|", false, false)) + " " + juce::String (juce::roundToInt (proc.tempoNow.load())) + " BPM", midi ? ".mid" : ".wav");
    return (midi ? proc.writeMidi (f) : proc.renderWav (f, proc.bars)) ? f : juce::File();
}
juce::File KnurrEditor::userFile()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("KNURR").getChildFile ("User.json");
}
KnurrEditor::KnurrEditor (KnurrProcessor& p) : AudioProcessorEditor (p), proc (p),
    web (juce::WebBrowserComponent::Options {}
       #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("KNURR")).withBackgroundColour (body))
       #endif
        .withNativeIntegrationEnabled().withEventListener ("ui", [this] (const juce::var& v) { event (v); })
        .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
        {
            if (path != "/" && path != "/index.html") return std::nullopt; const auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
            return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
        }))
{
    const int w = proc.editorW, h = proc.editorH;
    wav.text = "Drag audio to your DAW"; wav.make = [this] { return exportFile (false); }; mid.text = "Drag MIDI to your DAW"; mid.make = [this] { return exportFile (true); };
    for (int n : { 1, 2, 4, 8 }) len.addItem (juce::String (n) + (n == 1 ? " bar" : " bars"), n); len.setSelectedId (proc.bars, juce::dontSendNotification); len.onChange = [this] { proc.bars = len.getSelectedId(); };
    show.setButtonText ("Open folder"); show.onClick = [] { const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("KNURR"); d.createDirectory(); d.startAsProcess(); };
    show.setColour (juce::TextButton::buttonColourId, lift); show.setColour (juce::TextButton::textColourOffId, ink); show.setColour (juce::ComboBox::outlineColourId, lift);
    len.setColour (juce::ComboBox::backgroundColourId, lift); len.setColour (juce::ComboBox::textColourId, ink); len.setColour (juce::ComboBox::arrowColourId, ink); len.setColour (juce::ComboBox::outlineColourId, lift);
    for (auto* c : std::initializer_list<juce::Component*> { &web, &wav, &mid, &len, &show }) addAndMakeVisible (c);
    setResizable (true, true); setResizeLimits (480, 420, 2600, 1700); setSize (w, h); web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz (30);
}
KnurrEditor::~KnurrEditor() { stopTimer(); grab (-1); }
void KnurrEditor::paint (juce::Graphics& g) { g.fillAll (body); g.setColour (ink); g.fillRect (0, getHeight() - 50, getWidth(), 2); }
void KnurrEditor::resized()
{
    auto r = getLocalBounds(); auto b = r.removeFromBottom (50).withTrimmedTop (2).reduced (14, 7); web.setBounds (r); show.setBounds (b.removeFromRight (100)); b.removeFromRight (18); // corner grip
    len.setBounds (b.removeFromLeft (84)); b.removeFromLeft (8); wav.setBounds (b.removeFromLeft (b.getWidth() / 2 - 4)); b.removeFromLeft (8); mid.setBounds (b); proc.editorW = getWidth(); proc.editorH = getHeight();
}
void KnurrEditor::emit (juce::DynamicObject* o) { const juce::var v (o); web.emitEventIfBrowserIsVisible ("nat", v); }
void KnurrEditor::grab (int i) { if (held >= 0) proc.par[held]->endChangeGesture(); held = i; if (i >= 0) proc.par[i]->beginChangeGesture(); }
void KnurrEditor::sendAll()
{
    version = proc.stateVersion; auto* o = new juce::DynamicObject(); juce::Array<juce::var> a, s; for (int i = 0; i < NP; ++i) { sent[i] = proc.value (i); a.add (sent[i]); } for (auto& x : proc.steps) s.add ((int) x.load());
    o->setProperty ("all", a); o->setProperty ("s", s); o->setProperty ("i", proc.info); if (const auto f = userFile(); f.existsAsFile()) o->setProperty ("user", f.loadFileAsString()); emit (o);
}
void KnurrEditor::event (const juce::var& e)
{
    const auto t = e["t"].toString(); const int i = (int) e["i"]; const float v = (float) (double) e["v"];
    const auto param = [this] (int k, float x) { if (! std::isfinite (x)) return; x = juce::jlimit (defs[k].lo, defs[k].hi, x); if (std::abs (x - proc.value (k)) > 1e-7f) proc.setValue (k, x); sent[k] = proc.value (k); };
    if (t == "p") { if (juce::isPositiveAndBelow (i, (int) NP)) param (i, v); }
    else if (t == "all" || t == "s")
    {
        if (const auto* a = e["p"].getArray(); a != nullptr && a->size() == NP) { grab (-1); for (int k = 0; k < NP; ++k) param (k, (float) (double) a->getReference (k)); }
        if (const auto* s = e["s"].getArray(); s != nullptr && s->size() == STEPS) { for (int k = 0; k < STEPS; ++k) proc.steps[k] = pack (unpack ((unsigned) (juce::int64) s->getReference (k))); proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }
    }
    else if (t == "grab") grab (juce::isPositiveAndBelow (i, (int) NP) && v > .5f ? i : -1);
    else if (t == "on") proc.note ((int) e["n"], juce::jmax (.01f, v));
    else if (t == "off") proc.note ((int) e["n"], 0);
    else if (t == "info") proc.info = e["s"].toString();
    else if (t == "user") { const auto f = userFile(); f.getParentDirectory().createDirectory(); f.replaceWithText (e["s"].toString()); }
    else if (t == "ready") { ready = true; sendAll(); }
}
void KnurrEditor::timerCallback()
{
    if (! ready) return; if (version != proc.stateVersion) { sendAll(); return; }
    juce::Array<juce::var> p; for (int i = 0; i < NP; ++i) if (const float x = proc.value (i); std::abs (x - sent[i]) > 1e-6f) { sent[i] = x; p.add (juce::Array<juce::var> { i, x }); }
    auto* o = new juce::DynamicObject(); o->setProperty ("m", juce::Array<juce::var> { proc.meterStep.load(), proc.meterLfo.load(), proc.meterCut.load(), proc.meterPeak.load() });
    if (! p.isEmpty()) o->setProperty ("p", p); o->setProperty ("host", proc.hostRuns.load()); emit (o);
}
