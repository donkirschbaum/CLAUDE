# SCHLAGFERTIG

Groovebox und Sampler für macOS (AU, VST3, Standalone), Windows (VST3, Standalone, 64 Bit) und den Browser. Vier Gruppen zu je 12 Pads, inspiriert vom Arbeitsablauf kompakter Hardware-Sampler, mit eigener Gestaltung, eigenen Klängen und eigenen Patterns.

![SCHLAGFERTIG](docs/screenshot.png)

- 320 Projekte in 16 Stilen, jedes mit Kit, Patterns, 8 Szenen und Song
- 720 Klänge in 16 Kategorien, alle zur Laufzeit synthetisiert
- 6 Send-Effekte: Delay, Reverb, Distortion, Chorus, Filter, Kompressor, dazu 48 Effekt-Presets
- 12 Punch-in-Effekte mit Druck, Summenkompressor, Sidechain
- 12 Fader-Ziele mit Automation, Notenwiederholung, Swing, Quantisierung
- Sampling von Eingang und Summe, Chop, Zeitdehnung, eigene Dateien
- WAV-Export für Mix und Gruppen

Download: Release [`schlagfertig-latest`](../../../releases/tag/schlagfertig-latest). Installation: `INSTALLIEREN.txt` in der jeweiligen ZIP.

## Aufbau
`Source/Engine.h` Klangkern, `Source/Synth.h` und `Library.h` Klänge, `Source/Presets.h` Projekte, `Source/Bridge.h` Befehlsschicht für Plugin und Browser, `Web/page.html` Oberfläche (`Web/build.sh` baut `index.html`).

## Prüfen
`g++ -std=c++17 -O2 Tests/EngineTest.cpp -o t && ./t`, `python3 Tests/web_test.py`, Plugin-Hülle mit `-DSF_TESTS=ON`.
