# STELLWERK

Groovebox und polyphone Sampler-Workstation mit 16 Spuren, bedient wie ein Gleisplan im Stellwerk. AU, VST3 und Standalone für macOS (Apple Silicon und Intel) sowie eine Web-Version mit demselben Klangkern.

**Download:** [STELLWERK-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/stellwerk-latest/STELLWERK-macOS.zip) · [STELLWERK-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/stellwerk-latest/STELLWERK-Web.html)

![STELLWERK](docs/screenshot.png)

Eigenständiges Instrument mit eigenem Namen, eigener Oberfläche und eigenen Klängen. Das Prinzip (Audio-Tracks, Busse, Sends, Parameter-Locks) kennt man von Hardware-Workstations; es besteht keine Verbindung zu deren Herstellern, und es sind weder deren Code noch Samples oder Grafiken enthalten.

- **16 Spuren:** 8 Audio-Tracks, 4 Busse, 3 Sends, Mix; jeder Track läuft wahlweise in einen Bus oder direkt in den Mix
- **6 Maschinen:** Single, Multi (mehrere Zonen), Kit (8 Sounds mit eigenen Sequenzen), Grain, Swarm (bis 7 Oszillatoren), Stretch (Loops im Tempo); 8 Stimmen je Track
- **Sequencer:** bis 256 Steps, 8 Patterns, Song, eigene Länge, Geschwindigkeit und Richtung je Spur, Akkorde, Chance, Bedingungen, Wiederholung, Versatz, Swing, Live-Aufnahme, bis 8 Parameter-Locks je Step
- **Klang:** 7 Filtertypen, 2 LFOs mit 19 Zielen und 2 Effektplätze auf jeder Spur, 16 Effekte, Arpeggio, Akkorde
- **1376 Sounds** (172 Grundklänge in je 8 Bearbeitungen) und **768 Sets** (24 Stile, je 4 Patterns)
- **206 Werks-Samples**, alle berechnet; dazu 32 Plätze für eigene Audiodateien

Nicht enthalten: Aufnahme von externem Audio, Auto-Sampling, MIDI-Ausgabe.

## Aufbau
- `Source/Params.h`, `Fx.h`, `Factory.h`, `Engine.h`, `Sets.h` – Klangkern (C++17, ohne JUCE)
- `Source/Plugin*` – Plugin-Hülle (JUCE)
- `Web/page.html`, `Web/build.sh` – Oberfläche; ergibt `Web/index.html`, die auch im Plugin läuft
- `Tools/levels.sh` – Pegelausgleich aller Sounds und Sets
- `Tests/` – Klang- und Plugintest

Schrift: Barlow (SIL OFL 1.1).
