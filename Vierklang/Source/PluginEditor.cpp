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
    const float a = a0 + pos * (a1 - a0); const bool bip = s.getMinimum() < 0; const float z = bip ? a0 + (float)(-s.getMinimum() / (s.getMaximum() - s.getMinimum())) * (a1 - a0) : a0, th = juce::jmax(3.f, r * 0.13f);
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
    const bool big = b.getName() == "preset" || b.getName() == "pattern"; g.setFont(font(big ? 19.f : 13.f, big)); g.setColour(ink); g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(big ? 12 : 3, 0), big ? juce::Justification::centredLeft : juce::Justification::centred, 1, .8f);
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
        case pGain: return (v > 0.049f ? "+" : "") + juce::String(v, 1) + " dB";
        case pMTune: return (v > 0 ? "+" : "") + juce::String((int)v) + " st";
        case pOct: case pTrans: return (v > 0 ? "+" : "") + juce::String((int)v);
        case pBend: case pSLen: return juce::String((int)v);
        case pBpm: { const double h = proc.hostBpm.load(); if (par(pSMode) < .5f && h > 0) return "DAW " + juce::String(h, std::abs(h - std::round(h)) < .05 ? 0 : 1); return juce::String((int)v) + " BPM"; }
        case pCut: { const float h = 16.f * std::exp2(10.2f * v); return h < 1000 ? juce::String((int)h) + " Hz" : juce::String(h / 1000, 1) + " kHz"; }
        case pLRate: return par(pLMode) > 1.5f ? juce::String(bars[juce::jmin(15, (int)(v * 15.999f))]) : juce::String(0.05f * std::pow(600.f, v), 2) + " Hz";
        case pDTime: return par(pDSync) > .5f ? juce::String(dl[juce::jmin(11, (int)(v * 11.999f))]) : sec(0.002f * std::pow(700.f, v));
        case pVDepth: { const int m = juce::roundToInt(par(pVMode)); if (m == 0) return v < .25f ? juce::String("Poly") : juce::String("Duo ") + juce::String(juce::roundToInt((v - .25f) / .75f * 50)) + " ct"; if (m == 1) return juce::String(juce::roundToInt(v * 50)) + " ct"; return u8(m == 2 ? kChordNames[juce::jmin(13, (int)(v * 13.999f))] : kArpNames[juce::jmin(12, (int)(v * 12.999f))]); }
        case pSRes: return juce::StringArray::fromTokens(u8(defs()[id].choices), "|", "")[(int)v];
        case pSGate: return juce::String(juce::roundToInt((v <= .5f ? .1f + 1.8f * v : 2 * v) * 100)) + " %";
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

static juce::String noteName(int n) { return juce::MidiMessage::getMidiNoteName(n, true, true, 3); }
static bool isBlack(int n) { return juce::MidiMessage::isMidiNoteBlack(n); }

void Mini::paint(juce::Graphics& g)                                // Vorschau auf der Klangseite
{
    auto& q = proc.engine.seq; auto b = getLocalBounds().toFloat(); g.setColour(well); g.fillRoundedRectangle(b, 4); int lo = 127, hi = 0; const int play = proc.engine.uiStep.load();
    for (int s = 0; s < STEPS; ++s) for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) { lo = juce::jmin(lo, (int)q.note[s][k]); hi = juce::jmax(hi, (int)q.note[s][k]); }
    const float w = b.getWidth() / 16.f, sp = (float)juce::jmax(12, hi - lo + 2);
    for (int s = 0; s < STEPS; ++s) { g.setColour(juce::Colours::white.withAlpha(s == play ? .2f : .05f)); g.fillRect(w * (float)s + 1.5f, 3.f, w - 3, b.getHeight() - 6);
        for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) { g.setColour(voice[s / 4].brighter(.15f).withAlpha(q.on[s] ? 1.f : .3f)); g.fillRoundedRectangle(w * (float)s + 1.5f, 8 + (b.getHeight() - 24) * (1.f - ((float)q.note[s][k] - (float)lo + .5f) / sp), juce::jmax(4.f, (w - 3) * (float)q.gate[s][k] * .01f), 6, 2); } }
}

