#include "PluginEditor.h"
using namespace vk;
static juce::String u8(const char* s) { return juce::String::fromUTF8(s); }

namespace ui {
Look::Look()
{
    const auto faces = juce::Font::findAllTypefaceNames(); face = faces.contains("Avenir Next") ? juce::String("Avenir Next") : juce::Font::getDefaultSansSerifFontName();
    setDefaultSansSerifTypefaceName(face);
    setColour(juce::ComboBox::textColourId, ink); setColour(juce::ComboBox::arrowColourId, ink);
    setColour(juce::PopupMenu::backgroundColourId, light); setColour(juce::PopupMenu::textColourId, ink); setColour(juce::PopupMenu::headerTextColourId, soft);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, voice[2]); setColour(juce::PopupMenu::highlightedTextColourId, light);
    setColour(juce::TextEditor::backgroundColourId, light); setColour(juce::TextEditor::textColourId, ink); setColour(juce::TextEditor::highlightColourId, voice[1]); setColour(juce::TextEditor::highlightedTextColourId, ink); setColour(juce::CaretComponent::caretColourId, ink);
}
juce::Font Look::font(float h, bool b) const { return juce::Font(juce::FontOptions(face, h, b ? juce::Font::bold : juce::Font::plain)); }
void Look::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float d = (float)juce::jmin(w, h) - 4, cx = (float)x + (float)w * 0.5f, cy = (float)y + (float)h * 0.5f, r = d * 0.5f; const auto c = s.findColour(juce::Slider::rotarySliderFillColourId);
    const float a = a0 + pos * (a1 - a0); const bool bip = s.getMinimum() < 0; const float z = bip ? (a0 + a1) * 0.5f : a0, th = juce::jmax(3.f, r * 0.13f);
    juce::Path p; p.addCentredArc(cx, cy, r - th * .5f, r - th * .5f, 0, a0, a1, true); g.setColour(ink.withAlpha(.16f)); g.strokePath(p, juce::PathStrokeType(th));
    juce::Path q; q.addCentredArc(cx, cy, r - th * .5f, r - th * .5f, 0, juce::jmin(a, z), juce::jmax(a, z) + .01f, true); g.setColour(c); g.strokePath(q, juce::PathStrokeType(th));
    const float k = r - th - 3; g.setColour(ink); g.fillEllipse(cx - k, cy - k, 2 * k, 2 * k);
    g.setColour(light); g.drawLine(cx + std::sin(a) * k * .35f, cy - std::cos(a) * k * .35f, cx + std::sin(a) * k * .88f, cy - std::cos(a) * k * .88f, juce::jmax(2.f, k * .13f));
}
void Look::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    g.setColour(light); g.fillRoundedRectangle(0, 0, (float)w, (float)h, 3); juce::Path p; const float x = (float)w - 11, y = (float)h * .5f; p.addTriangle(x - 4, y - 2, x + 4, y - 2, x, y + 3); g.setColour(ink); g.fillPath(p);
}
void Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto on = b.findColour(juce::TextButton::buttonOnColourId); auto c = b.getToggleState() ? on : light; if (over) c = c.brighter(.15f); if (down) c = c.darker(.15f);
    g.setColour(c); g.fillRoundedRectangle(b.getLocalBounds().toFloat(), 3);
}
void Look::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool big = b.getName() == "preset"; g.setFont(font(big ? 19.f : 13.f, big)); g.setColour(ink); g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(big ? 12 : 3, 0), big ? juce::Justification::centredLeft : juce::Justification::centred, 1, .8f);
}

