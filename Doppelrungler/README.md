# DOPPELRUNGLER

Patchbarer Doppel-Synth nach dem Schaltungsprinzip von Rob Hordijks Benjolin: zwei komplette Einheiten auf einer Frontplatte, frei verkabelbar. Läuft als VST3 (Mac, Windows), AU und Standalone sowie als eine HTML-Datei im Browser.

![Frontplatte](docs/screenshot.png)

**Download:** Release [`doppelrungler-latest`](https://github.com/donkirschbaum/CLAUDE/releases/tag/doppelrungler-latest)

- je Einheit: zwei VCOs mit gegenseitiger Modulation, Rungler (8-Bit-Schieberegister, XOR, 3-Bit-Wandler), PWM-Komparator, State-Variable-Filter (LP/BP/HP)
- 29 Ausgänge und 16 Eingänge, mehrere Kabel pro Buchse
- Rungler A und B auf die jeweils andere Einheit, zwei Abschwächer, DAW-Clock, NOTE und GATE von MIDI
- 34 Presets, Zufallspatches, eigene Presets, WAV-Aufnahme im Browser

Eigener Code und eigenes Panel-Design, keine Verbindung zu Rob Hordijk oder einem Hersteller.

## Aufbau
- `Source/Engine.h` – Klangkern, gemeinsam für Plugin und Browser, vierfach überabgetastet
- `Source/Plugin*` – JUCE-Hülle, zeigt `Web/index.html` als WebView
- `Web/` – Oberfläche; `./build.sh` baut `index.html` (Node, Python 3, `pip install ziglang`)
- `Tests/` – Klangkern, Plugin-Hülle, Browser (Playwright)
