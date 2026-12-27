#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

AudioProcessor::BusesProperties KernschlagProcessor::buses() {
  auto b = AudioProcessor::BusesProperties().withOutput ("Summe", AudioChannelSet::stereo(), true);
  for (int t = 1; t <= ks::NTRK; ++t) b = b.withOutput ("Spur " + String (t), AudioChannelSet::stereo(), false);
  return b;
}

static String paramID (int i) {
  if (i < ks::NG) return ks::GINFO[i].key;
  return "t" + String ((i - ks::NG) / ks::NT + 1) + "_" + ks::TINFO[(i - ks::NG) % ks::NT].key;
}

KernschlagProcessor::KernschlagProcessor() : AudioProcessor (buses()), engine (std::make_unique<ks::Engine>()) {
  engine->prepare (48000.0f);
  AudioProcessorValueTreeState::ParameterLayout layout;
  for (int i = 0; i < ks::NP; ++i) {
    const auto& in = i < ks::NG ? ks::GINFO[i] : ks::TINFO[(i - ks::NG) % ks::NT];
    const String name = (i < ks::NG ? String() : "T" + String ((i - ks::NG) / ks::NT + 1) + " ") + String::fromUTF8 (in.name);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { paramID (i), 1 }, name,
                NormalisableRange<float> (in.lo, in.hi, in.isInt ? 1.0f : 0.0f), in.def));
  }
  apvts = std::make_unique<AudioProcessorValueTreeState> (*this, nullptr, "KS", std::move (layout));
  for (int i = 0; i < ks::NP; ++i) {
    params.push_back (apvts->getParameter (paramID (i)));
    raw.push_back (apvts->getRawParameterValue (paramID (i)));
  }
}

void KernschlagProcessor::setValue (int i, float v) {
  if (i < 0 || i >= ks::NP) return;
  auto* p = params[(size_t) i];
  p->beginChangeGesture();
  p->setValueNotifyingHost (p->convertTo0to1 (v));
  p->endChangeGesture();
}

void KernschlagProcessor::prepareToPlay (double rate, int) {
  engine->sr = (float) rate;
  engine->reset();
  engine->stop();
  wasPlaying = false;
}

bool KernschlagProcessor::isBusesLayoutSupported (const BusesLayout& l) const {
  if (l.getMainOutputChannelSet() != AudioChannelSet::stereo()) return false;
  for (int i = 1; i < l.outputBuses.size(); ++i)
    if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != AudioChannelSet::stereo()) return false;
  return true;
}

void KernschlagProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi) {
  ScopedNoDenormals noDenormals;
  buffer.clear();
  auto& e = *engine;
  const SpinLock::ScopedTryLockType lock (sampleLock);
  if (! lock.isLocked()) return;
  for (int i = 0; i < ks::NP; ++i) e.P[i] = raw[(size_t) i]->load();

  const bool sync = e.P[ks::G_host] > 0.5f;   // Host: Tempo und Position von der DAW
  bool hostPlaying = false;
  double ppq = 0.0;
  if (auto* ph = getPlayHead())
    if (auto info = ph->getPosition()) {
      if (auto bpm = info->getBpm()) {
        hostBpm = (float) *bpm;
        if (sync) e.P[ks::G_bpm] = (float) jlimit (20.0, 400.0, *bpm);
      }
      if (auto q = info->getPpqPosition()) { ppq = *q; hostPlaying = info->getIsPlaying(); }
    }
  const bool play = hostPlaying || manualPlay.load();
  if (hostPlaying && sync) {
    const double target = ppq * 4.0;
    if (! e.playing) e.start (jmax (0.0, target));
    else if (std::abs (e.pos - target) > 0.05) e.seek (target);   // Sprung oder Loop
    else e.pos = target;
  }
  else if (play && ! e.playing) e.start (0.0);
  else if (! play && e.playing) e.stop();

  auto main = getBusBuffer (buffer, false, 0);
  if (main.getNumChannels() < 2) return;
  const int total = buffer.getNumSamples();
  float solo[ks::NTRK][128];
  float* soloPtr[ks::NTRK];
  for (int t = 0; t < ks::NTRK; ++t) soloPtr[t] = solo[t];

  auto render = [&] (int from, int to) {
    for (int pos = from; pos < to; pos += 128) {
      const int n = jmin (128, to - pos);
      e.process (main.getWritePointer (0, pos), main.getWritePointer (1, pos), soloPtr, n);
      for (int t = 0; t < ks::NTRK; ++t) {
        auto* bus = getBus (false, t + 1);
        if (bus == nullptr || ! bus->isEnabled()) continue;
        auto out = getBusBuffer (buffer, false, t + 1);
        for (int ch = 0; ch < out.getNumChannels(); ++ch) out.copyFrom (ch, pos, solo[t], n);
      }
    }
  };

  int done = 0;
  for (const auto meta : midi) {
    const auto m = meta.getMessage();
    const int at = jlimit (done, total, meta.samplePosition);
    if (m.isNoteOn() && m.getNoteNumber() >= 36 && m.getNoteNumber() < 36 + ks::NTRK) {
      render (done, at);
      done = at;
      e.trigger (m.getNoteNumber() - 36, m.getFloatVelocity());
    }
  }
  render (done, total);
}