Knob::Knob(VierklangProcessor& p, int i, const char* l, juce::Colour c) : proc(p), id(i), label(u8(l)), slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox), att(p.apvts, defs()[i].id, slider)
{
    slider.setColour(juce::Slider::rotarySliderFillColourId, c); slider.setRotaryParameters(-2.4f, 2.4f, true); slider.setDoubleClickReturnValue(true, defs()[i].def); slider.setTitle(u8(defs()[i].name)); addAndMakeVisible(slider);
    slider.onValueChange = [this] { repaint(); };
}
void Knob::resized() { slider.setBounds(getLocalBounds().withTrimmedBottom(always ? 30 : 16)); }
void Knob::paint(juce::Graphics& g)
{
    auto& lf = static_cast<Look&>(getLookAndFeel()); auto b = getLocalBounds(); g.setColour(ink);
    if (always) { g.setFont(lf.font(12, true)); g.setColour(ink); g.drawFittedText(text(), b.removeFromBottom(15).expanded(8, 0), juce::Justification::centred, 1, .7f); g.setColour(soft); g.setFont(lf.font(12.5f)); g.drawFittedText(label, b.removeFromBottom(15), juce::Justification::centred, 1, .8f); return; }
    g.setFont(lf.font(12.5f, hot)); g.drawFittedText(hot ? text() : label, b.removeFromBottom(16), juce::Justification::centred, 1, .7f);
}
juce::String Knob::text() const
{
    const float v = (float)slider.getValue(); auto par = [&](int i) { return proc.apvts.getRawParameterValue(defs()[i].id)->load(); };
    auto sec = [](float s) { return s < 1 ? juce::String(juce::roundToInt(s * 1000)) + " ms" : juce::String(s, 1) + " s"; };
    static const char* bars[16] = {"4","2","1","3/4","1/2","3/8","1/3","1/4","3/16","1/6","1/8","1/12","1/16","1/24","1/32","1/48"}; static const char* dl[12] = {"1/32","1/24","1/16","1/12","3/32","1/8","1/6","3/16","1/4","3/8","1/2","3/4"};
    switch (id) {
        case pV1Pitch: case pV2Pitch: return (v > 0 ? "+" : "") + juce::String((int)v) + " ct";
        case pTune: return (v > 0 ? "+" : "") + juce::String((int)v) + " ct";
        case pOct: case pTrans: return (v > 0 ? "+" : "") + juce::String((int)v);
        case pBend: case pSLen: return juce::String((int)v);
        case pBpm: return juce::String((int)v) + " BPM";
        case pCut: { const float h = 16.f * std::exp2(10.2f * v); return h < 1000 ? juce::String((int)h) + " Hz" : juce::String(h / 1000, 1) + " kHz"; }
        case pLRate: return par(pLMode) > 1.5f ? juce::String(bars[juce::jmin(15, (int)(v * 15.999f))]) : juce::String(0.05f * std::pow(600.f, v), 2) + " Hz";
        case pDTime: return par(pDSync) > .5f ? juce::String(dl[juce::jmin(11, (int)(v * 11.999f))]) : sec(0.002f * std::pow(700.f, v));
        case pVDepth: { const int m = juce::roundToInt(par(pVMode)); if (m == 0) return v < .25f ? juce::String("Poly") : juce::String("Duo ") + juce::String(juce::roundToInt((v - .25f) / .75f * 50)) + " ct"; if (m == 1) return juce::String(juce::roundToInt(v * 50)) + " ct"; return u8(m == 2 ? kChordNames[juce::jmin(13, (int)(v * 13.999f))] : kArpNames[juce::jmin(12, (int)(v * 12.999f))]); }
        default: return juce::String(juce::roundToInt(v * 100)) + " %";
    }
}

Seg::Seg(VierklangProcessor& p, int i, juce::StringArray s, juce::Colour c) : items(std::move(s)), col(c), toggle(items.size() == 1), att(*p.apvts.getParameter(defs()[i].id), [this](float v) { cur = juce::roundToInt(v); repaint(); }) { setTitle(u8(defs()[i].name)); att.sendInitialUpdate(); }
void Seg::paint(juce::Graphics& g)
{
    auto& lf = static_cast<Look&>(getLookAndFeel()); const int n = items.size(); const float w = (float)getWidth() / (float)n; auto b = getLocalBounds().toFloat();
    g.setColour(light); g.fillRoundedRectangle(b, 3); g.setFont(lf.font(12.5f, false));
    for (int i = 0; i < n; ++i) {
        auto r = juce::Rectangle<float>(b.getX() + w * (float)i, b.getY(), w, b.getHeight()); const bool on = toggle ? cur > 0 : cur == i;
        if (on) { g.setColour(ink); g.fillRoundedRectangle(r, 3); g.setColour(col); g.fillRect(r.reduced(5, 0).removeFromBottom(2.5f)); }
        g.setColour(on ? light : ink);
        const auto& t = items[i];
        if (t.startsWith("~")) {
            juce::Path p; auto q = r.withSizeKeepingCentre(18, 9); const float l = q.getX(), R = q.getRight(), T = q.getY(), B = q.getBottom(), m = q.getCentreX();
            if (t == "~p") { p.startNewSubPath(l, B); p.lineTo(l, T); p.lineTo(m, T); p.lineTo(m, B); p.lineTo(R, B); p.lineTo(R, T); } else if (t == "~d") { p.startNewSubPath(l, B); p.lineTo(m, T); p.lineTo(R, B); } else { p.startNewSubPath(l, B); p.lineTo(m, T); p.lineTo(m, B); p.lineTo(R, T); p.lineTo(R, B); }
            g.strokePath(p, juce::PathStrokeType(1.7f));
        } else g.drawFittedText(t, r.toNearestInt().reduced(1, 0), juce::Justification::centred, 1, .75f);
    }
}
void Seg::mouseDown(const juce::MouseEvent& e) { const int i = juce::jlimit(0, items.size() - 1, e.x * items.size() / juce::jmax(1, getWidth())); att.setValueAsCompleteGesture((float)(toggle ? (cur ? 0 : 1) : i)); }
Combo::Combo(VierklangProcessor& p, int i) { addItemList(juce::StringArray::fromTokens(u8(defs()[i].choices), "|", ""), 1); setTitle(u8(defs()[i].name)); att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, defs()[i].id, *this); }

