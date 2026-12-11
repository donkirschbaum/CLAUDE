# TROMMEL-8

8-Kanal-Analog-Drumsynth mit Step-Sequencer als AU/VST3-Plugin für macOS (Apple Silicon und Intel) und als Standalone-App.
Die Kanalaufteilung ist an klassische analoge Drumsynths wie die Vermona DRM1 angelehnt (Kick, zwei Drums, Multi, Snare, zwei Hi-Hats, Clap) und übernimmt deren Reglersatz pro Kanal. Die Klangmodelle, die Bedienoberfläche und der Name sind eigenständig; es besteht keine Verbindung zum Hersteller.

![TROMMEL-8](docs/screenshot.png)

## Plugin bekommen
Jeder Push auf `Trommel8/` baut das Plugin über GitHub Actions („Build TROMMEL-8 macOS“).
Fertige ZIP: Release **`trommel8-latest`** → `TROMMEL-8-macOS.zip` (oder unter Actions → Artifacts).
Installation: siehe [`INSTALLIEREN.txt`](INSTALLIEREN.txt).

## Funktionen
- 8 Kanäle mit je 7 Klangreglern + Pan + Volume (Parametersatz wie bei der DRM1 MKIV), alle automatisierbar
- Hi-Hats wahlweise offen/geschlossen, Hat Choke, Kunsthall für Snare und Clap
- Klang-Zufall pro Kanal (RND im Kanalzug) und global („Alles zufällig“ würfelt Muster und Klänge)
- 200 Werks-Presets in 10 Genres (Tech House, Deep House, Dub Techno, Micro House, Minimal, Rominimal, Techno, Electro, Breaks, Downtempo) und eigene Presets
- 16-Step-Sequencer mit Akzenten, Swing und eigener Steplänge pro Spur (Polymetrik)
- Pro Spur: Mute, Solo, Random (stimmtypische Zufallsmuster), Clear, Längen-Drehregler
- Host Sync zu Ableton (Start/Stopp, Tempo, Taktposition) oder interne Clock
- MIDI-Noten ab C1 spielen die Stimmen
- **Export Audio to Ableton (alle Spuren)**: jede Spur als eigene, nahtlos loopbare Stereo-WAV per Drag & Drop, optional mit Mix-Spur

## Aufbau
- `Source/Presets.h` – Werks-Presets (Klang-Rollen + genretypische Muster, regelbasiert erzeugt)
- `Source/DrumEngine.h` – Klangerzeugung, Sequencer-Raster, Zufallsmuster, Offline-Rendering (ohne JUCE)
- `Source/PluginProcessor.*` – Parameter, Clock, Mute/Solo, Zustand, WAV-Export
- `Source/PluginEditor.*` – Oberfläche
- `Tests/EngineTest.cpp` – Engine-Test (läuft im CI), `Tests/PluginTest.cpp` – Plugin-Test mit Screenshot (`-DT8_TESTS=ON`)

## Selbst bauen
```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j 8
```
