# STREUGUT

Polyphoner Granular-Synthesizer. VST3, AU und Standalone für macOS, VST3 und Standalone für Windows, dazu eine Browser-Version. Oberfläche auf Englisch.

**[Download für den Mac (ZIP)](https://github.com/donkirschbaum/CLAUDE/releases/download/streugut-latest/STREUGUT-macOS.zip)** | **[Download für Windows (ZIP)](https://github.com/donkirschbaum/CLAUDE/releases/download/streugut-latest/STREUGUT-Windows.zip)** | **[Browser-Version (HTML)](https://github.com/donkirschbaum/CLAUDE/releases/download/streugut-latest/STREUGUT-Web.html)**

![STREUGUT](docs/screenshot.png)

Ein eigenständiges Instrument mit eigenem Namen, eigener Oberfläche, eigenem Code und eigenen Klängen. Vom Funktionsumfang her orientiert es sich an Hardware-Granularsynths wie dem GR-1, steht aber in keiner Verbindung zu Tasty Chips Electronics.

## Funktionen
- 16 Stimmen mit bis zu 128 Körnern je Stimme, insgesamt höchstens 1024 (im Browser 640)
- Density 0,1 bis 1000 Hz, Size 5 bis 5000 ms, Position, Spray, Scan, Hüllkurvenform, Grain Sync zum Tempo
- Streuung für Tonhöhe, Oktave, Panorama, Pegel, Richtung und Zeit; Sub-Oszillator
- Filter (LP 12, LP 24, BP, HP, Notch) mit Drive, zwei Hüllkurven, drei LFOs, Mod Wheel, Arpeggiator
- Drive, Crush, Chorus, Delay, Reverb
- **1280 Presets** in 16 Kategorien, **72 Klangquellen**, alle berechnet; eigene Samples bis 60 Sekunden
- **Random** für alles, dazu ein Würfel in jeder der 14 Sektionen und für die Klangquelle; Lock Source, Undo und Redo
- **Scale**: Root Key und 20 Tonleitern, rastet Noten und Pitch Spray ein
- **Host**: Tempo und Position der DAW für Arp, Grain Sync, LFOs und Delay. Im Browser folgt die Taste einer MIDI-Clock (Chrome, Edge, Firefox)

## Bedienung
| Aktion | Wirkung |
|---|---|
| In der Wellenform ziehen | seitlich Position, hoch und runter Spray |
| Regler ziehen, mit Shift | einstellen, fein einstellen |
| Doppelklick auf Regler | zurücksetzen |
| A W S E D F … | Töne spielen |
| Pfeil links, rechts | voriges, nächstes Preset |

## Bauen
`cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`. Browser-Version: `Web/build.sh` (braucht `pip install ziglang`), Presets: `node Tools/bank.mjs`.
Tests: `Tests/EngineTest.cpp`, `Tests/PluginTest.cpp`, `Tests/web_test.py`.

## Lizenz
AGPL-3.0, gebaut mit [JUCE](https://juce.com). Schrift: Barlow Condensed (OFL).