void Scope::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat(); g.setColour(well); g.fillRoundedRectangle(b, 5); g.reduceClipRegion(getLocalBounds().reduced(3));
    g.setColour(juce::Colours::white.withAlpha(.07f)); for (int i = 1; i < 8; ++i) g.fillRect(b.getWidth() * (float)i / 8.f, 0.f, 1.f, b.getHeight());
    const int N = 420, end = proc.engine.scopePos.load(std::memory_order_acquire);
    for (int v = 0; v < 4; ++v) {                                  // jede Stimme in ihrer Farbe, am Nulldurchgang ausgerichtet
        auto at = [&](int i) { return proc.engine.scope[v][(end - 1000 + i + 3 * Engine::SCOPE) % Engine::SCOPE].load(std::memory_order_relaxed); };
        int s = 0; float pk = 0; for (int i = 0; i < 1000; ++i) pk = juce::jmax(pk, std::abs(at(i)));
        for (int i = 1; i < 560; ++i) if (at(i - 1) <= 0 && at(i) > 0) { s = i; break; }
        const float cy = b.getHeight() * (.5f + .0f * (float)v); juce::Path p; const float sc = b.getHeight() * 1.05f;
        for (int i = 0; i < N; i += 1) { const float x = b.getWidth() * (float)i / (float)(N - 1), y = juce::jlimit(4.f, b.getHeight() - 4, cy - at(s + i) * sc); i ? p.lineTo(x, y) : p.startNewSubPath(x, y); }
        g.setColour(voice[v].brighter(.25f).withAlpha(pk > 1e-4f ? .95f : .25f)); g.strokePath(p, juce::PathStrokeType(1.6f));
    }
}

