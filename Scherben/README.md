# Scherben – Granular-Effekt (AU / VST3 / Standalone für macOS)

![Scherben](docs/screenshot.png)

## Download
**[Scherben-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/scherben-latest/Scherben-macOS.zip)** (Release `scherben-latest`).
Installation und Bedienung: [`INSTALLIEREN.txt`](INSTALLIEREN.txt).

## Was drin ist
- Bis zu 64 Körner aus einem 8-Sekunden-Puffer, Freeze, Feedback, Reverse
- Tonfeld mit drei Tonhöhen-Ecken, Akkorde
- Tempo-Sync für Größe, Rate, Delay und LFOs
- 2 Effektplätze mit 8 Typen, dazu Delay und Hall
- 4 LFOs, 16 Presets, Zufallsfunktion

Vom Funktionsprinzip her an Granular-Effekte wie GRFX von Imaginando angelehnt. Code, Presets und Gestaltung sind eigenständig; keine Verbindung zu Imaginando.

## Aufbau
```
Source/Engine.h           Klangerzeugung (ohne JUCE)
Source/Presets.h          Presets
Source/PluginProcessor.*  Parameter, Transport, Zustand
Source/PluginEditor.*     Oberfläche
Tests/                    Engine- und Headless-Plugintest
```
Selbst bauen: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 8`
