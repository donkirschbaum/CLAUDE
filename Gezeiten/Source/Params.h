// GEZEITEN - Parameterliste (reines C++, ohne JUCE)
#pragma once
#include <string>
#include <vector>

namespace gz
{
enum Kind { Lin, Log, Choice, Whole };
struct ParamDef { std::string id, name; float lo, hi, def; Kind kind; const char* choices; const char* unit; };

// Filterblock: zweimal hintereinander (A, B)
enum FilterParam { fMode, fCut, fQ, fRes, fLfoWave, fLfoRate, fLfoSync, fLfoAmt, fEnvAmt, fFolAmt, fSeqCut, fSeqQ, fSeqRes, kFilterParams };
enum GlobalParam
{
    pRoute = kFilterParams * 2, pLoop,
    pDrive, pNoise, pMetal, pFolAtk, pFolRel,
    pFA, pFD, pFS, pFR, pVA, pVD, pVS, pVR, pVcaAmt, pKeyTrack, pTrig,
    pVcaDrive, pMix, pOut,
    pFxType, pFxPos, pFxSync, pFx1, pFx2, pFx3, pFxFb, pFxMix,
    pRun, pRate, pSteps, pSwing, pGlide, pPattern,
    pPadX, pPadY, pPadXTo, pPadYTo,
    kNumParams
};
inline int fp (int filter, int which) { return filter * kFilterParams + which; }

enum Route { rStereo, rSerial, rParallel, rFeedback, rParFeedback, kRoutes };
enum Mode  { mLP, mBP, mHP, mNotch };
constexpr int kLfoWaves = 64, kFx = 15, kPatterns = 8, kSteps = 32;
enum Lane { lCutA, lQA, lResA, lCutB, lQB, lResB, lGate, kLanes };

// rate: Nummer des Reglers (0..2), der bei Sync Notenwerte statt freier Geschwindigkeit stellt, sonst -1
struct FxInfo { const char* name; const char* p[3]; bool timed; int rate; };
inline const FxInfo& fxInfo (int i)
{
    static const FxInfo f[kFx] = {
        { "Stereo-Delay",     { "Time", "Offset", "Tone" }, true, -1 },
        { "Ping-Pong",        { "Time", "Width", "Tone" }, true, -1 },
        { "Delay + Reverb",   { "Time", "Reverb", "Tone" }, true, -1 },
        { "Reverb",           { "Size", "Treble", "Pre-delay" }, false, -1 },
        { "Chorus",           { "Rate", "Depth", "Width" }, false, 0 },
        { "Chorus + Reverb",  { "Rate", "Depth", "Reverb" }, false, 0 },
        { "Flanger",          { "Rate", "Depth", "Center" }, false, 0 },
        { "Phaser",           { "Rate", "Depth", "Center" }, false, 0 },
        { "Tremolo + Delay",  { "Time", "Depth", "Rate" }, true, 2 },
        { "Pitch Shift",      { "Semitones", "Fine", "Grain" }, false, -1 },
        { "Pitch Echo",       { "Time", "Semitones", "Tone" }, true, -1 },
        { "Waveguide",        { "Pitch", "Treble", "Spread" }, false, -1 },
        { "Bitcrusher",       { "Bits", "Rate", "Tone" }, false, -1 },
        { "Tape Slip",        { "Rate", "Depth", "Dirt" }, false, 0 },
        { "Vowel Filter",     { "Vowel", "Rate", "Sharpness" }, false, 1 } };
    return f[i < 0 ? 0 : i >= kFx ? kFx - 1 : i];
}
// Notenwerte in Vierteln
constexpr int kDivs = 14;
inline float divBeats (int i)
{
    static const float d[kDivs] = { 16, 8, 4, 3, 2, 1.5f, 1, 0.75f, 2.0f / 3, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f };
    return d[i < 0 ? 0 : i >= kDivs ? kDivs - 1 : i];
}
constexpr int kDelayDivs = 9;
inline float delayBeats (float v)
{
    static const float d[kDelayDivs] = { 0.125f, 0.25f, 1.0f / 3, 0.5f, 2.0f / 3, 0.75f, 1, 1.5f, 2 };
    const int i = (int) (v * (kDelayDivs - 1) + 0.5f);
    return d[i < 0 ? 0 : i >= kDelayDivs ? kDelayDivs - 1 : i];
}
inline const char* delayName (float v)
{
    static const char* d[kDelayDivs] = { "1/32", "1/16", "1/8T", "1/8", "1/4T", "1/8.", "1/4", "1/4.", "1/2" };
    const int i = (int) (v * (kDelayDivs - 1) + 0.5f);
    return d[i < 0 ? 0 : i >= kDelayDivs ? kDelayDivs - 1 : i];
}
constexpr int kModDivs = 12;
inline int modIndex (float v) { const int i = (int) (v * (kModDivs - 1) + 0.5f); return i < 0 ? 0 : i >= kModDivs ? kModDivs - 1 : i; }
inline float modBeats (float v) { static const float d[kModDivs] = { 32, 16, 8, 4, 3, 2, 1.5f, 1, 0.75f, 0.5f, 1.0f / 3, 0.25f }; return d[modIndex (v)]; }
inline const char* modName (float v) { static const char* d[kModDivs] = { "8 bars", "4 bars", "2 bars", "1 bar", "1/2.", "1/2", "1/4.", "1/4", "1/8.", "1/8", "1/8T", "1/16" }; return d[modIndex (v)]; }
constexpr int kRates = 7;
inline float rateBeats (int i)
{
    static const float d[kRates] = { 1, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f, 2 };
    return d[i < 0 ? 0 : i >= kRates ? kRates - 1 : i];
}

inline const std::vector<ParamDef>& params()
{
    static const std::vector<ParamDef> list = []
    {
        std::vector<ParamDef> v;
        static std::string waves, steps, fx;
        const char* shapes[16] = { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Pulse 25", "Pulse 12", "Pulse 75",
                                   "Decay", "Rise", "Trapezoid", "Double Wave", "Half Wave", "Staircase", "Random", "Drift" };
        const char* var[4] = { "", " Stepped", " Skewed", " Folded" };
        for (int i = 0; i < kLfoWaves; ++i) waves += (i ? "|" : "") + std::string (shapes[i % 16]) + var[i / 16];
        for (int i = 1; i <= kSteps; ++i) steps += (i > 1 ? "|" : "") + std::to_string (i);
        for (int i = 0; i < kFx; ++i) fx += (i ? "|" : "") + std::string (fxInfo (i).name);
        const char* sync = "Free|4 bars|2 bars|1 bar|1/2.|1/2|1/4.|1/4|1/8.|1/4T|1/8|1/8T|1/16|1/16T|1/32";
        for (int f = 0; f < 2; ++f)
        {
            const std::string i = f ? "b_" : "a_", n = f ? "B " : "A ";
            v.push_back ({ i + "mode", n + "Type", 0, 3, 0, Choice, "Low-pass|Band-pass|High-pass|Notch", "" });
            v.push_back ({ i + "cut", n + "Cutoff", 20, 18000, 1200, Log, nullptr, "Hz" });
            v.push_back ({ i + "q", n + "Q", 0, 1, 0.2f, Lin, nullptr, "%" });
            v.push_back ({ i + "res", n + "Resonance", 0, 1, 0.3f, Lin, nullptr, "%" });
            v.push_back ({ i + "lfowave", n + "LFO Shape", 0, 63, 0, Choice, waves.c_str(), "" });
            v.push_back ({ i + "lforate", n + "LFO Rate", 0.02f, 40, 1, Log, nullptr, "Hz" });
            v.push_back ({ i + "lfosync", n + "LFO Sync", 0, 14, 3, Choice, sync, "" });
            v.push_back ({ i + "lfoamt", n + "LFO Depth", -1, 1, 0, Lin, nullptr, "%" });
            v.push_back ({ i + "envamt", n + "Envelope", -1, 1, 0, Lin, nullptr, "%" });
            v.push_back ({ i + "folamt", n + "Follower", -1, 1, 0, Lin, nullptr, "%" });
            v.push_back ({ i + "seqcut", n + "Seq Cutoff", 0, 1, 0.5f, Lin, nullptr, "%" });
            v.push_back ({ i + "seqq", n + "Seq Q", 0, 1, 0.5f, Lin, nullptr, "%" });
            v.push_back ({ i + "seqres", n + "Seq Resonance", 0, 1, 0.5f, Lin, nullptr, "%" });
        }
        auto L = [&] (const char* id, const char* n, float lo, float hi, float d, Kind k = Lin, const char* u = "%") { v.push_back ({ id, n, lo, hi, d, k, nullptr, u }); };
        auto C = [&] (const char* id, const char* n, int count, int d, const char* c) { v.push_back ({ id, n, 0, (float) (count - 1), (float) d, Choice, c, "" }); };
        C ("route", "Routing", 5, 0, "Stereo|Serial|Parallel|Feedback|Parallel + Feedback");
        L ("loop", "Loop Feedback", 0, 1, 0);
        L ("drive", "Input", -12, 30, 0, Lin, "dB");
        L ("noise", "Noise", 0, 1, 0);
        L ("metal", "Metal", 0, 1, 0);
        L ("folatk", "Follower Attack", 0.0005f, 0.5f, 0.005f, Log, "s");
        L ("folrel", "Follower Release", 0.01f, 3, 0.15f, Log, "s");
        L ("fa", "Filter Attack", 0.001f, 8, 0.002f, Log, "s");
        L ("fd", "Filter Decay", 0.005f, 10, 0.25f, Log, "s");
        L ("fs", "Filter Sustain", 0, 1, 0);
        L ("fr", "Filter Release", 0.005f, 10, 0.2f, Log, "s");
        L ("va", "VCA Attack", 0.001f, 8, 0.002f, Log, "s");
        L ("vd", "VCA Decay", 0.005f, 10, 0.3f, Log, "s");
        L ("vs", "VCA Sustain", 0, 1, 0.7f);
        L ("vr", "VCA Release", 0.005f, 10, 0.15f, Log, "s");
        L ("vcaamt", "VCA Envelope", 0, 1, 0);
        L ("track", "Key Track", 0, 1, 0);
        C ("trig", "Trigger", 3, 2, "MIDI|Steps|MIDI + Steps");
        L ("vcadrive", "Drive", 0, 1, 0.1f);
        L ("mix", "Mix", 0, 1, 1);
        L ("out", "Output", -30, 12, 0, Lin, "dB");
        C ("fxtype", "Effect", kFx, 0, fx.c_str());
        C ("fxpos", "Effect Position", 2, 1, "Pre Filter|Post Filter");
        C ("fxsync", "Effect Sync", 2, 1, "Free|Sync");
        L ("fx1", "Effect 1", 0, 1, 0.6f);
        L ("fx2", "Effect 2", 0, 1, 0.4f);
        L ("fx3", "Effect 3", 0, 1, 0.6f);
        L ("fxfb", "Effect Feedback", 0, 1, 0.35f);
        L ("fxmix", "Effect Amount", 0, 1, 0);
        C ("run", "Sequencer", 3, 2, "Off|Always|With DAW");
        C ("rate", "Step Length", kRates, 3, "1/4|1/8|1/8T|1/16|1/16T|1/32|1/2");
        v.push_back ({ "steps", "Steps", 0, 31, 15, Choice, steps.c_str(), "" });
        L ("swing", "Swing", 0, 1, 0);
        L ("glide", "Glide", 0, 1, 0.1f);
        C ("pattern", "Pattern", kPatterns, 0, "A|B|C|D|E|F|G|H");
        L ("padx", "Pad X", 0, 1, 0.5f);
        L ("pady", "Pad Y", 0, 1, 0.5f);
        const char* to = "Off|Cutoff A + B|Cutoff A|Cutoff B|Cutoff opposed|Q A + B|Resonance A + B|LFO Depth|Effect Amount|Loop Feedback";
        C ("padxto", "Pad X Target", 10, 1, to);
        C ("padyto", "Pad Y Target", 10, 6, to);
        return v;
    }();
    return list;
}
} // namespace gz