void Steps::paint(juce::Graphics& g)
{
    auto& lf = static_cast<Look&>(getLookAndFeel()); auto& q = proc.engine.seq; const auto r = roll(); const float w = colW(); const int play = proc.engine.uiStep.load(), rs = proc.engine.recStep.load(), len = juce::roundToInt(proc.apvts.getRawParameterValue("slen")->load());
    g.setColour(well); g.fillRoundedRectangle(r.toFloat(), 4);
    for (int s = 0; s < 16; ++s) {
        const auto c = voice[s / 4]; auto col_ = juce::Rectangle<float>(w * (float)s, 0, w, (float)r.getHeight()).reduced(1.5f, 2); const bool in = s < len;
        g.setColour(juce::Colours::white.withAlpha(s == play ? .20f : s == rs ? .16f : in ? .055f : .015f)); g.fillRect(col_);
        if (lane < 0) {
            g.setColour(juce::Colours::white.withAlpha(.08f)); for (int n = 36; n < 96; n += 12) g.fillRect(col_.getX(), (96.f - (float)n) / 72.f * (float)r.getHeight(), col_.getWidth(), 1.f);
            int lo = 999; float ly = 0; const bool on = q.on[s] && in;
            for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) {
                const int n = q.note[s][k]; const float y = juce::jlimit(4.f, (float)r.getHeight() - 8, (96.f - (float)n) / 72.f * (float)r.getHeight()), gw = juce::jmax(5.f, (col_.getWidth() + (q.gate[s][k] >= TIE ? 4.f : 0.f)) * (float)q.gate[s][k] * .01f);
                g.setColour(c.brighter(.15f).withAlpha(on ? .45f + .55f * (float)q.vel[s][k] / 127.f : .2f)); g.fillRoundedRectangle(col_.getX(), y - 3, gw, 6, 2); if (n < lo) { lo = n; ly = y; }
            }
            if (lo < 999) { g.setColour(light.withAlpha(on ? .9f : .35f)); g.setFont(lf.font(11.5f)); g.drawText(juce::MidiMessage::getMidiNoteName(lo, true, true, 3), juce::Rectangle<float>(col_.getX(), ly < (float)r.getHeight() - 24 ? ly + 4 : ly - 18, col_.getWidth(), 14), juce::Justification::centred); }
            auto btn = juce::Rectangle<float>(w * (float)s, (float)r.getBottom() + 4, w, 20).reduced(1.5f, 0); g.setColour(on ? c : light.withAlpha(in ? 1.f : .4f)); g.fillRoundedRectangle(btn, 3); g.setColour(on ? (s / 4 == 1 ? ink : light) : ink.withAlpha(in ? 1.f : .4f)); g.setFont(lf.font(12.5f, true)); g.drawText(juce::String(s + 1), btn, juce::Justification::centred);
            int gt = 0; for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) gt = juce::jmax(gt, (int)q.gate[s][k]);
            auto gb = juce::Rectangle<float>(w * (float)s, (float)r.getBottom() + 28, w, 10).reduced(1.5f, 0); g.setColour(ink.withAlpha(.15f)); g.fillRect(gb); g.setColour(gt >= TIE ? c : ink.withAlpha(.7f)); g.fillRect(gb.withWidth(gb.getWidth() * (float)gt * .01f));
        } else {
            const bool act = q.lane[lane] >= 0; const float v = q.lval[lane][s]; g.setColour(voice[lane].withAlpha(act && in ? .95f : .25f)); auto bar = col_; g.fillRect(bar.removeFromBottom(juce::jmax(2.f, col_.getHeight() * v)));
        }
    }
    if (lane >= 0 && q.lane[lane] < 0) { g.setColour(light); g.setFont(lf.font(15)); g.drawText(u8("Oben ein Ziel für diese Spur wählen, dann Werte einzeichnen"), r, juce::Justification::centred); }
}
void Steps::mouseDown(const juce::MouseEvent& e)
{
    auto& q = proc.engine.seq; col = juce::jlimit(0, 15, (int)((float)e.x / colW()));
    if (lane >= 0) { part = 3; mouseDrag(e); return; }
    if (e.y < roll().getBottom()) {
        part = 0; if (e.mods.isRightButtonDown() || e.mods.isAltDown()) { q.clearStep(col); part = -1; repaint(); return; }
        startNote = yToNote((float)e.y); if (q.empty(col)) q.add(col, startNote, 100); else if (e.mods.isShiftDown()) q.add(col, startNote, 100);
        q.on[col] = 1; for (int k = 0; k < POLY; ++k) orig[k] = q.note[col][k];
    } else if (e.y < roll().getBottom() + 26) { part = 1; setOn = !q.on[col]; q.on[col] = setOn ? 1 : 0; } else { part = 2; mouseDrag(e); }
    repaint();
}
void Steps::mouseDrag(const juce::MouseEvent& e)
{
    auto& q = proc.engine.seq; const int c = juce::jlimit(0, 15, (int)((float)e.x / colW()));
    if (part == 0) { const int d = yToNote((float)e.y) - startNote; for (int k = 0; k < POLY; ++k) if (q.vel[col][k]) q.note[col][k] = (uint8_t)juce::jlimit(0, 127, orig[k] + d); }
    else if (part == 1) q.on[c] = setOn ? 1 : 0;
    else if (part == 2) { const int g = juce::jlimit(3, TIE, juce::roundToInt(((float)e.x / colW() - (float)col) * 106.f)); for (int k = 0; k < POLY; ++k) q.gate[col][k] = (uint8_t)g; }
    else if (part == 3 && q.lane[lane] >= 0) q.lval[lane][c] = juce::jlimit(0.f, 1.f, 1.f - ((float)e.y - 2) / (float)(getHeight() - 4));
    repaint();
}
} // namespace ui

