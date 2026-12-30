# Contrapunkt – Multi-Playhead-Sequencer (AU / VST3 / Standalone für macOS)

Ein Piano-Roll-Pattern, bis zu vier Playheads, die es gleichzeitig abspielen –
jeder mit eigenem Tempo-Faktor, eigener Richtung, Transposition, Velocity, MIDI-Kanal und Pan.
Daraus entstehen kanonartige, sich ständig verschiebende Muster.

## Was gebaut wird
| Datei | Zweck |
|---|---|
| `Contrapunkt.component` (AU Instrument) | Mit eingebautem Synth **und** MIDI-Ausgang – läuft in jeder DAW |
| `Contrapunkt MIDI.component` (AU MIDI FX) | Für den **MIDI-FX-Slot in Logic Pro** – steuert jedes Logic-Instrument |
| `Contrapunkt.vst3` | Für Ableton Live, Bitwig, Reaper, Cubase … |
| `Contrapunkt.app` | Standalone (Play-Button + internes Tempo, MIDI-Out über Einstellungen) |

## Download
- **macOS** (AU, AU MIDI FX, VST3, Standalone – Apple Silicon + Intel): [Contrapunkt-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/contrapunkt-latest/Contrapunkt-macOS.zip)
- **Windows** (VST3, Standalone – 64 Bit): [Contrapunkt-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/contrapunkt-latest/Contrapunkt-Windows.zip)

Installation: siehe `INSTALLIEREN.txt` im jeweiligen ZIP. Gebaut wird automatisch per GitHub Actions bei jeder Änderung im Ordner `Contrapunkt/`.

Selbst bauen (Xcode bzw. Visual Studio 2022 + CMake): `cmake -B build && cmake --build build --config Release`

## Bedienung
- **Piano Roll**: Klick = Note setzen (und nach rechts ziehen für die Länge), Note ziehen = verschieben, rechter Rand = Länge,
  Doppelklick / Rechtsklick = löschen, Mausrad auf Note = Velocity, Mausrad daneben = Oktave scrollen.
- **Length**: Loop-Länge in 16teln (1–64). **Generate** erzeugt eine zufällige Melodie in der gewählten Skala; `<` `>` rotieren das Pattern.
- **Root / Scale**: Alle Ausgabenoten werden auf die Skala quantisiert (rot umrandete Noten liegen außerhalb).
- **Transpose in**: *Scale degrees* = Playhead-Transposition in Skalenstufen (diatonisch, wie eine tonale Fugenantwort), oder in Halbtönen.
- **Playheads**: Rate 1/4x … 4x, Richtung Forward / Reverse / Ping-Pong / Reverse Ping-Pong, Transpose, Velocity-Faktor, MIDI-Kanal, Pan (Synth).
- **MIDI -> DAW**: Feld in die DAW ziehen → eine MIDI-Spur pro Playhead (Typ-1-MIDI-Datei). Die „MIDI“-Felder je Playhead liefern einzelne Clips. „Export“ = Länge (Auto = bis alle Playheads wieder synchron sind).
- **Setup**: MIDI-Ausgang wählen – intern, IAC-Treiber (oder ein anderes MIDI-Gerät) oder virtueller Port „Contrapunkt Out“.
- **4 LFOs + Matrix**: Sync/Hz, Shape, Offset, Phase; bipolare Zuweisung auf Rate, Transpose, Velocity und Pan jedes Playheads.
- **8 × 8 Slots**: Pattern und Sequencer-Einstellungen speichern und direkt anspringen.
- **Rnd** je Playhead.
- **Host Sync**: an = Tempo/Position von der DAW, aus = eigenes Tempo.
- **Oct −/+** transponiert die ganze Sequenz, **View −/+** (oder Mausrad) verschiebt nur die Ansicht.
- **MIDI keys transpose**: eingehende MIDI-Noten transponieren alles relativ zu C4.
- **Sync**: Läuft die DAW, folgt Contrapunkt der Host-Position und dem Host-Tempo. Sonst startet **Play** die interne Uhr.

## Tipps pro DAW
- **Logic Pro**: `Contrapunkt MIDI` in den MIDI-FX-Slot einer Software-Instrument-Spur – oder `Contrapunkt` als Instrument.
- **Ableton Live**: `Contrapunkt` (VST3/AU) auf eine MIDI-Spur; andere Spuren können „MIDI From → Contrapunkt“ empfangen.
  Mit vier Spuren auf den Kanälen 1–4 bekommt jeder Playhead sein eigenes Instrument.

## Projektstruktur
```
Source/Sequencer.h        Engine (Echtzeit-sicher, ohne JUCE testbar)
Source/Synth.h            kleiner polyphoner Synth
Source/PluginProcessor.*  Parameter, Transport, MIDI, State
Source/PluginEditor.*     Oberfläche
Tests/                    Engine- und Headless-Plugin-Tests
```
