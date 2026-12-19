#include "DistrhoUI.hpp"
#include "KolbenCore.hpp"
#include "Presets.hpp"
#include "Font.hpp"
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstring>

START_NAMESPACE_DISTRHO
using namespace kolben;

static const float W = 900, H = 580;
static const float kScopeTop = 60, kScopeH = 200, kTrigX = 800, kTrigY = 160, kTrigR = 68;
struct KnobPos { int param; const char* label; float x, y; };
static const KnobPos kKnobs[] = {
    {kPitch, "Pitch", 90, 325}, {kBend, "Bend", 200, 325}, {kTime, "Time", 310, 325}, {kWave, "Wave", 420, 325},
    {kFmFreq, "FM Freq", 590, 325}, {kFmInt, "FM Int", 700, 325},
    {kDecay, "Decay", 90, 470}, {kAttack, "Attack", 200, 470}, {kNoise, "Noise", 310, 470}, {kPunch, "Punch", 420, 470},
    {kVolume, "Volume", 590, 470}};
static const int kKnobCount = 11;
static const float kR = 34;

class KolbenUI : public UI {
public:
    KolbenUI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT) {
        const double s = getScaleFactor();
        setGeometryConstraints(600, 387, true, false);
        if (s > 1.01) setSize((uint)(W * s), (uint)(H * s));
        fFont = createFontFromMemory("barlow", kFontData, kFontSize, false);
        std::memcpy(fV, kPresets[0].v, sizeof(float) * kSoundParams);
        fV[kVelocity] = 1; fV[kKeyTrack] = 0;
        changed();
    }
