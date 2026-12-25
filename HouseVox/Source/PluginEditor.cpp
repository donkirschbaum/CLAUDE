#include "PluginEditor.h"
#include <BinaryData.h>

void DragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    g.setColour (juce::Colour (0xff6fcf97));
    g.drawRoundedRectangle (r, 6.0f, 1.5f);
    g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
    g.drawText ("LOOP IN DIE DAW ZIEHEN (WAV)", getLocalBounds(), juce::Justification::centred);
}

void DragTile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 5) return;
    dragging = true;
    // Dauerhafter Ordner, weil DAWs die Datei oft nur verknuepfen
    const auto file = processor.exportLoop (juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("HouseVox"));
    if (file.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
}

juce::WebBrowserComponent::Options HouseVoxEditor::options()
{
    auto o = juce::WebBrowserComponent::Options {}
                 .withKeepPageLoadedWhenBrowserIsHidden()
                 .withNativeIntegrationEnabled()
                 .withResourceProvider ([] (const juce::String& path) -> std::optional<juce::WebBrowserComponent::Resource>
                 {
                     if (path != "/" && path != "/index.html") return std::nullopt;
                     auto* b = reinterpret_cast<const std::byte*> (BinaryData::index_html);
                     return juce::WebBrowserComponent::Resource { std::vector<std::byte> (b, b + BinaryData::index_htmlSize), "text/html" };
                 })
                 .withEventListener ("ready", [this] (const juce::var&)
                 {
                     auto* d = new juce::DynamicObject();
                     d->setProperty ("sr", processor.getRate());
                     d->setProperty ("json", processor.getUiState());
                     web.emitEventIfBrowserIsVisible ("restore", juce::var (d));
                 });

    for (const char* name : { "loop", "audition", "play", "sync", "state" })
        o = o.withEventListener (name, [this, n = juce::String (name)] (const juce::var& v) { processor.handleUiEvent (n, v); });
    return o;
}

HouseVoxEditor::HouseVoxEditor (HouseVoxProcessor& p)
    : AudioProcessorEditor (p), processor (p), dragTile (p), web (options())
{
    addAndMakeVisible (web);
    addAndMakeVisible (dragTile);
    setResizable (true, true);
    setResizeLimits (800, 560, 1600, 1200);
    setSize (1220, 860);
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    startTimerHz (20);
}

void HouseVoxEditor::resized()
{
    auto r = getLocalBounds();
    dragTile.setBounds (r.removeFromBottom (44).reduced (10, 5));
    web.setBounds (r);
}

void HouseVoxEditor::timerCallback()
{
    auto* d = new juce::DynamicObject();
    d->setProperty ("bpm", processor.getBpm());
    d->setProperty ("sr", processor.getRate());
    d->setProperty ("phase", processor.getPhase());
    d->setProperty ("running", processor.isRunning());
    web.emitEventIfBrowserIsVisible ("host", juce::var (d));
}
