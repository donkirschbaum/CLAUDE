// 40 eigene Werks-Presets, fünf je Modus
#pragma once
#include "Engine.h"

namespace stern {

struct Preset
{
    const char* name; int modus, raster;
    float zeit, dichte, ton, spreiz, beweg, klang, raum, rueck, breite, streu, zufall, fold, crush, hall;
    int zauber; float staerke, mix;
};

inline const Preset kPresets[] = {
    { "Sternenregen", 0, 5, 90.0f, 0.6f, 0.0f, 0.2f, 0.3f, 0.6f, 0.3f, 0.0f, 0.8f, 0.3f, 0.2f, 0.0f, 0.0f, 0.35f, 0, 0.5f, 0.5f },
    { "Sanfte Wolke", 0, 3, 320.0f, 0.7f, 0.0f, 0.0f, 0.3f, 0.45f, 0.3f, 0.0f, 0.7f, 0.25f, 0.0f, 0.0f, 0.0f, 0.55f, 1, 0.4f, 0.55f },
    { "Stottertakt", 0, 5, 70.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.5f, 0.1f, 0.0f, 0.4f, 0.05f, 0.0f, 0.0f, 0.15f, 0.1f, 0, 0.5f, 0.7f },
    { "Staubteppich", 0, 3, 500.0f, 1.0f, -12.0f, 0.3f, 0.4f, 0.35f, 0.4f, 0.2f, 1.0f, 0.6f, 0.3f, 0.0f, 0.0f, 0.6f, 0, 0.5f, 0.6f },
    { "Rostkörner", 0, 4, 110.0f, 0.6f, 0.0f, 0.0f, 0.2f, 0.55f, 0.2f, 0.1f, 0.6f, 0.2f, 0.2f, 0.45f, 0.35f, 0.2f, 6, 0.35f, 0.55f },
    { "Kirchenfenster", 1, 3, 260.0f, 0.6f, 0.0f, 0.3f, 0.4f, 0.55f, 0.35f, 0.0f, 0.8f, 0.2f, 0.0f, 0.0f, 0.0f, 0.55f, 0, 0.5f, 0.55f },
    { "Glasgarten", 1, 5, 140.0f, 0.7f, 12.0f, 0.2f, 0.6f, 0.65f, 0.4f, 0.0f, 1.0f, 0.3f, 0.2f, 0.0f, 0.0f, 0.45f, 1, 0.5f, 0.5f },
    { "Tiefe Akkorde", 1, 2, 480.0f, 0.5f, -12.0f, 0.2f, 0.2f, 0.4f, 0.2f, 0.0f, 0.6f, 0.1f, 0.0f, 0.1f, 0.0f, 0.45f, 0, 0.5f, 0.55f },
    { "Kaleidoskop", 1, 4, 160.0f, 0.8f, 0.0f, 0.6f, 0.9f, 0.55f, 0.3f, 0.3f, 1.0f, 0.3f, 0.2f, 0.0f, 0.0f, 0.35f, 2, 0.5f, 0.55f },
    { "Spieluhr", 1, 3, 120.0f, 0.3f, 12.0f, 0.0f, 0.3f, 0.6f, 0.45f, 0.0f, 0.7f, 0.1f, 0.0f, 0.0f, 0.1f, 0.4f, 0, 0.5f, 0.5f },
    { "Kometenschweif", 2, 2, 520.0f, 0.5f, 0.0f, 0.0f, 0.6f, 0.5f, 0.45f, 0.0f, 0.8f, 0.2f, 0.0f, 0.0f, 0.0f, 0.5f, 0, 0.5f, 0.55f },
    { "Sirenenlicht", 2, 3, 240.0f, 0.6f, 7.0f, 0.2f, 0.8f, 0.6f, 0.35f, 0.0f, 0.9f, 0.2f, 0.1f, 0.0f, 0.0f, 0.35f, 2, 0.6f, 0.5f },
    { "Bandleiern", 2, 3, 300.0f, 0.6f, 0.0f, 0.0f, 0.1f, 0.35f, 0.2f, 0.0f, 0.4f, 0.1f, 0.1f, 0.1f, 0.2f, 0.2f, 1, 0.6f, 0.65f },
    { "Sinkflug", 2, 2, 640.0f, 0.4f, -5.0f, 0.1f, 1.0f, 0.4f, 0.4f, 0.2f, 0.7f, 0.3f, 0.0f, 0.0f, 0.0f, 0.55f, 0, 0.5f, 0.55f },
    { "Laserfäden", 2, 5, 80.0f, 0.7f, 12.0f, 0.3f, 0.9f, 0.7f, 0.3f, 0.3f, 1.0f, 0.2f, 0.3f, 0.2f, 0.0f, 0.25f, 3, 0.3f, 0.45f },
    { "Schlaflied", 3, 1, 600.0f, 0.5f, 0.0f, 0.0f, 0.2f, 0.4f, 0.35f, 0.6f, 0.8f, 0.2f, 0.0f, 0.0f, 0.0f, 0.7f, 1, 0.4f, 0.6f },
    { "Rückwärtsmeer", 3, 2, 450.0f, 0.8f, 0.0f, 0.4f, 0.3f, 0.45f, 0.4f, 1.0f, 1.0f, 0.4f, 0.1f, 0.0f, 0.0f, 0.75f, 0, 0.5f, 0.65f },
    { "Nebelchor", 3, 1, 800.0f, 0.6f, 12.0f, 0.3f, 0.4f, 0.55f, 0.3f, 0.5f, 0.9f, 0.3f, 0.0f, 0.0f, 0.0f, 0.8f, 5, 0.55f, 0.6f },
    { "Dämmerung", 3, 2, 700.0f, 0.4f, -12.0f, 0.2f, 0.2f, 0.3f, 0.3f, 0.7f, 0.6f, 0.3f, 0.0f, 0.0f, 0.0f, 0.65f, 0, 0.5f, 0.6f },
    { "Traumspirale", 3, 3, 350.0f, 0.7f, 7.0f, 0.4f, 0.7f, 0.6f, 0.5f, 0.8f, 1.0f, 0.3f, 0.2f, 0.0f, 0.0f, 0.55f, 2, 0.5f, 0.55f },
    { "Halo", 4, 3, 220.0f, 0.3f, 0.0f, 0.2f, 0.2f, 0.55f, 0.35f, 0.0f, 0.7f, 0.1f, 0.0f, 0.0f, 0.0f, 0.45f, 0, 0.5f, 0.5f },
    { "Geisterzimmer", 4, 2, 300.0f, 0.4f, 0.0f, 0.0f, 0.5f, 0.45f, 0.45f, 0.3f, 0.9f, 0.2f, 0.0f, 0.0f, 0.0f, 0.65f, 0, 0.5f, 0.55f },
    { "Punktiertes Echo", 4, 4, 130.0f, 0.2f, 0.0f, 0.0f, 0.0f, 0.5f, 0.55f, 0.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.1f, 0.25f, 0, 0.5f, 0.5f },
    { "Aufsteiger", 4, 3, 200.0f, 0.3f, 0.0f, 0.3f, 1.0f, 0.65f, 0.4f, 0.0f, 0.9f, 0.15f, 0.0f, 0.0f, 0.0f, 0.5f, 1, 0.3f, 0.5f },
    { "Kellerhall", 4, 2, 180.0f, 0.3f, -12.0f, 0.0f, 0.0f, 0.3f, 0.5f, 0.1f, 0.5f, 0.1f, 0.1f, 0.3f, 0.15f, 0.55f, 0, 0.5f, 0.55f },
    { "Flut und Ebbe", 5, 3, 400.0f, 0.6f, 0.0f, 0.0f, 0.5f, 0.5f, 0.3f, 0.0f, 0.8f, 0.2f, 0.0f, 0.0f, 0.0f, 0.45f, 0, 0.5f, 0.6f },
    { "Pumpwerk", 5, 3, 250.0f, 0.7f, 0.0f, 0.1f, 0.9f, 0.45f, 0.15f, 0.0f, 0.6f, 0.1f, 0.0f, 0.2f, 0.0f, 0.2f, 0, 0.5f, 0.7f },
    { "Langsame Brandung", 5, 1, 800.0f, 0.7f, -12.0f, 0.2f, 0.1f, 0.35f, 0.4f, 0.2f, 1.0f, 0.4f, 0.0f, 0.0f, 0.0f, 0.65f, 1, 0.5f, 0.65f },
    { "Wellenglitzer", 5, 5, 100.0f, 0.8f, 12.0f, 0.4f, 0.9f, 0.7f, 0.35f, 0.0f, 1.0f, 0.3f, 0.2f, 0.0f, 0.0f, 0.4f, 0, 0.5f, 0.5f },
    { "Atemzug", 5, 2, 500.0f, 0.5f, 0.0f, 0.2f, 0.2f, 0.5f, 0.3f, 0.2f, 0.7f, 0.2f, 0.0f, 0.0f, 0.0f, 0.55f, 5, 0.4f, 0.55f },
    { "Leitstern", 6, 5, 120.0f, 0.2f, 0.0f, 0.0f, 0.2f, 0.6f, 0.35f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f, 0, 0.5f, 0.5f },
    { "Funkfeuer", 6, 5, 60.0f, 0.35f, 0.0f, 0.2f, 0.0f, 0.55f, 0.3f, 0.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.25f, 0.2f, 3, 0.25f, 0.55f },
    { "Sternbild", 6, 3, 200.0f, 0.3f, 7.0f, 0.3f, 0.3f, 0.65f, 0.5f, 0.2f, 1.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.55f, 0, 0.5f, 0.5f },
    { "Morsezeichen", 6, 5, 45.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 0.25f, 0.0f, 0.5f, 0.0f, 0.0f, 0.2f, 0.45f, 0.15f, 7, 0.6f, 0.6f },
    { "Polarlicht", 6, 4, 350.0f, 0.5f, 0.0f, 0.5f, 0.5f, 0.6f, 0.45f, 0.3f, 1.0f, 0.3f, 0.1f, 0.0f, 0.0f, 0.65f, 1, 0.5f, 0.55f },
    { "Umlaufbahn", 7, 3, 300.0f, 0.6f, 0.0f, 0.0f, 0.3f, 0.5f, 0.3f, 0.0f, 1.0f, 0.2f, 0.0f, 0.0f, 0.0f, 0.4f, 0, 0.5f, 0.55f },
    { "Schnelle Monde", 7, 5, 150.0f, 0.8f, 12.0f, 0.2f, 1.0f, 0.6f, 0.3f, 0.0f, 1.0f, 0.2f, 0.2f, 0.0f, 0.0f, 0.3f, 0, 0.5f, 0.5f },
    { "Saturnring", 7, 2, 700.0f, 0.7f, -12.0f, 0.3f, 0.2f, 0.4f, 0.45f, 0.2f, 1.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.65f, 2, 0.4f, 0.6f },
    { "Karussell", 7, 3, 220.0f, 0.5f, 0.0f, 0.3f, 0.6f, 0.55f, 0.25f, 0.4f, 1.0f, 0.1f, 0.0f, 0.15f, 0.0f, 0.3f, 1, 0.5f, 0.55f },
    { "Schwerelos", 7, 1, 900.0f, 0.8f, 7.0f, 0.4f, 0.4f, 0.55f, 0.5f, 0.4f, 1.0f, 0.6f, 0.3f, 0.0f, 0.0f, 0.75f, 0, 0.5f, 0.65f },
};
constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
static_assert (kNumPresets == 40);

inline std::array<float, kNumParams> presetValues (const Preset& p)
{
    std::array<float, kNumParams> v {};
    for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = params()[(size_t) i].def;
    v[engineSel] = (float) p.modus; v[division] = (float) p.raster; v[size] = p.zeit; v[density] = p.dichte;
    v[pitch] = p.ton; v[spread] = p.spreiz; v[motion] = p.beweg; v[tone] = p.klang; v[space] = p.raum;
    v[reverse] = p.rueck; v[width] = p.breite; v[scatter] = p.streu; v[timing] = p.zufall; v[fold] = p.fold;
    v[crush] = p.crush; v[reverb] = p.hall; v[magicType] = (float) p.zauber; v[magicAmt] = p.staerke; v[mix] = p.mix;
    return v;
}

} // namespace stern
