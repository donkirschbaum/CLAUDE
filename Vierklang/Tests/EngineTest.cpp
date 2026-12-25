// VIERKLANG – Engine-Test (ohne JUCE). "--levels" gibt den Pegelausgleich der Werksbank aus.
#include "Bounce.h"
#include "Random.h"
#include <cstdio>
#include <memory>
#include <set>
#include <chrono>
using namespace vk;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FEHLER: " __VA_ARGS__); std::printf("\n"); } } while (0)
static std::vector<float> L, R;
static void load(Engine& e, const Patch& p) { for (int i = 0; i < NUM_PARAMS; ++i) e.p[i] = p.p[i]; e.seq = p.seq; }
static void run(Engine& e, float sec, Transport t = {}) {
    const int n = (int)(sec * 48000), b = 256; const size_t o = L.size(); L.resize(o + (size_t)n); R.resize(o + (size_t)n);
    for (int i = 0; i < n; i += b) { const int m = std::min(b, n - i); e.process(&L[o + (size_t)i], &R[o + (size_t)i], m, t); t.ppq += m / 48000.0 * t.bpm / 60; }
}
static float rms(size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += 0.5 * (L[i] * L[i] + R[i] * R[i]); return (float)std::sqrt(s / (double)(b - a)); }
static float pitchOf(size_t a, size_t b) { int c = 0; size_t f = 0, l = 0; for (size_t i = a + 1; i < b; ++i) if (L[i - 1] < 0 && L[i] >= 0) { if (!c) f = i; l = i; ++c; } return c > 1 ? 48000.f * (float)(c - 1) / (float)(l - f) : 0; }
static void dft(float f, size_t a, size_t n, double& m) { double s = 0, c = 0; for (size_t i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos(6.283185307 * (double)i / (double)n), x = L[a + i] * w; s += x * std::sin(6.283185307 * f * (double)i / 48000); c += x * std::cos(6.283185307 * f * (double)i / 48000); } m = 2 * std::sqrt(s * s + c * c) / (double)n * 2; }
// lautestes 100-ms-Fenster, bei kurzen Klängen zählt die Spitze (-12 dB)
static float maxWindow() { float m = 0; for (float x : L) m = std::max(m, std::fabs(x) * 0.25f); for (float x : R) m = std::max(m, std::fabs(x) * 0.25f); for (size_t i = 0; i + 4800 <= L.size(); i += 2400) m = std::max(m, rms(i, i + 4800)); return m; }
static Patch plain() { Patch p; p.p[pDrift] = 0; p.p[pCut] = 1; p.p[pRes] = 0; p.p[pAVel] = 0; p.p[pCVel] = 0; p.p[pAS] = 1; return p; }