void Steps::fit()
{
    auto& q = proc.engine.seq; int lo = 999, hi = 0; for (int s = 0; s < STEPS; ++s) for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) { lo = juce::jmin(lo, (int)q.note[s][k]); hi = juce::jmax(hi, (int)q.note[s][k]); }
    if (lo > 900) return; ROWS = 24; low = lo / 12 * 12; if (hi > low + 23) low = lo;
    if (hi > low + 23) { ROWS = 38; low = juce::jmax(12, juce::jmin(lo, hi - 37)); if (hi < low + 36) --low; }
}
void Steps::paint(juce::Graphics& g)
{
    auto& lf = static_cast<Look&>(getLookAndFeel()); auto& q = proc.engine.seq; const float w = colW(), rh = rowH(), R = (float)rollH(); const int play = proc.engine.uiStep.load(), rs = proc.engine.recStep.load(), len = juce::roundToInt(proc.apvts.getRawParameterValue("slen")->load());
    g.setColour(well); g.fillRoundedRectangle(0, 0, (float)getWidth(), R, 4);
    if (lane < 0) for (int i = 0; i < ROWS; ++i) {                  // Tastenspalte und Halbtonzeilen
        const int n = low + ROWS - 1 - i; const float y = (float)i * rh; const bool bl = isBlack(n); g.setColour(bl ? ink.brighter(.12f) : light); g.fillRect(0.f, y, (float)GUT - 3, rh - 1);
        g.setColour(bl ? ground : ink); g.setFont(lf.font(juce::jmin(12.5f, rh - 1.f), n % 12 == 0)); g.drawText(noteName(n), juce::Rectangle<float>(0, y, (float)GUT - 3, rh), juce::Justification::centred);
        const bool lockOn = proc.apvts.getRawParameterValue("scon")->load() > .5f; const int rt = (int)proc.apvts.getRawParameterValue("scroot")->load(), mask = scaleMask(rt, (int)proc.apvts.getRawParameterValue("scale")->load());
        if (lockOn ? !(mask >> (n % 12) & 1) : bl) { g.setColour(juce::Colours::black.withAlpha(lockOn ? .6f : .28f)); g.fillRect((float)GUT, y, (float)(getWidth() - GUT), rh); } if (lockOn && n % 12 == rt) { g.setColour(voice[2].withAlpha(.28f)); g.fillRect((float)GUT, y, (float)(getWidth() - GUT), rh); } g.setColour(juce::Colours::white.withAlpha(n % 12 == 0 ? .28f : .06f)); g.fillRect((float)GUT, y + rh - 1, (float)(getWidth() - GUT), 1.f);
    }
    for (int s = 0; s < 16; ++s) {
        const auto c = voice[s / 4]; const float x = (float)GUT + w * (float)s; const bool in = s < len, on = q.on[s] && in;
        g.setColour(juce::Colours::white.withAlpha(s == play ? .22f : s == rs ? .2f : in ? ((s / 4) % 2 ? .10f : .06f) : .015f)); g.fillRect(x + 1.5f, 0.f, w - 3, R); if (s % 4 == 0) { g.setColour(juce::Colours::white.withAlpha(.3f)); g.fillRect(x - .5f, 0.f, 1.f, R); }
        int gt = 0, up = 0, dn = 0;
        if (lane >= 0) { g.setColour(voice[lane].withAlpha(q.lane[lane] >= 0 && in ? .95f : .25f)); const float h = juce::jmax(3.f, (R - 4) * q.lval[lane][s]); g.fillRect(x + 1.5f, R - 2 - h, w - 3, h); }
        for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) {
            const int n = q.note[s][k], G = q.gate[s][k]; gt = juce::jmax(gt, G); if (lane >= 0) continue; if (n > low + ROWS - 1) { ++up; continue; } if (n < low) { ++dn; continue; }
            g.setColour(c.brighter(.1f).withAlpha(on ? .6f + .4f * (float)q.vel[s][k] / 127.f : .25f)); g.fillRoundedRectangle(x + 1.5f, (float)(low + ROWS - 1 - n) * rh + 1, juce::jmax(6.f, G >= TIE ? w + .5f : (w - 3) * (float)G * .01f), rh - 3, 2); if (G < TIE) { g.setColour(light.withAlpha(.75f)); g.fillRect(x + 1.5f + juce::jmax(6.f, (w - 3) * (float)G * .01f) - 4, (float)(low + ROWS - 1 - n) * rh + 4, 2.f, rh - 9); }
        }
        g.setColour(light); g.setFont(lf.font(13, true)); if (up) g.drawText("+" + juce::String(up) + " above", juce::Rectangle<float>(x, 2, w, 16), juce::Justification::centred); if (dn) g.drawText("+" + juce::String(dn) + " below", juce::Rectangle<float>(x, R - 18, w, 16), juce::Justification::centred);
        g.setColour(ink); g.setFont(lf.font(13, true)); g.drawFittedText(u8(chordName(q, s).c_str()), juce::Rectangle<float>(x, R + 1, w, 18).toNearestInt(), juce::Justification::centred, 1, .7f);
        const juce::Rectangle<float> btn(x + 1.5f, R + 21, w - 3, 26); g.setColour(on ? c : light.withAlpha(in ? 1.f : .4f)); g.fillRoundedRectangle(btn, 3); g.setColour(on ? (s / 4 == 1 ? ink : light) : ink.withAlpha(in ? 1.f : .4f)); g.drawText(juce::String(s + 1), btn, juce::Justification::centred);
        const juce::Rectangle<float> gb(x + 1.5f, R + 51, w - 3, 13); g.setColour(ink.withAlpha(.15f)); g.fillRect(gb); g.setColour(gt >= TIE ? c : ink.withAlpha(.8f)); g.fillRect(gb.withWidth(gb.getWidth() * (float)gt * .01f));
    }
    g.setColour(ink); g.setFont(lf.font(12.5f)); g.drawText("Step", 0, rollH() + 21, GUT - 3, 26, juce::Justification::centred); g.drawText("Length", 0, rollH() + 49, GUT - 3, 17, juce::Justification::centred);
    if (lane >= 0 && q.lane[lane] < 0) { g.setColour(light); g.setFont(lf.font(17)); g.drawText(u8("Pick a target for this lane above, then draw values"), getLocalBounds().withTrimmedBottom(STRIP), juce::Justification::centred); }
}
std::vector<int> Steps::shape(int n) const
{
    const bool on = proc.apvts.getRawParameterValue("scon")->load() > .5f; const int rt = (int)proc.apvts.getRawParameterValue("scroot")->load(), sc = (int)proc.apvts.getRawParameterValue("scale")->load(); auto q = [&](int x) { return on ? snapNote(x, rt, sc) : x; };
    if (chord < 0) return { q(n) }; int o[5]; const int c = chordNotes(chord, q(n), inv, o); std::vector<int> v; for (int i = 0; i < c; ++i) { const int x = q(o[i]); if (x < 128 && std::find(v.begin(), v.end(), x) == v.end()) v.push_back(x); } return v;
}
void Steps::ping(const std::vector<int>& v)                         // kurz vorhören, solange die Sequenz steht
{
    if (proc.apvts.getRawParameterValue("srun")->load() > .5f || proc.engine.recStep.load() >= 0) return;
    timerCallback(); sounding = v; for (int n : v) proc.keys.noteOn(1, n, .7f); startTimer(260);
}
void Steps::stretch(float end)                                     // angefasste Noten bis Position "end" (in Steps) ziehen
{
    auto& q = proc.engine.seq; q = before;
    for (auto& d : dn) removeNote(q, d.s, d.n);
    if (chord >= 0 && !existed) { const int last = juce::jmin(15, (int)std::ceil(end - 1e-4f) - 1); for (int s = dn[0].s; s <= juce::jmax(last, dn[0].s); ++s) for (int k = 0; k < POLY; ++k) if (q.vel[s][k]) removeNote(q, s, q.note[s][k]); }
    for (auto& d : dn) { setNote(q, d.s, d.n, d.vel, juce::jmax(.25f, end - (float)d.s)); q.on[d.s] = 1; }
    proc.edited(); repaint();
}
void Steps::mouseDown(const juce::MouseEvent& e)
{
    auto& q = proc.engine.seq; col = colAt(e.x); moved = false; dn.clear(); before = q;
    if (e.y < rollH()) {
        if (lane >= 0) { part = 3; mouseDrag(e); return; }
        dragNote = low + ROWS - 1 - juce::jlimit(0, ROWS - 1, (int)((float)e.y / rowH())); if (e.x < GUT) { part = -1; ping({ dragNote }); return; }
        part = 0; existed = findNote(q, col, dragNote) >= 0;
        if (existed) {                                              // vorhandene Note: ziehen ändert die Länge, Klick löscht. Im Akkordmodus der ganze Akkord
            for (int k = 0; k < POLY; ++k) if (q.vel[col][k] && (chord >= 0 || q.note[col][k] == dragNote)) dn.push_back({ chainStart(q, col, q.note[col][k]), (int)q.note[col][k], (int)q.vel[col][k] });
            if (e.mods.isRightButtonDown() || e.mods.isAltDown()) mouseUp(e);
        } else if (!e.mods.isRightButtonDown()) { const auto v = shape(dragNote); for (int n : v) dn.push_back({ col, n, 100 }); stretch((float)col + newLen); ping(v); } else part = -1;
        return;
    }
    if (e.y < rollH() + 49) { part = 1; setOn = !q.on[col]; mouseDrag(e); return; }
    part = 2; existed = true; for (int k = 0; k < POLY; ++k) if (q.vel[col][k]) dn.push_back({ chainStart(q, col, q.note[col][k]), (int)q.note[col][k], (int)q.vel[col][k] });
    mouseDrag(e);
}
void Steps::mouseDrag(const juce::MouseEvent& e)
{
    auto& q = proc.engine.seq; const int c = colAt(e.x); const float x = juce::jlimit(0.f, 16.f, (float)(e.x - GUT) / colW());
    if ((part == 0 && (moved || std::abs(e.getDistanceFromDragStartX()) > 5)) || part == 2) { moved = true; if (!dn.empty()) stretch(std::round(x * 4.f) / 4.f); }
    else if (part == 1) { q.on[c] = setOn ? 1 : 0; proc.edited(); }
    else if (part == 3 && q.lane[lane] >= 0) q.lval[lane][c] = juce::jlimit(0.f, 1.f, 1.f - ((float)e.y - 2) / (float)(rollH() - 4));
    repaint();
}
void Steps::mouseUp(const juce::MouseEvent&)
{
    if (part == 0 && existed && !moved) { for (auto& d : dn) removeNote(proc.engine.seq, d.s, d.n); proc.edited(); }
    part = -1; dn.clear(); repaint();
}
void Steps::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& d) { wheelAcc += d.deltaY * 12.f; const int n = (int)wheelAcc; if (n) { wheelAcc -= (float)n; low = juce::jlimit(12, 103, low + n); repaint(); } }
} // namespace ui

