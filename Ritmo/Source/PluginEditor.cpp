// Ritmo – Editor.
#include "PluginEditor.h"
#include "BinaryData.h"

RitmoEditor::RitmoEditor (RitmoProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    auto options = juce::WebBrowserComponent::Options {}
        .withBackend (juce::WebBrowserComponent::Options::Backend::defaultBackend)
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const juce::String& url) { return getResource (url); })
        .withEventListener ("ritmo", [this] (const juce::var& m)
        {
            if (m["t"].toString() == "ready") { ready = true; emit (proc.restoreState()); return; }
            proc.handleUI (m);
        });

    web = std::make_unique<juce::WebBrowserComponent> (options);
    addAndMakeVisible (*web);
    web->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable (true, true);
    setResizeLimits (420, 520, 1900, 1600);
    setSize (1180, 900);
    startTimerHz (30);
}

RitmoEditor::~RitmoEditor() { stopTimer(); }

void RitmoEditor::resized() { if (web) web->setBounds (getLocalBounds()); }

std::optional<juce::WebBrowserComponent::Resource> RitmoEditor::getResource (const juce::String& url)
{
    const auto path = url.fromFirstOccurrenceOf (juce::WebBrowserComponent::getResourceProviderRoot(), false, false);
    if (path.isEmpty() || path == "/" || path.startsWith ("index"))
    {
        juce::WebBrowserComponent::Resource r;
        r.data.resize ((size_t) BinaryData::index_htmlSize);
        std::memcpy (r.data.data(), BinaryData::index_html, r.data.size());
        r.mimeType = "text/html";
        return r;
    }
    return std::nullopt;
}

void RitmoEditor::emit (const juce::var& m)
{
    if (web) web->emitEventIfBrowserIsVisible ("native", m);
}

void RitmoEditor::timerCallback()
{
    if (! ready) return;
    auto* o = new juce::DynamicObject();
    o->setProperty ("t", "tick");
    o->setProperty ("s", proc.currentStep());
    o->setProperty ("lit", (int) proc.takeLit());
    o->setProperty ("playing", proc.transportPlaying.load());
    o->setProperty ("hb", proc.hostBpm.load());
    o->setProperty ("host", proc.host.load());
    o->setProperty ("sw", proc.swapCount());
    o->setProperty ("fa", proc.fillPending());
    emit (juce::var (o));
}
