// Ritmo – Klangerzeugung und Sequencer (ohne JUCE-Abhängigkeit).
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace ritmo
{
constexpr int NI = 17;     // Instrumente
constexpr int NKITS = 8;   // Klang-Kits
constexpr int MAXSTEPS = 16;

enum Inst { CLAVE, BELL, GUIRO, SHAKER, BONGO, CONGA, TUMBA, TIMBAL, CAJON, DJEMBE,
            AGOGO, SHEKERE, TAMBORA, SURDO, TRI, PALMAS, CYM };

extern const char* const kInstIds[NI];
extern const char* const kInstVars[NI];
int instIndex (const std::string& id);

struct Pattern
{
    int st = 16;
    char t[NI][MAXSTEPS];
    Pattern();
    bool used (int i) const;
};

struct Kit { float p, d, lp, rev; bool tri; };
extern const Kit kKits[NKITS];

struct Settings
{
    int kit = 0;
    float vol[NI];
    bool mute[NI] {}, solo[NI] {};
    float inten = .6f, jam = .2f, swing = 0.f;
    bool rev = true;
    Settings();
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    enum { LP, HP, BP };
    void set (int type, float f, float q, float sr);
    inline float proc (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

struct Partial
{
    bool on = false;
    uint8_t kind = 0, inst = 0, wave = 0, nOsc = 0, stage = 0;
    float t = 0, end = 0;                 // Sekunden (t < 0 = verzögerter Start)
    float v = 0, a = .002f, d = .1f, g = 0, gm = 1, m1 = 1, m2 = 1;
    float f = 0, fm = 1, pdEnd = 0;
    float ph[5] {}, fr[5] {};
    int gn = 0; float gr = .02f; bool glong = false;
    uint32_t rng = 22222;
    Biquad bq;
};

class Reverb
{
public:
    void prepare (double sr);
    void process (float in, float& l, float& r);
private:
    struct Comb { std::vector<float> b; int i = 0; float st = 0; };
    struct AP { std::vector<float> b; int i = 0; };
    Comb cL[4], cR[4]; AP aL[2], aR[2];
};

class Engine
{
public:
    void prepare (double sampleRate);
    void setSettings (const Settings& s);
    const Settings& settings() const { return S; }
    void setPattern (const Pattern& p);
    void queuePattern (const Pattern& p, bool withFill);
    bool hasQueued() const { return hasQ; }
    int sub() const { return pat.st == 12 ? 3 : 4; }
    int steps() const { return pat.st; }
    int queuedSub() const { return qpat.st == 12 ? 3 : 4; }
    int queuedSteps() const { return qpat.st; }

    void resetSequencer();
    void stopSequencer();
    void triggerFill (bool playing);
    void doStep (int pos, bool swapFirst);
    void hit (int inst, char c, float vel);
    // stemL/stemR (optional): NI+1 Zeiger je Kanal – ein trockener Kanal pro Instrument, der letzte ist der Hall.
    void render (float* L, float* R, int n, float* const* stemL = nullptr, float* const* stemR = nullptr);

    std::atomic<int> curStep { -1 };
    std::atomic<uint32_t> litMask { 0 };
    std::atomic<int> swapCount { 0 };
    std::atomic<bool> fillFlag { false };

private:
    float rnd();
    char jamHit (int i, char c, int s);
    char fillHit (int i, int s, char c);
    void calcFill();
    Partial* alloc (int inst);
    void osc (int inst, int wave, float f1, float f2, float v, float d, float pd = .03f, float delay = 0);
    void noise (int inst, int type, float f, float q, float v, float d, float a = .001f, float delay = 0);
    void bell (int inst, float v, bool low);
    void guiro (int inst, float v, bool lng);
    void metal (int inst, float v, float d);
    void initEnv (Partial& p, float v, float a, float d);

    double sr = 44100;
    Settings S;
    Kit K = { 1, 1, 18000, .22f, false };
    Pattern pat, qpat;
    bool hasQ = false;
    bool fillAct = false, fillArm = false, crash = false;
    int fillStart = 99, lastPos = -1;
    bool fillSet[NI] {};
    uint32_t seed = 0x1234567u;

    std::array<Partial, 192> parts;
    float cg[NI] {}, tg[NI] {}, panL[NI] {}, panR[NI] {};
    float revAmt = .22f, revCur = .22f;
    Biquad lpL, lpR; float lpFreq = -1;
    Biquad stL[NI + 1], stR[NI + 1];
    Reverb verb;
};
} // namespace ritmo
