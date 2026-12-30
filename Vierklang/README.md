# VIERKLANG – vierstimmiger Hybrid-Synth (AU/VST3)

Polyphoner Synthesizer für Mac (Apple Silicon und Intel) und Windows 10/11 (64 Bit). Der Aufbau orientiert sich am Korg minilogue xd: zwei VCOs, ein dritter digitaler Oszillator, 2-Pol-Multimode-Filter, drei Effekte gleichzeitig, 16-Step-Sequencer mit vier Motion-Spuren. Klangmodelle, Oberfläche, Name und Presets sind eigenständig; es besteht keine Verbindung zu Korg.

![VIERKLANG](docs/screenshot.png)
![Sequencer](docs/sequencer.png)

## Plugin bekommen
- **Mac:** [VIERKLANG-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/vierklang-latest/VIERKLANG-macOS.zip) (VST3, AU, Standalone). ZIP entpacken, Rechtsklick auf `Install.command` → Öffnen.
- **Windows 10/11:** [VIERKLANG-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/vierklang-latest/VIERKLANG-Windows.zip) (VST3, Standalone). ZIP entpacken, Doppelklick auf `Install.bat`.

Details und Bedienung: [`INSTALLIEREN.txt`](INSTALLIEREN.txt).

## Web-Version
`Web/index.html` ist derselbe Synth als einzelne HTML-Datei (Engine als WebAssembly). Herunterladen und im Browser öffnen, ohne Installation. Quellen: `Web/page.html`, `Web/glue.cpp`, bauen mit `Web/build.sh` (emscripten).

## Was drin steckt
- 2 VCOs mit Shape, Sync, Ringmodulation und Cross Mod (2-fach Oversampling, bandbegrenzte Kanten)
- Multi-Oszillator: 4 Rauscharten, 16 FM-Algorithmen, 8 digitale Modelle
- 4 oder 8 Stimmen; Poly/Duo, Unison, 14 Akkorde, 13 Arp-Muster, Latch, Portamento
- Mod-FX (Chorus, Ensemble, Phaser, Flanger), 7 Delays, 10 Halltypen
- Sequencer mit großem Notenraster: 16 Steps mit bis zu 8 Noten, 20 Akkordtypen mit Umkehrungen, Play/Pause, Step-Länge 1/32 bis 1/1, Swing, Bindungen, Aufnahme, 4 Motion-Spuren, Host-Sync
- 328 eigene Sequenzen, eine pro Klang, dazu 32 stimmgeführte Akkordfolgen; frei austauschbar und um eigene erweiterbar
- Noten beliebig lang ziehen, auch über mehrere Steps
- Zurück/Vor durch alle Änderungen
- Filter umschaltbar: LP, BP, HP, Notch
- Musikalischer Zufall: pro Modul, pro Bereich oder alles, mit Lautstärke-Angleich und Undo
- Root Key und 13 Skalen, zuschaltbar, jedem Klang und jeder Sequenz zugeordnet
- Master Gain, Master Tune (±24 Halbtöne), Tempo-Regler und Host-Sync in der Kopfzeile, Audio-Export der Sequenz per Ziehen in die DAW (im Web als WAV-Datei)
- 328 eigene Presets in 14 Gruppen (darunter Dub Chords, Stabs, FX, Percussion, Dub Bass, Risers), eigene Presets speichern
- Import eigener `.mnlgxdprog`- und `.mnlgxdlib`-Dateien (es liegen keine fremden Klänge bei)

## Aufbau
- `Source/Params.h`, `Dsp.h`, `Multi.h`, `Engine.h` – Klangerzeugung ohne JUCE
- `Source/Import.h`, `Presets.h`, `Presets2.inc` (200 Erweiterungs-Presets), `Patterns.h`, `PresetLevels.inc` – Dateiimport, Werksbank, Sequenzen und Akkorde, Pegelausgleich
- `Source/PluginProcessor.*`, `PluginEditor.*` – Plugin und Oberfläche
- `Tests/EngineTest.cpp` (läuft im CI), `Tests/PluginTest.cpp` (`-DVK_TESTS=ON`)

## Selbst bauen (optional)
```
cd Vierklang
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j 8
```