// ==================================================================== Editor
using namespace ui;
VierklangEditor::VierklangEditor(VierklangProcessor& p) : AudioProcessorEditor(p), proc(p), page(*this), scope(p), mini(p), steps(p), kb(p.keys, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel(&look); addAndMakeVisible(page); page.setSize(W, H);
    auto add = [&](std::unique_ptr<juce::Component> c, juce::Rectangle<int> r, int id) { c->setBounds(r); page.addAndMakeVisible(*c); by[id] = c.get(); perView.push_back({ c.get(), view }); items.push_back(std::move(c)); };
    auto knob = [&](int id, const char* l, juce::Colour c, int x, int y, int s, bool always = false) { auto k = std::make_unique<ui::Knob>(p, id, l, c); knobs.push_back(k.get()); k->always = always; const int m = always && s < 50 ? 16 : 0; add(std::move(k), { x - m, y, s + 2 * m, s + (always ? 30 : 16) }, id); };
    auto seg = [&](int id, juce::StringArray s, juce::Colour c, int x, int y, int w, int h = 24) { add(std::make_unique<Seg>(p, id, std::move(s), c), { x, y, w, h }, id); };
    auto combo = [&](int id, int x, int y, int w) { add(std::make_unique<Combo>(p, id), { x, y, w, 24 }, id); };
    auto sec = [&](int x, int y, int w, int h, const char* n, juce::Colour c) { secs.push_back({ { x, y, w, h }, u8(n), c, view }); };
    auto cap = [&](int x, int y, int w, const char* t) { caps.push_back({ { x, y, w, 14 }, u8(t), view }); };
    auto die = [&](int m, juce::Colour c, int x, int y, int w = 18, int h = 18) { auto d = std::make_unique<ui::Die>(c, u8(rndName(m))); d->onClick = [this, m] { roll(m); }; add(std::move(d), { x, y, w, h }, 1000 + m); };
    const auto A = voice[0], B = voice[1], C = voice[2], D = voice[3]; const juce::StringArray waves { "~p", "~d", "~s" }, oct { "16'", "8'", "4'", "2'" };

    // Reihe 1: Klangquellen -> Mixer -> Filter
    int y = 104; const int h1 = 222;
    sec(20, y, 176, h1, "VCO 1", A); die(rVco1, A, 170, y + 8); seg(pV1Wave, waves, A, 32, y + 36, 152, 28); seg(pV1Oct, oct, A, 32, y + 74, 152); knob(pV1Pitch, "Pitch", A, 34, y + 114, 70, true); knob(pV1Shape, "Shape", A, 112, y + 114, 70, true);
    sec(204, y, 176, h1, "VCO 2", B); die(rVco2, B, 354, y + 8); seg(pV2Wave, waves, B, 216, y + 36, 152, 28); seg(pV2Oct, oct, B, 216, y + 74, 152); knob(pV2Pitch, "Pitch", B, 218, y + 114, 70, true); knob(pV2Shape, "Shape", B, 296, y + 114, 70, true);
    sec(388, y, 100, h1, "X-Mod", B); die(rXmod, B, 462, y + 8); seg(pSync, { "Sync" }, B, 400, y + 36, 76); seg(pRing, { "Ring" }, B, 400, y + 66, 76); knob(pXmod, "Cross Mod", B, 403, y + 114, 70, true);
    sec(496, y, 252, h1, "Multi", C); die(rMulti, C, 722, y + 8); seg(pMType, { "Noise", "FM", "Digital" }, C, 508, y + 36, 228); combo(pMNoise, 508, y + 68, 228); combo(pMVpm, 508, y + 68, 228); combo(pMWave, 508, y + 68, 228);
    knob(pMShape, "Shape", C, 508, y + 114, 70, true); knob(pMShift, "Alt", C, 586, y + 114, 70, true); seg(pMOct, oct, C, 656, y + 118, 84, 22); seg(pMRoute, { "pre", "post" }, C, 656, y + 166, 84, 22); cap(656, y + 142, 84, "Octave"); cap(656, y + 190, 84, "Filter");
    sec(756, y, 96, h1, "Mixer", D); die(rMixer, D, 827, y + 8); knob(pMix1, "VCO 1", A, 780, y + 32, 46); knob(pMix2, "VCO 2", B, 780, y + 94, 46); knob(pMix3, "Multi", C, 780, y + 156, 46);
    sec(860, y, 360, h1, "Filter", D); seg(pFType, { "LP", "BP", "HP", "Notch" }, D, 934, y + 8, 250); die(rFilter, D, 1194, y + 8); knob(pCut, "Cutoff", D, 874, y + 46, 124, true); knob(pRes, "Resonance", D, 1012, y + 62, 92, true); seg(pDrive, { "0", "50", "100" }, D, 1118, y + 48, 90); cap(1118, y + 74, 90, "Drive %"); seg(pKtrk, { "0", "50", "100" }, D, 1118, y + 98, 90); cap(1118, y + 124, 90, "Keytrack %"); knob(pCVel, "Velocity", D, 1138, y + 146, 48);

    // Reihe 2: Modulation -> Effekte
    y += h1 + 8; const int h2 = 200;
    sec(20, y, 250, h2, "Amp Envelope", A); die(rAmp, A, 244, y + 8); int x = 28; for (auto k : { std::pair<int, const char*>{ pAA, "Attack" }, { pAD, "Decay" }, { pAS, "Sustain" }, { pAR, "Release" } }) { knob(k.first, k.second, A, x, y + 40, 56); x += 59; } knob(pAVel, "Velocity", A, 32, y + 124, 48); knob(pLevel, "Level", A, 92, y + 124, 48); seg(pVoices, { "4", "8" }, A, 160, y + 132, 94); cap(160, y + 158, 94, "Voices");
    sec(278, y, 190, h2, "Mod Envelope", B); die(rModEnv, B, 442, y + 8); x = 286; for (auto k : { std::pair<int, const char*>{ pEA, "Attack" }, { pED, "Decay" }, { pEInt, "Amount" } }) { knob(k.first, k.second, B, x, y + 40, 56); x += 59; } seg(pETgt, { "Cutoff", "Pitch 2", "Pitch" }, B, 290, y + 132, 166); cap(290, y + 158, 166, "Target");
    sec(476, y, 272, h2, "LFO", C); die(rLfo, C, 722, y + 8); seg(pLWave, waves, C, 488, y + 36, 112); seg(pLMode, { "1x", "Free", "BPM" }, C, 488, y + 66, 112); knob(pLRate, "Rate", C, 608, y + 34, 60); knob(pLInt, "Amount", C, 676, y + 34, 60); seg(pLTgt, { "Cutoff", "Shape", "Pitch" }, C, 488, y + 124, 144); cap(488, y + 150, 144, "Target"); combo(pLOsc, 640, y + 124, 96); cap(640, y + 150, 96, "Oscillator"); seg(pLKey, { "Key Sync" }, C, 488, y + 168, 118, 22); seg(pLVoice, { "Per Voice" }, C, 618, y + 168, 118, 22);
    sec(756, y, 464, h2, "Effects", D); die(gEffects, D, 1194, y + 8); die(rModFx, A, 881, y + 39); die(rDelay, B, 1035, y + 39); die(rReverb, C, 1189, y + 39); const int fx[3] = { 768, 922, 1076 };
    seg(pMFOn, { "Modulation" }, A, fx[0], y + 36, 108); combo(pMFType, fx[0], y + 66, 132); combo(pMFSub, fx[0], y + 96, 132); knob(pMFRate, "Rate", A, fx[0] + 12, y + 128, 48); knob(pMFDepth, "Depth", A, fx[0] + 72, y + 128, 48);
    seg(pDOn, { "Delay" }, B, fx[1], y + 36, 108); combo(pDType, fx[1], y + 66, 132); seg(pDSync, { "Tempo Sync" }, B, fx[1], y + 96, 132); knob(pDTime, "Time", B, fx[1] - 2, y + 128, 45); knob(pDDepth, "Depth", B, fx[1] + 43, y + 128, 45); knob(pDMix, "Mix", B, fx[1] + 89, y + 128, 45);
    seg(pROn, { "Reverb" }, C, fx[2], y + 36, 108); combo(pRType, fx[2], y + 66, 132); knob(pRTime, "Time", C, fx[2] - 2, y + 128, 45); knob(pRDepth, "Depth", C, fx[2] + 43, y + 128, 45); knob(pRMix, "Mix", C, fx[2] + 89, y + 128, 45);

    // Reihe 3: Spielweise und Sequencer
    y += h2 + 8; const int h3 = 244;
    sec(20, y, 372, h3, "Performance", A); die(rPerf, A, 366, y + 8); seg(pVMode, { "Poly", "Unison", "Chord", "Arp" }, A, 32, y + 36, 236); seg(pLatch, { "Latch" }, A, 276, y + 36, 50); seg(pLegato, { "Leg." }, A, 332, y + 36, 48);
    knob(pVDepth, "Mode Depth", A, 36, y + 70, 70, true); x = 124; for (auto k : { std::pair<int, const char*>{ pGlide, "Glide" }, { pDrift, "Drift" }, { pBend, "Bend" }, { pWAmt, "Mod Wheel" } }) { knob(k.first, k.second, k.first == pWAmt ? C : A, x, y + 76, 50); x += 66; }
    x = 124; combo(pArpRate, 32, y + 184, 78); cap(32, y + 210, 78, "Arp Rate"); for (auto k : { std::pair<int, const char*>{ pArpGate, "Arp Gate" }, { pOct, "Octave" }, { pTrans, "Transp." }, { pTune, "Fine" } }) { knob(k.first, k.second, A, x, y + 150, 50); x += 66; }
    combo(pWTgt, 276, y + 216, 104); cap(178, y + 221, 94, "Wheel Target:");
    auto put = [&](juce::Component& c, int px, int py, int w, int h) { c.setBounds(px, py, w, h); page.addAndMakeVisible(c); perView.push_back({ &c, view }); };
    sec(400, y, 820, h3, "Sequence", B); die(gSequencer, B, 1194, y + 8); put(mini, 412, y + 40, 796, h3 - 52); mini.onClick = [this] { setView(1); };

    // Seite 2: Sequencer über die ganze Fläche
    view = 1; y = 104; sec(20, y, 1200, 692, "Sequencer", B);
    put(play, 132, y + 8, 92, 32); put(pause, 230, y + 8, 92, 32); put(restart, 328, y + 8, 84, 32); seg(pSMode, { "Host", "Free", "Key" }, B, 424, y + 12, 170);
    put(patPrev, 612, y + 8, 30, 32); put(patName, 646, y + 8, 262, 32); put(patNext, 912, y + 8, 30, 32); put(patSave, 948, y + 8, 80, 32); put(rec, 1040, y + 12, 84, 24); put(rest, 1130, y + 12, 78, 24);
    for (int i = 0; i < 5; ++i) { tabs[i].setButtonText(i ? "Lane " + juce::String(i) : "Notes"); put(tabs[i], 32 + i * 57, y + 64, 54, 26); tabs[i].setColour(juce::TextButton::buttonOnColourId, i ? voice[i - 1] : B); tabs[i].onClick = [this, i] { setLane(i - 1); }; }
    { auto d = std::make_unique<ui::Die>(B, "Current Page"); d->onClick = [this] { roll(steps.lane < 0 ? (int)rNotes : rLane1 + steps.lane); }; add(std::move(d), { 320, y + 66, 22, 22 }, 1100); }
    put(chordBox, 352, y + 64, 134, 26); put(invBox, 490, y + 64, 108, 26); put(lenBox, 602, y + 64, 86, 26); put(octDn, 696, y + 64, 26, 26); put(octUp, 725, y + 64, 26, 26); put(clear, 757, y + 64, 56, 26); cap(352, y + 93, 134, "Input"); cap(490, y + 93, 108, "Inversion"); cap(602, y + 93, 86, "New Note"); cap(692, y + 93, 64, "Octave");
    x = 830; for (auto k : { std::pair<int, const char*>{ pSRes, "Step Length" }, { pSLen, "Steps" }, { pSGate, "Note Length" }, { pSSwing, "Swing" }, { pBpm, "Tempo" } }) { knob(k.first, k.second, B, x, y + 44, 42, true); x += 78; }
    put(steps, 32, y + 124, 1176, 558); put(laneTgt, 356, y + 64, 210, 26); put(smooth, 574, y + 64, 80, 26); view = 0;
    rec.setColour(juce::TextButton::buttonOnColourId, A); smooth.setColour(juce::TextButton::buttonOnColourId, B); play.setColour(juce::TextButton::buttonOnColourId, C); play.setButtonText("Play"); pause.setButtonText("Pause"); restart.setButtonText("Restart"); patName.setName("pattern");
    auto run = [this](bool on) { auto* q = proc.apvts.getParameter("srun"); q->beginChangeGesture(); q->setValueNotifyingHost(on ? 1.f : 0.f); q->endChangeGesture(); proc.engine.recStep = -1; proc.engine.audition = on; const int m = juce::roundToInt(proc.apvts.getRawParameterValue("smode")->load());
        say(!on ? u8("Paused. Play continues from the same spot.") : m == 0 && !proc.hostPlaying ? u8("Running. Locks to the DAW clock once the DAW plays.") : m == 2 ? u8("Hold a key to run the sequence at that pitch.") : u8("Sequencer running.")); };
    play.onClick = [run] { run(true); }; pause.onClick = [run] { run(false); }; restart.onClick = [this] { proc.engine.restart = true; };
    patPrev.onClick = [this] { proc.stepPattern(-1); steps.fit(); }; patNext.onClick = [this] { proc.stepPattern(1); steps.fit(); }; patName.onClick = [this] { patternMenu(); }; patSave.onClick = [this] { startNaming(true); };
    chordBox.addItem("Single Note", 1); for (int i = 0; i < TOOLCHORDS; ++i) chordBox.addItem(u8(kTool[i].name), i + 2); chordBox.setSelectedId(1, juce::dontSendNotification); for (int i = 0; i < 4; ++i) invBox.addItem(i ? "Inversion " + juce::String(i) : juce::String("Root Position"), i + 1); invBox.setSelectedId(1, juce::dontSendNotification);
    chordBox.onChange = [this] { steps.chord = chordBox.getSelectedId() - 2; say(steps.chord < 0 ? u8("Click places a note, drag right to make it longer.") : u8("Click places the chord on this root, drag to make it longer.")); }; invBox.onChange = [this] { steps.inv = invBox.getSelectedId() - 1; };
    { static const float lens[8] = {.25f,.5f,1,2,3,4,8,16}; static const char* const ln[8] = {"1/4 Step","1/2 Step","1 Step","2 Steps","3 Steps","4 Steps","8 Steps","16 Steps"}; for (int i = 0; i < 8; ++i) lenBox.addItem(ln[i], i + 1); lenBox.setSelectedId(3, juce::dontSendNotification); lenBox.onChange = [this] { steps.newLen = lens[juce::jlimit(0, 7, lenBox.getSelectedId() - 1)]; }; }
    octDn.onClick = [this] { steps.low = juce::jmax(12, steps.low - 12); }; octUp.onClick = [this] { steps.low = juce::jmin(96, steps.low + 12); };
    laneTgt.addItem("No Target", 1); for (int i = 0; i < NUM_PARAMS; ++i) if (defs()[i].kind == vk::Knob || defs()[i].kind == vk::Bip || i == pV1Pitch || i == pV2Pitch) { if (i == pLevel || i == pSSwing || i == pSGate || i == pGain) continue; laneIds.push_back(i); laneTgt.addItem(u8(defs()[i].name), (int)laneIds.size() + 1); }
    laneTgt.onChange = [this] { if (steps.lane < 0) return; const int k = laneTgt.getSelectedId() - 2; auto& q = proc.engine.seq; const int t = k >= 0 ? laneIds[(size_t)k] : -1; if (t == q.lane[steps.lane]) return; q.lane[steps.lane] = t; if (t >= 0) { const auto& d = defs()[t]; const float v = (proc.apvts.getRawParameterValue(d.id)->load() - d.lo) / (d.hi - d.lo); for (auto& f : q.lval[steps.lane]) f = v; } steps.repaint(); };
    smooth.onClick = [this] { if (steps.lane >= 0) { auto& s = proc.engine.seq.laneSmooth[steps.lane]; s = s ? 0 : 1; } };
    rec.onClick = [this] { auto& r = proc.engine.recStep; r = r.load() >= 0 ? -1 : 0; if (r.load() >= 0) setLane(-1); };
    rest.onClick = [this] { auto& r = proc.engine.recStep; const int s = r.load(); if (s >= 0) { proc.engine.seq.clearStep(s); proc.edited(); r = (s + 1) % juce::jmax(1, juce::roundToInt(proc.apvts.getRawParameterValue("slen")->load())); } };
    clear.onClick = [this] { auto& q = proc.engine.seq; if (steps.lane < 0) { for (int i = 0; i < STEPS; ++i) { q.clearStep(i); q.on[i] = 1; } proc.edited(); } else for (auto& f : q.lval[steps.lane]) f = .5f; steps.repaint(); };

    // Kopfzeile
    for (auto* b : { &prev, &next, &name, &save, &import }) page.addAndMakeVisible(*b);
    name.setName("preset"); prev.setBounds(262, 22, 30, 34); name.setBounds(296, 22, 200, 34); next.setBounds(500, 22, 30, 34); save.setBounds(538, 22, 60, 34); import.setBounds(604, 22, 64, 34);
    undo.setButtonText("Undo"); redo.setButtonText("Redo"); undo.setBounds(682, 22, 60, 34); redo.setBounds(746, 22, 60, 34); viewTab[0].setButtonText("Sound"); viewTab[1].setButtonText("Sequencer"); viewTab[0].setBounds(508, 62, 58, 30); viewTab[1].setBounds(594, 62, 80, 30);
    view = 2; knob(pBpm, "Tempo", B, 824, 12, 46, true); topTempo = knobs.back(); knob(pMTune, "Master Tune", D, 898, 12, 46, true); knob(pGain, "Master Gain", A, 972, 12, 46, true);
    seg(pScOn, { "Scale" }, C, 262, 62, 54, 30); combo(pScRoot, 320, 62, 50); combo(pScale, 374, 62, 126); for (int id : { (int)pScRoot, (int)pScale }) by[id]->setSize(by[id]->getWidth(), 30);
    die(gSound, C, 568, 67, 20, 20); die(gSequencer, B, 676, 67, 20, 20); die(gGlobal, B, 1040, 54, 64, 34); static_cast<ui::Die*>(by[1000 + gGlobal])->setButtonText("Random"); view = 0;
    host.setBounds(1040, 14, 64, 34); bounce.setBounds(704, 62, 102, 30); bounce.setButtonText("Drag to DAW"); host.setColour(juce::TextButton::buttonOnColourId, C); page.addAndMakeVisible(host); page.addAndMakeVisible(bounce);
    host.onClick = [this] { const bool on = proc.apvts.getRawParameterValue("smode")->load() > .5f; auto put1 = [this](const char* id, float v) { auto* q = proc.apvts.getParameter(id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(v)); q->endChangeGesture(); };
        proc.engine.audition = false; proc.engine.recStep = -1; put1("smode", on ? 0.f : 1.f); if (on) put1("srun", 1.f); else if (!proc.hostPlaying) put1("srun", 0.f);
        say(!on ? u8("Own tempo, set with the knob.") : proc.hostBpm.load() <= 0 ? u8("No DAW clock found. The knob sets the tempo.") : proc.hostPlaying ? u8("Running in sync with the DAW.") : u8("Ready: starts and stops with the DAW.")); };
    bounce.prepare = [this] { proc.prepareBounce(); }; bounce.make = [this] { return doBounce(); }; bounce.menu = [this] { bounceMenu(); };
    for (auto* b : { &undo, &redo, &viewTab[0], &viewTab[1] }) page.addAndMakeVisible(*b); for (int i = 0; i < 2; ++i) { viewTab[i].setColour(juce::TextButton::buttonOnColourId, B); viewTab[i].onClick = [this, i] { setView(i); }; }
    undo.onClick = [this] { proc.travel(-1); steps.fit(); say("Undone"); }; redo.onClick = [this] { proc.travel(1); steps.fit(); say("Redone"); };
    prev.onClick = [this] { proc.step(-1); steps.fit(); }; next.onClick = [this] { proc.step(1); steps.fit(); }; name.onClick = [this] { presetMenu(); }; save.onClick = [this] { saveDialog(); }; import.onClick = [this] { doImport(); };
    scope.setBounds(1112, 14, 108, 78); page.addAndMakeVisible(scope); page.addChildComponent(nameEdit); nameEdit.setBounds(name.getBounds()); nameEdit.setFont(look.font(18)); nameEdit.setIndents(10, 6);
    nameEdit.onReturnKey = [this] { const auto t = nameEdit.getText().trim(); nameEdit.setVisible(false); if (t.isNotEmpty()) { if (namingPattern) { proc.saveUserPattern(t); say("Sequence saved: " + t); } else { proc.saveUser(t); say("Sound saved: " + t); } } }; nameEdit.onEscapeKey = [this] { nameEdit.setVisible(false); }; nameEdit.onFocusLost = nameEdit.onEscapeKey;

    kb.setBounds(20, H - 72, 1200, 64); kb.setAvailableRange(24, 96); kb.setKeyWidth(1200.f / 43.f); kb.setScrollButtonsVisible(false); kb.setOctaveForMiddleC(3); kb.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, light); kb.setColour(juce::MidiKeyboardComponent::blackNoteColourId, ink); kb.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, voice[0].withAlpha(.8f)); kb.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, voice[1].withAlpha(.4f)); kb.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, soft); kb.setColour(juce::MidiKeyboardComponent::textLabelColourId, soft); page.addAndMakeVisible(kb);
    page.addMouseListener(this, true); steps.fit(); setLane(-1); setView(0); timerCallback(); startTimerHz(30);
    setResizable(true, true); getConstrainer()->setFixedAspectRatio((double)W / H); setResizeLimits(W * 6 / 10, H * 6 / 10, W * 2, H * 2); setSize(W * 9 / 10, H * 9 / 10);
}
VierklangEditor::~VierklangEditor() { page.removeMouseListener(this); proc.engine.recStep = -1; stopTimer(); setLookAndFeel(nullptr); }
void VierklangEditor::paint(juce::Graphics& g) { g.fillAll(ground); }
void VierklangEditor::resized() { page.setTransform(juce::AffineTransform::scale((float)getWidth() / (float)W)); }