// ==================================================================== Editor
using namespace ui;
VierklangEditor::VierklangEditor(VierklangProcessor& p) : AudioProcessorEditor(p), proc(p), page(*this), scope(p), steps(p), kb(p.keys, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel(&look); addAndMakeVisible(page); page.setSize(W, H);
    auto add = [&](std::unique_ptr<juce::Component> c, juce::Rectangle<int> r, int id) { c->setBounds(r); page.addAndMakeVisible(*c); by[id] = c.get(); items.push_back(std::move(c)); };
    auto knob = [&](int id, const char* l, juce::Colour c, int x, int y, int s, bool always = false) { auto k = std::make_unique<ui::Knob>(p, id, l, c); knobs.push_back(k.get()); k->always = always; add(std::move(k), { x, y, s, s + (always ? 30 : 16) }, id); };
    auto seg = [&](int id, juce::StringArray s, juce::Colour c, int x, int y, int w, int h = 24) { add(std::make_unique<Seg>(p, id, std::move(s), c), { x, y, w, h }, id); };
    auto combo = [&](int id, int x, int y, int w) { add(std::make_unique<Combo>(p, id), { x, y, w, 24 }, id); };
    auto sec = [&](int x, int y, int w, int h, const char* n, juce::Colour c) { secs.push_back({ { x, y, w, h }, u8(n), c }); };
    auto cap = [&](int x, int y, int w, const char* t) { caps.push_back({ { x, y, w, 14 }, u8(t) }); };
    const auto A = voice[0], B = voice[1], C = voice[2], D = voice[3]; const juce::StringArray waves { "~p", "~d", "~s" }, oct { "16'", "8'", "4'", "2'" };

    // Reihe 1: Klangquellen -> Mixer -> Filter
    int y = 104; const int h1 = 222;
    sec(20, y, 176, h1, "VCO 1", A); seg(pV1Wave, waves, A, 32, y + 36, 152, 28); seg(pV1Oct, oct, A, 32, y + 74, 152); knob(pV1Pitch, "Pitch", A, 34, y + 114, 70, true); knob(pV1Shape, "Shape", A, 112, y + 114, 70, true);
    sec(204, y, 176, h1, "VCO 2", B); seg(pV2Wave, waves, B, 216, y + 36, 152, 28); seg(pV2Oct, oct, B, 216, y + 74, 152); knob(pV2Pitch, "Pitch", B, 218, y + 114, 70, true); knob(pV2Shape, "Shape", B, 296, y + 114, 70, true);
    sec(388, y, 100, h1, "Kopplung", B); seg(pSync, { "Sync" }, B, 400, y + 36, 76); seg(pRing, { "Ring" }, B, 400, y + 66, 76); knob(pXmod, "Cross Mod", B, 403, y + 114, 70, true);
    sec(496, y, 252, h1, "Multi", C); seg(pMType, { "Rauschen", "FM", "Digital" }, C, 508, y + 36, 228); combo(pMNoise, 508, y + 68, 228); combo(pMVpm, 508, y + 68, 228); combo(pMWave, 508, y + 68, 228);
    knob(pMShape, "Shape", C, 508, y + 114, 70, true); knob(pMShift, "Alt", C, 586, y + 114, 70, true); seg(pMOct, oct, C, 656, y + 118, 84, 22); seg(pMRoute, { "vor", "nach" }, C, 656, y + 166, 84, 22); cap(656, y + 142, 84, "Oktave"); cap(656, y + 190, 84, "Filter");
    sec(756, y, 96, h1, "Mixer", D); knob(pMix1, "VCO 1", A, 780, y + 32, 46); knob(pMix2, "VCO 2", B, 780, y + 94, 46); knob(pMix3, "Multi", C, 780, y + 156, 46);
    sec(860, y, 360, h1, "Filter", D); knob(pCut, "Cutoff", D, 874, y + 46, 124, true); knob(pRes, "Resonanz", D, 1012, y + 62, 92, true); seg(pDrive, { "0", "50", "100" }, D, 1118, y + 48, 90); cap(1118, y + 74, 90, "Drive %"); seg(pKtrk, { "0", "50", "100" }, D, 1118, y + 98, 90); cap(1118, y + 124, 90, "Keytrack %"); knob(pCVel, "Velocity", D, 1138, y + 146, 48);

    // Reihe 2: Modulation -> Effekte
    y += h1 + 8; const int h2 = 200;
    sec(20, y, 250, h2, "Amp-Hüllkurve", A); int x = 28; for (auto k : { std::pair<int, const char*>{ pAA, "Attack" }, { pAD, "Decay" }, { pAS, "Sustain" }, { pAR, "Release" } }) { knob(k.first, k.second, A, x, y + 40, 56); x += 59; } knob(pAVel, "Velocity", A, 32, y + 124, 48); knob(pLevel, "Pegel", A, 92, y + 124, 48); seg(pVoices, { "4", "8" }, A, 160, y + 132, 94); cap(160, y + 158, 94, "Stimmen");
    sec(278, y, 190, h2, "Mod-Hüllkurve", B); x = 286; for (auto k : { std::pair<int, const char*>{ pEA, "Attack" }, { pED, "Decay" }, { pEInt, "Stärke" } }) { knob(k.first, k.second, B, x, y + 40, 56); x += 59; } seg(pETgt, { "Cutoff", "Pitch 2", "Pitch" }, B, 290, y + 132, 166); cap(290, y + 158, 166, "Ziel");
    sec(476, y, 272, h2, "LFO", C); seg(pLWave, waves, C, 488, y + 36, 112); seg(pLMode, { "1x", "Frei", "BPM" }, C, 488, y + 66, 112); knob(pLRate, "Rate", C, 608, y + 34, 60); knob(pLInt, "Stärke", C, 676, y + 34, 60); seg(pLTgt, { "Cutoff", "Shape", "Pitch" }, C, 488, y + 124, 144); cap(488, y + 150, 144, "Ziel"); combo(pLOsc, 640, y + 124, 96); cap(640, y + 150, 96, "Oszillator"); seg(pLKey, { "Key Sync" }, C, 488, y + 168, 118, 22); seg(pLVoice, { "Pro Stimme" }, C, 618, y + 168, 118, 22);
    sec(756, y, 464, h2, "Effekte", D); const int fx[3] = { 768, 922, 1076 };
    seg(pMFOn, { "Modulation" }, A, fx[0], y + 36, 132); combo(pMFType, fx[0], y + 66, 132); combo(pMFSub, fx[0], y + 96, 132); knob(pMFRate, "Tempo", A, fx[0] + 12, y + 128, 48); knob(pMFDepth, "Tiefe", A, fx[0] + 72, y + 128, 48);
    seg(pDOn, { "Delay" }, B, fx[1], y + 36, 132); combo(pDType, fx[1], y + 66, 132); seg(pDSync, { "Tempo-Sync" }, B, fx[1], y + 96, 132); knob(pDTime, "Zeit", B, fx[1] - 2, y + 128, 45); knob(pDDepth, "Tiefe", B, fx[1] + 43, y + 128, 45); knob(pDMix, "Anteil", B, fx[1] + 89, y + 128, 45);
    seg(pROn, { "Reverb" }, C, fx[2], y + 36, 132); combo(pRType, fx[2], y + 66, 132); knob(pRTime, "Zeit", C, fx[2] - 2, y + 128, 45); knob(pRDepth, "Tiefe", C, fx[2] + 43, y + 128, 45); knob(pRMix, "Anteil", C, fx[2] + 89, y + 128, 45);

    // Reihe 3: Spielweise und Sequencer
    y += h2 + 8; const int h3 = 244;
    sec(20, y, 372, h3, "Spielweise", A); seg(pVMode, { "Poly", "Unison", "Akkord", "Arp" }, A, 32, y + 36, 236); seg(pLatch, { "Latch" }, A, 276, y + 36, 50); seg(pLegato, { "Leg." }, A, 332, y + 36, 48);
    knob(pVDepth, "Modus-Tiefe", A, 36, y + 70, 70, true); x = 124; for (auto k : { std::pair<int, const char*>{ pGlide, "Glide" }, { pDrift, "Drift" }, { pBend, "Bend" }, { pWAmt, "Modrad" } }) { knob(k.first, k.second, k.first == pWAmt ? C : A, x, y + 76, 50); x += 66; }
    x = 124; combo(pArpRate, 32, y + 184, 78); cap(32, y + 210, 78, "Arp-Rate"); for (auto k : { std::pair<int, const char*>{ pArpGate, "Arp-Gate" }, { pOct, "Oktave" }, { pTrans, "Transp." }, { pTune, "Fein" } }) { knob(k.first, k.second, A, x, y + 150, 50); x += 66; }
    combo(pWTgt, 276, y + 216, 104); cap(178, y + 221, 94, "Modrad-Ziel:");
    sec(400, y, 820, h3, "Sequencer", B); seg(pSMode, { "Aus", "Host", "Frei", "Taste" }, B, 500, y + 8, 180); combo(pSRes, 688, y + 8, 64); knob(pSLen, "Steps", B, 764, y + 2, 34); knob(pSSwing, "Swing", B, 812, y + 2, 34); knob(pBpm, "Tempo", B, 860, y + 2, 34);
    for (auto* b : { &rec, &rest, &clear, &smooth }) page.addAndMakeVisible(*b);
    rec.setBounds(912, y + 8, 82, 24); rest.setBounds(1000, y + 8, 60, 24); clear.setBounds(1066, y + 8, 60, 24); rec.setColour(juce::TextButton::buttonOnColourId, A); smooth.setColour(juce::TextButton::buttonOnColourId, B);
    for (int i = 0; i < 5; ++i) { tabs[i].setButtonText(i ? "Spur " + juce::String(i) : "Noten"); tabs[i].setBounds(412 + i * 60, y + 56, 56, 22); tabs[i].setColour(juce::TextButton::buttonOnColourId, i ? voice[i - 1] : B); page.addAndMakeVisible(tabs[i]); tabs[i].onClick = [this, i] { setLane(i - 1); }; }
    laneTgt.setBounds(722, y + 55, 190, 24); smooth.setBounds(920, y + 55, 74, 24); page.addAndMakeVisible(laneTgt); laneTgt.addItem("Kein Ziel", 1); for (int i = 0; i < NUM_PARAMS; ++i) if (defs()[i].kind == vk::Knob || defs()[i].kind == vk::Bip || i == pV1Pitch || i == pV2Pitch) { if (i == pLevel || i == pSSwing) continue; laneIds.push_back(i); laneTgt.addItem(u8(defs()[i].name), (int)laneIds.size() + 1); }
    laneTgt.onChange = [this] { if (steps.lane < 0) return; const int k = laneTgt.getSelectedId() - 2; auto& q = proc.engine.seq; const int t = k >= 0 ? laneIds[(size_t)k] : -1; if (t == q.lane[steps.lane]) return; q.lane[steps.lane] = t; if (t >= 0) { const auto& d = defs()[t]; const float v = (proc.apvts.getRawParameterValue(d.id)->load() - d.lo) / (d.hi - d.lo); for (auto& f : q.lval[steps.lane]) f = v; } steps.repaint(); };
    smooth.onClick = [this] { if (steps.lane >= 0) { auto& s = proc.engine.seq.laneSmooth[steps.lane]; s = s ? 0 : 1; } };
    rec.onClick = [this] { auto& r = proc.engine.recStep; r = r.load() >= 0 ? -1 : 0; if (r.load() >= 0) setLane(-1); };
    rest.onClick = [this] { auto& r = proc.engine.recStep; const int s = r.load(); if (s >= 0) { proc.engine.seq.clearStep(s); r = (s + 1) % juce::jmax(1, juce::roundToInt(proc.apvts.getRawParameterValue("slen")->load())); } };
    clear.onClick = [this] { auto& q = proc.engine.seq; if (steps.lane < 0) for (int i = 0; i < STEPS; ++i) { q.clearStep(i); q.on[i] = 1; } else for (auto& f : q.lval[steps.lane]) f = .5f; steps.repaint(); };
    steps.setBounds(412, y + 88, 796, 146); page.addAndMakeVisible(steps);

    // Kopfzeile
    for (auto* b : { &prev, &next, &name, &save, &import }) page.addAndMakeVisible(*b);
    name.setName("preset"); prev.setBounds(262, 22, 30, 34); name.setBounds(296, 22, 290, 34); next.setBounds(590, 22, 30, 34); save.setBounds(628, 22, 84, 34); import.setBounds(718, 22, 72, 34);
    prev.onClick = [this] { proc.step(-1); }; next.onClick = [this] { proc.step(1); }; name.onClick = [this] { presetMenu(); }; save.onClick = [this] { saveDialog(); }; import.onClick = [this] { doImport(); };
    scope.setBounds(806, 14, 414, 78); page.addAndMakeVisible(scope); page.addChildComponent(nameEdit); nameEdit.setBounds(name.getBounds()); nameEdit.setFont(look.font(18)); nameEdit.setIndents(10, 6);
    nameEdit.onReturnKey = [this] { const auto t = nameEdit.getText().trim(); nameEdit.setVisible(false); if (t.isNotEmpty()) { proc.saveUser(t); say("Gespeichert: " + t); } }; nameEdit.onEscapeKey = [this] { nameEdit.setVisible(false); }; nameEdit.onFocusLost = nameEdit.onEscapeKey;

    kb.setBounds(20, H - 72, 1200, 64); kb.setAvailableRange(24, 96); kb.setKeyWidth(1200.f / 43.f); kb.setScrollButtonsVisible(false); kb.setOctaveForMiddleC(3); kb.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, light); kb.setColour(juce::MidiKeyboardComponent::blackNoteColourId, ink); kb.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, voice[0].withAlpha(.8f)); kb.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, voice[1].withAlpha(.4f)); kb.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, soft); kb.setColour(juce::MidiKeyboardComponent::textLabelColourId, soft); page.addAndMakeVisible(kb);
    setLane(-1); timerCallback(); startTimerHz(30);
    setResizable(true, true); getConstrainer()->setFixedAspectRatio((double)W / H); setResizeLimits(W * 6 / 10, H * 6 / 10, W * 2, H * 2); setSize(W * 9 / 10, H * 9 / 10);
}
VierklangEditor::~VierklangEditor() { proc.engine.recStep = -1; stopTimer(); setLookAndFeel(nullptr); }
void VierklangEditor::paint(juce::Graphics& g) { g.fillAll(ground); }
void VierklangEditor::resized() { page.setTransform(juce::AffineTransform::scale((float)getWidth() / (float)W)); }

