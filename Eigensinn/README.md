# EIGENSINN

West-Coast-Synthesizer ohne Kabel: Modulationsoszillator, Komplexoszillator mit Wellenfalter, Low Pass Gate, Cycler, XLFO, 8-Schritt-Sequenz und zwei Effekte. VST3, AU und Standalone für macOS (Apple Silicon und Intel), VST3 und Standalone für Windows (64 Bit) sowie eine Browser-Version mit demselben Klangkern. Bedienoberfläche auf Englisch.

**Download:** [EIGENSINN-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/eigensinn-latest/EIGENSINN-macOS.zip) · [EIGENSINN-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/eigensinn-latest/EIGENSINN-Windows.zip) · [EIGENSINN-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/eigensinn-latest/EIGENSINN-Web.html)

![EIGENSINN](docs/screenshot.png)

- **2048 Presets in 16 Kategorien:** Plucks, Percussion, Bells, Keys, Leads, Basses, Acid Lines, Sequences, Self-Playing, Drones, Pads, Dub, Techno, Ambient, Glitch, Effects. Jedes ist gemessen, im Pegel angeglichen und bringt eine passende Sequenz mit. Dazu eigene Presets
- **Random:** ein Master-Knopf für einen komplett neuen Klang, ein kleiner Würfel in jeder Klangsektion und einer für die Modulation. Jedes Ergebnis wird kurz vorgerendert und im Pegel angeglichen
- **Modulation ohne Kabel:** Quelle wählen, Regler drehen. Sechs Quellen (Cycler, XLFO, Uncertainty, Envelope, Velocity, Pressure) auf zehn Ziele
- **Stimmen:** Mono, Legato oder vierstimmig; 14 Skalen, 6 Stimmungen
- **Master:** BPM und Tune (±24 Halbtöne), beide bleiben beim Presetwechsel stehen
- **DAW:** Host-Sync per Knopf (Tempo, Start, Stopp, Position), Audio per Ziehen auf eine Spur (1 bis 16 Takte), MIDI, alle Regler und Modulationstiefen automatisierbar

Installation und Bedienung: [INSTALL.txt](INSTALL.txt)

## Aufbau
- `Source/Params.h` – alle Parameter; `Source/Engine.h` – Klangkern (C++17, ohne JUCE); `Source/Plugin*` – Plugin-Hülle (JUCE)
- `Tools/gen.js` – Klang-Generator für Presets und Random; `Tools/bank.js` – wählt die Presets aus; `Tools/check.js` – misst alle
- `Web/build.sh` – ergibt `Web/index.html`, die auch im Plugin läuft
- `Tests/` – Klangkern, Plugin-Hülle, Browser-Version

Vom Funktionsumfang des Buchla Ziggy angeregt. Code, Klänge, Name und Oberfläche sind eigenständig, keine Schaltungsemulation und keine Verbindung zu Buchla. Schrift: Familjen Grotesk (SIL OFL 1.1).