void VierklangEditor::Page::paint(juce::Graphics& g)
{
    auto& lf = e.look; g.fillAll(ground);
    g.setColour(ink); g.setFont(lf.font(31, true).withExtraKerningFactor(.02f)); g.drawText("VIERKLANG", 20, 18, 230, 34, juce::Justification::centredLeft);
    for (int i = 0; i < 4; ++i) { g.setColour(voice[i]); g.fillRect(21 + i * 48, 56, 45, 5); }        // vier Stimmen
    g.setFont(lf.font(12.5f)); g.setColour(e.msgTicks > 0 ? ink : soft); g.drawFittedText(e.msgTicks > 0 ? e.message : e.proc.patchGroup + u8("  ·  Sequence: ") + e.proc.patternName, 20, 64, 236, 34, juce::Justification::centredLeft, 2, .85f);
    for (auto& s : e.secs) {
        if (s.view != e.view) continue;
        g.setColour(panel); g.fillRoundedRectangle(s.r.toFloat(), 5); g.setColour(s.c); g.fillRect(s.r.getX() + 12, s.r.getY() + 13, 9, 9);
        g.setColour(ink); g.setFont(lf.font(15, true)); g.drawText(s.name, s.r.getX() + 27, s.r.getY() + 7, s.r.getWidth() - 34, 20, juce::Justification::centredLeft);
    }
    g.setFont(lf.font(12.5f)); g.setColour(soft); for (auto& c : e.caps) if (c.view == e.view && !(c.view == 1 && e.steps.lane >= 0)) g.drawFittedText(c.t, c.r, juce::Justification::centred, 1, .8f);
}
void VierklangEditor::setLane(int l)
{
    steps.lane = l; for (int i = 0; i < 5; ++i) tabs[i].setToggleState(i == l + 1, juce::dontSendNotification);
    const bool seq = view == 1; laneTgt.setVisible(seq && l >= 0); smooth.setVisible(seq && l >= 0); for (juce::Component* c : { (juce::Component*)&chordBox, (juce::Component*)&invBox, (juce::Component*)&lenBox, (juce::Component*)&octDn, (juce::Component*)&octUp }) c->setVisible(seq && l < 0); page.repaint();
    if (l >= 0) { int id = 1; for (size_t i = 0; i < laneIds.size(); ++i) if (laneIds[i] == proc.engine.seq.lane[l]) id = (int)i + 2; laneTgt.setSelectedId(id, juce::dontSendNotification); }
    steps.repaint();
}
void VierklangEditor::roll(int m)
{
    proc.random(m); if (m == rNotes || m == gSequencer || m == gGlobal) steps.fit(); if (view) setLane(steps.lane);
    const bool lock = proc.apvts.getRawParameterValue("scon")->load() > .5f; juce::String t = "Randomized: " + u8(rndName(m));
    if (m == rNotes || m == gSequencer || m == gGlobal) { const auto keys_ = juce::StringArray::fromTokens(u8(defs()[pScRoot].choices), "|", ""), sc = juce::StringArray::fromTokens(u8(defs()[pScale].choices), "|", ""); t << " (" << keys_[(int)proc.apvts.getRawParameterValue("scroot")->load()] << " " << sc[(int)proc.apvts.getRawParameterValue("scale")->load()] << (lock ? ", locked)" : ")"); }
    say(t);
}
void VierklangEditor::setView(int v)
{
    view = v; for (auto& c : perView) c.first->setVisible(c.second == v || c.second == 2); for (int i = 0; i < 2; ++i) viewTab[i].setToggleState(i == v, juce::dontSendNotification);
    lastType = -1; setLane(steps.lane); page.repaint();
}
juce::File VierklangEditor::doBounce()
{
    using T = VierklangProcessor::Take; const auto st = proc.prepareBounce();
    if (st == T::empty) { say("The sequence is empty. Place some notes first."); return {}; }
    if (st == T::rendering) { say(u8("Rendering … keep dragging.")); return {}; }
    const auto f = st == T::ready ? proc.takeBounce() : juce::File();
    say(f == juce::File() ? juce::String("Could not write the audio file.") : "Drop it on an audio track (" + juce::String(proc.exportTempo(), 1) + " BPM)."); return f;
}
void VierklangEditor::bounceMenu()
{
    juce::PopupMenu m; m.addSectionHeader("Drag the button onto an audio track"); static const int rn[4] = {1,2,4,8};
    for (int i = 0; i < 4; ++i) m.addItem(1 + i, juce::String(rn[i]) + (i ? " cycles" : " cycle"), true, proc.bounceRuns == rn[i]);
    m.addSeparator(); m.addItem(10, "Seamless Loop", true, proc.bounceLoop); m.addItem(11, "With Tail", true, !proc.bounceLoop);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bounce).withParentComponent(this), [this](int r) {
        if (r >= 1 && r <= 4) proc.bounceRuns = rn[r - 1]; else if (r == 10 || r == 11) proc.bounceLoop = r == 10; if (r > 0) proc.prepareBounce(); });
}
void VierklangEditor::say(const juce::String& m) { message = m; msgTicks = 150; page.repaint(16, 60, 244, 42); }
void VierklangEditor::timerCallback()
{
    scope.repaint(); if (view) steps.repaint(); else mini.repaint();
    if (touched > 0 && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown() && --touched == 0) proc.commit();
    host.setToggleState(proc.apvts.getRawParameterValue("smode")->load() < .5f, juce::dontSendNotification); topTempo->repaint(); undo.setEnabled(proc.canUndo()); redo.setEnabled(proc.canRedo()); undo.setAlpha(proc.canUndo() ? 1.f : .5f); redo.setAlpha(proc.canRedo() ? 1.f : .5f);
    { const bool on = proc.apvts.getRawParameterValue("srun")->load() > .5f; play.setToggleState(on, juce::dontSendNotification); pause.setEnabled(on); pause.setAlpha(on ? 1.f : .5f); invBox.setEnabled(steps.chord >= 0); invBox.setAlpha(steps.chord >= 0 ? 1.f : .5f); } for (auto* k : knobs) k->refresh();
    if (msgTicks > 0 && --msgTicks == 0) page.repaint(16, 60, 244, 42);
    const int t = juce::roundToInt(proc.apvts.getRawParameterValue("mtype")->load()); if (t != lastType) { lastType = t; by[pMNoise]->setVisible(!view && t == 0); by[pMVpm]->setVisible(!view && t == 1); by[pMWave]->setVisible(!view && t == 2); }
    for (int i : { (int)pVDepth, (int)pLRate, (int)pDTime }) by[i]->repaint();
    const bool r = proc.engine.recStep.load() >= 0; rec.setToggleState(r, juce::dontSendNotification); rest.setEnabled(r); rest.setAlpha(r ? 1.f : .5f); if (steps.lane >= 0) smooth.setToggleState(proc.engine.seq.laneSmooth[steps.lane] != 0, juce::dontSendNotification);
    const int s = proc.patchSerial.load(); if (s != serial) { serial = s; name.setButtonText(proc.patchName); patName.setButtonText(proc.patternName); page.repaint(16, 60, 244, 42); setLane(steps.lane); }
}
void VierklangEditor::presetMenu()
{
    juce::PopupMenu m; m.addSectionHeader("Factory Bank"); for (int c = 0; c < NGROUPS; ++c) { juce::PopupMenu s; for (int i = 0; i < catCount(c); ++i) { const int k = catFirst(c) + i; s.addItem(1 + k, proc.getProgramName(k), true, proc.getCurrentProgram() == k); } m.addSubMenu(u8(kCats[c]), s); }
    const auto l = proc.listUser(); if (!l.isEmpty()) { m.addSeparator(); m.addSectionHeader("My Library"); juce::StringArray gs; for (auto& u : l) gs.addIfNotAlreadyThere(u.group); for (auto& g : gs) { juce::PopupMenu s; for (int i = 0; i < l.size(); ++i) if (l[i].group == g) s.addItem(1000 + i, l[i].name); m.addSubMenu(g, s); } }
    m.addSeparator(); m.addItem(500, "Init Sound"); m.addItem(501, u8("Open Preset Folder"));
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(name).withParentComponent(this), [this, l](int r) {
        if (r >= 1 && r <= NBANK) { proc.loadPatch(factory(r - 1), r - 1); steps.fit(); } else if (r == 500) proc.loadPatch(Patch(), -1); else if (r == 501) { VierklangProcessor::userDir().createDirectory(); VierklangProcessor::userDir().revealToUser(); } else if (r >= 1000 && r - 1000 < l.size()) proc.loadUser(l[r - 1000].file); });
}
void VierklangEditor::saveDialog() { startNaming(false); }
void VierklangEditor::startNaming(bool pat)
{
    namingPattern = pat; nameEdit.setBounds((pat ? patName : name).getBounds()); nameEdit.setText((pat ? proc.patternName.upToFirstOccurrenceOf(" *", false, false) : proc.patchName), false);
    nameEdit.setVisible(true); nameEdit.toFront(true); nameEdit.grabKeyboardFocus(); nameEdit.selectAll(); say(u8("Type a name and press Enter"));
}
void VierklangEditor::patternMenu()
{
    juce::PopupMenu m; for (int c : { 8, 9, 0, 1, 2, 3, 4, 5, 6, 7 }) { juce::PopupMenu s; for (int i = 0; i < 16; ++i) { const auto n = u8(pattern(c * 16 + i).name.c_str()); s.addItem(1 + c * 16 + i, n, true, n == proc.patternName); } m.addSubMenu(u8(kPatCats[c]), s); if (c == 9) m.addSeparator(); }
    const auto l = proc.listPatterns(); if (!l.isEmpty()) { m.addSeparator(); m.addSectionHeader("My Sequences"); for (int i = 0; i < l.size(); ++i) m.addItem(1000 + i, l[i].getFileNameWithoutExtension()); }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(patName).withParentComponent(this), [this, l](int r) { if (r >= 1 && r <= NPAT) { proc.usePattern(pattern(r - 1)); const int vm = juce::roundToInt(proc.apvts.getRawParameterValue("vmode")->load()); if (r > NBANK && (vm == 1 || vm == 2)) say(u8("This sound is monophonic. For chords, choose Poly under Performance.")); } else if (r >= 1000 && r - 1000 < l.size()) proc.loadUserPattern(l[r - 1000]); steps.fit(); });
}
void VierklangEditor::doImport()
{
    chooser = std::make_unique<juce::FileChooser>(u8("Import Sounds"), juce::File(), "*.mnlgxdprog;*.mnlgxdlib;*.vierklang;*.prog_bin");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this](const juce::FileChooser& c) { juce::StringArray f; for (auto& r : c.getResults()) f.add(r.getFullPathName()); if (!f.isEmpty()) say(proc.importFiles(f)); });
}
