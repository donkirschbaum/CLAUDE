# Agogik – Multi-Playhead-Sequencer (AU / AU MIDI FX / VST3 / App für macOS)

Eine Piano Roll, bis zu 8 Playheads mit eigener Zeit. Eigenständiges Projekt.

**Windows:** [Agogik-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/agogik-win-latest/Agogik-Windows.zip) · VST3 + App, MIDI über loopMIDI · `packaging/INSTALLIEREN-Windows.txt`

**macOS:** [Agogik-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/agogik-latest/Agogik-macOS.zip) · Installation: `INSTALLIEREN.txt`

![Agogik](docs/screenshot.png)

- Je Playhead: Rate, Richtung, Loop-Bereich, Versatz, Transpose, Velocity/Kompression, Gate, MIDI-Kanal, Echos
- Zeitkurven: Swing, Strum, Beschleunigen, Bremsen, Bounce, Elastisch, Welle, Stottern
- Sequenzlänge 1-64 Steps; Playheads folgen ihr (Loop-Länge "Auto") oder haben eine eigene
- Zufalls-Sequenz: Töne (wenig bis sehr viele), Range (eng bis sehr weit) und lange Töne, jeweils auch "Zufall" (ersetzt die Noten)
- Offset-Timer je Playhead: wartet N Steps und setzt dann ein (12 = Einsatz auf Step 13). Lese-Versatz: beginnt sofort, aber mitten in der Sequenz
- 4 Automationsspuren (Transpose, Velocity, Gate, Zeitkurve), 16 Speicherplätze
- Einstellungen: MIDI-Ausgang (IAC, virtueller Port, DAW) global und je Playhead

Bedienung Piano Roll: Klick = Note, ziehen = verschieben, rechter Rand = Länge, Rechtsklick = löschen,
Mausrad auf Note = Velocity. Speichern: "Speichern", dann Platz anklicken. Automation: Balken malen, Alt = 0.

Selbst bauen: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`
