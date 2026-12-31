# SANDBANK

Vierstimmiger Wavetable- und FM-Synthesizer, der durch eine animierte 12-Band-Filterbank läuft, mit Sequencer auf 15 Spuren. VST3, AU und Standalone für macOS (Apple Silicon und Intel), VST3 und Standalone für Windows (64 Bit) sowie eine Browser-Version mit demselben Klangkern. Bedienoberfläche auf Englisch.

**Download:** [SANDBANK-All.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/sandbank-latest/SANDBANK-All.zip) (alles) · [macOS](https://github.com/donkirschbaum/CLAUDE/releases/download/sandbank-latest/SANDBANK-macOS.zip) · [Windows](https://github.com/donkirschbaum/CLAUDE/releases/download/sandbank-latest/SANDBANK-Windows.zip) · [Browser](https://github.com/donkirschbaum/CLAUDE/releases/download/sandbank-latest/SANDBANK-Web.html)

![SANDBANK](docs/screenshot.png)

- **2048 Presets in 16 Kategorien**, nach Rezepten je Kategorie erzeugt, einzeln gemessen und im Pegel angeglichen, jedes mit eigener Sequenz. Dazu eigene Presets und Favoriten
- **Oszillator:** 56 Wellenformen (48 berechnete Wavetables, Pulse, Saw, vier FM-Arten, Swarm), Poly, Mono oder Unison, 16 Skalen
- **Filterbank:** 12 feste Bänder von 70 Hz bis über 5,6 kHz, acht ineinander blendbare Filterformen, je Band ein Regler und eine Schritt-Spur
- **Schritte:** Noten, Audio-Eingang, Rauschen und 12 Bänder; je Spur eigene Länge (1 bis 64) und eigenes Tempo, Swing, Zufall, Chance
- **Dazu:** zwei LFOs, Hüllkurve, Arpeggiator, Drive, Chorus, Delay, Hall, Random gesamt und je Sektion
- **DAW:** Host-Sync per Knopf, Audio per Ziehen auf eine Spur, Audio-Eingang (Side-Chain), alle Regler automatisierbar

Installation und Bedienung: [INSTALL.txt](INSTALL.txt)

## Aufbau
- `Source/Params.h` – Parameter und Pattern-Format; `Source/Waves.h`, `Source/Engine.h` – Klangkern (C++17, ohne JUCE); `Source/Plugin*` – Plugin-Hülle (JUCE)
- `Tools/gen.js` – Klang-Generator für Presets und Random; `Tools/bank.js` – Auswahl; `Tools/level.js` – Pegel; `Tools/check.js` – misst alle
- `Web/build.sh` – ergibt `Web/index.html`, die auch im Plugin läuft
- `Tests/` – Klangkern, Plugin-Hülle, Browser-Version

Vom Funktionsumfang des Flame Mäander-M angeregt. Code, Wellenformen, Klänge, Name und Oberfläche sind eigenständig, keine Schaltungsemulation und keine Verbindung zu Flame Instruments. Schrift: Asap Condensed (SIL OFL 1.1).
