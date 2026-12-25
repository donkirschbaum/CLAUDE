#include "PluginProcessor.h"
#include "PluginEditor.h"

HouseVoxProcessor::HouseVoxProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}

void HouseVoxProcessor::prepareToPlay (double sampleRate, int) { rate = sampleRate; }

bool HouseVoxProcessor::isRunning() const
{
    return (sync.load() && hostPlaying.load() && ! hostMuted.load()) || manualPlay.load();
}

void HouseVoxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    midi.clear();

    bool playing = false;
    double ppq = 0.0, bpm = 0.0;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            playing = pos->getIsPlaying();
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q; else playing = false;
        }

    if (bpm > 0) hostBpm = bpm;
    if (playing != hostPlaying.load())
    {
        hostPlaying = playing;
        hostMuted = false;
        if (sync) manualPlay = false;
    }

    const juce::SpinLock::ScopedTryLockType lock (audioLock);
    if (! lock.isLocked()) return;

    const int n = buffer.getNumSamples();
    const int len = loop.audio.getNumSamples();

    if (restart.exchange (false)) freePos = 0.0;

    if (len > 0 && isRunning())
    {
        const bool locked = sync && playing && ! hostMuted && bpm > 0;
        const double loopBeats = loopBars * 4.0;
        const double step = loop.sampleRate / rate.load();

        for (int i = 0; i < n; ++i)
        {
            double p;
            if (locked)
            {
                // Position direkt aus der Songposition -> bleibt auch nach Spruengen im Takt
                double beat = std::fmod (ppq + i * bpm / 60.0 / rate.load(), loopBeats);
                if (beat < 0) beat += loopBeats;
                p = beat / loopBeats * len;
                freePos = p;
            }
            else
            {
                p = freePos;
                freePos += step;
                if (freePos >= len) freePos -= len;
            }

            const int a = juce::jlimit (0, len - 1, (int) p), b = (a + 1) % len;
            const float f = (float) (p - (int) p);
            for (int ch = 0; ch < 2; ++ch)
            {
                const float* s = loop.audio.getReadPointer (ch);
                buffer.setSample (ch, i, s[a] + f * (s[b] - s[a]));
            }
        }
        phase = freePos / len;
    }

    const int shotLen = shot.audio.getNumSamples();
    if (shotPos < shotLen)
    {
        const int count = juce::jmin (n, shotLen - shotPos);
        for (int ch = 0; ch < 2; ++ch)
            buffer.addFrom (ch, 0, shot.audio, ch, shotPos, count);
        shotPos += count;
    }
}

// PCM kommt als Base64 (16 Bit, stereo verschachtelt)
HouseVoxProcessor::Clip HouseVoxProcessor::decode (const juce::var& data)
{
    Clip c;
    juce::MemoryOutputStream bytes;
    if (! juce::Base64::convertFromBase64 (bytes, data["pcm"].toString())) return c;
    const int frames = (int) (bytes.getDataSize() / 4);
    const double sr = (double) data["sr"];
    if (frames <= 0 || sr < 8000.0) return c;
    c.sampleRate = sr;
    c.audio.setSize (2, frames);
    auto* src = static_cast<const char*> (bytes.getData());
    for (int i = 0; i < frames; ++i)
        for (int ch = 0; ch < 2; ++ch)
            c.audio.setSample (ch, i, (float) (juce::int16) juce::ByteOrder::littleEndianShort (src + i * 4 + ch * 2) / 32768.0f);
    return c;
}

