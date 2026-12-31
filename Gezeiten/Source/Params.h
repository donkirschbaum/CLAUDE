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

struct FxInfo { const char* name; const char* p[3]; bool timed; };
inline const FxInfo& fxInfo (int i)
{
    static const FxInfo f[kFx] = {
        { "Stereo-Delay",     { "Zeit", "Versatz", "Ton" }, true },
        { "Ping-Pong",        { "Zeit", "Breite", "Ton" }, true },
        { "Delay + Hall",     { "Zeit", "Hall", "Ton" }, true },
        { "Hall",             { "Größe", "Höhen", "Vorlauf" }, false },
        { "Chorus",           { "Tempo", "Tiefe", "Breite" }, false },
        { "Chorus + Hall",    { "Tempo", "Tiefe", "Hall" }, false },
        { "Flanger",          { "Tempo", "Tiefe", "Lage" }, false },
        { "Phaser",           { "Tempo", "Tiefe", "Lage" }, false },
        { "Tremolo + Delay",  { "Zeit", "Tiefe", "Tempo" }, true },
        { "Tonhöhe",          { "Halbtöne", "Fein", "Körnung" }, false },
        { "Tonhöhen-Echo",    { "Zeit", "Halbtöne", "Ton" }, true },
        { "Wellenleiter",     { "Tonhöhe", "Höhen", "Spreizung" }, false },
        { "Bitcrusher",       { "Bits", "Rate", "Ton" }, false },
        { "Bandschlupf",      { "Tempo", "Tiefe", "Schmutz" }, false },
        { "Vokalfilter",      { "Vokal", "Tempo", "Schärfe" }, false } };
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
        const char* shapes[16] = { "Sinus", "Dreieck", "Säge auf", "Säge ab", "Rechteck", "Puls 25", "Puls 12", "Puls 75",
                                   "Abfall", "Anstieg", "Trapez", "Doppelwelle", "Halbwelle", "Treppe", "Zufall", "Drift" };
        const char* var[4] = { "", " gerastert", " geneigt", " gefaltet" };
        for (int i = 0; i < kLfoWaves; ++i) waves += (i ? "|" : "") + std::string (shapes[i % 16]) + var[i / 16];
        for (int i = 1; i <= kSteps; ++i) steps += (i > 1 ? "|" : "") + std::to_string (i);
        for (int i = 0; i < kFx; ++i) fx += (i ? "|" : "") + std::string (fxInfo (i).name);
        const char* sync = "Frei|4 Takte|2 Takte|1 Takt|1/2.|1/2|1/4.|1/4|1/8.|1/4T|1/8|1/8T|1/16|1/16T|1/32";
        for (int f = 0; f < 2; ++f)
        {
            const std::string i = f ? "b_" : "a_", n = f ? "B " : "A ";
            v.push_back ({ i + "mode", n + "Typ", 0, 3, 0, Choice, "Tiefpass|Bandpass|Hochpass|Kerbe", "" });
            v.push_back ({ i + "cut", n + "Cutoff", 20, 18000, 1200, Log, nullptr, "Hz" });
            v.push_back ({ i + "q", n + "Güte", 0, 1, 0.2f, Lin, nullptr, "%" });
            v.push_back ({ i + "res", n + "Resonanz", 0, 1, 0.3f, Lin, nullptr, "%" });
            v.push_back ({ i + "lfowave", n + "LFO Form", 0, 63, 0, Choice, waves.c_str(), "" });
            v.push_back ({ i + "lforate", n + "LFO Tempo", 0.02f, 40, 1, Log, nullptr, "Hz" });
            v.push_back ({ i + "lfosync", n + "LFO Sync", 0, 14, 0, Choice, sync, "" });
            v.push_back ({ i + "lfoamt", n + "LFO Tiefe", -1, 1, 0, Lin, nullptr, "%" });
            v.push_back ({ i + "envamt", n + "Hüllkurve", -1, 1, 0, Lin, nullptr, "%" });
            v.push_back ({ i + "folamt", n + "Folger", -1, 1, 0, Lin, nullptr, "%" });
            v.push_back ({ i + "seqcut", n + "Seq Cutoff", 0, 1, 0.5f, Lin, nullptr, "%" });
            v.push_back ({ i + "seqq", n + "Seq Güte", 0, 1, 0.5f, Lin, nullptr, "%" });
            v.push_back ({ i + "seqres", n + "Seq Resonanz", 0, 1, 0.5f, Lin, nullptr, "%" });
        }
        auto L = [&] (const char* id, const char* n, float lo, float hi, float d, Kind k = Lin, const char* u = "%") { v.push_back ({ id, n, lo, hi, d, k, nullptr, u }); };
        auto C = [&] (const char* id, const char* n, int count, int d, const char* c) { v.push_back ({ id, n, 0, (float) (count - 1), (float) d, Choice, c, "" }); };
        C ("route", "Verschaltung", 5, 0, "Stereo|Seriell|Parallel|Rückkopplung|Parallel + Rückk.");
        L ("loop", "Rückkopplung", 0, 1, 0);
        L ("drive", "Eingang", -12, 30, 0, Lin, "dB");
        L ("noise", "Rauschen", 0, 1, 0);
        L ("metal", "Metall", 0, 1, 0);
        L ("folatk", "Folger An", 0.0005f, 0.5f, 0.005f, Log, "s");
        L ("folrel", "Folger Ab", 0.01f, 3, 0.15f, Log, "s");
        L ("fa", "Filter Attack", 0.001f, 8, 0.002f, Log, "s");
        L ("fd", "Filter Decay", 0.005f, 10, 0.25f, Log, "s");
        L ("fs", "Filter Sustain", 0, 1, 0);
        L ("fr", "Filter Release", 0.005f, 10, 0.2f, Log, "s");
        L ("va", "VCA Attack", 0.001f, 8, 0.002f, Log, "s");
        L ("vd", "VCA Decay", 0.005f, 10, 0.3f, Log, "s");
        L ("vs", "VCA Sustain", 0, 1, 0.7f);
        L ("vr", "VCA Release", 0.005f, 10, 0.15f, Log, "s");
        L ("vcaamt", "VCA Hüllkurve", 0, 1, 0);
        L ("track", "Tonfolge", 0, 1, 0);
        C ("trig", "Auslöser", 3, 2, "MIDI|Steps|MIDI + Steps");
        L ("vcadrive", "Sättigung", 0, 1, 0.1f);
        L ("mix", "Mix", 0, 1, 1);
        L ("out", "Pegel", -30, 12, 0, Lin, "dB");
        C ("fxtype", "Effekt", kFx, 0, fx.c_str());
        C ("fxpos", "Effekt Lage", 2, 1, "Vor Filter|Nach Filter");
        C ("fxsync", "Effekt Sync", 2, 1, "Frei|Sync");
        L ("fx1", "Effekt 1", 0, 1, 0.6f);
        L ("fx2", "Effekt 2", 0, 1, 0.4f);
        L ("fx3", "Effekt 3", 0, 1, 0.6f);
        L ("fxfb", "Effekt Feedback", 0, 1, 0.35f);
        L ("fxmix", "Effekt Anteil", 0, 1, 0);
        C ("run", "Sequencer", 3, 1, "Aus|Immer|Mit Host");
        C ("rate", "Step-Länge", kRates, 3, "1/4|1/8|1/8T|1/16|1/16T|1/32|1/2");
        v.push_back ({ "steps", "Steps", 0, 31, 15, Choice, steps.c_str(), "" });
        L ("swing", "Swing", 0, 1, 0);
        L ("glide", "Glide", 0, 1, 0.1f);
        C ("pattern", "Pattern", kPatterns, 0, "A|B|C|D|E|F|G|H");
        L ("padx", "Pad X", 0, 1, 0.5f);
        L ("pady", "Pad Y", 0, 1, 0.5f);
        const char* to = "Aus|Cutoff A + B|Cutoff A|Cutoff B|Cutoff gegenläufig|Güte A + B|Resonanz A + B|LFO-Tiefe|Effekt-Anteil|Rückkopplung";
        C ("padxto", "Pad X Ziel", 10, 1, to);
        C ("padyto", "Pad Y Ziel", 10, 6, to);
        return v;
    }();
    return list;
}
} // namespace gz
