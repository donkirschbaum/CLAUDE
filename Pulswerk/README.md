# Pulswerk – Rhythmus-Multieffekt (VST3 / AU / Standalone für macOS)

![Pulswerk](docs/screenshot.png)

## Download
**[Pulswerk-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/pulswerk-latest/Pulswerk-macOS.zip)** (Release `pulswerk-latest`, Apple Silicon und Intel, ab macOS 11).
Installation und Bedienung: [`INSTALLIEREN.txt`](INSTALLIEREN.txt).

## Was drin ist
- 8 Effektstufen: Filter (9 Typen inkl. Phaser, Comb, Vokal, Ringmod, Pitch), Drive, Lo-Fi, Glitch, Gate, Pan, Delay, Hall
- Je Stufe zwei Step-Sequenzer (32 Schritte, 6 Schrittformen, eigene Länge und Rate)
- Reihenfolge änderbar, Swing, Host- oder freies Tempo, Limiter
- 160 Werks-Presets (regelbasiert erzeugt) und eigene Preset-Bibliothek

![Bibliothek](docs/bibliothek.png)

Das Prinzip „rhythmischer Multieffekt mit Step-Sequenzern“ ist von Plugins wie Tantra 2 (DS Audio) angeregt. Code, Presets und Gestaltung sind eigenständig; keine Verbindung zu DS Audio.

## Aufbau
```
Source/Engine.h           Klangerzeugung (ohne JUCE)
Source/Presets.h          Werks-Presets
Source/Library.h          Preset-Bibliothek auf der Festplatte
Source/PluginProcessor.*  Parameter, Transport, Zustand
Source/PluginEditor.*     Oberfläche
Tests/                    Engine- und Headless-Plugintest
```
Selbst bauen: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 8`
