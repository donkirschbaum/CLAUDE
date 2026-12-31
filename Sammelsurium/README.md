# SAMMELSURIUM

Modulares Rack mit über 1500 Open-Source-Modulen: Mutable Instruments samt Parasites-Firmware, Befaco, Benjolin, über 40 Drum- und Percussion-Module und vieles mehr, sortiert nach Hersteller und nach Typ. VST3, AU und Standalone für macOS, VST3 und Standalone für Windows, dazu eine Browser-Version mit demselben Klangkern. Oberfläche auf Englisch.

**Download:** [SAMMELSURIUM-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/sammelsurium-latest/SAMMELSURIUM-macOS.zip) · [SAMMELSURIUM-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/sammelsurium-latest/SAMMELSURIUM-Windows.zip) · [SAMMELSURIUM-Web.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/sammelsurium-latest/SAMMELSURIUM-Web.zip)

![SAMMELSURIUM](docs/screenshot.png)

- **Start mit leerem Rack**, darin nur der Mixer als Ausgang
- **Presets in 37 Genres**, 592 Stück, fertig verkabelt: Deep House, House, Tribal, Minimal, Rominimal, Techno, Dub Techno, Dub, Experimental, Benjolin, Percussion, Polyrhythm, FX and Noise und weitere. RANDOM baut im gewählten Genre ein neues Rack
- **Mixer 16** als letztes Modul jedes Presets: 16 Mono-Kanäle mit Pan, Mute, Solo und zwei Sends
- **Modulfenster:** jedes Modul in voller Größe, nach Typ, Hersteller oder Buchstabe von A bis Z, oben Favorites (Stern) und Essential (alles, was die Presets verwenden)
- **Maßstab und Anordnung wie im Original:** Breite, Regler, Buchsen und LEDs sitzen dort, wo sie im Quellcode des Moduls stehen, gezeichnet in einem eigenen schwarzen oder weißen Design (Settings)
- **Audio to DAW:** Länge in Steps (1 bis 1024), ein Knopf für den Mix und einer je Mixerkanal, einzeln oder gemeinsam ziehbar. 24-Bit-WAV
- **Ein Tempo für alles:** Clocks und Sequencer mit eigenem BPM-Regler folgen dem Master-Tempo oben oder dem Host, per Rechtsklick lösbar
- **DAW:** Tempo und Position vom Host, MIDI, 16 Makros, Level und Mute der 16 Kanäle automatisierbar, 16 zusätzliche Mono-Ausgänge

Bedienung und Installation: [INSTALL.txt](INSTALL.txt). Urheber und Lizenzen aller Module: [CREDITS.md](CREDITS.md).

## Was fehlt
Module, die eigene Dateien laden (Sampler), Modul-Displays und die Kontextmenüs der Originale sind nicht dabei. Die Originalgrafiken der Frontplatten sind nicht dabei, weil viele nicht frei lizenziert sind. Zehn Sammlungsmodule verraten ihre Positionen nicht und sind automatisch angeordnet. Ein paar Module gibt es nur im Plugin, weil sie im Browser nicht laufen.

## Aufbau
- `Engine/` – C-Schnittstelle, eigene Module (`native.cpp`) und der Ersatz für alles, was sonst ein Fenster braucht
- `Tools/fetch.sh` – holt die Modulsammlungen in den Ständen aus `versions.json`; `build.py` – baut sie für macOS, Windows (MinGW), WebAssembly und Linux
- `Tools/catalogue.*` – prüft jedes Modul einzeln und schreibt `Web/catalogue.json`; `bank.js` – rendert, misst und pegelt die Presets
- `Web/` – Oberfläche, Patch-Generator (`gen.js`), Browser-Version; `Source/` – Plugin-Hülle (JUCE)

## Lizenz
GPL-3.0. Grundlage sind VCV Rack und die fensterlose Anpassung aus DISTRHO Cardinal. Eigenständiges Projekt ohne Verbindung zu VCV, DISTRHO oder den genannten Herstellern.
