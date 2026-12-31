// Test des Klangkerns
#include "Engine.h"
#include <cstdio>
#include <memory>
using namespace sb; static int bad = 0; static void ok (bool c, const char* t, double v = 0) { std::printf ("%s %s (%.4g)\n", c ? "ok    " : "FEHLER", t, v); if (! c) ++bad; }
static float L[48000 * 4], R[48000 * 4]; static double rms (Engine& e, double sec, const float* in = nullptr) { const int n = (int) (sec * 48000); for (int i = 0; i < n; i += 480) e.process (in ? in + i : nullptr, nullptr, L + i, R + i, 480); double s = 0; for (int i = 0; i < n; ++i) s += (double) L[i] * L[i] + (double) R[i] * R[i]; return std::sqrt (s / n / 2); }
static double freq (int from, int n) { int c = 0; double first = 0, last = 0; for (int i = from + 1; i < from + n; ++i) if (L[i - 1] < 0 && L[i] >= 0) { const double t = i - L[i] / (double) (L[i] - L[i - 1]); if (! c) first = t; last = t; ++c; } return c > 1 ? (c - 1) * 48000. / (last - first) : 0; }
int main()
{
    auto p = std::make_unique<Engine>(); auto& e = *p; e.set (cut, 1); e.set (color, 0); ok (rms (e, .5) < 1e-5, "Still ohne Noten");
    e.note (69, 1); rms (e, 1); const double f = freq (24000, 24000); ok (std::fabs (f - 440) < 2, "Stimmung A4", f); e.note (69, 0); rms (e, 3); ok (rms (e, 1) < 1e-4, "Note klingt aus");
    // Akkord, fuenfte Note klaut eine Stimme
    for (int n : { 48, 52, 55, 60, 64 }) e.note (n, .8f); rms (e, .2); int on = 0; for (auto& v : e.v) on += v.stage > 0; ok (on == 4, "Vierstimmig", on); e.off(); rms (e, 3);
    // Filterformen
    { static float in[48000 * 4]; for (int i = 0; i < 48000 * 4; ++i) in[i] = .2f * std::sin (6.2831853f * 2000 * (float) i / 48000); e.set (input, 1); e.set (type, 7); e.set (cut, 1); const double a = rms (e, 1, in); e.set (cut, .2f); rms (e, .3, in); const double b = rms (e, 1, in); ok (a > b * 20, "Tiefpass sperrt 2 kHz", a / b); e.set (type, 0); rms (e, .3, in); const double c = rms (e, 1, in); ok (c > b * 20, "Hochpass laesst 2 kHz durch", c / b);
      e.set (mix, 1); rms (e, .5, in); ok (rms (e, 1, in) < 1e-4, "Nur Schritte: ohne Schritte still"); for (int s = 0; s < 16; s += 4) e.pat.put ((3 + 8) * TrackLen + 3 + s, 127); e.start (true); ok (rms (e, 2, in) > .01, "Schritt oeffnet sein Band"); e.start (false); e.set (input, 0); e.set (mix, 0); }
    // Noten-Spur: Transposition und Bindung
    e.pat.clear(); e.set (type, 7); e.set (cut, 1); e.set (voice, 1); e.pat.put (3, 127); e.pat.put (NoteAt, 64 + 9); e.pat.put (1, 1); e.pat.put (TieAt, 1); e.set (sus, 1); e.start (true); rms (e, 1); ok (std::fabs (freq (24000, 24000) - 440) < 2, "Noten-Spur spielt A4", freq (24000, 24000)); e.note (72, 1); rms (e, 1); ok (std::fabs (freq (24000, 24000) - 880) < 4, "Taste transponiert", freq (24000, 24000)); e.note (72, 0); e.start (false); rms (e, 3); ok (rms (e, 1) < 1e-4, "Stopp beendet die Note");
    // Arpeggiator
    e.set (voice, 0); e.set (arp, 1); e.set (arate, 1); e.set (bpm, 120); e.note (60, 1); e.note (64, 1); e.note (67, 1); int seen[128] = {}, ch = 0, last = -1; for (int i = 0; i < 200; ++i) { rms (e, .01); for (auto& v : e.v) if (v.gate && v.note != last) { last = v.note; ++seen[last]; ++ch; } } ok (seen[60] && seen[64] && seen[67] && ch >= 7 && ch <= 9, "Arpeggio: Achtel bei 120", ch); e.off(); e.set (arp, 0); rms (e, 3); ok (rms (e, 1) < 1e-4, "Arpeggio endet");
    // Taktgenauigkeit mit Host
    { int hits = 0, prev = -1; e.pat.clear(); for (int s = 0; s < 16; ++s) e.pat.put (3 * TrackLen + 3 + s, 127); for (int b = 0; b < 400; ++b) { e.host (b * .02); e.start (true); rms (e, .01); if (e.step[3] != prev) { ++hits; prev = e.step[3]; } } ok (hits == 32, "Host: 32 Sechzehntel in 8 Schlaegen", hits); e.host (-1); e.start (false); }
    // Dauerlauf mit zufaelligen Werten
    { uint32_t s = 7; const auto r = [&] { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s & 0xffff) / 65535.f; }; bool good = true; float pk = 0; for (int k = 0; k < 1500; ++k) { for (int i = 0; i < 12; ++i) { const int q = (int) (r() * (NumPar - .01f)); e.set (q, table[q].lo + r() * (table[q].hi - table[q].lo)); } for (int i = 0; i < 40; ++i) e.pat.put ((int) (r() * PatLen), (int) (r() * 255)); e.start (r() > .3f); e.note ((int) (r() * 127), r() > .4f ? r() : 0); rms (e, .02); for (int i = 0; i < 960; ++i) { good &= std::isfinite (L[i]) && std::isfinite (R[i]); pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i]))); } } ok (good && pk <= 1, "Zufallswerte: sauber und unter 0 dB", pk); }
    for (float sr : { 22050.f, 44100.f, 96000.f, 192000.f }) { Engine q; q.prepare (sr); q.set (cut, 1); q.set (color, 0); q.note (69, 1); const int n = (int) sr; std::vector<float> a ((size_t) n), b ((size_t) n); q.process (nullptr, nullptr, a.data(), b.data(), n); int c = 0; for (int i = n / 2 + 1; i < n; ++i) c += a[(size_t) i - 1] < 0 && a[(size_t) i] >= 0; ok (std::abs (c - 220) <= 2, "Tonhoehe bei anderer Samplerate", sr); }
    std::printf (bad ? "%d Fehler\n" : "Alles in Ordnung\n", bad); return bad != 0;
}
