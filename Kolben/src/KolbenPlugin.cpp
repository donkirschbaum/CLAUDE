#include "DistrhoPlugin.hpp"
#include "KolbenCore.hpp"
#include "Presets.hpp"
#include <cstring>

START_NAMESPACE_DISTRHO

static const char* const kNames[]   = {"Decay","Pitch","Bend","Time","FM Freq","FM Int","Attack","Noise","Wave","Punch","Volume","Velocity","Key Track"};
static const char* const kSymbols[] = {"decay","pitch","bend","time","fmfreq","fmint","attack","noise","wave","punch","volume","velocity","keytrack"};

class KolbenPlugin : public Plugin {
public:
    KolbenPlugin() : Plugin(kolben::kParamCount, kolben::kPresetCount, 0) {
        loadProgram(0);
        fTarget[kolben::kVelocity] = 1;
        fTarget[kolben::kKeyTrack] = 0;
        sampleRateChanged(getSampleRate());
    }
protected:
    const char* getLabel() const override { return "Kolben"; }
    const char* getDescription() const override { return "Analog style kick drum synthesizer"; }
    const char* getMaker() const override { return "Kolben Audio"; }
    const char* getLicense() const override { return "ISC"; }
    uint32_t getVersion() const override { return d_version(1, 0, 0); }

    void initParameter(uint32_t i, Parameter& p) override {
        p.hints = kParameterIsAutomatable;
        p.name = kNames[i];
        p.symbol = kSymbols[i];
        if (i < kolben::kSoundParams) {
            p.unit = "%";
            p.ranges.min = 0; p.ranges.max = 100;
            p.ranges.def = kolben::kPresets[0].v[i] * 100;
        } else {
            p.hints |= kParameterIsBoolean | kParameterIsInteger;
            p.ranges.min = 0; p.ranges.max = 1;
            p.ranges.def = i == kolben::kVelocity ? 1 : 0;
        }
    }
    // Host program lists are ASCII only, the plugin window shows the real spelling
    void initProgramName(uint32_t i, String& out) override {
        char b[96]; int w = 0;
        for (const unsigned char* s = (const unsigned char*)kolben::kPresets[i].name; *s && w < 90; ++s) {
            if (*s == 0xC3 && s[1]) {
                ++s;
                const char* r = *s == 0xA4 ? "ae" : *s == 0xB6 ? "oe" : *s == 0xBC ? "ue" : *s == 0x9F ? "ss" : "?";
                while (*r) b[w++] = *r++;
            } else b[w++] = (char)*s;
        }
        b[w] = 0; out = b;
    }
    float getParameterValue(uint32_t i) const override { return i < kolben::kSoundParams ? fTarget[i] * 100 : fTarget[i]; }
    void setParameterValue(uint32_t i, float v) override {
        if (i >= kolben::kParamCount) return;
        fTarget[i] = i < kolben::kSoundParams ? kolben::clampf(v, 0.f, 100.f) / 100 : (v > 0.5f ? 1.f : 0.f);
    }
    void loadProgram(uint32_t i) override {
        if (i < (uint32_t)kolben::kPresetCount) std::memcpy(fTarget, kolben::kPresets[i].v, sizeof(float) * kolben::kSoundParams);
    }
    void activate() override { sampleRateChanged(getSampleRate()); }
    void sampleRateChanged(double r) override {
        fVoice.setSampleRate(r);
        fCoef = 1.f - std::exp(-1.f / (0.004f * (float)r));
        std::memcpy(fVoice.p, fTarget, sizeof(fTarget));
    }
    void run(const float**, float** outputs, uint32_t frames, const MidiEvent* ev, uint32_t evCount) override {
        uint32_t e = 0;
        for (uint32_t i = 0; i < frames; ++i) {
            while (e < evCount && ev[e].frame <= i) { midi(ev[e]); ++e; }
            for (int k = 0; k < kolben::kSoundParams; ++k) fVoice.p[k] += fCoef * (fTarget[k] - fVoice.p[k]);
            outputs[0][i] = outputs[1][i] = fVoice.tick();
        }
        while (e < evCount) midi(ev[e++]);
    }
private:
    void midi(const MidiEvent& m) {
        if (m.size != 3 || (m.data[0] & 0xF0) != 0x90 || m.data[2] == 0) return;
        std::memcpy(fVoice.p, fTarget, sizeof(fTarget));
        const double v = fTarget[kolben::kVelocity] > .5f ? std::pow(m.data[2] / 127.0, 1.5) : 1.0;
        const double semi = fTarget[kolben::kKeyTrack] > .5f ? m.data[1] - 36 : 0;
        fSeed = fSeed * 1664525u + 1013904223u;
        fVoice.trigger(v, semi, fSeed);
    }
    kolben::Voice fVoice;
    float fTarget[kolben::kParamCount];
    float fCoef = 0.01f;
    uint32_t fSeed = 4711;
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KolbenPlugin)
};

Plugin* createPlugin() { return new KolbenPlugin(); }
END_NAMESPACE_DISTRHO
