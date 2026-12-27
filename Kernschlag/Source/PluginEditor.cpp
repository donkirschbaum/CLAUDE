#include "PluginEditor.h"
#include <BinaryData.h>

using namespace juce;

KernschlagEditor::KernschlagEditor (KernschlagProcessor& p) : AudioProcessorEditor (p), proc (p) {
  auto options = WebBrowserComponent::Options {}
      .withNativeIntegrationEnabled()
      .withKeepPageLoadedWhenBrowserIsHidden()
      .withEventListener ("ui", [this] (const var& m) { fromUI (m); })
      .withResourceProvider ([] (const String& url) -> std::optional<WebBrowserComponent::Resource> {
        if (url != "/" && url != "/index.html") return std::nullopt;
        const auto* d = reinterpret_cast<const std::byte*> (BinaryData::index_html);
        return WebBrowserComponent::Resource { std::vector<std::byte> (d, d + BinaryData::index_htmlSize), "text/html" };
      });
  web = std::make_unique<WebBrowserComponent> (options);
  addAndMakeVisible (*web);
  web->goToURL (WebBrowserComponent::getResourceProviderRoot());
  setResizable (true, true);
  setResizeLimits (900, 600, 2400, 1600);
  setSize (1200, 800);
  startTimerHz (30);
}

void KernschlagEditor::resized() { web->setBounds (getLocalBounds()); }

void KernschlagEditor::fromUI (const var& m) {
  const auto type = m["t"].toString();
  auto& e = *proc.engine;
  if (type == "ready") {
    if (! proc.initialised.exchange (true)) {   // neue Instanz: Start-Groove der Oberfläche übernehmen
      if (auto* a = m["p"].getArray()) for (int i = 0; i < jmin (ks::NP, a->size()); ++i) proc.setValue (i, (float) (*a)[i]);
      if (auto* a = m["b"].getArray()) for (int i = 0; i < jmin (ks::NTRK * ks::NT, a->size()); ++i) e.B[i] = (float) (*a)[i];
      if (auto* a = m["s"].getArray()) for (int i = 0; i < jmin (ks::NSTEPS, a->size()); ++i) e.steps[i] = (float) (*a)[i];
    }
    uiReady = true;
    sendState();
  }
  else if (type == "d") {
    const auto which = m["a"].toString();
    if (auto* d = m["d"].getArray())
      for (int k = 0; k + 1 < d->size(); k += 2) {
        const int i = (int) (*d)[k];
        const float v = (float) (*d)[k + 1];
        if (i < 0) continue;
        if (which == "par" && i < ks::NP) { proc.setValue (i, v); shown[i] = proc.getValue (i); }
        else if (which == "bsc" && i < ks::NTRK * ks::NT) e.B[i] = v;
        else if (which == "stp" && i < ks::NSTEPS) e.steps[i] = v;
      }
  }
  else if (type == "play") proc.manualPlay = (bool) m["on"];
  else if (type == "trig") {
    const int t = (int) m["tr"];
    if (t >= 0 && t < ks::NTRK) { const SpinLock::ScopedLockType lock (proc.sampleLock); e.trigger (t, (float) m["v"]); }
  }
  else if (type == "smp") {
    MemoryOutputStream pcm;
    if (Base64::convertFromBase64 (pcm, m["b64"].toString()))
      proc.setSample ((int) m["tr"], pcm.getData(), (int) (pcm.getDataSize() / 2), (float) m["rate"], m["name"].toString());
  }
}

void KernschlagEditor::sendState() {
  auto& e = *proc.engine;
  Array<var> p, b, s, names;
  for (int i = 0; i < ks::NP; ++i) { shown[i] = proc.getValue (i); p.add (shown[i]); }
  for (float v : e.B) b.add (v);
  s.ensureStorageAllocated (ks::NSTEPS);
  for (float v : e.steps) s.add (v);
  for (int t = 0; t < ks::NTRK; ++t) names.add (proc.sampleNames[t]);
  auto* o = new DynamicObject();
  o->setProperty ("t", "state");
  o->setProperty ("p", p);
  o->setProperty ("b", b);
  o->setProperty ("s", s);
  o->setProperty ("names", names);
  version = proc.stateVersion;
  web->emitEventIfBrowserIsVisible ("native", var (o));
}

void KernschlagEditor::timerCallback() {
  if (! uiReady) return;
  if (version != proc.stateVersion) { sendState(); return; }
  Array<var> changed;
  for (int i = 0; i < ks::NP; ++i) {
    const float v = proc.getValue (i);
    if (std::abs (v - shown[i]) > 1.0e-4f) { shown[i] = v; changed.add (i); changed.add (v); }
  }
  if (! changed.isEmpty()) {
    auto* o = new DynamicObject();
    o->setProperty ("t", "p");
    o->setProperty ("d", changed);
    web->emitEventIfBrowserIsVisible ("native", var (o));
  }
  Array<var> step, meter;
  for (int t = 0; t < ks::NTRK; ++t) { step.add (proc.engine->curStep[t]); meter.add (proc.engine->meter[t]); }
  auto* o = new DynamicObject();
  o->setProperty ("t", "inf");
  o->setProperty ("step", step);
  o->setProperty ("meter", meter);
  o->setProperty ("play", proc.engine->playing);
  o->setProperty ("hostBpm", proc.hostBpm.load());
  web->emitEventIfBrowserIsVisible ("native", var (o));
}
