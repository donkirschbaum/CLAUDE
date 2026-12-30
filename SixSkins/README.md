# Six Skins

Percussion-Groovebox mit sechs Spuren: 29 synthetische Engines plus Sampler, Step-Sequencer mit eigener Länge je Spur, 200 Global-Presets und 200 Sequencer-Presets. Dieselbe C++-Soundengine und dieselbe Oberfläche laufen im Browser und als Mac-Plugin (VST3, AU, Standalone).

Installation und Bedienung: [INSTALLIEREN.txt](INSTALLIEREN.txt). Release: `sixskins-latest` (Mac und Windows).

## Aufbau

| Pfad | Inhalt |
| --- | --- |
| `shared/spec.mjs` | Alle Parameter und die Engine-Definitionen |
| `shared/presets.mjs` | Werksrhythmen, Presets, Random-Funktionen |
| `core/groove.h` | Soundengine, Sequencer, Effekte |
| `web/` | Oberfläche |
| `plugin/Plugin.cpp` | JUCE-Hülle |
| `dist/index.html` | Fertige Webversion in einer Datei |

## Nach einer Änderung

    pip install ziglang
    node tools/gen.mjs && sh tools/build-wasm.sh && node tools/build-web.mjs

Ergebnis mit einchecken, GitHub Actions baut dann das Mac-Plugin.
