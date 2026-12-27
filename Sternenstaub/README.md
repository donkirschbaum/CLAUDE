# Sternenstaub – granularer Live-Puffer-Effekt (AU / VST3 / Standalone für macOS)

![Sternenstaub](docs/screenshot.png)

## Download
**[Sternenstaub-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/sternenstaub-latest/Sternenstaub-macOS.zip)** (Release `sternenstaub-latest`).
Installation und Bedienung: [`INSTALLIEREN.txt`](INSTALLIEREN.txt).

## Was drin ist
- Laufender 12-Sekunden-Puffer, keine Samples nötig, bis zu 30 Körner
- 8 Modi: Korn, Mosaik, Gleiten, Traum, Echo-Halo, Gezeiten, Sterne, Umlauf
- Takt-Sync im Songraster, XY-Feld mit HOLD, Einfrieren
- Wavefold, Bitcrush, Ping-Pong-Raum, Hall und 7 Zauber-Effekte
- 40 eigene Presets, eigene speichern

Vom Funktionsprinzip her an Celestine von ijo audio angelehnt. Name, Code,
Presets und Gestaltung sind eigenständig; keine Verbindung zu ijo audio.
Der Klang ist nicht identisch mit dem Original.

## Selbst bauen
`cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 8`
