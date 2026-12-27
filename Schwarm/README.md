# Schwarm – Granular-Synthesizer (AU / VST3 / Standalone für macOS)

![Schwarm](docs/screenshot.png)

## Download
**[Releases → schwarm-latest](https://github.com/donkirschbaum/CLAUDE/releases/tag/schwarm-latest)** → `Schwarm-macOS.zip`.
Installation und Bedienung: [`INSTALLIEREN.txt`](INSTALLIEREN.txt).

## Was drin ist
- 8 Stimmen, 4 Layer: Granular oder Oszillator
- FM zwischen den Layern (6 Verschaltungen)
- Eigene Samples per Laden oder Ziehen, dazu 6 berechnete Werksklänge
- Filter und Hüllkurve pro Layer, 2 LFOs, Ping-Pong-Delay, Reverb
- 12 Presets, Random, alle Regler automatisierbar

Vom Funktionsprinzip her an Granular-Synths wie FRMS von Imaginando angelehnt. Code, Klänge und Gestaltung sind eigenständig; keine Verbindung zu Imaginando.

## Aufbau
```
Source/Engine.h           Klangerzeugung (ohne JUCE)
Source/PluginProcessor.*  Parameter, MIDI, Effekte, Samples, Presets, Zustand
Source/PluginEditor.*     Oberfläche
Tests/                    Engine- und Headless-Plugintest
```
Selbst bauen: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 8`