protected:
    void parameterChanged(uint32_t i, float v) override {
        if (i >= kParamCount) return;
        fV[i] = i < kSoundParams ? v / 100 : v; changed();
    }
    void programLoaded(uint32_t i) override {
        if (i < (uint32_t)kPresetCount) { std::memcpy(fV, kPresets[i].v, sizeof(float) * kSoundParams); changed(); }
    }

    void onNanoDisplay() override {
        const float s = getWidth() / W;
        scale(s, s);
        fontFaceId(fFont);
        const Color bg(29,111,106), dark(13,42,43), cream(244,236,216), red(229,67,45), mint(169,214,201);
        box(0, 0, W, H, bg);
        // header
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE); fontSize(36); fillColor(cream); text(24, 31, "Kolben", nullptr);
        box(230, 12, 40, 36, dark); box(274, 12, 342, 36, dark); box(620, 12, 40, 36, dark);
        tri(250, 30, -1, cream); tri(640, 30, 1, cream);
        char b[128];
        fillColor(cream); fontSize(21); text(288, 31, fPreset >= 0 ? kPresets[fPreset].name : "Eigene Einstellung", nullptr);
        textAlign(ALIGN_RIGHT | ALIGN_MIDDLE); fillColor(mint); fontSize(17);
        if (fPreset >= 0) { std::snprintf(b, sizeof b, "%s  %d/%d", kCategories[kPresets[fPreset].category], fPreset + 1, kPresetCount); text(602, 31, b, nullptr); }
        else text(602, 31, "Presets", nullptr);
        std::snprintf(b, sizeof b, "Velocity %s", fV[kVelocity] > .5f ? "an" : "aus"); toggle(674, 100, b, fV[kVelocity] > .5f);
        std::snprintf(b, sizeof b, "Keytrack %s", fV[kKeyTrack] > .5f ? "an" : "aus"); toggle(780, 100, b, fV[kKeyTrack] > .5f);

        if (fBrowser) { drawBrowser(dark, cream, red, mint); return; }

        // scope
        box(0, kScopeTop, W, kScopeH, dark);
        const float x0 = 24, x1 = 700, mid = kScopeTop + kScopeH / 2, amp = kScopeH / 2 - 14;
        if (!fMin.empty()) {
            const int n = (int)fMin.size();
            beginPath(); moveTo(x0, mid - fMax[0] * amp);
            for (int i = 1; i < n; ++i) lineTo(x0 + (x1 - x0) * i / (n - 1), mid - fMax[i] * amp - .7f);
            for (int i = n - 1; i >= 0; --i) lineTo(x0 + (x1 - x0) * i / (n - 1), mid - fMin[i] * amp + .7f);
            closePath(); fillColor(cream); fill();
            beginPath();
            for (int i = 0; i <= 200; ++i) {
                const float px = x0 + (x1 - x0) * i / 200, t = fLen * i / 200;
                const float f = fLow * std::pow(2.f, 5.5f * fV[kBend] * dis(t / fTp));
                const float y = kScopeTop + kScopeH - 12 - (kScopeH - 24) * kolben::clampf(std::log2(f / 20) / 9.f, 0.f, 1.f);
                if (i) lineTo(px, y); else moveTo(px, y);
            }
            strokeColor(red); strokeWidth(3); stroke();
        }
        fontSize(16); textAlign(ALIGN_RIGHT | ALIGN_BOTTOM); fillColor(mint);
        std::snprintf(b, sizeof b, "%.0f ms", fLen * 1000); text(x1, kScopeTop + kScopeH - 6, b, nullptr);
        // trigger
        circle(kTrigX, kTrigY, kTrigR + 8, bg);
        circle(kTrigX, kTrigY, fPressed ? kTrigR - 5 : kTrigR, red);
        textAlign(ALIGN_CENTER | ALIGN_MIDDLE); fillColor(cream); fontSize(32); text(kTrigX, kTrigY, "Trig", nullptr);
        // knobs
        for (int k = 0; k < kKnobCount; ++k) {
            const KnobPos& q = kKnobs[k]; const float v = fV[q.param];
            const float a0 = 2.356194f, a = a0 + 4.712389f * v;
            beginPath(); arc(q.x, q.y, kR + 8, a0, a0 + 4.712389f, CW); strokeColor(dark); strokeWidth(6); stroke();
            if (v > .004f) { beginPath(); arc(q.x, q.y, kR + 8, a0, a, CW); strokeColor(k == fDrag ? red : mint); strokeWidth(6); stroke(); }
            circle(q.x, q.y, kR, cream);
            beginPath(); moveTo(q.x + std::cos(a) * 12, q.y + std::sin(a) * 12); lineTo(q.x + std::cos(a) * (kR - 5), q.y + std::sin(a) * (kR - 5));
            strokeColor(dark); strokeWidth(5); lineCap(ROUND); stroke();
            textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
            fillColor(cream); fontSize(21); text(q.x, q.y + 54, q.label, nullptr);
            fillColor(mint); fontSize(17); value(q.param, v, b, sizeof b); text(q.x, q.y + 73, b, nullptr);
        }
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE); fillColor(mint); fontSize(17);
        text(672, 452, "Doppelklick: Presetwert", nullptr);
        text(672, 473, "Umschalt + Ziehen: fein", nullptr);
    }

    bool onMouse(const MouseEvent& e) override {
        const float s = getWidth() / W, x = e.pos.getX() / s, y = e.pos.getY() / s;
        if (e.button != 1) return false;
        if (!e.press) {
            if (fDrag >= 0) { editParameter(kKnobs[fDrag].param, false); fDrag = -1; repaint(); }
            if (fPressed) { fPressed = false; sendNote(0, 36, 0); repaint(); }
            return true;
        }
        if (y > 12 && y < 48) {
            if (x > 230 && x < 270) { step(-1); return true; }
            if (x > 620 && x < 660) { step(1); return true; }
            if (x > 274 && x < 616) { fBrowser = !fBrowser; if (fPreset >= 0) fCat = kPresets[fPreset].category; repaint(); return true; }
            if (x > 674 && x < 774) { flip(kVelocity); return true; }
            if (x > 780 && x < 880) { flip(kKeyTrack); return true; }
        }
        if (fBrowser) {
            if (y > 78 && y < 558) {
                const int row = (int)((y - 78) / 48);
                if (x < 250) { fCat = row; repaint(); }
                else if (x > 270) { const int idx = fCat * 20 + row + (x > 580 ? 10 : 0); load(idx); hit(); }
            }
            return true;
        }
        if (dist(x, y, kTrigX, kTrigY) < kTrigR + 8) { hit(); fPressed = true; repaint(); return true; }
        const int k = knobAt(x, y);
        if (k >= 0) {
            const int p = kKnobs[k].param;
            if (fLastKnob == k && e.time - fLastTime < 350) {
                editParameter(p, true); set(p, kPresets[fBase].v[p]); editParameter(p, false); fLastKnob = -1; return true;
            }
            fLastKnob = k; fLastTime = e.time; fDrag = k; fY = y; editParameter(p, true); repaint();
        }
        return true;
    }
    bool onMotion(const MotionEvent& e) override {
        if (fDrag < 0) return false;
        const float y = e.pos.getY() / (getWidth() / W);
        if (std::fabs(y - fY) > 0.01f) fLastKnob = -1;
        set(kKnobs[fDrag].param, fV[kKnobs[fDrag].param] + (fY - y) / ((e.mod & kModifierShift) ? 1400.f : 190.f));
        fY = y; return true;
    }
    bool onScroll(const ScrollEvent& e) override {
        const float s = getWidth() / W;
        const int k = fBrowser ? -1 : knobAt(e.pos.getX() / s, e.pos.getY() / s);
        if (k < 0) return false;
        const int p = kKnobs[k].param;
        editParameter(p, true); set(p, fV[p] + e.delta.getY() * ((e.mod & kModifierShift) ? .002f : .02f)); editParameter(p, false);
        return true;
    }
