# KERNSCHLAG 8

8-Spur-Drummachine als Mac-Plugin (AU/VST3/Standalone) und Browser-Version. Eigenständiges Instrument, inspiriert vom Konzept moderner Hybrid-Drummachines; kein Produkt von und keine Verbindung zu Polyend.

**Download:** https://github.com/donkirschbaum/CLAUDE/releases/download/kernschlag-latest/KERNSCHLAG-macOS.zip

![Screenshot](docs/screenshot.png)

## Funktionen
- 8 Spuren, 16 Instrumente mit je 4 Varianten (modellierte Analog-Stimmen, FM, Saite, Modal, Glitch, eigene Samples)
- Sequencer: 64 Steps, 8 Pattern mit Kette, Länge und Laufrichtung pro Spur, Chance, Micro-Timing, Ratchets, Bedingungen, Fill, Parameter-Locks (Tonhöhe, Länge, Farbe), Swing, Euklid
- Pro Spur Filter, Drive, Bitcrush, LFO, Sends; Ping-Pong-Delay, Hall, Sättigung, Kompressor, DJ-Filter
- Morph A/B, XY-Pad, viele kleine Würfel-Buttons, Undo
- Plugin: DAW-Sync, MIDI-Noten 36-43 spielen Spur 1-8, Summe + 8 Einzelausgänge, Automation, Zustand im Projekt
- Browser: Projekt speichern/laden, WAV- und MIDI-Export

## Tasten (Browser)
Leertaste Start/Stopp, 1-8 Spur anspielen, Cmd/Ctrl+Z Undo.

## Bauen
`bash Web/build.sh` (braucht `pip install ziglang`), danach `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`.
