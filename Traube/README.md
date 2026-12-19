# Traube – Akkordgenerator (VST3 / AU / Standalone für macOS)

Generativer Akkord-Sequencer mit eingebautem Synth: vier Takte, 16 Steps, Harmonie und Rhythmus getrennt würfelbar.

![Traube](docs/screenshot.png)

## Download
**[Releases → traube-latest](https://github.com/donkirschbaum/CLAUDE/releases/tag/traube-latest)** → `Traube-macOS.zip`.
Installation und Bedienung: [`INSTALLIEREN.txt`](INSTALLIEREN.txt).

## Was drin ist
- Akkordfolgen in 7 Skalen, vom Dreiklang bis zur Undezime, vier Lagen (Close, Open, Drop 2, Fourths)
- Stimmführung: Jede Umkehrung wird so gewählt, dass sich die Stimmen möglichst wenig bewegen
- Rhythmus über Density und Syncopation, dazu Hit, Accent und Hold pro Step von Hand
- Anticipate: späte Schläge spielen schon den nächsten Akkord
- Synth mit vier Klängen (Stab, Organ, E-Piano, Pad), Filter, Chorus, Reverb
- Random all würfelt alle Pattern- und Klangeinstellungen, Tempo und Lautstärke bleiben
- Tempo im Plugin immer automatisch vom Host, MIDI-Ausgang, MIDI-Clips per Ziehen (alles, nur Akkorde, nur Bass)
- 8 Speicherplätze, Undo, alle Regler automatisierbar

Das Konzept „wenige Regler formen ein 16-Step-Muster“ ist von Iftahs Acid-Generator Sting angeregt. Code, Akkordlogik und Gestaltung sind eigenständig; Traube steht in keiner Verbindung zu Iftah.

## Aufbau
```
Source/Model.h            Generator und Player (ohne JUCE, echtzeitsicher)
Source/Synth.h            polyphoner Synth
Source/PluginProcessor.*  Parameter, Transport, MIDI, Zustand
Source/PluginEditor.*     Oberfläche
Tests/                    Engine- und Headless-Plugintest
```
Selbst bauen: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 8`