private:
    float fV[kParamCount];
    std::vector<float> fMin, fMax;
    float fLen = .5f, fLow = 50, fTp = .05f, fY = 0;
    int fPreset = 0, fBase = 0, fCat = 0, fDrag = -1, fLastKnob = -1; uint fLastTime = 0;
    bool fBrowser = false, fPressed = false;
    FontId fFont;

    static float dis(float x) { return x >= 1 ? 0 : (std::exp(-3.5f * x) - .0301974f) / .9698026f; }
    static float dist(float x, float y, float a, float b) { return std::sqrt((x - a) * (x - a) + (y - b) * (y - b)); }
    int knobAt(float x, float y) const { for (int k = 0; k < kKnobCount; ++k) if (dist(x, y, kKnobs[k].x, kKnobs[k].y) < kR + 12) return k; return -1; }
    void box(float x, float y, float w, float h, const Color& c) { beginPath(); rect(x, y, w, h); fillColor(c); fill(); }
    void circle(float x, float y, float r, const Color& c) { beginPath(); NanoVG::circle(x, y, r); fillColor(c); fill(); }
    void tri(float x, float y, int d, const Color& c) { beginPath(); moveTo(x + 6 * d, y); lineTo(x - 5 * d, y - 8); lineTo(x - 5 * d, y + 8); closePath(); fillColor(c); fill(); }
    void toggle(float x, float w, const char* t, bool on) {
        box(x, 12, w, 36, on ? Color(244,236,216) : Color(13,42,43));
        textAlign(ALIGN_CENTER | ALIGN_MIDDLE); fontSize(18); fillColor(on ? Color(13,42,43) : Color(244,236,216)); text(x + w / 2, 31, t, nullptr);
    }
    void drawBrowser(const Color& dark, const Color& cream, const Color& red, const Color& mint) {
        box(0, kScopeTop, W, H - kScopeTop, dark);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE); fontSize(21);
        for (int i = 0; i < kCategoryCount; ++i) {
            if (i == fCat) box(0, 78 + i * 48, 250, 46, cream);
            fillColor(i == fCat ? dark : mint); text(24, 102 + i * 48, kCategories[i], nullptr);
        }
        for (int i = 0; i < 20; ++i) {
            const int idx = fCat * 20 + i; const float x = i < 10 ? 270 : 580, y = 78 + (i % 10) * 48;
            if (idx == fPreset) box(x, y, 300, 46, red);
            fillColor(cream); text(x + 16, y + 24, kPresets[idx].name, nullptr);
        }
    }
    static void value(int p, float v, char* b, size_t n) {
        switch (p) {
        case kDecay:  std::snprintf(b, n, "%.0f ms", 50 * std::pow(80.0, v)); break;
        case kPitch:  std::snprintf(b, n, "%.1f Hz", 20 * std::pow(12.5, v)); break;
        case kBend:   std::snprintf(b, n, "+%.0f HT", 66 * v); break;
        case kTime:   std::snprintf(b, n, "%.0f ms", 5 * std::pow(300.0, v)); break;
        case kFmFreq: std::snprintf(b, n, "%.0f Hz", 3 * std::pow(1000.0, v)); break;
        case kFmInt:  std::snprintf(b, n, "±%.1f HT", 36 * v * v); break;
        default:      std::snprintf(b, n, "%.0f %%", v * 100);
        }
    }
    void set(int p, float v) { fV[p] = kolben::clampf(v, 0.f, 1.f); setParameterValue(p, p < kSoundParams ? fV[p] * 100 : fV[p]); changed(); }
    void flip(int p) { editParameter(p, true); set(p, fV[p] > .5f ? 0 : 1); editParameter(p, false); }
    void load(int i) { for (int p = 0; p < kSoundParams; ++p) { editParameter(p, true); set(p, kPresets[i].v[p]); editParameter(p, false); } }
    void step(int d) { load(((fPreset >= 0 ? fPreset : fBase) + d + kPresetCount) % kPresetCount); }
    void hit() { sendNote(0, 36, 120); }
    void changed() {
        fPreset = -1;
        for (int i = 0; i < kPresetCount && fPreset < 0; ++i) {
            bool same = true;
            for (int p = 0; p < kSoundParams && same; ++p) same = std::fabs(kPresets[i].v[p] - fV[p]) < .0012f;
            if (same) fPreset = fBase = i;
        }
        // draw exactly what the voice plays, at a light rate
        Voice v; v.setSampleRate(12000); std::memcpy(v.p, fV, sizeof fV);
        fLen = .05f * std::pow(80.f, fV[kDecay]); fTp = .005f * std::pow(300.f, fV[kTime]); fLow = 20 * std::pow(12.5f, fV[kPitch]);
        const int cols = 676, total = (int)(fLen * 12000) + 1;
        fMin.assign(cols, 0); fMax.assign(cols, 0);
        v.trigger(1, 0, 12345); float last = 0;
        for (int i = 0, c = 0; i < total; ++i) {
            const float y = kolben::clampf(v.tick(), -1.f, 1.f);
            const int to = std::min(cols - 1, (int)((int64_t)i * cols / total));
            for (; c < to; ) { ++c; fMin[c] = fMax[c] = last; }
            fMin[to] = std::min(fMin[to], y); fMax[to] = std::max(fMax[to], y); last = y;
        }
        for (int c = 0; c < cols; ++c) { fMin[c] = std::min(fMin[c], 0.f); fMax[c] = std::max(fMax[c], 0.f); }
        repaint();
    }
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KolbenUI)
};
UI* createUI() { return new KolbenUI(); }
END_NAMESPACE_DISTRHO
