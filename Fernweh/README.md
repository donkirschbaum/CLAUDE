# FERNWEH

Kompakter Mehr-Engine-Synthesizer mit Sequencer und Vierspur-Tape. AU, VST3 und Standalone für macOS (Apple Silicon und Intel) sowie eine Web-Version mit demselben Klangkern.

**Download:** [FERNWEH-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/fernweh-latest/FERNWEH-macOS.zip) · [FERNWEH-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/fernweh-latest/FERNWEH-Web.html)

![FERNWEH](docs/screenshot.png)

- **13 Engines** mit je vier Makros: Twin, Ratio, Wire, Table, Choir, Swarm, Drawbar, Tear, Grit, Chime, Breeze, Kit (Drums), Sample (eigene Audiodatei)
- **1020 Klänge:** 85 Grundklänge in je 12 Bearbeitungen (Close, Wide, Night, Bright, Tape, Dust, Dance, Dream, Broken, Small, Huge), dazu eigene
- **Sequencer:** mehrstimmiges Grid mit bis zu 64 Steps, 8 Patterns mit Kette, Notenlänge, Anschlag, Chance, Wiederholung, Tonleitern, Aufnahme, Undo und MIDI-Export; dazu Arp, Euclid und Wander
- **156 Pattern-Vorlagen:** Melodien, Akkordfolgen und Drums
- **Tape:** 4 Spuren, 1-16 Takte, Overdub, Speed 0,25-2x, Reverse, WAV-Export
- Filter, Hüllkurve, 2 LFOs mit 8 Zielen, 2 Effektplätze (Echo, Hall, Chorus, Phaser, Crush, Wobble, Resonator, Gate)

## Aufbau
- `Source/Params.h`, `Source/Engine.h` – Parameter und Klangkern (C++17, ohne JUCE)
- `Source/Plugin*` – Plugin-Hülle (JUCE)
- `Web/page.html`, `Web/build.sh` – Oberfläche; ergibt `Web/index.html`, die auch im Plugin läuft
- `Tools/bank.txt`, `Tools/build.py` – Klänge und Sequenzen; `Tools/levels.json` gleicht die Lautstärke an
- `Tests/` – Klang- und Plugintest

Schriften: Big Shoulders Display und Familjen Grotesk (SIL OFL 1.1). Eigenständiges Projekt.