int main(int argc, char** argv) {
    const bool levels = argc > 1;
    auto E = std::make_unique<Engine>(); Engine& e = *E;
    { // Tonhöhe je Welle und Oktave
        for (int w = 0; w < 3; ++w) { Patch p = plain(); p.p[pV1Wave] = (float)w; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(69, 1); run(e, 1); const float f = pitchOf(9600, 48000); CHECK(std::fabs(f - 440) < 1, "Pitch Welle %d: %.2f", w, f); }
        Patch p = plain(); p.p[pV1Pitch] = 1200; p.p[pV1Oct] = 0; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(69, 1); run(e, 1); CHECK(std::fabs(pitchOf(9600, 48000) - 440) < 1, "Pitch/Oktave");
        for (int m = 0; m < 24; ++m) { p = plain(); p.p[pMix1] = 0; p.p[pMix3] = 1; p.p[pMShape] = 0; p.p[pMType] = m < 16 ? 1.f : 2.f; p.p[pMVpm] = (float)(m % 16); p.p[pMWave] = (float)(m % 8); if (m == 17 || m == 19) p.p[pMShape] = .5f;
            load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(57, 1); run(e, 1); double a = 0, c = 0, d = 0; dft(220, 12000, 24000, a); dft(110, 12000, 24000, c); dft(440, 12000, 24000, d);
            CHECK(a + c + d > 0.01, "Multi %d stumm auf Grundton: %.4f", m, a + c + d); }
    }
    { // Aliasing der Säge bei hoher Note
        Patch p = plain(); load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(93, 1); run(e, 1.2f); double f0 = 0, worst = 0; dft(1760, 9600, 48000, f0);
        for (float f = 300; f < 12000; f += 110) { const float r = std::fmod(f, 1760.f); if (r < 60 || r > 1700) continue; double m; dft(f, 9600, 48000, m); worst = std::max(worst, m); }
        const double db = 20 * std::log10(worst / f0); std::printf("Aliasing Säge 1760 Hz: %.1f dB\n", db); CHECK(db < -50, "Aliasing");
    }
    { // Filter: Dämpfung und Selbstschwingung
        Patch p = plain(); p.p[pMix1] = 0; p.p[pMix3] = .02f; p.p[pMType] = 0; p.p[pMNoise] = 1; p.p[pCut] = .5f; p.p[pRes] = 1; p.p[pKtrk] = 0; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(60, 1); run(e, 2);
        const float f = pitchOf(48000, 96000), want = 16 * std::exp2(5.1f); std::printf("Selbstschwingung %.1f Hz (soll %.1f), Pegel %.3f\n", f, want, rms(48000, 96000)); CHECK(std::fabs(f / want - 1) < .06 && rms(48000, 96000) > .02, "Selbstschwingung");
        p = plain(); p.p[pCut] = .45f; p.p[pKtrk] = 0; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(69, 1); run(e, 1); double a, b; dft(1760, 9600, 24000, a); dft(3520, 9600, 24000, b);
        const double sl = 20 * std::log10(b / a) + 6.02; std::printf("Flankensteilheit %.1f dB/Okt\n", sl); CHECK(sl < -10 && sl > -14, "Steilheit");
    }
    { // Stimmen, Unison, Akkord, Voice-Stealing
        Patch p = plain(); load(e, p); e.prepare(48000); for (int i = 0; i < 6; ++i) { e.noteOn(48 + 3 * i, .8f); run(e, .02f); } CHECK(e.activeVoices() == 4, "Poly 4: %d", e.activeVoices());
        p.p[pVoices] = 1; load(e, p); e.prepare(48000); for (int i = 0; i < 9; ++i) { e.noteOn(48 + 3 * i, .8f); run(e, .02f); } CHECK(e.activeVoices() == 8, "Poly 8: %d", e.activeVoices());
        p = plain(); p.p[pVMode] = 1; load(e, p); e.prepare(48000); run(e, .01f); e.noteOn(60, 1); run(e, .05f); CHECK(e.activeVoices() == 4, "Unison");
        p.p[pVMode] = 2; p.p[pVDepth] = .55f; load(e, p); e.prepare(48000); run(e, .01f); e.noteOn(60, 1); run(e, .05f); CHECK(e.activeVoices() == 4, "Akkord %d", e.activeVoices()); e.noteOff(60); run(e, 4); CHECK(e.activeVoices() == 0, "Akkord Release %d", e.activeVoices());
        p = plain(); load(e, p); e.prepare(48000); e.noteOn(60, 1); e.setSustain(true); e.noteOff(60); run(e, 1); CHECK(e.activeVoices() == 1, "Sustain"); e.setSustain(false); run(e, 4); CHECK(e.activeVoices() == 0, "Sustain los");
    }
    { // Sequencer: Step 1 auf Taktanfang, 16 Anschläge pro Takt
        Patch p = plain(); p.p[pAS] = 0; p.p[pAD] = .36f; p.p[pAA] = 0; p.p[pSRun] = 1; p.p[pSMode] = 0; for (int s = 0; s < 16; ++s) p.seq.add(s, 60, 127, 40);
        load(e, p); e.prepare(48000); L.clear(); R.clear(); Transport t; t.playing = true; t.bpm = 120; run(e, 2, t); int hits = 0; float env = 0; bool hi = false; std::vector<size_t> at;
        for (size_t i = 0; i < L.size(); ++i) { env = std::max(std::fabs(L[i]), env * .9985f); if (!hi && env > .1f) { hi = true; ++hits; at.push_back(i); } if (hi && env < .03f) hi = false; }
        CHECK(hits == 16, "Sequencer: %d Anschläge", hits); if (at.size() > 4) { std::printf("Step 1 bei %.2f ms, Step 5 bei %.2f ms\n", at[0] / 48.0, at[4] / 48.0); CHECK(at[0] < 240 && std::fabs((double)at[4] - 24000) < 300, "Timing"); }
        L.clear(); R.clear(); run(e, .5f); run(e, 1); CHECK(rms(L.size() - 4800, L.size()) < 1e-3, "Seq stoppt nicht");
        p.p[pSRun] = 0; p.p[pVMode] = 3; p.p[pVDepth] = .2f; load(e, p); e.prepare(48000); run(e, .01f); e.noteOn(60, 1); e.noteOn(64, 1); std::set<int> ac; for (int i = 0; i < 50; ++i) { run(e, .02f); ac.insert(e.activeVoices()); } CHECK(*ac.rbegin() >= 1, "Arp stumm"); e.noteOff(60); e.noteOff(64); run(e, 3); CHECK(e.activeVoices() == 0, "Arp hängt");
    }
    { // Import: selbst erzeugte Datei im Geräteformat
        std::vector<uint8_t> b(1024, 0); std::memcpy(&b[0], "PROG", 4); std::memcpy(&b[4], "Testklang", 9); std::memcpy(&b[156], "PRED", 4); std::memcpy(&b[160], "SQ", 2);
        auto w = [&](int i, int v) { b[(size_t)i] = v & 255; b[(size_t)i + 1] = (uint8_t)(v >> 8); };
        b[16] = 3; b[21] = 3; w(19, 512); b[22] = 1; b[23] = 2; w(24, 1023); w(60, 700); w(78, 1013); w(85, 1); b[89] = 3; b[88] = 1; b[92] = 2; w(164, 1250); b[166] = 8; b[162] = b[163] = 255; b[170] = 5; b[150] = 13; b[124] = 50; b[174] = 3; b[175] = 42; b[172] = 1; b[182] = 1; b[214] = 255; b[219] = 3;
        b[190] = 64; b[198] = 100; b[206] = 128 + 72; Patch p; CHECK(importXd(b.data(), b.size(), p), "Import");
        CHECK(p.name == "Testklang" && p.p[pVMode] == 1 && p.p[pV1Pitch] == 1200 && p.p[pOct] == 1 && std::fabs(p.p[pEInt] - 1) < 1e-4 && p.p[pLInt] == -1 && p.p[pMFType] == 2 && p.p[pMFSub] == 2 && p.p[pBpm] == 125 && p.p[pSLen] == 8, "Importwerte");
        CHECK(p.seq.vel[0][0] == 100 && p.seq.note[0][0] == 64 && p.seq.on[0] == 1 && p.seq.on[1] == 0 && p.seq.on[2] == 1 && p.seq.lane[0] == pCut && std::fabs(p.seq.lval[0][0] - 1) < 1e-3, "Importsequenz"); CHECK(!importXd(b.data() + 1, 900, p), "Import Müll");
    }
    { // alle FX-Kombinationen und Extremwerte bleiben endlich
        Rng r; for (int k = 0; k < 400; ++k) { Patch p; for (int i = 0; i < NUM_PARAMS; ++i) { const Def& d = defs()[i]; const float u = (k & 1) ? (float)(r.u() & 1) : r.uni(); p.p[i] = d.lo + u * (d.hi - d.lo); if (d.kind == Choice || d.kind == IntK) p.p[i] = std::round(p.p[i]); }
            for (int s = 0; s < 16; ++s) p.seq.add(s, 24 + (int)(r.u() % 80u), 100, (int)(r.u() % 101u)); load(e, p); if (k % 20 == 0) e.prepare(k % 40 ? 44100 : 96000); L.clear(); R.clear(); e.noteOn(36 + k % 60, 1); run(e, .12f); e.noteOff(36 + k % 60); run(e, .06f);
            bool ok = true; for (size_t i = 0; i < L.size(); ++i) ok &= std::isfinite(L[i]) && std::isfinite(R[i]) && std::fabs(L[i]) <= 1.51f; CHECK(ok, "nicht endlich bei %d", k); if (!ok) e.prepare(48000); e.allOff(); }
    }
    { // Pause hält die Position, Von vorn setzt sie zurück; Notenlänge und Step-Länge wirken
        Patch p = plain(); p.p[pSRun] = 1; p.p[pBpm] = 120; for (int s = 0; s < 16; ++s) p.seq.add(s, 60, 127, 40); load(e, p); e.prepare(48000); run(e, 1.3f); const int at = e.uiStep; CHECK(at == 10, "Step %d statt 10", at);
        e.p[pSRun] = 0; run(e, 1); CHECK(e.uiStep == at && e.activeVoices() == 0, "Pause: Step %d, %d Stimmen", (int)e.uiStep, e.activeVoices()); e.p[pSRun] = 1; run(e, .02f); CHECK(e.uiStep == at, "Weiter bei %d", (int)e.uiStep);
        e.restart = true; run(e, .02f); CHECK(e.uiStep == 0, "Von vorn: %d", (int)e.uiStep); e.p[pSRes] = 7; e.restart = true; run(e, 1.2f); CHECK(e.uiStep == 2, "1/4: %d", (int)e.uiStep);
        float old[NUM_PARAMS] {}; old[pSMode] = 2; old[pSRes] = 1; migrate10(old); CHECK(old[pSRun] == 1 && old[pSMode] == 1 && old[pSRes] == 5, "Migration");
    }
    { // alle Muster der Bank, jedes klingt
        std::set<std::string> seqs, pn; for (int i = 0; i < NBANK; ++i) { const Pattern q = pattern(i); std::string k = std::to_string(q.slen) + "/" + std::to_string(q.sres); int c = 0; for (int s = 0; s < 16; ++s) for (int j = 0; j < POLY; ++j) if (q.seq.vel[s][j]) { ++c; k += ";" + std::to_string(s) + ":" + std::to_string(q.seq.note[s][j]); CHECK(q.seq.note[s][j] >= 24 && q.seq.note[s][j] <= 100, "Note außerhalb in %s", q.name.c_str()); }
            CHECK(c > 0, "Muster leer: %s", q.name.c_str()); CHECK(seqs.insert(k).second, "Muster doppelt: %s", q.name.c_str()); CHECK(pn.insert(q.name).second, "Mustername doppelt: %s", q.name.c_str());
            Patch p = factory(i); CHECK(p.p[pSRun] == 0, "startet von selbst"); p.p[pSRun] = 1; load(e, p); e.prepare(48000); L.clear(); R.clear(); run(e, 2.5f); const float m = 20 * std::log10(maxWindow() + 1e-9f); CHECK(m > -40 && m < -2, "Sequenz %s: %.1f dB", p.name.c_str(), m); }
        int o[5]; Seq q; const int n = chordNotes(4, 60, 1, o); for (int i = 0; i < n; ++i) q.add(0, o[i], 100); CHECK(n == 4 && chordName(q, 0) == "Cmaj7/E", "Akkordname %s", chordName(q, 0).c_str());
    }
    { // Akkordfolgen: vier Stimmen, kleine Schritte in den Oberstimmen; lange Noten; Play bei stehender DAW
        std::set<std::string> nm; for (int i = 0; i < NBANK; ++i) nm.insert(pattern(i).name);
        for (int i = NBANK; i < NPAT; ++i) { const Pattern q = pattern(i); CHECK(q.name.rfind("FEHLER", 0) != 0, "%s", q.name.c_str()); CHECK(nm.insert(q.name).second, "Name doppelt %s", q.name.c_str()); int c = 0; for (int s = 0; s < 16; ++s) for (int k = 0; k < POLY; ++k) if (q.seq.vel[s][k]) { ++c; CHECK(q.seq.note[s][k] >= 41 && q.seq.note[s][k] <= 78, "Lage %s", q.name.c_str()); } CHECK(c >= 16, "%s zu leer", q.name.c_str()); }
        { const Pattern q = pattern(NBANK); std::printf("%s:", q.name.c_str()); for (int s = 0; s < 16; s += 4) { std::printf(" %s [", chordName(q.seq, s).c_str()); for (int k = 0; k < POLY; ++k) if (q.seq.vel[s][k]) std::printf("%d ", (int)q.seq.note[s][k]); std::printf("]"); } std::printf("\n"); }
        Seq z; setNote(z, 2, 60, 100, 5.5f); CHECK(findNote(z, 7, 60) >= 0 && findNote(z, 8, 60) < 0 && chainStart(z, 6, 60) == 2 && z.gate[7][0] == 48, "lange Note"); setNote(z, 2, 60, 100, 2); CHECK(findNote(z, 3, 60) >= 0 && findNote(z, 4, 60) < 0, "kürzen"); removeNote(z, 2, 60); CHECK(z.empty(2) && z.empty(3), "löschen");
        Patch p = plain(); p.p[pSRun] = 1; setNote(p.seq, 0, 60, 127, 12); load(e, p); e.prepare(48000); L.clear(); R.clear(); run(e, 1.4f); CHECK(rms(L.size() - 4800, L.size()) > .02f && e.uiStep == 11, "lange Note hält nicht"); run(e, .5f); CHECK(rms(L.size() - 2400, L.size()) < .02f, "lange Note endet nicht");
        p.p[pSMode] = 0; load(e, p); e.prepare(48000); Transport h; h.bpm = 120; L.clear(); R.clear(); run(e, .3f, h); CHECK(rms(0, L.size()) < 1e-4f, "Host steht"); e.audition = true; run(e, .3f, h); CHECK(rms(L.size() - 4800, L.size()) > .02f, "Play bei stehender DAW"); h.playing = true; run(e, .2f, h); h.playing = false; run(e, 1.5f, h); CHECK(rms(L.size() - 2400, L.size()) < 1e-3f, "DAW-Stopp hält nicht an");
    }
    { // Export: exakte Länge, Anschlag am Anfang, nahtlos, Ausklang endet
        Patch p = factory(0); p.p[pSRes] = 2; p.p[pSLen] = 16; Bouncer b; b.begin(p, 48000, 125, 2, true); CHECK(b.total() == 184320, "Exportlänge %lld", b.total()); std::vector<float> x((size_t)b.total()), y(x); b.render(x.data(), y.data(), (int)x.size());
        float pk = 0, seam = 0, mx = 0; for (float v : x) pk = std::max(pk, std::fabs(v)); for (size_t i = 1; i < x.size(); ++i) mx = std::max(mx, std::fabs(x[i] - x[i - 1])); seam = std::fabs(x[0] - x.back()); CHECK(pk > .05f && seam <= mx * 1.5f + .01f, "Loop-Naht %.4f (max %.4f)", seam, mx);
        b.begin(p, 44100, 120, 1, false); std::vector<float> u((size_t)b.total()), w(u); b.render(u.data(), w.data(), (int)u.size()); float head = 0, end = 0; for (int i = 0; i < 4410; ++i) { head = std::max(head, std::fabs(u[(size_t)i])); end = std::max(end, std::fabs(u[u.size() - 1 - (size_t)i])); } CHECK(head > .03f && end < 1e-3f, "Export mit Ausklang %.3f %.5f", head, end); }
    { // Filtertypen: Durchlass bei 1/8, 1 und 8 mal Eckfrequenz; Master Tune
        const float fs = 96000, fc = 1000; const char* nm[4] = {"LP","BP","HP","Notch"}; float r[4][3];
        for (int ty = 0; ty < 4; ++ty) for (int q = 0; q < 3; ++q) { Filter f; const float w = fc * (q == 0 ? .125f : q == 1 ? 1.f : 8.f); float pk = 0; for (int i = 0; i < 48000; ++i) { const float y = f.tick(.1f * std::sin(TAU * w * (float)i / fs), std::tan(PI * fc / fs), .2f, 0, ty); if (i > 24000) pk = std::max(pk, std::fabs(y)); } r[ty][q] = 20 * std::log10(pk / .1f + 1e-6f); }
        for (int ty = 0; ty < 4; ++ty) std::printf("Filter %-5s %6.1f %6.1f %6.1f dB\n", nm[ty], r[ty][0], r[ty][1], r[ty][2]);
        CHECK(r[0][0] > -2 && r[0][2] < -30, "LP"); CHECK(r[1][0] < -10 && r[1][1] > -4 && r[1][2] < -10, "BP"); CHECK(r[2][0] < -30 && r[2][2] > -2, "HP"); CHECK(r[3][0] > -2 && r[3][1] < -25 && r[3][2] > -2, "Notch");
        for (int m : {-24, 24}) { Patch p = plain(); p.p[pMTune] = (float)m; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(69, 1); run(e, 1); const float w = 440 * std::exp2((float)m / 12); CHECK(std::fabs(pitchOf(9600, 48000) / w - 1) < .003f, "Master Tune %d: %.1f", m, pitchOf(9600, 48000)); }
    }
    { // Zufall: hörbar, im Pegel, nur das gewählte Modul ändert sich, reproduzierbar
        int quiet = 0, loud = 0; float lo = 99, hi = -99; std::set<std::string> pn; auto en = std::make_unique<Engine>();
        for (int s = 1; s <= 150; ++s) { Patch p; randomize(p, gGlobal, (uint32_t)s); const float d = loudness(p, *en); lo = std::min(lo, d); hi = std::max(hi, d); quiet += d < -24; loud += d > -9; pn.insert(p.name); int c = 0; for (int i = 0; i < 16; ++i) for (int k = 0; k < POLY; ++k) if (p.seq.vel[i][k]) { ++c; CHECK(p.seq.note[i][k] >= 30 && p.seq.note[i][k] <= 90, "Zufallsnote %d", (int)p.seq.note[i][k]); } CHECK(c >= 4, "Zufallssequenz %d zu leer (%d)", s, c); CHECK(p.p[pMTune] == 0 && p.p[pBpm] == 120 && p.p[pSRun] == 0 && p.p[pTrans] == 0, "Global ändert Transport"); }
        std::printf("Zufall: %.1f bis %.1f dB, %d leise, %d laut\n", lo, hi, quiet, loud); CHECK(quiet <= 3 && loud <= 3, "Zufallspegel");
        Patch a = factory(32), b = a, c2 = a; randomize(b, rReverb, 5); randomize(c2, rReverb, 5); int ch = 0, odd = 0; for (int i = 0; i < NUM_PARAMS; ++i) { CHECK(b.p[i] == c2.p[i], "nicht reproduzierbar"); if (a.p[i] != b.p[i]) { ++ch; odd += i < pROn || i > pRMix; } } CHECK(ch >= 3 && odd == 0, "Reverb-Zufall %d/%d", ch, odd);
        b = a; randomize(b, rLane3, 9); CHECK(b.seq.lane[2] >= 0 && b.seq.lane[0] == a.seq.lane[0] && b.seq.note[0][0] == a.seq.note[0][0], "Lane-Zufall"); b = a; randomize(b, rNotes, 3); bool nd = false; for (int i = 0; i < 16; ++i) for (int k = 0; k < POLY; ++k) nd |= b.seq.vel[i][k] != a.seq.vel[i][k]; CHECK(nd && b.p[pCut] == a.p[pCut] && b.pat != a.pat, "Noten-Zufall");
        b = a; const auto t0 = std::chrono::steady_clock::now(); randomize(b, gGlobal, 4); std::printf("Dauer Global %.0f ms\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 1000);
    }
    { // Scale: Klaviatur, Chord-Modus und Sequenz rasten ein; aus = unverändert; jeder Klang hat eine passende Tonart; Gain
        CHECK(snapNote(61, 0, 0) == 60 && snapNote(66, 0, 0) == 65 && snapNote(63, 0, 10) == 63 && snapNote(60, 0, 0) == 60, "Einrasten");
        Patch p = plain(); p.p[pScOn] = 1; p.p[pScRoot] = 9; p.p[pScale] = 1; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(70, 1); run(e, 1); CHECK(std::fabs(pitchOf(9600, 48000) - 440) < 1, "Scale live %.1f", pitchOf(9600, 48000)); e.noteOff(70); run(e, 4); CHECK(e.activeVoices() == 0, "Scale: Note hängt");
        p.p[pScOn] = 0; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(70, 1); run(e, 1); CHECK(std::fabs(pitchOf(9600, 48000) - 466.16f) < 1, "Scale aus");
        int miss = 0, tot = 0; for (int i = 0; i < NPAT; ++i) { const Pattern q = pattern(i); const int m = scaleMask(q.root, q.scale); int bad = 0, c = 0; for (int s = 0; s < 16; ++s) for (int k = 0; k < POLY; ++k) if (q.seq.vel[s][k]) { ++c; bad += !(m >> (q.seq.note[s][k] % 12) & 1); } tot += c; miss += bad; if (i < 96) CHECK(bad == 0, "Tonart %s", q.name.c_str()); } std::printf("Tonart passt zu %.1f %% aller Noten\n", 100.0 * (tot - miss) / tot); CHECK(miss * 25 < tot, "Tonarterkennung");
        for (int s = 1; s < 60; ++s) { Patch z; z.p[pScOn] = 1; z.p[pScRoot] = (float)(s % 12); z.p[pScale] = (float)(s % 13); randomize(z, s & 1 ? gSequencer : rNotes, (uint32_t)s); const int m = scaleMask(s % 12, s % 13); CHECK((int)z.p[pScRoot] == s % 12 && (int)z.p[pScale] == s % 13, "Zufall ändert Tonart"); for (int a = 0; a < 16; ++a) for (int k = 0; k < POLY; ++k) if (z.seq.vel[a][k]) CHECK(m >> (z.seq.note[a][k] % 12) & 1, "Zufall außerhalb der Scale"); }
        p = plain(); p.p[pLevel] = .3f; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(60, 1); run(e, 1); const float r0 = rms(24000, 48000); p.p[pGain] = -12; load(e, p); e.prepare(48000); L.clear(); R.clear(); e.noteOn(60, 1); run(e, 1); const float gd = 20 * std::log10(rms(24000, 48000) / r0); CHECK(std::fabs(gd + 12) < .6f, "Gain %.2f", gd);
        p = factory(6); p.p[pGain] = 12; load(e, p); e.prepare(48000); L.clear(); R.clear(); for (int n : {36,43,48}) e.noteOn(n, 1); run(e, 1); float pk = 0; for (float x : L) pk = std::max(pk, std::fabs(x)); CHECK(pk <= 1, "Gain übersteuert %.2f", pk);
    }
    // Werksbank
    std::set<std::string> names; std::vector<float> lv; double cpu = 0, aud = 0;
    for (int i = 0; i < NBANK; ++i) {
        const Patch p = factory(i); CHECK(p.name.rfind("FEHLER", 0) != 0, "Preset %d: %s", i, p.name.c_str()); CHECK(names.insert(p.name).second, "Name doppelt %s", p.name.c_str());
        load(e, p); e.prepare(48000); L.clear(); R.clear(); run(e, .02f); const bool mono = p.p[pVMode] == 1 || p.p[pVMode] == 2; const int cat = catOf(i), root = cat == 0 ? 48 : 60; const bool sq = i >= 96 && std::string(bankText(i)).find(',') != std::string::npos; if (sq) e.p[pSRun] = 1;
        const auto t0 = std::chrono::steady_clock::now();
        if (!sq) { e.noteOn(root, .8f); if (!mono && cat != 0 && cat != 7) { e.noteOn(root + 4, .8f); e.noteOn(root + 7, .8f); } }
        run(e, 3); if (!sq) { e.noteOff(root); e.noteOff(root + 4); e.noteOff(root + 7); } run(e, 1);
        cpu += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); aud += 4;
        const float m = 20 * std::log10(maxWindow() + 1e-9f); lv.push_back(m); CHECK(m > -45, "Preset %s zu leise: %.1f dB", p.name.c_str(), m); if (!levels) CHECK(m > -25.5f && m < -8, "Pegel %s: %.1f dB", p.name.c_str(), m);
    }
    std::printf("CPU: %.1f %% eines Kerns im Schnitt\n", 100 * cpu / aud);
    if (levels) { FILE* f = std::fopen(argv[1], "w"); std::fprintf(f, "static const float kLevelDb[NBANK] = {"); for (int i = 0; i < NBANK; ++i) std::fprintf(f, "%.1f%s", (double)std::min(12.f, kLevelDb[i] + (-15.f - lv[(size_t)i])), i < NBANK - 1 ? "," : "};\n"); std::fclose(f); }
    std::printf(fails ? "%d Fehler\n" : "Alle Tests bestanden\n", fails); return fails != 0;
}
