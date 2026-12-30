// Standard MIDI file from the pulses of a patch: one track per part, drums on channel 10
#pragma once
#include "Engine.h"

namespace hw {
inline std::vector<unsigned char> midiFile(const std::vector<Ev>& ev, double from, double to, double bpm) {
    static const char* const name[] = { "Drums", "Bass", "Chords", "Lead" }; const int tpq = 480; std::vector<unsigned char> f;
    auto str = [](std::vector<unsigned char>& t, const char* s) { while (*s) t.push_back((unsigned char)*s++); }; auto be = [](std::vector<unsigned char>& t, unsigned v, int n) { while (n--) t.push_back((unsigned char)(v >> (n * 8))); };
    auto var = [](std::vector<unsigned char>& t, long v) { unsigned char b[5]; int n = 0; do { b[n++] = (unsigned char)(v & 127); v >>= 7; } while (v && n < 5); while (n--) t.push_back((unsigned char)(b[n] | (n ? 128 : 0))); };
    const long end = std::lround((to - from) * tpq); int count = 1; std::vector<unsigned char> body; auto chunk = [&](const std::vector<unsigned char>& t) { str(body, "MTrk"); be(body, (unsigned)t.size(), 4); body.insert(body.end(), t.begin(), t.end()); };
    { std::vector<unsigned char> t; const unsigned us = (unsigned)std::lround(60e6 / bpm); be(t, 0x00FF5103, 4); be(t, us, 3); be(t, 0x00FF5804, 4); be(t, 0x04021808, 4); var(t, end); be(t, 0xFF2F00, 3); chunk(t); }
    for (int tr = 0; tr < 4; ++tr) {
        struct N { long t; int on, n, v; }; std::vector<N> l; std::vector<std::pair<long, long>> last[128]; const int chn = tr == 0 ? 9 : tr - 1;
        for (auto& e : ev) { if ((tr == 0) != (e.role < BASS) || (tr && e.role != BASS + tr - 1)) continue; const long a = std::lround((e.beat - from) * tpq), z = std::max(a + 20, std::min(end, a + std::lround((double)e.len * tpq))); if (a < -4 || a >= end - 4) continue; for (int i = 0; i < e.n; ++i) last[e.note[i]].push_back({ std::max(0L, a), z }), l.push_back({ std::max(0L, a), 1, e.note[i], e.vel }); }
        for (int n = 0; n < 128; ++n) { auto& q = last[n]; std::sort(q.begin(), q.end()); for (size_t i = 0; i < q.size(); ++i) l.push_back({ i + 1 < q.size() ? std::min(q[i].second, q[i + 1].first) : q[i].second, 0, n, 0 }); }
        if (l.empty()) continue; std::stable_sort(l.begin(), l.end(), [](const N& a, const N& b) { return a.t != b.t ? a.t < b.t : a.on < b.on; });
        std::vector<unsigned char> t; be(t, 0x00FF03, 3); const std::string s = name[tr]; t.push_back((unsigned char)s.size()); str(t, s.c_str()); long at = 0; for (auto& x : l) { var(t, x.t - at); at = x.t; t.push_back((unsigned char)((x.on ? 0x90 : 0x80) | chn)); t.push_back((unsigned char)x.n); t.push_back((unsigned char)(x.on ? std::max(1, x.v) : 0)); }
        var(t, std::max(0L, end - at)); be(t, 0xFF2F00, 3); chunk(t); ++count;
    }
    str(f, "MThd"); be(f, 6, 4); be(f, 1, 2); be(f, (unsigned)count, 2); be(f, (unsigned)tpq, 2); f.insert(f.end(), body.begin(), body.end()); return f;
}
} // namespace hw
