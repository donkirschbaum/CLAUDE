# KREUZBLENDE

8-Spur-Performance-Sampler mit Szenen und Crossfader. AU, VST3 und Standalone für macOS, VST3 und Standalone für Windows, dazu eine Browser-Version.

**[Download für den Mac (ZIP)](https://github.com/donkirschbaum/CLAUDE/releases/download/kreuzblende-latest/KREUZBLENDE-macOS.zip)** | **[Download für Windows (ZIP)](https://github.com/donkirschbaum/CLAUDE/releases/download/kreuzblende-latest/KREUZBLENDE-Windows.zip)** | **[Browser-Version (HTML)](https://github.com/donkirschbaum/CLAUDE/releases/download/kreuzblende-latest/KREUZBLENDE-Web.html)**

![KREUZBLENDE](docs/screenshot.png)

Ein eigenständiges Instrument mit eigenem Namen, eigener Oberfläche und eigenen Klängen. Es arbeitet nach dem Prinzip der Hardware-Performance-Sampler (Parameter-Locks, Szenen, Slicing, Live-Resampling), steht aber in keiner Verbindung zu deren Herstellern und enthält weder deren Code noch Samples oder Grafiken.

## Inhalt
- **512 Sets** in 16 Stilen, jedes mit 4 Patterns, 16 Szenen und Song-Ablauf (2048 Patterns)
- **384 Spur-Klänge** (Sample samt Filter, LFOs und Effekten) und **280 Werkssamples**, alle im Plugin synthetisiert

## Funktionen
- 8 Spuren mit One-Shot, Loop, Scheiben, Live-Puffer und Live-Eingang; Time-Stretch im Takt; Spur 8 wahlweise als Master-Kanalzug
- Sequencer bis 64 Steps, eigene Länge und eigenes Tempo je Spur, 46 lockbare Parameter pro Step, 25 Trig-Bedingungen, Retrig, Mikrotiming, Swing
- 16 Szenen je Pattern, Crossfader blendet stufenlos zwischen A und B
- Je Spur Multimode-Filter mit Hüllkurve, 3 LFOs und 2 Effekte aus 15 Typen
- Live-Puffer nimmt Mix, Eingang oder eine Spur taktgenau auf, einmalig oder laufend
- 16 Patterns, Song-Modus, Zufall und Euklid, Rückgängig, eigene Samples per Drag-and-drop (bis 3 Minuten, werden im Projekt gespeichert)
- Plugin: Host-Sync, 34 automatisierbare Parameter, 8 Einzelausgänge, Loops als WAV in die DAW ziehen

## Bedienung
| Aktion | Wirkung |
|---|---|
| Klick auf Step, ziehen | Trigs setzen oder löschen |
| Rechtsklick oder lange drücken | Step wählen, danach schreiben die Regler Parameter-Locks |
| „Szene A“ / „Szene B“ über den Reglern | Regler schreiben in die Szene |
| Doppelklick auf Regler | zurücksetzen oder Lock entfernen |
| Leertaste, 1 bis 8, A bis K | Start/Stop, Spuren, Klaviatur |
| MIDI 36 bis 43 | Spuren 1 bis 8 |
| MIDI ab 48 | gewählte Spur chromatisch oder Scheiben |

## Bauen
`cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`. Browser-Version: `Web/build.sh` (braucht `pip install ziglang`).
Tests: `Tests/EngineTest.cpp`, `Tests/PluginTest.cpp`, `Tests/web_test.py`.

## Lizenz
AGPL-3.0, gebaut mit [JUCE](https://juce.com). Schrift: Sofia Sans Condensed (OFL).