void KernschlagProcessor::setSample (int track, const void* data, int num, float rate, const String& name) {
  if (track < 0 || track >= ks::NTRK) return;
  const auto* src = static_cast<const int16*> (data);
  num = jlimit (0, ks::SAMPLEMAX, num);
  const SpinLock::ScopedLockType lock (sampleLock);
  for (int i = 0; i < num; ++i) engine->sample[track][i] = (float) src[i] / 32767.0f;
  engine->slen[track] = num;
  engine->srate[track] = rate;
  sampleNames[track] = name;
}

void KernschlagProcessor::getStateInformation (MemoryBlock& block) {
  MemoryOutputStream out (block, false);
  out.writeInt (0x4b533801);
  out.writeInt (ks::NP);
  for (int i = 0; i < ks::NP; ++i) out.writeFloat (getValue (i));
  out.write (engine->B, sizeof (engine->B));
  out.write (engine->steps, sizeof (engine->steps));
  for (int t = 0; t < ks::NTRK; ++t) {
    const int n = engine->slen[t];
    out.writeInt (n);
    if (n <= 0) continue;
    out.writeString (sampleNames[t]);
    out.writeFloat (engine->srate[t]);
    for (int i = 0; i < n; ++i) out.writeShort ((short) roundToInt (jlimit (-1.0f, 1.0f, engine->sample[t][i]) * 32767.0f));
  }
}

void KernschlagProcessor::setStateInformation (const void* data, int size) {
  MemoryInputStream in (data, (size_t) size, false);
  if (size < 8 || in.readInt() != 0x4b533801) return;
  const int count = in.readInt();
  if (count != ks::NP && count != ks::NP - 1) return;   // NP - 1: Stand aus Version 1.0 (ohne Host-Schalter)
  for (int i = 0; i < ks::NP; ++i)
    if (! (count < ks::NP && i == ks::G_host)) setValue (i, in.readFloat());
  in.read (engine->B, (int) sizeof (engine->B));
  in.read (engine->steps, (int) sizeof (engine->steps));
  for (int t = 0; t < ks::NTRK; ++t) {
    const int n = jlimit (0, ks::SAMPLEMAX, in.readInt());
    String name;
    float rate = 48000.0f;
    std::vector<int16> pcm ((size_t) n);
    if (n > 0) {
      name = in.readString();
      rate = in.readFloat();
      for (auto& s : pcm) s = in.readShort();
    }
    setSample (t, pcm.data(), n, rate, name);
  }
  initialised = true;
  ++stateVersion;
}

AudioProcessorEditor* KernschlagProcessor::createEditor() { return new KernschlagEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KernschlagProcessor(); }