void VierklangEditor::Page::paint(juce::Graphics& g)
{
    auto& lf = e.look; g.fillAll(ground);
    g.setColour(ink); g.setFont(lf.font(31, true).withExtraKerningFactor(.02f)); g.drawText("VIERKLANG", 20, 18, 230, 34, juce::Justification::centredLeft);
    for (int i = 0; i < 4; ++i) { g.setColour(voice[i]); g.fillRect(21 + i * 48, 56, 45, 5); }        // vier Stimmen
    g.setFont(lf.font(13)); g.setColour(e.msgTicks > 0 ? ink : soft); g.drawFittedText(e.msgTicks > 0 ? e.message : e.proc.patchGroup, 298, 60, 490, 20, juce::Justification::centredLeft, 1);
    for (auto& s : e.secs) {
        g.setColour(panel); g.fillRoundedRectangle(s.r.toFloat(), 5); g.setColour(s.c); g.fillRect(s.r.getX() + 12, s.r.getY() + 13, 9, 9);
        g.setColour(ink); g.setFont(lf.font(15, true)); g.drawText(s.name, s.r.getX() + 27, s.r.getY() + 7, s.r.getWidth() - 34, 20, juce::Justification::centredLeft);
    }
    g.setFont(lf.font(12.5f)); g.setColour(soft); for (auto& c : e.caps) g.drawFittedText(c.t, c.r, juce::Justification::centred, 1, .8f);
}
void VierklangEditor::setLane(int l)
{
    steps.lane = l; for (int i = 0; i < 5; ++i) tabs[i].setToggleState(i == l + 1, juce::dontSendNotification);
    laneTgt.setVisible(l >= 0); smooth.setVisible(l >= 0);
    if (l >= 0) { int id = 1; for (size_t i = 0; i < laneIds.size(); ++i) if (laneIds[i] == proc.engine.seq.lane[l]) id = (int)i + 2; laneTgt.setSelectedId(id, juce::dontSendNotification); }
    steps.repaint();
}
void VierklangEditor::say(const juce::String& m) { message = m; msgTicks = 150; page.repaint(290, 56, 500, 30); }
void VierklangEditor::timerCallback()
{
    scope.repaint(); steps.repaint(); for (auto* k : knobs) k->refresh();
    if (msgTicks > 0 && --msgTicks == 0) page.repaint(290, 56, 500, 30);
    const int t = juce::roundToInt(proc.apvts.getRawParameterValue("mtype")->load()); if (t != lastType) { lastType = t; by[pMNoise]->setVisible(t == 0); by[pMVpm]->setVisible(t == 1); by[pMWave]->setVisible(t == 2); }
    for (int i : { (int)pVDepth, (int)pLRate, (int)pDTime }) by[i]->repaint();
    const bool r = proc.engine.recStep.load() >= 0; rec.setToggleState(r, juce::dontSendNotification); rest.setEnabled(r); rest.setAlpha(r ? 1.f : .5f); if (steps.lane >= 0) smooth.setToggleState(proc.engine.seq.laneSmooth[steps.lane] != 0, juce::dontSendNotification);
    const int s = proc.patchSerial.load(); if (s != serial) { serial = s; name.setButtonText(proc.patchName); page.repaint(290, 56, 500, 30); setLane(steps.lane); }
}
void VierklangEditor::presetMenu()
{
    juce::PopupMenu m; m.addSectionHeader("Werksbank"); for (int c = 0; c < 8; ++c) { juce::PopupMenu s; for (int i = 0; i < 16; ++i) s.addItem(1 + c * 16 + i, proc.getProgramName(c * 16 + i), true, proc.getCurrentProgram() == c * 16 + i); m.addSubMenu(u8(kCats[c]), s); }
    const auto l = proc.listUser(); if (!l.isEmpty()) { m.addSeparator(); m.addSectionHeader("Meine Bibliothek"); juce::StringArray gs; for (auto& u : l) gs.addIfNotAlreadyThere(u.group); for (auto& g : gs) { juce::PopupMenu s; for (int i = 0; i < l.size(); ++i) if (l[i].group == g) s.addItem(1000 + i, l[i].name); m.addSubMenu(g, s); } }
    m.addSeparator(); m.addItem(500, "Neutraler Startklang"); m.addItem(501, u8("Presetordner öffnen"));
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(name).withParentComponent(this), [this, l](int r) {
        if (r >= 1 && r <= 128) proc.loadPatch(factory(r - 1), r - 1); else if (r == 500) proc.loadPatch(Patch(), -1); else if (r == 501) { VierklangProcessor::userDir().createDirectory(); VierklangProcessor::userDir().revealToUser(); } else if (r >= 1000 && r - 1000 < l.size()) proc.loadUser(l[r - 1000].file); });
}
void VierklangEditor::saveDialog() { nameEdit.setText(proc.patchName, false); nameEdit.setVisible(true); nameEdit.toFront(true); nameEdit.grabKeyboardFocus(); nameEdit.selectAll(); say(u8("Namen eingeben und Enter drücken")); }
void VierklangEditor::doImport()
{
    chooser = std::make_unique<juce::FileChooser>(u8("Klänge importieren"), juce::File(), "*.mnlgxdprog;*.mnlgxdlib;*.vierklang;*.prog_bin");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this](const juce::FileChooser& c) { juce::StringArray f; for (auto& r : c.getResults()) f.add(r.getFullPathName()); if (!f.isEmpty()) say(proc.importFiles(f)); });
}