void HouseVoxProcessor::handleUiEvent (const juce::String& name, const juce::var& data)
{
    if (name == "loop")
    {
        auto next = decode (data);
        if (next.audio.getNumSamples() == 0) return;
        const juce::SpinLock::ScopedLockType lock (audioLock);
        const int oldLen = loop.audio.getNumSamples();
        freePos = oldLen > 0 ? freePos / oldLen * next.audio.getNumSamples() : 0.0;
        std::swap (loop, next);
        loopBars = juce::jlimit (1, 8, (int) data["bars"]);
        loopBpm = (double) data["bpm"];
    }
    else if (name == "audition")
    {
        auto next = decode (data);
        const juce::SpinLock::ScopedLockType lock (audioLock);
        std::swap (shot, next);
        shotPos = 0;
    }
    else if (name == "play")
    {
        const bool on = (bool) data["on"];
        if (on && ! isRunning()) restart = true;
        hostMuted = ! on;
        manualPlay = on && ! (sync && hostPlaying);
    }
    else if (name == "sync")
    {
        sync = (bool) data["on"];
        hostMuted = false;
    }
    else if (name == "state")
    {
        const juce::ScopedLock lock (stateLock);
        uiState = data["json"].toString();
    }
}

juce::String HouseVoxProcessor::getUiState() const
{
    const juce::ScopedLock lock (stateLock);
    return uiState;
}

juce::File HouseVoxProcessor::exportLoop (const juce::File& folder)
{
    juce::AudioBuffer<float> copy;
    double sr, bpm;
    int bars;
    {
        const juce::SpinLock::ScopedLockType lock (audioLock);
        copy.makeCopyOf (loop.audio);
        sr = loop.sampleRate; bpm = loopBpm; bars = loopBars;
    }
    if (copy.getNumSamples() == 0 || ! folder.createDirectory()) return {};

    const auto file = folder.getNonexistentChildFile ("HouseVox_" + juce::String (juce::roundToInt (bpm)) + "bpm_"
                                                          + juce::String (bars) + "bar_"
                                                          + juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M%S"), ".wav", false);
    std::unique_ptr<juce::FileOutputStream> out (file.createOutputStream());
    if (out == nullptr) return {};
    juce::WavAudioFormat format;
    std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (out.get(), sr, 2, 24, {}, 0));
    if (writer == nullptr) return {};
    out.release(); // gehoert jetzt dem Writer
    writer->writeFromAudioSampleBuffer (copy, 0, copy.getNumSamples());
    return file;
}

void HouseVoxProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::MemoryOutputStream s (dest, false);
    s.writeString ("HVOX1");
    s.writeString (getUiState());
    s.writeBool (sync.load());

    const juce::SpinLock::ScopedLockType lock (audioLock);
    s.writeDouble (loop.sampleRate);
    s.writeDouble (loopBpm);
    s.writeInt (loopBars);
    s.writeInt (loop.audio.getNumSamples());
    for (int i = 0; i < loop.audio.getNumSamples(); ++i)
        for (int ch = 0; ch < 2; ++ch)
            s.writeShort ((short) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, loop.audio.getSample (ch, i)) * 32767.0f));
}

void HouseVoxProcessor::setStateInformation (const void* data, int size)
{
    juce::MemoryInputStream s (data, (size_t) size, false);
    if (s.readString() != "HVOX1") return;
    const auto json = s.readString();
    const bool wasSync = s.readBool();

    Clip next;
    next.sampleRate = s.readDouble();
    const double bpm = s.readDouble();
    const int bars = s.readInt();
    const int frames = s.readInt();
    if (frames < 0 || (juce::int64) frames * 4 > s.getNumBytesRemaining() || next.sampleRate < 8000.0) return;
    next.audio.setSize (2, frames);
    for (int i = 0; i < frames; ++i)
        for (int ch = 0; ch < 2; ++ch)
            next.audio.setSample (ch, i, (float) s.readShort() / 32767.0f);

    {
        const juce::ScopedLock lock (stateLock);
        uiState = json;
    }
    sync = wasSync;
    const juce::SpinLock::ScopedLockType lock (audioLock);
    std::swap (loop, next);
    loopBpm = bpm;
    loopBars = juce::jlimit (1, 8, bars);
    freePos = 0.0;
}

juce::AudioProcessorEditor* HouseVoxProcessor::createEditor() { return new HouseVoxEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HouseVoxProcessor(); }
