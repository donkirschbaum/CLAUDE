# HAMMERWERK

Drum-Maschine mit 12 Spuren, analog modellierten Stimmen, Samples und Step-Sequencer mit Parameter-Locks. VST3, AU und Standalone für macOS (Apple Silicon und Intel) VST3 und Standalone für Windows (64 Bit), sowie eine Browser-Version mit demselben Klangkern.

**Download:** [HAMMERWERK-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/hammerwerk-latest/HAMMERWERK-macOS.zip) · [HAMMERWERK-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/hammerwerk-latest/HAMMERWERK-Windows.zip) · [HAMMERWERK-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/hammerwerk-latest/HAMMERWERK-Web.html)

![HAMMERWERK](docs/screenshot.png)

- **40 Klangmaschinen:** 7 Kicks, 6 Snares, Claps, Rims, Toms, Conga, Hats, Becken, Glocken, Geräusche und 6 Synths, je mit fünf eigenen Makros
- **Pro Spur:** Sample-Ebene (44 eingebaute Samples oder eigene Datei), Overdrive, Filter mit 7 Typen, zwei Hüllkurven, LFO, Delay- und Hall-Send, Choke
- **576 Kits** in 18 Stilen mit je 4 Patterns, 12 Szenen und 12 Makros, dazu **1280 Einzelklänge**
- **Sequencer:** 16 Patterns, 64 Steps, Länge und Tempo pro Spur, Parameter-Locks, Bedingungen, Wirbel, Versatz, Slide, Swing, Kette, Live-Aufnahme
- **Summe:** Delay, Hall, Verzerrer, Kompressor, FX-LFO und eigene FX-Spur mit Locks
- **DAW:** Host-Sync, Summe und 12 Einzelausgänge, 499 automatisierbare Parameter, Export als WAV, Einzelspuren und MIDI

Bedienung und Installation: [Mac](INSTALLIEREN.txt), [Windows](packaging/INSTALLIEREN-Windows.txt)

## Aufbau
- `Source/Engine.h`, `Source/Samples.h` – Klangkern und berechnete Samples (C++17, ohne JUCE)
- `Source/Plugin*` – Plugin-Hülle (JUCE)
- `Tools/params.js`, `Tools/bank.js` – Parameter, Klänge und Kits; `Tools/build.js` erzeugt `Source/Params.h`
- `Tools/check.js` – rendert alle Klänge und Kits, `schreiben` gleicht die Pegel neu ab (`Tools/levels.json`)
- `Web/page.html`, `Web/app.js`, `Web/build.sh` – Oberfläche; ergibt `Web/index.html`, die auch im Plugin läuft
- `Tests/` – Klangkern und Plugin-Hülle

Vom Funktionsprinzip moderner analoger Drum-Maschinen mit Sequencer angeregt (z. B. Elektron Analog Rytm). Code, Klänge, Kits, Name und Gestaltung sind eigenständig; keine Verbindung zu Elektron. Schriften: Sofia Sans (SIL OFL 1.1).
