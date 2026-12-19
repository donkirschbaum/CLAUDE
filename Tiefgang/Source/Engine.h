// TIEFGANG - Klangkern und Bassline-Generator. Dieselbe Datei steckt im Plugin und (als WebAssembly) in der Web-Version.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace tiefgang
{
// ---------------------------------------------------------------- Parameter
// X (id, Gruppe, Name, Art, min, max, Grundwert, Info)   Art: f linear, e exponentiell, i ganzzahlig, b Schalter, c Auswahl
#define TG_PARAMS \
 X(bpm,"Global","Tempo",'f',60,200,124,"BPM") X(host,"Global","Host Sync",'b',0,1,1,"") \
 X(key,"Global","Key",'c',0,11,9,"C|C#|D|D#|E|F|F#|G|G#|A|A#|B") \
 X(scale,"Global","Scale",'c',0,8,0,"Minor|Harmonic Minor|Dorian|Phrygian|Phrygian Dominant|Major|Mixolydian|Minor Pentatonic|Blues") \
 X(oct,"Global","Octave",'i',-1,2,0,"") X(bars,"Global","Length",'c',0,2,1,"1 Bar|2 Bars|4 Bars") X(take,"Global","Take",'i',1,8,1,"") \
 X(synth,"Global","Synth On",'b',0,1,1,"") X(keys,"Global","MIDI Keys",'c',0,1,0,"Play|Transpose") \
 X(style,"Line","Style",'c',0,11,0,"Deep House|Tech House|Techno|Dub Techno|Acid|UK Garage|Drum & Bass|Dubstep|Trance|Electro|Funk|808") \
 X(roots,"Line","Roots",'c',0,6,0,"Static|1 1 6 7|1 6 3 7|1 1 4 4|1 5 6 4|1 1 b2 b2|1 7 6 5") \
 X(dens,"Line","Density",'f',0,1,.5f,"%") X(move,"Line","Movement",'f',0,1,.5f,"%") X(sync,"Line","Offbeat",'f',0,1,.5f,"%") \
 X(jump,"Line","Octave Jumps",'f',0,1,.4f,"%") X(slide,"Line","Slides",'f',0,1,.2f,"%") X(len,"Line","Note Length",'f',0,1,.5f,"%") \
 X(swing,"Feel","Swing",'f',0,1,0,"%") X(accent,"Feel","Accent",'f',0,1,.5f,"%") \
 X(wave,"Sound","Wave",'c',0,5,2,"Sine|Triangle|Saw|Square|Reese|FM") X(shape,"Sound","Shape",'f',0,1,.2f,"%") X(det,"Sound","Detune",'f',0,1,0,"%") X(sub,"Sound","Sub",'f',0,1,.4f,"%") \
 X(cut,"Filter","Cutoff",'e',40,12000,500,"Hz") X(res,"Filter","Resonance",'f',0,1,.2f,"%") X(env,"Filter","Env Amount",'f',0,1,.4f,"%") X(edec,"Filter","Env Decay",'e',.03f,2,.2f,"s") \
 X(wob,"Filter","Wobble",'f',0,1,0,"%") X(wrate,"Filter","Wobble Rate",'c',0,6,3,"1/1|1/2|1/4|1/8|1/8T|1/16|1/4T") \
 X(att,"Amp","Attack",'e',.001f,.3f,.002f,"s") X(dec,"Amp","Decay",'e',.03f,3,.4f,"s") X(sus,"Amp","Sustain",'f',0,1,.7f,"%") X(rel,"Amp","Release",'e',.01f,1.5f,.06f,"s") X(glide,"Amp","Glide",'e',.005f,.4f,.05f,"s") \
 X(drive,"Output","Drive",'f',0,1,.2f,"%") X(width,"Output","Width",'f',0,1,.2f,"%") X(echo,"Output","Echo",'f',0,1,0,"%") X(duck,"Output","Duck",'f',0,1,0,"%") X(kick,"Output","Guide Kick",'f',0,1,0,"%") X(vol,"Output","Volume",'f',0,1,.7f,"%")

#define X(id,g,n,k,a,b,d,i) p_##id,
enum { TG_PARAMS NP };
#undef X
struct Param { const char* id; const char* group; const char* name; char kind; float min, max, def; const char* info; };
#define X(id,g,n,k,a,b,d,i) { #id, g, n, k, (float) (a), (float) (b), (float) (d), i },
static const Param kParams[NP] = { TG_PARAMS };
#undef X

// ---------------------------------------------------------------- Pattern: 8 Takes, je 64 Steps zu 5 Werten
constexpr int STEPS = 64, FIELDS = 5, PATN = STEPS * FIELDS, TAKES = 8, LOW = -4, HIGH = 12;
enum { ON, DEG, VEL, LEN, SLD };

static const int kScaleN[9] = { 7, 7, 7, 7, 7, 7, 7, 5, 6 };
static const int kScale[9][7] = { { 0,2,3,5,7,8,10 }, { 0,2,3,5,7,8,11 }, { 0,2,3,5,7,9,10 }, { 0,1,3,5,7,8,10 }, { 0,1,4,5,7,8,10 }, { 0,2,4,5,7,9,11 }, { 0,2,4,5,7,9,10 }, { 0,3,5,7,10,0,0 }, { 0,3,5,6,7,10,0 } };
inline int degToSemi (int sc, int d) { const int n = kScaleN[sc], o = (d + 70 * n) / n - 70; return o * 12 + kScale[sc][d - o * n]; }
inline int semiToDeg (int sc, int s) { int best = 0, e = 99; for (int d = -14; d <= 21; ++d) { const int x = std::abs (degToSemi (sc, d) - s) * 2 + (degToSemi (sc, d) > s ? 1 : 0); if (x < e) { e = x; best = d; } } return best; }
inline int baseNote (int key) { return 28 + (key + 8) % 12; }          // Grundton zwischen E1 und D#2, damit der Sub hörbar bleibt

// ---------------------------------------------------------------- Stile
// Wahrscheinlichkeit 0-9 pro 16tel, Gewichte für Intervalle { -5, -2, 0, 2, 3, 5, 7, 10, 12 } Halbtöne über dem Grundton
struct Style { const char* name; int bpm; float swing; int sound; const char* hits; float len; float w[9]; float dens, move, sync, jump, slide, length; int scale, roots; };
static const Style kStyles[12] = {
 { "Deep House", 122, .30f, 0, "9053204360425034", 1.7f, { 1,3,9,2,4,3,5,4,3 }, .50f,.50f,.50f,.35f,.15f,.50f, 2, 0 },
 { "Tech House", 127, .20f, 1, "3064306520753064", .8f,  { 0,2,9,0,3,1,3,4,5 }, .55f,.40f,.55f,.50f,.10f,.40f, 0, 0 },
 { "Techno",     134, .00f, 2, "0777077707770777", .8f,  { 0,1,9,1,1,0,1,1,2 }, .65f,.25f,.50f,.15f,.00f,.50f, 3, 0 },
 { "Dub Techno", 120, .15f, 3, "8002003002040030", 3.2f, { 2,3,9,0,2,2,4,2,1 }, .45f,.40f,.50f,.15f,.15f,.60f, 0, 0 },
 { "Acid",       130, .00f, 4, "8565756685657667", .7f,  { 0,2,9,2,4,2,3,4,8 }, .70f,.65f,.50f,.60f,.45f,.50f, 3, 0 },
 { "UK Garage",  132, .55f, 5, "7005204600640325", 1.6f, { 2,4,8,1,5,3,5,4,3 }, .50f,.60f,.55f,.40f,.35f,.50f, 0, 1 },
 { "Drum & Bass",174, .00f, 6, "9002003400500320", 4.5f, { 1,4,9,2,4,2,3,2,2 }, .45f,.50f,.50f,.20f,.35f,.70f, 0, 1 },
 { "Dubstep",    140, .00f, 7, "9000002004003020", 6.0f, { 1,3,9,1,3,1,2,1,2 }, .45f,.40f,.50f,.20f,.35f,.75f, 3, 5 },
 { "Trance",     138, .00f, 8, "0078007800780078", .9f,  { 0,1,9,0,1,0,1,1,3 }, .60f,.20f,.50f,.25f,.00f,.50f, 0, 2 },
 { "Electro",    128, .00f, 9, "9036205470360454", .8f,  { 0,4,9,1,4,3,4,4,6 }, .55f,.50f,.50f,.50f,.15f,.45f, 0, 0 },
 { "Funk",       112, .25f, 10,"9035205360545346", .9f,  { 3,4,8,3,4,5,6,6,6 }, .60f,.65f,.50f,.50f,.25f,.50f, 2, 3 },
 { "808",        142, .00f, 11,"9003003002600304", 5.0f, { 0,3,9,0,4,1,3,1,2 }, .45f,.45f,.50f,.35f,.40f,.70f, 0, 2 },
};
static const int kRoots[7][4] = { { 0,0,0,0 }, { 0,0,-4,-2 }, { 0,-4,3,-2 }, { 0,0,5,5 }, { 0,7,-4,5 }, { 0,0,1,1 }, { 0,-2,-4,-5 } };

// ---------------------------------------------------------------- Klänge: alle Parameter ab p_wave bis p_echo, danach Volume
constexpr int S0 = p_wave, SN = p_echo - p_wave + 1;
struct Sound { const char* name; float v[SN]; float vol; };
static const Sound kSounds[] = {
//                  wave shape det sub  cut  res  env  edec wob rate att   dec  sus  rel  gli  drv  wid  echo   vol
 { "Warm Harbour", { 2,.15f,.10f,.60f, 330,.15f,.35f,.22f, 0,3, .003f,.50f,.60f,.08f,.05f,.18f,.15f,0    }, 0.84f },
 { "Short Stab",   { 3,.25f,.00f,.45f, 420,.35f,.50f,.10f, 0,3, .001f,.18f,.25f,.04f,.03f,.35f,.15f,0    }, 0.80f },
 { "Engine Room",  { 2,.30f,.15f,.70f, 180,.25f,.35f,.12f, 0,3, .002f,.22f,.40f,.05f,.04f,.50f,.10f,0    }, 0.91f },
 { "Fog Signal",   { 1,.20f,.20f,.80f, 240,.20f,.20f,.50f, 0,3, .006f,1.2f,.60f,.25f,.08f,.15f,.35f,.30f }, 0.55f },
 { "Squelch",      { 2,.00f,.00f,.00f, 260,.82f,.62f,.20f, 0,3, .001f,.45f,.35f,.04f,.06f,.45f,.10f,.10f }, 0.70f },
 { "Two Step",     { 3,.10f,.12f,.75f, 480,.30f,.30f,.16f, 0,3, .002f,.40f,.55f,.06f,.07f,.25f,.25f,0    }, 0.70f },
 { "Reese Trench", { 4,.40f,.45f,.65f, 520,.20f,.15f,.60f, .20f,0, .004f,1.5f,.85f,.10f,.08f,.45f,.60f,0 }, 0.69f },
 { "Wobble Keel",  { 2,.50f,.30f,.80f, 200,.45f,.10f,.40f, .70f,3, .004f,2.0f,.90f,.08f,.09f,.60f,.35f,0 }, 0.78f },
 { "Offbeat Roll", { 2,.10f,.25f,.50f, 600,.25f,.45f,.14f, 0,3, .001f,.25f,.50f,.05f,.02f,.30f,.30f,0    }, 0.80f },
 { "Circuit",      { 3,.50f,.00f,.30f, 700,.45f,.45f,.13f, 0,3, .001f,.22f,.35f,.04f,.04f,.30f,.10f,0    }, 0.83f },
 { "Finger Slap",  { 5,.35f,.00f,.40f, 1400,.15f,.40f,.12f, 0,3, .001f,.45f,.35f,.05f,.04f,.22f,.10f,0   }, 0.57f },
 { "Long 808",     { 0,.20f,.00f,.00f, 900,.05f,.30f,.08f, 0,3, .001f,2.2f,.30f,.18f,.09f,.40f,.00f,0    }, 0.61f },
 { "Pure Sub",     { 0,.00f,.00f,.00f, 600,.00f,.00f,.20f, 0,3, .004f,1.0f,.90f,.06f,.05f,.05f,.00f,0    }, 0.62f },
 { "FM Donk",      { 5,.60f,.00f,.50f, 2600,.10f,.50f,.07f, 0,3, .001f,.20f,.15f,.05f,.03f,.25f,.15f,0   }, 0.68f },
 { "Hollow Organ", { 5,.15f,.08f,.55f, 1600,.05f,.10f,.10f, 0,3, .002f,.60f,.70f,.04f,.03f,.12f,.25f,0   }, 0.59f },
 { "Neuro Plate",  { 4,.80f,.60f,.60f, 700,.55f,.25f,.30f, .50f,4, .002f,1.0f,.80f,.06f,.06f,.80f,.70f,0 }, 0.84f },
 { "Soft Triangle",{ 1,.05f,.00f,.40f, 500,.10f,.15f,.25f, 0,3, .004f,.70f,.65f,.10f,.06f,.08f,.10f,.12f }, 0.59f },
 { "Iron Hull",    { 3,.35f,.20f,.60f, 300,.50f,.55f,.18f, 0,3, .001f,.35f,.50f,.05f,.04f,.90f,.20f,0    }, 0.95f },
};
constexpr int NSOUND = (int) (sizeof kSounds / sizeof kSounds[0]);
inline void loadSound (float* P, int s) { if (s < 0 || s >= NSOUND) return; std::memcpy (P + S0, kSounds[s].v, sizeof kSounds[s].v); P[p_vol] = kSounds[s].vol; }
inline void loadStyle (float* P, int s)
{
    const auto& y = kStyles[s]; P[p_style] = (float) s; P[p_dens] = y.dens; P[p_move] = y.move; P[p_sync] = y.sync; P[p_jump] = y.jump; P[p_slide] = y.slide; P[p_len] = y.length; P[p_swing] = y.swing; P[p_roots] = (float) y.roots;
}

// ---------------------------------------------------------------- Generator
struct Rng { uint32_t s; explicit Rng (uint32_t x) : s (x * 2654435761u ^ 0x9e3779b9u) { for (int i = 0; i < 4; ++i) next(); } uint32_t next() { s += 0x6d2b79f5u; uint32_t t = (s ^ s >> 15) * (1u | s); t ^= t + (t ^ t >> 7) * (61u | t); return t ^ t >> 14; } float operator()() { return (float) (next() >> 8) / 16777216.f; } };

// Gleicher Seed = gleiche Linie. Die Zufallswerte stehen vorab fest, deshalb verändern die Regler eine Linie schrittweise, statt sie neu zu würfeln.
// lock 1 = Rhythmus von a behalten, lock 2 = Tonfolge von a behalten
inline void generate (float* a, const float* P, uint32_t seed, int lock)
{
    const auto& y = kStyles[(int) P[p_style]]; const int sc = (int) P[p_scale]; Rng r (seed * 2u + 1u), q (seed * 2u + 2u);
    float u[STEPS], sl[STEPS], ve[STEPS], le[STEPS], v[STEPS]; int kept[STEPS], nk = 0;
    for (int i = 0; i < STEPS; ++i) if (a[i * FIELDS + ON] > .5f) kept[nk++] = (int) a[i * FIELDS + DEG];
    // Form A A' A B: Takt 2 und 4 wiederholen Takt 1 mit neuem Ende
    auto form = [] (float* x, Rng& g) { for (int i = 0; i < 16; ++i) x[i] = g(); for (int b = 1; b < 4; ++b) for (int i = 0; i < 16; ++i) { const float n = g(); x[b * 16 + i] = (b == 1 && i >= 11) || (b == 3 && i >= 7) ? n : x[i]; } };
    form (u, r); form (sl, r); form (ve, r); form (le, r); form (v, q);
    const float ex = std::pow (8.f, .5f - P[p_dens]); bool on[STEPS];
    for (int i = 0; i < STEPS; ++i)
    {
        float w = (float) (y.hits[i % 16] - '0') / 9.f; w *= i % 4 ? .4f + 1.2f * P[p_sync] : 1.6f - 1.2f * P[p_sync]; w = w <= 0 ? 0 : std::pow (std::min (w, 1.f), ex);
        on[i] = (lock & 1) ? a[i * FIELDS + ON] > .5f : u[i] < w;
    }
    if (! (lock & 1)) for (int b = 0; b < 4; ++b) { bool any = false; for (int i = 0; i < 16; ++i) any = any || on[b * 16 + i]; if (! any) { int m = 0; for (int i = 1; i < 16; ++i) if (y.hits[i] > y.hits[m]) m = i; on[b * 16 + m] = true; } }
    static const int iv[9] = { -5, -2, 0, 2, 3, 5, 7, 10, 12 }; const int low = baseNote ((int) P[p_key]) >= 33 ? -5 : -2; int k = 0;
    for (int i = 0; i < STEPS; ++i)
    {
        float* c = a + i * FIELDS; if (! on[i]) { c[ON] = 0; continue; }
        if (! (lock & 1))
        {
            int gap = 1; while (gap < 16 && ! on[(i + gap) % STEPS]) ++gap;
            const bool s = sl[i] < P[p_slide] && gap <= 6; const float want = y.len * (.25f + 1.5f * P[p_len]) * (.8f + .4f * le[i]);
            c[SLD] = s ? 1.f : 0.f; c[LEN] = s ? (float) gap : std::max (.25f, std::min (want, (float) gap - .05f));
            c[VEL] = std::min (1.f, (i % 4 == 0 ? .82f : .62f) + (ve[i] > .78f ? .3f : .16f * ve[i]));
        }
        else if (c[VEL] <= 0) c[VEL] = .8f;
        c[ON] = 1;
        if ((lock & 2) && nk > 0) { c[DEG] = (float) kept[k++ % nk]; continue; }
        float w[9], sum = 0; for (int j = 0; j < 9; ++j) { w[j] = y.w[j] * (iv[j] == 0 ? 1.f : iv[j] == 12 ? 2 * P[p_jump] : 2 * P[p_move]); if (iv[j] < low) w[j] = 0; if (i % 4 == 0 && iv[j] != 0) w[j] *= .6f; sum += w[j]; }
        int semi = 0; if (i % 16 != 0) { float x = v[i] * sum; for (int j = 0; j < 9; ++j) { x -= w[j]; if (x < 0) { semi = iv[j]; break; } } }
        semi += kRoots[(int) P[p_roots]][i / 16]; if (semi > 14) semi -= 12; if (semi < -5) semi += 12;
        int d = semiToDeg (sc, semi); while (d < LOW) d += kScaleN[sc]; while (d > HIGH) d -= kScaleN[sc]; c[DEG] = (float) d;
    }
}

// ---------------------------------------------------------------- Synth und Sequencer
struct Svf { float a = 0, b = 0; float lp (float x, float g, float k) { const float h = (x - a * (k + g) - b) / (1 + g * (g + k)), bp = g * h + a, l = g * bp + b; a = g * h + bp; b = g * bp + l; return l; } void clear() { a = b = 0; } };
struct MidiEv { int at; bool on; int note; float vel; };
constexpr float TAU = 6.28318530718f;

struct Engine
{
    float P[NP]; float pat[TAKES][PATN]; float meter[8];       // Pegel L, Pegel R, Position in 16teln, läuft, Tempo, Note, -, -
    MidiEv ev[256]; int nev = 0; double sr = 48000;

    Engine() { for (int i = 0; i < NP; ++i) P[i] = kParams[i].def; std::memset (pat, 0, sizeof pat); std::memset (meter, 0, sizeof meter); }
    void prepare (double s)
    {
        sr = s; f1.clear(); f2.clear(); std::memset (cho, 0, sizeof cho); std::memset (dl, 0, sizeof dl); amp = fe = 0; gate = false; held = -1; note = -1; kEnv = 0; duckEnv = 0; wp = dp = 0; hpS = eHp[0] = eHp[1] = eLp[0] = eLp[1] = 0; dcx = dcy = 0; d1 = d2 = 0; sCut = P[p_cut]; sVol = P[p_vol]; sDr = P[p_drive]; trans = 0;
    }
    void setPlay (bool on) { if (on == playing) return; playing = on; pos = 0; first = true; if (! on) release(); }
    // Host-Transport zu Beginn jedes Blocks. Kleine Abweichungen werden geglättet, Sprünge setzen neu auf.
    void host (bool run, double ppq)
    {
        if (P[p_host] < .5f) return; if (run != playing) { playing = run; first = true; if (! run) release(); }
        if (run) { const double x = ppq * 4; if (first || std::abs (x - pos) > .06) { if (! first) release(); pos = x; first = true; } else drift = x - pos; }
    }
    void keyOn (int n, float v) { if (P[p_keys] > .5f) { trans = ((n % 12) - (int) P[p_key] + 18) % 12 - 6; return; } const bool leg = gate && held >= 0; held = n; start (n, v, leg, 0); seqOff = 1e18; }
    void keyOff (int n) { if (n == held) { held = -1; stop (0); } }
    void allOff() { held = -1; release(); }

    void process (float* L, float* R, int n, float* kL = nullptr)
    {
        nev = 0; float pk[2] = { 0, 0 }; for (int o = 0; o < n;) { const int m = std::min (64, n - o); block (L + o, R + o, kL ? kL + o : nullptr, m, o); o += m; }
        for (int i = 0; i < n; ++i) { pk[0] = std::max (pk[0], std::abs (L[i])); pk[1] = std::max (pk[1], std::abs (R[i])); }
        meter[0] = pk[0]; meter[1] = pk[1]; meter[2] = (float) std::fmod (std::max (pos, 0.0), (double) length()); meter[3] = playing; meter[4] = P[p_bpm]; meter[5] = gate ? (float) note : -1.f;
    }
    int length() const { return 16 << (int) P[p_bars]; }

private:
    Svf f1, f2; double pos = 0, drift = 0, seqOff = 1e18; bool playing = false, first = true, gate = false, tie = false; int held = -1, note = -1, trans = 0;
    double ph[3] = { 0, 0, 0 }, sp = 0, lfo = 0; float cur = 40, target = 40, vel = 1, amp = 0, fe = 0; int stage = 0; float tri = 0, d1 = 0, d2 = 0, dcx = 0, dcy = 0;
    float cho[4096], dl[2][131072]; int wp = 0, dp = 0; float hpS = 0, eHp[2] {}, eLp[2] {}, chPh = 0, sCut = 500, sVol = .7f, sDr = .2f; double kPh = 0; float kEnv = 0, kT = 0, duckEnv = 0;

    void push (int at, bool on, int n, float v) { if (nev < 256) ev[nev++] = { at, on, n, v }; }
    void start (int n, float v, bool legato, int at)
    {
        const int old = gate ? note : -1; note = n; target = (float) n; vel = v;
        if (! legato) { cur = target; stage = 1; fe = 1; if (amp < .02f) { ph[0] = 0; ph[1] = .31; ph[2] = .67; sp = 0; } }
        if (old >= 0 && (! legato || old == n)) push (at, false, old, 0); push (at, true, n, v); if (old >= 0 && legato && old != n) push (at, false, old, 0); gate = true;
    }
    void stop (int at) { if (gate) push (at, false, note, 0); gate = false; stage = 3; tie = false; }
    void release() { stop (0); seqOff = 1e18; }

    void step (long k, double t, int at)
    {
        const int len = length(), i = (int) (((k % len) + len) % len); const float* c = pat[std::clamp ((int) P[p_take], 1, TAKES) - 1] + i * FIELDS;
        if (i % 4 == 0) { kEnv = 1; kT = 0; kPh = 0; duckEnv = 1; }
        if (c[ON] < .5f || held >= 0) return;
        const int sc = (int) P[p_scale], n = std::clamp (baseNote ((int) P[p_key]) + 12 * (int) P[p_oct] + degToSemi (sc, (int) c[DEG]) + trans, 0, 127);
        const float a = P[p_accent], v = std::clamp (.8f + (c[VEL] - .8f) * 2 * a, .08f, 1.f);
        start (n, v, gate && tie, at); tie = c[SLD] > .5f; seqOff = t + c[LEN] + (tie ? .02 : 0);
    }
    static float blep (double t, double d) { if (t < d) { const float x = (float) (t / d); return x + x - x * x - 1; } if (t > 1 - d) { const float x = (float) ((t - 1) / d); return x * x + x + x + 1; } return 0; }
    static float saw (double p, double d) { return (float) (2 * p - 1) - blep (p, d); }
    static double wrap (double x) { return x - std::floor (x); }

    float osc (int w, double p, double d, float sh, float e)
    {
        switch (w)
        {
            case 0: return std::sin (TAU * (float) p + sh * 1.6f * std::sin (TAU * (float) p)) * (1 - .1f * sh);
            case 1: { const float t = (float) (4 * std::abs (p - .5) - 1), x = t * (1 + sh * 2.2f); return std::sin (x * 1.5707963f); }
            case 2: return (saw (p, d) - sh * .8f * saw (wrap (p + .5 - .35 * sh), d)) * .8f;
            case 3: { const double pw = .5 - .42 * sh; return (saw (p, d) - saw (wrap (p + 1 - pw), d) + (float) (1 - 2 * pw) * -1.f) * .8f; }
            default: { const float x = sh * 7.f * (.15f + .85f * e); return std::sin (TAU * (float) p + x * std::sin (2 * TAU * (float) p)); }
        }
    }

    void block (float* L, float* R, float* kOut, int n, int off)
    {
        const double inc = P[p_bpm] / 60.0 * 4 / sr; const double sw = P[p_swing] * .5; int nx = 0; struct { int at; long k; double t; } q[40];
        if (playing)
        {
            // Zeitfenster [p0, p1): lückenlos aneinandergereiht, damit kein Step fehlt oder doppelt kommt
            const double p0 = pos, p1 = pos + n * inc + std::clamp (drift, -n * inc * .5, n * inc * .5); drift = 0;
            for (long k = (long) std::floor (p0) - 1; k <= (long) std::floor (p1) + 1 && nx < 40; ++k) { const double t = k + ((k & 1) ? sw : 0.0); if (t >= p0 && t < p1) { q[nx].at = std::clamp ((int) ((t - p0) / inc), 0, n - 1); q[nx].k = k; q[nx++].t = t; } }
            pos = p1; first = false;
        }
        const double startPos = pos - n * inc; int qi = 0;
        const float s2 = (float) (sr * 2); auto co = [] (float t, float fs) { return 1 - std::exp (-1.f / std::max (1.f, t * fs)); };
        const float aA = 1 / std::max (1.f, P[p_att] * s2), aD = co (P[p_dec] * .4f, s2), aR = co (P[p_rel] * .35f, s2), aE = std::exp (-1.f / (P[p_edec] * .45f * s2)), aG = co (P[p_glide] * .35f, s2);
        const int w = (int) P[p_wave]; const float sh = P[p_shape], det = P[p_det], sub = P[p_sub], res = P[p_res], k1 = 1.9f - 1.75f * std::pow (res, .6f), k2 = 1.5f - .7f * res;
        static const float rate[7] = { 1.f/16, 1.f/8, 1.f/4, 1.f/2, .75f, 1.f, 3.f/8 }; const float lr = rate[(int) P[p_wrate]]; const double r1 = std::exp2 (-det * .025), r2 = std::exp2 (det * .025);
        const int dt = std::clamp ((int) (sr * 60 / P[p_bpm] * .75), 64, 131000), dt2 = std::max (32, dt - (int) (sr * .011)); const float hpc = 1 - std::exp (-TAU * 220 / (float) sr), lpc = 1 - std::exp (-TAU * 2600 / (float) sr);
        const float kDec = std::exp (-1.f / (.11f * (float) sr)), duDec = std::exp (-1.f / (float) (.28 * 60 / P[p_bpm] * sr));
        for (int i = 0; i < n; ++i)
        {
            while (qi < nx && q[qi].at <= i)
            {
                if (seqOff <= q[qi].t && held < 0) { if (gate && ! (tie && seqOff + .05 > q[qi].t)) stop (off + i); seqOff = 1e18; }
                step (q[qi].k, q[qi].t, off + i); ++qi;
            }
            if (playing && held < 0 && gate && startPos + i * inc >= seqOff) { stop (off + i); seqOff = 1e18; }
            sCut += (P[p_cut] - sCut) * .002f; sVol += (P[p_vol] - sVol) * .002f; sDr += (P[p_drive] - sDr) * .002f;
            if (playing) lfo = (startPos + i * inc) * lr / 2; else lfo += inc * lr / 2;
            const float lv = .5f - .5f * std::cos (TAU * (float) wrap (lfo)), oct = P[p_env] * 5.5f * fe * (.4f + .6f * vel) + (cur - 40) / 36 + P[p_wob] * 4.5f * lv;
            const float fc = std::clamp (sCut * std::exp2 (oct), 30.f, std::min (18000.f, (float) sr * .45f)), g = std::tan (3.14159265f * fc / s2);
            float out = 0; const float pre = 1 + 5 * sDr * sDr, dg = 1 + 14 * sDr * sDr;
            for (int o = 0; o < 2; ++o)
            {
                cur += (target - cur) * aG; const double f = 440 * std::exp2 ((cur - 69) / 12), d = f / s2;
                if (stage == 1) { amp += aA; if (amp >= 1) { amp = 1; stage = 2; } } else if (stage == 2) amp += (P[p_sus] - amp) * aD; else amp -= amp * aR;
                fe *= aE; float x;
                if (w == 4) { ph[0] = wrap (ph[0] + d * r1); ph[1] = wrap (ph[1] + d * r2); ph[2] = wrap (ph[2] + d * 2 * (1 + det * .006)); x = .55f * (saw (ph[0], d) + saw (ph[1], d)) + .45f * sh * saw (ph[2], d * 2); }
                else { ph[0] = wrap (ph[0] + d * r1); x = osc (w, ph[0], d, sh, fe); if (det > .001f) { ph[1] = wrap (ph[1] + d * r2); x = .62f * (x + osc (w, ph[1], d, sh, fe)); } }
                sp = wrap (sp + d); x = std::tanh (x * .8f * pre) / (.6f + .4f * pre);
                x = f2.lp (std::tanh (f1.lp (x, g, k1) * (1 + res * .4f)), g, k2); x = x * 1.25f + sub * .8f * std::sin (TAU * (float) sp);
                x *= amp * (.45f + .55f * vel); x = std::tanh (x * dg + .12f * sDr) / std::pow (dg, .6f);
                out += o ? .5f * x : .25f * x; if (! o) { d2 = x; } else { out += .25f * d1; d1 = x; }        // einfache Dezimierung 2:1
            }
            const float y0 = out - dcx + (1 - 12.f / (float) sr) * dcy; dcx = out; dcy = y0; float m = y0;
            if (! playing) duckEnv *= duDec; const float du = 1 - P[p_duck] * std::min (1.f, duckEnv * 1.4f); duckEnv *= duDec; m *= du;
            // Breite nur oberhalb von 220 Hz und nur im Seitensignal: in Mono bleibt der Bass unverändert
            hpS += (m - hpS) * hpc; cho[wp] = m - hpS; chPh += .37f / (float) sr; if (chPh >= 1) chPh -= 1; const float dly = (float) sr * (.009f + .003f * std::sin (TAU * chPh)), fr = dly - std::floor (dly); const int di = (int) dly;
            const float side = P[p_width] * .9f * (cho[(wp - di) & 4095] * (1 - fr) + cho[(wp - di - 1) & 4095] * fr); wp = (wp + 1) & 4095;
            float e[2] = { dl[0][(dp - dt) & 131071], dl[1][(dp - dt2) & 131071] }; for (int c = 0; c < 2; ++c) { eLp[c] += (e[c] - eLp[c]) * lpc; eHp[c] += (eLp[c] - eHp[c]) * hpc; dl[c][dp] = m + .5f * (eLp[c] - eHp[c]); e[c] = (eLp[c] - eHp[c]) * P[p_echo] * .8f; } dp = (dp + 1) & 131071;
            const float gv = sVol * sVol * 1.6f * (P[p_synth] > .5f ? 1.f : 0.f); float a = (m + side + e[0]) * gv, b = (m - side + e[1]) * gv;
            kPh += (46 + 170 * std::exp (-kT * 38)) / sr; kT += 1 / (float) sr; kEnv *= kDec; const float kk = kEnv > 1e-4f ? std::tanh (1.6f * kEnv * std::sin (TAU * (float) wrap (kPh))) * P[p_kick] * .8f : 0; if (kOut) { kOut[i] = kk; } else { a += kk; b += kk; }
            L[i] = soft (a); R[i] = soft (b);
        }
    }
    static float soft (float x) { const float a = std::abs (x); return a < .8f ? x : std::copysign (.8f + .2f * std::tanh ((a - .8f) * 5), x); }
};

// MIDI-Datei (Format 0, 480 Ticks pro Viertel) aus dem aktuellen Take, mit Swing, Akzent und überlappenden Slides. Liefert die Länge in Bytes.
inline int midiFile (const float* P, const float* pat, uint8_t* o)
{
    struct Ev { int t; uint8_t s, n, v; }; Ev e[STEPS * 2 + 2]; int ne = 0; const int len = 16 << (int) P[p_bars], end = len * 120;
    for (int i = 0; i < len; ++i)
    {
        const float* c = pat + i * FIELDS; if (c[ON] < .5f) continue;
        const int t = (int) std::lround ((i + ((i & 1) ? P[p_swing] * .5f : 0)) * 120), n = std::clamp (baseNote ((int) P[p_key]) + 12 * (int) P[p_oct] + degToSemi ((int) P[p_scale], (int) c[DEG]), 0, 127);
        int nx = i + 1; while (nx < len && pat[nx * FIELDS] < .5f) ++nx; const int lim = nx < len ? (int) std::lround ((nx + ((nx & 1) ? P[p_swing] * .5f : 0)) * 120) : end;
        int off = std::min (t + std::max (10, (int) std::lround (c[LEN] * 120)), lim); if (c[SLD] > .5f && off >= lim - 12 && nx < len && pat[nx * FIELDS + DEG] != c[DEG]) off = lim + 10;
        e[ne++] = { t, 0x90, (uint8_t) n, (uint8_t) std::clamp ((int) std::lround (127 * std::clamp (.8f + (c[VEL] - .8f) * 2 * P[p_accent], .08f, 1.f)), 1, 127) }; e[ne++] = { std::min (off, end), 0x80, (uint8_t) n, 0 };
    }
    std::sort (e, e + ne, [] (const Ev& a, const Ev& b) { return a.t != b.t ? a.t < b.t : a.s < b.s; });
    int k = 0; auto w = [&] (std::initializer_list<int> l) { for (int x : l) o[k++] = (uint8_t) x; }; const int us = (int) (60000000 / P[p_bpm]);
    w ({ 'M','T','h','d',0,0,0,6,0,0,0,1,480 >> 8,480 & 255,'M','T','r','k',0,0,0,0, 0,0xff,0x51,3,us >> 16,(us >> 8) & 255,us & 255, 0,0xff,0x58,4,4,2,24,8 }); int last = 0;
    auto delta = [&] (int t) { const int d = t - last; last = t; if (d >= 16384) o[k++] = (uint8_t) (128 | d >> 14); if (d >= 128) o[k++] = (uint8_t) (128 | ((d >> 7) & 127)); o[k++] = (uint8_t) (d & 127); };
    for (int i = 0; i < ne; ++i) { delta (e[i].t); w ({ e[i].s, e[i].n, e[i].v }); } delta (end); w ({ 0xff, 0x2f, 0 });
    const int tl = k - 22; o[18] = (uint8_t) (tl >> 24); o[19] = (uint8_t) (tl >> 16); o[20] = (uint8_t) (tl >> 8); o[21] = (uint8_t) tl; return k;
}

// Export: spielt das Pattern zweimal und behält den zweiten Durchlauf, dadurch ist die Schleife samt Echo nahtlos
struct Render
{
    Engine e; float b[2][512]; long len = 0, at = 0;
    void begin (double sr) { e.P[p_host] = 0; e.P[p_kick] = 0; e.P[p_synth] = 1; e.prepare (sr); len = std::lround (e.length() / 4.0 * 60 / e.P[p_bpm] * sr); at = -len; e.setPlay (true); }
    int next() { if (at >= len) return 0; const int n = (int) std::min (512L, at < 0 ? -at : len - at); e.process (b[0], b[1], n); at += n; return at <= 0 ? -1 : n; }   // -1 = Vorlauf
};
}
