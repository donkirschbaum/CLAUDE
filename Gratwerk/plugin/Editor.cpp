#include "Editor.h"
using namespace juce;
static const Colour cWald (0xff17352b), cKarte (0xffd5e4c6), cBlatt (0xfff3f7ec), cTinte (0xff14231d), cSchild (0xffffd21f), cWeg (0xffd3212d), cWasser (0xff1f6a96), cLinie (0xffa9c094), cMatt (0xff45584c);
static Font fnt (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }
constexpr int BW = 1180, BH = 780;
GwLook::GwLook()
{
    setColour (ComboBox::backgroundColourId, Colours::white); setColour (ComboBox::textColourId, cTinte); setColour (ComboBox::outlineColourId, cLinie); setColour (ComboBox::arrowColourId, cTinte); setColour (PopupMenu::backgroundColourId, cBlatt); setColour (PopupMenu::textColourId, cTinte); setColour (PopupMenu::highlightedBackgroundColourId, cWald); setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TextButton::buttonColourId, cBlatt); setColour (TextButton::buttonOnColourId, cWald); setColour (TextButton::textColourOffId, cTinte); setColour (TextButton::textColourOnId, Colours::white); setColour (TextEditor::backgroundColourId, Colours::white); setColour (TextEditor::textColourId, cTinte); setColour (TextEditor::outlineColourId, cLinie); setColour (TextEditor::focusedOutlineColourId, cWasser); setColour (CaretComponent::caretColourId, cTinte); setColour (TextEditor::highlightColourId, cSchild); setColour (TextEditor::highlightedTextColourId, cTinte);
    setColour (ListBox::backgroundColourId, cBlatt); setColour (ScrollBar::thumbColourId, cWald); setColour (Slider::thumbColourId, cSchild); setColour (Slider::trackColourId, cSchild); setColour (Slider::backgroundColourId, Colour (0xff3c6455)); setColour (TooltipWindow::backgroundColourId, cTinte); setColour (TooltipWindow::textColourId, Colours::white);
}
void GwLook::drawButtonBackground (Graphics& g, Button& b, const Colour& c, bool over, bool down) { g.setColour (over || down ? c.brighter (0.15f) : c); g.fillRoundedRectangle (b.getLocalBounds().toFloat(), 3); if (b.hasKeyboardFocus (true)) { g.setColour (cWasser); g.drawRoundedRectangle (b.getLocalBounds().toFloat().reduced (1), 3, 2); } }
Font GwLook::getTextButtonFont (TextButton& b, int h) { return fnt (b.getProperties().contains ("big") ? 24.0f : jmin (15.0f, h * 0.55f), true); }
Font GwLook::getComboBoxFont (ComboBox&) { return fnt (14); }
void GwLook::positionComboBoxText (ComboBox& b, Label& l) { l.setBounds (4, 1, b.getWidth() - 20, b.getHeight() - 2); l.setFont (fnt (14)); l.setMinimumHorizontalScale (0.8f); l.setBorderSize ({ 1, 2, 1, 1 }); }
void GwLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&) { g.setColour (Colours::white); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 3); g.setColour (cLinie); g.drawRoundedRectangle (0.5f, 0.5f, w - 1.0f, h - 1.0f, 3, 1); Path p; p.addTriangle (w - 16.0f, h * 0.42f, w - 7.0f, h * 0.42f, w - 11.5f, h * 0.64f); g.setColour (cTinte); g.fillPath (p); }

