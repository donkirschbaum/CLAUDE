# Gratwerk

Wave-Terrain-Synthesizer für den Browser und als Plugin (VST3 für Mac und Windows, AU für Mac). Ein roter Weg läuft über ein Höhenfeld, die Höhen entlang des Wegs sind die Wellenform.

**Download:** [GRATWERK.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/gratwerk-latest/GRATWERK.zip). Installation steht in `LIESMICH.txt`.

- 1024 Klänge in 16 Kategorien, 64 Kombis aus vier Ebenen
- 4 Ebenen mit je 8 Stimmen, als Schichtung, geteilte Tastatur oder über MIDI-Kanäle
- 2 Oszillatoren mit 24 Geländen, 4 eigenen Geländen aus Bild oder WAV und 18 Wegen, jeweils überblendbar
- Bis 7 Stimmen Unisono, 2 Sub-Oszillatoren, 4 Rauschfarben, Kreuz- und Ringmodulation
- 6 Filtertypen, 3 Hüllkurven, 3 LFOs, Matrix mit 8 Plätzen, 2 Makros
- Je Ebene Verzerrer, Bitreduktion, Chorus/Flanger/Phaser, Delay und Hall mit Schimmer
- Arpeggiator und 16-Schritt-Sequenzer für Tonhöhe und Modulation

## Aufbau

| Ordner | Inhalt |
|---|---|
| `engine/` | Klangkern in C++ ohne Abhängigkeiten, nativ und als WebAssembly |
| `web/` | Browser-Oberfläche, `tools/build_web.mjs` macht daraus eine Datei |
| `plugin/` | JUCE-Plugin und Testprogramm |
| `presets/` | Werksklänge, erzeugt von `tools/make_presets.mjs` |

## Selbst bauen

```sh
sh tools/build_wasm.sh && node tools/test_engine.mjs && node tools/build_web.mjs
cmake -S . -B build && cmake --build build --config Release
```

Jeder Push, der diesen Ordner ändert, baut Mac und Windows, prüft beide mit pluginval und aktualisiert die ZIP im Release.

Eigenständiges Instrument ohne Verbindung zu Hardware-Herstellern. Lizenz: AGPL-3.0, wegen JUCE.