GwParam* Ctl::p() const { return layer < -1 ? ed.pr.glob (idx) : ed.pr.par (layer < 0 ? ed.layer : layer, idx); }
struct Knob : Ctl
{
    String label; bool dark; float shown = -1; int sl = -1; float n0 = 0;
    Knob (GwEditor& e, int l, int i, String nm, bool d = false) : Ctl (e, l, i), label (nm), dark (d) { setWantsKeyboardFocus (false); setTitle (nm); }
    void sync() override { const float v = p()->getValue(); const int s = layer == -1 ? ed.layer : layer; if (v != shown || s != sl) { shown = v; sl = s; repaint(); } }
    void paint (Graphics& g) override
    {
        const float v = p()->getValue(); const auto ink = dark ? Colours::white : cTinte; const float d = jmin (36.0f, getHeight() - 28.0f), cx = getWidth() * 0.5f, cy = d * 0.5f + 1, r = d * 0.5f - 2; const float a0 = -MathConstants<float>::pi * 0.75f, a = a0 + v * MathConstants<float>::pi * 1.5f, a1 = -a0;
        Path t, q; t.addCentredArc (cx, cy, r, r, 0, a0, a1, true); g.setColour (dark ? Colour (0xff3c6455) : Colour (0xffc3d3b4)); g.strokePath (t, PathStrokeType (4)); q.addCentredArc (cx, cy, r, r, 0, a0, a, true); g.setColour (dark ? cSchild : cWeg); if (v > 0.002f) g.strokePath (q, PathStrokeType (4));
        g.setColour (ink); g.drawLine (cx + std::sin (a) * r * 0.25f, cy - std::cos (a) * r * 0.25f, cx + std::sin (a) * r * 0.8f, cy - std::cos (a) * r * 0.8f, 2.5f);
        g.setFont (fnt (12.5f)); g.drawFittedText (label, 0, (int) d + 1, getWidth(), 13, Justification::centred, 1, 0.75f); g.setFont (fnt (12.5f, true)); g.drawFittedText (p()->getText (v, 40), 0, (int) d + 14, getWidth(), 13, Justification::centred, 1, 0.75f);
    }
    void mouseDown (const MouseEvent&) override { ed.pr.remember(); n0 = p()->getValue(); p()->beginChangeGesture(); }
    void mouseUp (const MouseEvent&) override { p()->endChangeGesture(); }
    void put (float n) { p()->setReal (gw::normToVal (p()->def, n)); sync(); }
    void mouseDrag (const MouseEvent& e) override { put (n0 - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 170.0f)); }
    void mouseDoubleClick (const MouseEvent&) override { n0 = p()->getDefaultValue(); put (n0); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { const auto& d = p()->def; p()->beginChangeGesture(); if (d.curve == gw::INT) p()->setReal (p()->real() + (w.deltaY > 0 ? 1.0f : -1.0f)); else put (p()->getValue() + w.deltaY * 0.08f); p()->endChangeGesture(); sync(); }
};
struct Choice : Ctl
{
    ComboBox box; String label;
    Choice (GwEditor& e, int l, int i, String nm) : Ctl (e, l, i), label (nm) { box.addItemList (StringArray::fromTokens (U (gw::PARAMS[i].opts), "|", ""), 1); box.setTitle (nm); box.onChange = [this] { ed.pr.remember(); auto* q = p(); q->beginChangeGesture(); q->setReal (q->def.mn + (float) box.getSelectedId() - 1); q->endChangeGesture(); }; addAndMakeVisible (box); sync(); }
    void sync() override { const int id = roundToInt (p()->real() - p()->def.mn) + 1; if (box.getSelectedId() != id && ! box.isPopupActive()) box.setSelectedId (id, dontSendNotification); }
    void resized() override { box.setBounds (2, label.isEmpty() ? 6 : 17, getWidth() - 4, 28); }
    void paint (Graphics& g) override { g.setColour (cTinte); g.setFont (fnt (12.5f)); g.drawText (label, 3, 0, getWidth() - 4, 15, Justification::left); }
};
struct Steps : Ctl   // 16 Schritte, eine Zeile
{
    bool mod; String last; Steps (GwEditor& e, bool m) : Ctl (e, -1, gw::S1 + (m ? 1 : 0)), mod (m) {}
    GwParam* at (int i) const { return ed.pr.par (ed.layer, idx + 2 * i); } int now() const { return ed.pr.engine->part[ed.layer].curStep; }
    void sync() override { String s (now()); for (int i = 0; i < 16; ++i) s << at (i)->getValue() << ","; s << ed.pr.par (ed.layer, gw::Q_LEN)->real(); if (s != last) { last = s; repaint(); } }
    void paint (Graphics& g) override
    {
        const float w = getWidth() / 16.0f, h = (float) getHeight(); const int len = roundToInt (ed.pr.par (ed.layer, gw::Q_LEN)->real());
        for (int i = 0; i < 16; ++i) { const Rectangle<float> r (i * w + 1, 0, w - 3, h); const float v = at (i)->real(), n = at (i)->getValue(); const bool rest = ! mod && v < -24; const float al = i < len ? 1.0f : 0.35f; g.setColour (Colour (0xffdfe9d3).withMultipliedAlpha (al)); g.fillRoundedRectangle (r, 3); g.setColour (cWasser.withMultipliedAlpha (al)); if (! rest) { const float y0 = h * 0.5f, y1 = h * (1 - n); g.fillRect (r.getX(), jmin (y0, y1) - 1, r.getWidth(), std::abs (y1 - y0) + 2); }
            if (! mod) { g.setColour (cTinte); g.setFont (fnt (13, true)); g.drawText (rest ? U ("–") : String (roundToInt (v)), r.toNearestInt().removeFromBottom (17), Justification::centred); } if (i == now()) { g.setColour (cWeg); g.drawRoundedRectangle (r.reduced (1), 3, 2.5f); } }
    }
    void go (const MouseEvent& e) { const int i = jlimit (0, 15, (int) (e.position.x / getWidth() * 16)); auto* q = at (i); q->beginChangeGesture(); q->setReal (gw::normToVal (q->def, 1 - e.position.y / getHeight())); q->endChangeGesture(); sync(); }
    void mouseDown (const MouseEvent& e) override { ed.pr.remember(); go (e); } void mouseDrag (const MouseEvent& e) override { go (e); }
};
// ---------------------------------------------------------------- Karte
static Colour tint (float t) { static const float T[7][4] = { { 0, 74, 140, 170 }, { .22f, 150, 196, 190 }, { .32f, 150, 190, 120 }, { .52f, 205, 214, 140 }, { .7f, 214, 176, 112 }, { .86f, 172, 120, 86 }, { 1, 250, 250, 246 } }; int i = 0; while (i < 5 && t > T[i + 1][0]) ++i; const float u = jlimit (0.0f, 1.0f, (t - T[i][0]) / (T[i + 1][0] - T[i][0])); return Colour ((uint8) gw::lerp (T[i][1], T[i + 1][1], u), (uint8) gw::lerp (T[i][2], T[i + 1][2], u), (uint8) gw::lerp (T[i][3], T[i + 1][3], u)); }
Point<float> MapView::proj (float x, float y, float z) const { const float c = std::cos (yaw), s = std::sin (yaw), X = x * c - y * s, Y = x * s + y * c, S = jmin (w3 * 0.36f, h3 * 0.72f), d = 1 / (1 + (1 - Y) * 0.16f); return { w3 / 2 + X * S * d * 1.35f, h3 * 0.56f + Y * S * 0.46f * d - z * S * 0.2f * d }; }
float MapView::ht (int a, int b, float m, float x, float y) const { const auto& t = *ed.pr.tables; return m < 0.001f ? t.at (a, x, y) : gw::lerp (t.at (a, x, y), t.at (b, x, y), m); }
void MapView::build (const float* k)
{
    const int sc = 2; if (! back.isValid() || back.getWidth() != getWidth() * sc) back = Image (Image::ARGB, getWidth() * sc, (int) h3 * sc, true); back.clear (back.getBounds()); Graphics g (back); g.addTransform (AffineTransform::scale ((float) sc)); constexpr int N = 52; std::vector<float> z; std::vector<Point<float>> q; for (int j = 0; j <= N; ++j) for (int i = 0; i <= N; ++i) { const float x = i * 2.0f / N - 1, y = j * 2.0f / N - 1, v = ht ((int) k[0], (int) k[1], k[2], x, y); z.push_back (v); q.push_back (proj (x, y, v)); }
    struct C { float d; int o; }; std::vector<C> cs; const float c = std::cos (yaw), s = std::sin (yaw); for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) cs.push_back ({ i * s + j * c, j * (N + 1) + i }); std::sort (cs.begin(), cs.end(), [] (const C& a, const C& b) { return a.d < b.d; });
    for (const auto& e : cs) { const size_t o = (size_t) e.o; const Point<float> P[4] = { q[o], q[o + 1], q[o + N + 2], q[o + N + 1] }; const float H[4] = { z[o], z[o + 1], z[o + N + 2], z[o + N + 1] }; const float sh = jlimit (0.55f, 1.25f, 1 + ((H[1] - H[0]) - (H[3] - H[0])) * 2.2f); auto t = tint (((H[0] + H[1] + H[2] + H[3]) / 4 + 1) / 2); t = Colour ((uint8) jmin (255.0f, t.getRed() * sh), (uint8) jmin (255.0f, t.getGreen() * sh), (uint8) jmin (255.0f, t.getBlue() * sh));
        Path p; p.startNewSubPath (P[0]); for (int i = 1; i < 4; ++i) p.lineTo (P[i]); p.closeSubPath(); g.setColour (t); g.fillPath (p); g.strokePath (p, PathStrokeType (0.7f));
        const float mn = jmin (jmin (H[0], H[1]), jmin (H[2], H[3])), mx = jmax (jmax (H[0], H[1]), jmax (H[2], H[3])); for (int L = (int) std::ceil (mn * 6); L <= (int) std::floor (mx * 6); ++L) { const float v = L / 6.0f; Point<float> r[4]; int n = 0; for (int i = 0; i < 4; ++i) { const float a = H[i], b = H[(i + 1) & 3]; if ((a < v) != (b < v)) r[n++] = P[i] + (P[(i + 1) & 3] - P[i]) * ((v - a) / (b - a)); } if (n >= 2) { g.setColour (Colour (0xff6b3d20).withAlpha (L % 3 ? 0.4f : 0.8f)); g.drawLine ({ r[0], r[1] }, L % 3 ? 0.8f : 1.3f); } } }
}
static void liveKey (GwEditor& ed, float* k, bool& act)
{
    auto& q = ed.pr.engine->part[ed.layer]; act = q.snapOn > 0.5f; if (act) { for (int i = 0; i < gw::KEYN; ++i) k[i] = q.snap[ed.osc][i]; if (k[0] < 0 || k[0] > 27 || k[3] > 17 || k[4] > 17) act = false; }
    if (! act) { static const int M[13] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13 }; for (int i = 0; i < 13; ++i) k[i] = ed.pr.par (ed.layer, ed.osc * 18 + M[i])->real(); }
}
void MapView::tick() { float k[gw::KEYN]; bool a; liveKey (ed, k, a); String s; for (float f : k) s << f << ","; s << yaw << ed.pr.version.load(); if (a || was || s != lastKey) { walk += 0.031f; was = a; lastKey = s; repaint(); } }
void MapView::paint (Graphics& g)
{
    w3 = (float) getWidth(); h3 = getHeight() - 52.0f; g.setGradientFill (ColourGradient (Colour (0xffb9d9e4), 0, 0, cKarte, 0, h3, false)); g.fillRect (0.0f, 0.0f, w3, h3); float k[gw::KEYN]; bool act; liveKey (ed, k, act);
    const String id = String (k[0]) + "," + String (k[1]) + "," + String (k[2], 2) + "," + String (yaw, 3) + "," + String (getWidth()) + "," + String (ed.pr.version.load()); if (id != shown) { build (k); shown = id; } g.drawImage (back, { 0, 0, w3, h3 });
    const auto& T = *ed.pr.tables; const int pa = (int) k[3], pb = (int) k[4]; const float c = std::cos (k[9] * 6.2831853f) * k[6], s = std::sin (k[9] * 6.2831853f) * k[6], mid = jlimit (0.02f, 0.98f, 0.5f + 0.46f * k[11]); constexpr int N = 360; Point<float> pt[N + 1]; float hs[N + 1]; auto fold = [] (float v) { return gw::Tables::mirror (v) * 2 / gw::TN - 1; };
    for (int i = 0; i <= N; ++i) { const float t0 = (float) i / N; float t = t0 < mid ? 0.5f * t0 / mid : 0.5f + 0.5f * (t0 - mid) / (1 - mid); t *= k[10]; t -= std::floor (t); const int j = jlimit (0, gw::PN, roundToInt (t * gw::PN)); const float x = gw::lerp (T.px[pa][j], T.px[pb][j], k[5]), y = gw::lerp (T.py[pa][j], T.py[pb][j], k[5]), X = k[7] + x * c - y * s, Y = k[8] + x * s + y * c, v = ht ((int) k[0], (int) k[1], k[2], X, Y); pt[i] = proj (fold (X), fold (Y), v + 0.03f); const float w = std::sin (MathConstants<float>::pi * t0); hs[i] = v * (1 - k[12] + k[12] * w * w); }
    Path p; p.startNewSubPath (pt[0]); for (int i = 1; i <= N; ++i) { if (pt[i].getDistanceFrom (pt[i - 1]) < 60) p.lineTo (pt[i]); else p.startNewSubPath (pt[i]); } g.setColour (Colours::white.withAlpha (0.8f)); g.strokePath (p, PathStrokeType (6, PathStrokeType::curved, PathStrokeType::rounded)); g.setColour (cWeg); g.strokePath (p, PathStrokeType (3, PathStrokeType::curved, PathStrokeType::rounded));
    if (act) { const auto q = pt[(int) (gw::frac (walk) * N)]; g.setColour (cSchild); g.fillEllipse (q.x - 6, q.y - 6, 12, 12); g.setColour (cTinte); g.drawEllipse (q.x - 6, q.y - 6, 12, 12, 2); }
    g.setColour (cBlatt); g.fillRect (0.0f, h3, w3, 52.0f); float mn = 9, mx = -9; for (float v : hs) { mn = jmin (mn, v); mx = jmax (mx, v); } const float sc = 40 / jmax (0.1f, mx - mn); Path l; for (int i = 0; i <= N; ++i) { const Point<float> q ((float) i / N * w3, h3 + 46 - (hs[i] - mn) * sc); if (i) l.lineTo (q); else l.startNewSubPath (q); } Path f (l); f.lineTo (w3, h3 + 52); f.lineTo (0, h3 + 52); f.closeSubPath(); g.setColour (Colour (0xffc9b18b)); g.fillPath (f); g.setColour (cWeg); g.strokePath (l, PathStrokeType (2.2f));
}
void MapView::mouseDown (const MouseEvent& e) { last = e.position; if (! e.mods.isPopupMenu()) { ed.pr.remember(); for (int i : { 7, 8 }) ed.pr.par (ed.layer, ed.osc * 18 + i)->beginChangeGesture(); } }
void MapView::mouseUp (const MouseEvent& e) { if (! e.mods.isPopupMenu()) for (int i : { 7, 8 }) ed.pr.par (ed.layer, ed.osc * 18 + i)->endChangeGesture(); }
void MapView::mouseDrag (const MouseEvent& e)
{
    const auto d = e.position - last; last = e.position; if (e.mods.isPopupMenu() || e.mods.isShiftDown()) { yaw += d.x * 0.008f; repaint(); return; }
    const float S = jmin (w3 * 0.36f, h3 * 0.72f), u = d.x / S / 1.35f, v = d.y / S / 0.46f, c = std::cos (yaw), s = std::sin (yaw); auto* x = ed.pr.par (ed.layer, ed.osc * 18 + 7); auto* y = ed.pr.par (ed.layer, ed.osc * 18 + 8); x->setReal (x->real() + u * c + v * s); y->setReal (y->real() - u * s + v * c);
}
void MapView::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) { auto* p = ed.pr.par (ed.layer, ed.osc * 18 + 6); p->beginChangeGesture(); p->setReal (p->real() * std::exp (w.deltaY * 0.5f)); p->endChangeGesture(); }
// ---------------------------------------------------------------- Klangliste
Browser::Browser (GwEditor& e) : ed (e)
{
    StringArray cs { "Alle", "Kombis", "Eigene" }; for (auto* c : gw::PRESET_CAT) cs.addIfNotAlreadyThere (U (c)); for (auto& c : cs) { auto* b = cats.add (new TextButton (c)); b->onClick = [this, c] { cat = c; fill(); }; addAndMakeVisible (b); }
    q.setTextToShowWhenEmpty (U ("1024 Klänge durchsuchen"), cMatt); q.setFont (fnt (16)); q.onTextChange = [this] { fill(); }; name.setTextToShowWhenEmpty (U ("Name für eigenen Klang"), cMatt); name.setFont (fnt (15)); list.setRowHeight (40); for (auto* c : std::initializer_list<Component*> { &q, &name, &list, &close, &save, &exp, &imp }) addAndMakeVisible (c);
    close.onClick = [this] { ed.openBrowser (false); }; save.onClick = [this] { ed.pr.saveOwn (ed.layer, name.getText().trim().isEmpty() ? "Eigener Klang" : name.getText().trim()); name.clear(); cat = "Eigene"; fill(); };
    exp.onClick = [this] { ed.chooser = std::make_unique<FileChooser> ("Projekt speichern", File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Gratwerk-Projekt.json"), "*.json"); ed.chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& f) { if (f.getResult() != File()) f.getResult().replaceWithText (ed.pr.projectText()); }); };
    imp.onClick = [this] { ed.chooser = std::make_unique<FileChooser> ("Projekt oder Klang laden", File::getSpecialLocation (File::userDocumentsDirectory), "*.json"); ed.chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& f) { if (f.getResult().existsAsFile()) { ed.pr.remember(); if (ed.pr.loadProject (f.getResult().loadFileAsString(), ed.layer)) ed.openBrowser (false); else AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Gratwerk", "Diese Datei ist kein Gratwerk-Projekt."); } }); };
    fill();
}
void Browser::fill()
{
    items.clear(); const auto s = q.getText().trim(); auto add = [&] (Sel x, const String& n, const String& sub) { if (s.isEmpty() || (n + " " + sub).containsIgnoreCase (s)) items.add ({ x, n, sub }); };
    if (cat != "Kombis" && cat != "Eigene") for (int i = 0; i < gw::NPRESET; ++i) { const auto c = U (gw::PRESET_CAT[i]); if (cat == "Alle" || c == cat) add ({ 0, i }, U (gw::PRESET_NAME[i]), c); }
    if (cat == "Alle" || cat == "Kombis") for (int i = 0; i < gw::NMULTI; ++i) add ({ 1, i }, U (gw::MULTIS[i].name), "Kombi: " + U (gw::MULTIS[i].kind)); if (cat == "Alle" || cat == "Eigene") { const auto f = GwProcessor::ownFiles(); for (int i = 0; i < f.size(); ++i) add ({ 2, i }, f[i].getFileNameWithoutExtension(), "Eigener Klang"); }
    for (auto* b : cats) b->setToggleState (b->getButtonText() == cat, dontSendNotification); list.updateContent(); list.repaint();
}
void Browser::paint (Graphics& g) { g.fillAll (cBlatt); g.setColour (cSchild); g.fillRect (0, 0, getWidth(), 48); g.setColour (cKarte); g.fillRect (0, 48, getWidth(), 76); g.fillRect (0, getHeight() - 46, getWidth(), 46); }
void Browser::resized()
{
    auto r = getLocalBounds(); auto t = r.removeFromTop (48).reduced (10, 8); close.setBounds (t.removeFromRight (110)); t.removeFromRight (8); q.setBounds (t); auto c = r.removeFromTop (76).reduced (10, 6); const int per = (cats.size() + 1) / 2, w = c.getWidth() / per; for (int i = 0; i < cats.size(); ++i) cats[i]->setBounds (c.getX() + (i % per) * w, c.getY() + (i / per) * 33, w - 5, 29);
    auto b = r.removeFromBottom (46).reduced (10, 8); imp.setBounds (b.removeFromRight (130)); b.removeFromRight (6); exp.setBounds (b.removeFromRight (150)); b.removeFromRight (6); save.setBounds (b.removeFromRight (140)); b.removeFromRight (6); name.setBounds (b); list.setBounds (r.reduced (6, 4));
}
void Browser::paintListBoxItem (int row, Graphics& g, int w, int h, bool)
{
    for (int c = 0; c < 4; ++c) { const int i = row * 4 + c; if (i >= items.size()) break; const auto& it = items.getReference (i); const Rectangle<int> r (c * w / 4 + 2, 1, w / 4 - 4, h - 2); const bool cur = it.s.type == ed.pr.sel.type && it.s.index == ed.pr.sel.index; if (cur) { g.setColour (cWald); g.fillRoundedRectangle (r.toFloat(), 3); } g.setColour (cur ? Colours::white : cTinte); g.setFont (fnt (15, true)); g.drawText (it.n, r.getX() + 8, 3, r.getWidth() - 12, 18, Justification::left); g.setFont (fnt (12.5f)); g.setColour (cur ? Colours::white : cMatt); g.drawText (it.sub, r.getX() + 8, 20, r.getWidth() - 12, 15, Justification::left); }
}
void Browser::listBoxItemClicked (int row, const MouseEvent& e) { const int i = row * 4 + jlimit (0, 3, e.x * 4 / jmax (1, list.getVisibleRowWidth())); if (i < items.size()) { ed.pr.choose (ed.layer, items[i].s); list.repaint(); if (e.getNumberOfClicks() > 1) ed.openBrowser (false); } }
// ---------------------------------------------------------------- Editor
struct GDef { const char* g; int x, y, cols; }; struct Tab { const char* n; std::vector<GDef> g; };
static const std::vector<Tab>& tabDefs()
{
    static const std::vector<Tab> t { { "Klang", { { "Oszillator 1", 0, 0, 6 }, { "Oszillator 2", 6, 0, 6 }, { "Mischer", 12, 0, 3 }, { "Unisono", 15, 0, 3 } } }, { "Filter und Hüllkurven", { { "Filter", 0, 0, 7 }, { "Hüllkurve 1 · Lautstärke", 7, 0, 4 }, { "Hüllkurve 2 · Filter", 11, 0, 4 }, { "Hüllkurve 3 · frei", 7, 1, 4 }, { "Spiel", 0, 1, 7 } } }, { "LFO und Matrix", { { "LFO 1", 0, 0, 3 }, { "LFO 2", 3, 0, 3 }, { "LFO 3", 6, 0, 3 }, { "Matrix", 9, 0, 9 } } }, { "Effekte", { { "Verzerrer", 0, 0, 2 }, { "Modulation", 2, 0, 5 }, { "Delay", 7, 0, 5 }, { "Hall", 12, 0, 5 } } }, { "Arpeggio und Sequenz", { { "Taktgeber", 0, 0, 14 }, { "Schritte", 0, 1, 18 } } }, { "Ebenen", { { "Ebene", 0, 0, 4 } } } };
    return t;
}
GwEditor::GwEditor (GwProcessor& p) : AudioProcessorEditor (p), pr (p), layer (p.uiLayer)
{
    setLookAndFeel (&look); addAndMakeVisible (stage); stage.addAndMakeVisible (face); stage.addAndMakeVisible (map); auto dark = [] (TextButton& b) { b.setColour (TextButton::buttonColourId, Colour (0xff2a5042)); b.setColour (TextButton::textColourOffId, Colours::white); };
    for (auto* b : { &prev, &next, &title }) { b->setColour (TextButton::buttonColourId, cSchild); stage.addAndMakeVisible (b); } prev.getProperties().set ("big", 1); next.getProperties().set ("big", 1); title.setTitle (U ("Klangliste öffnen")); title.setTooltip (U ("Klangliste öffnen")); title.setAlpha (0.011f);
    for (auto* b : { &dice, &undo, &stop }) { dark (*b); stage.addAndMakeVisible (b); } prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); }; title.onClick = [this] { openBrowser (! browser); }; dice.onClick = [this] { pr.randomise (layer); }; undo.onClick = [this] { pr.undo(); }; stop.onClick = [this] { ks.allNotesOff (0); pr.panic(); };
    for (int i = 0; i < 4; ++i) { auto* b = layB.add (new TextButton ("Ebene " + String (i + 1))); b->onClick = [this, i] { setLayer (i); }; stage.addAndMakeVisible (b); } for (int i = 0; i < 2; ++i) { auto* b = oscB.add (new TextButton ("Osz. " + String (i + 1))); b->onClick = [this, i] { osc = i; oscB[0]->setToggleState (i == 0, dontSendNotification); oscB[1]->setToggleState (i == 1, dontSendNotification); }; stage.addAndMakeVisible (b); } oscB[0]->setToggleState (true, dontSendNotification);
    for (size_t i = 0; i < tabDefs().size(); ++i) { auto* b = tabs.add (new TextButton (U (tabDefs()[i].n))); b->onClick = [this, i] { showTab ((int) i); }; stage.addAndMakeVisible (b); }
    gctls.add (new Knob (*this, -2, 0, "Pegel", true)); gctls.add (new Knob (*this, -2, 1, "Tempo", true)); gctls[0]->setBounds (1050, 4, 60, 64); gctls[1]->setBounds (1112, 4, 62, 64); for (auto* c : gctls) stage.addAndMakeVisible (c);
    mod.setSliderStyle (Slider::LinearBarVertical); mod.setSliderStyle (Slider::LinearVertical); mod.setTextBoxStyle (Slider::NoTextBox, true, 0, 0); mod.setRange (0, 1); mod.onValueChange = [this] { pr.uiMod ((float) mod.getValue()); }; mod.setTooltip ("Modulationsrad"); mod.setTitle ("Modulationsrad"); stage.addAndMakeVisible (mod);
    kb.setAvailableRange (24, 108); kb.setKeyWidth (23); kb.setOctaveForMiddleC (4); kb.setColour (MidiKeyboardComponent::keyDownOverlayColourId, cSchild); kb.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, cSchild.withAlpha (0.35f)); kb.setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xfffbfdf7)); kb.setColour (MidiKeyboardComponent::blackNoteColourId, cTinte); stage.addAndMakeVisible (kb); ks.addListener (this);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) BW / BH); setResizeLimits (BW * 6 / 10, BH * 6 / 10, BW * 2, BH * 2); showTab (0); setLayer (layer); setSize (BW, BH); startTimerHz (30);
}
GwEditor::~GwEditor() { stopTimer(); ks.removeListener (this); pr.panic(); setLookAndFeel (nullptr); }
void GwEditor::setLayer (int k) { layer = pr.uiLayer = k; for (int i = 0; i < 4; ++i) layB[i]->setToggleState (i == k, dontSendNotification); for (auto* c : ctls) c->sync(); }
void GwEditor::step (int d) { auto s = pr.sel; const int n = s.type == 0 ? gw::NPRESET : s.type == 1 ? gw::NMULTI : GwProcessor::ownFiles().size(); if (n) { s.index = (s.index + d + n) % n; pr.choose (layer, s); } }
void GwEditor::openBrowser (bool o) { if (o) { browser = std::make_unique<Browser> (*this); stage.addAndMakeVisible (*browser); browser->setBounds (0, 72, BW, 608); } else { Component::SafePointer<GwEditor> sp (this); MessageManager::callAsync ([sp] { if (sp) sp->browser.reset(); }); } }
void GwEditor::showTab (int t)
{
    tab = t; ctls.clear(); terrB.clear(); groups.clear(); for (int i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState (i == t, dontSendNotification); constexpr int X0 = 10, Y0 = 374, CW = 64, CH = 66, HD = 24; auto add = [this] (Ctl* c, Rectangle<int> r) { ctls.add (c); stage.addAndMakeVisible (c); c->setBounds (r); };
    for (const auto& gd : tabDefs()[(size_t) t].g) {
        const String gn = U (gd.g); const int copies = gn == "Ebene" ? 4 : 1;
        for (int cp = 0; cp < copies; ++cp) { const int gx = X0 + (gd.x + cp * 4) * CW + cp * 8, gy = Y0 + (gd.y ? gd.y * CH + HD + 6 : 0); int c = 0, r = 0; const int cols = gd.cols;
            if (gn == "Matrix") { for (int s = 0; s < 8; ++s) { const int x = gx + 6 + (s / 4) * 286, y = gy + HD + (s % 4) * CH; add (new Choice (*this, -1, gw::M1 + 3 * s, "Quelle " + String (s + 1)), { x, y, 112, 50 }); add (new Choice (*this, -1, gw::M1 + 3 * s + 1, "Ziel"), { x + 112, y, 112, 50 }); add (new Knob (*this, -1, gw::M1 + 3 * s + 2, U ("Stärke")), { x + 224, y, 56, CH }); } groups.push_back ({ "Modulationsmatrix", { gx, gy, 580, HD + 4 * CH } }); continue; }
            if (gn == "Schritte") { add (new Steps (*this, false), { gx + 6, gy + HD, BW - 32, 110 }); add (new Steps (*this, true), { gx + 6, gy + HD + 114, BW - 32, 50 }); groups.push_back ({ U ("Schritte: oben Tonhöhe (ganz unten = Pause), unten Modulationsquelle „Sequenz“"), { gx, gy, BW - 20, 190 } }); continue; }
            for (int i = 0; i < gw::NP; ++i) if (U (gw::PARAMS[i].group) == gn) { const bool ch = gw::PARAMS[i].opts[0] != 0; const int w = ch ? 2 : 1; if (c + w > cols) { c = 0; ++r; } const Rectangle<int> b (gx + 3 + c * CW, gy + HD + r * CH, w * CW - 4, ch ? 50 : CH); const int L = gn == "Ebene" ? cp : -1; if (ch) add (new Choice (*this, L, i, U (gw::PARAMS[i].name)), b); else add (new Knob (*this, L, i, U (gw::PARAMS[i].name)), b); c += w; }
            groups.push_back ({ copies > 1 ? "Ebene " + String (cp + 1) : gn, { gx, gy, cols * CW - 4, HD + (r + 1) * CH } }); } }
    if (t == 0) { const Rectangle<int> r (X0 + 15 * CW, Y0 + HD + CH + 8, 3 * CW + 4, 190); groups.push_back ({ U ("Eigene Gelände"), r }); for (int i = 0; i < 4; ++i) { auto* b = terrB.add (new TextButton ("Bild oder WAV " + String (i + 1))); b->setColour (TextButton::buttonColourId, cKarte); b->setTooltip (U ("Lädt ein Bild oder eine WAV-Datei als Gelände „Eigenes ") + String (i + 1) + U ("“")); b->setBounds (r.getX() + 6, r.getY() + 28 + i * 39, r.getWidth() - 12, 33); stage.addAndMakeVisible (b);
        b->onClick = [this, i] { chooser = std::make_unique<FileChooser> (U ("Gelände laden"), File::getSpecialLocation (File::userHomeDirectory), "*.png;*.jpg;*.jpeg;*.gif;*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, i] (const FileChooser& f) { if (! f.getResult().existsAsFile()) return; if (pr.loadTerrain (i, f.getResult())) pr.par (layer, osc * 18)->setReal ((float) (24 + i)); else AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Gratwerk", "Diese Datei kann ich nicht als Bild oder Ton lesen."); }); }; } }
    face.repaint(); if (browser) browser->toFront (false);
}
void GwEditor::timerCallback() { for (auto* c : ctls) c->sync(); for (auto* c : gctls) c->sync(); if (! browser) map.tick(); undo.setEnabled (pr.canUndo()); for (int i = 0; i < 4; ++i) layB[i]->setAlpha (pr.par (i, gw::ON)->real() > 0.5f ? 1.0f : 0.55f); if (seen != pr.version.load()) { seen = pr.version.load(); face.repaint(); } }
void GwEditor::paint (Graphics& g) { g.fillAll (cKarte); }
void GwEditor::Face::paint (Graphics& g)
{
    g.fillAll (cKarte); g.setColour (cWald); g.fillRect (0, 0, BW, 72); g.fillRect (0, 680, BW, 100); g.setColour (Colours::white); g.setFont (fnt (28, true)); g.drawText ("Gratwerk", 16, 0, 150, 72, Justification::left);
    Path s; s.startNewSubPath (166, 11); s.lineTo (700, 11); s.lineTo (724, 36); s.lineTo (700, 61); s.lineTo (166, 61); s.closeSubPath(); g.setColour (cSchild); g.fillPath (s); g.setColour (cTinte); g.setFont (fnt (21, true)); g.drawText (e.pr.title, 220, 13, 420, 27, Justification::left); g.setFont (fnt (14)); g.drawText (e.pr.subtitle, 220, 38, 420, 18, Justification::left);
    for (const auto& q : e.groups) { g.setColour (cBlatt); g.fillRoundedRectangle (q.r.toFloat(), 5); g.setColour (cTinte); g.setFont (fnt (15, true)); g.drawText (q.n, q.r.getX() + 9, q.r.getY() + 3, q.r.getWidth() - 12, 18, Justification::left); }
}
void GwEditor::resized()
{
    stage.setTransform (AffineTransform::scale ((float) getWidth() / BW)); stage.setBounds (0, 0, BW, BH); face.setBounds (0, 0, BW, BH); face.toBack(); prev.setBounds (170, 15, 42, 42); next.setBounds (650, 15, 42, 42); title.setBounds (216, 13, 430, 46); dice.setBounds (738, 18, 82, 36); undo.setBounds (826, 18, 110, 36); stop.setBounds (942, 18, 82, 36);
    map.setBounds (0, 72, BW, 256); for (int i = 0; i < 4; ++i) { layB[i]->setBounds (10 + i * 82, 82, 78, 30); layB[i]->toFront (false); } for (int i = 0; i < 2; ++i) { oscB[i]->setBounds (BW - 160 + i * 76, 82, 72, 30); oscB[i]->toFront (false); }
    int x = 10; for (auto* t : tabs) { const int w = 34 + t->getButtonText().length() * 8; t->setBounds (x, 335, w, 32); x += w + 6; } mod.setBounds (8, 684, 28, 92); kb.setBounds (44, 686, BW - 52, 88);
}
