# Shruthi XT – AU/VST3-Plugin

Emulation des Mutable Instruments Shruthi-1 mit XT-Bedienfeld als Plugin für Ableton Live (macOS, Apple Silicon und Intel).

## Plugin bekommen
Jeder Push baut das Plugin automatisch über GitHub Actions:
1. Reiter **Actions** öffnen → letzten Lauf „Build macOS (AU + VST3)" wählen.
2. Unten unter **Artifacts** `ShruthiXT-macOS` herunterladen.
3. Anleitung in `INSTALLIEREN.txt` folgen.

Der erste Build dauert etwa 10–15 Minuten (JUCE wird mitgebaut).

## Aufbau
- `Source/ShruthiEngine.*` – Klangerzeugung (Firmware-Logik: Modmatrix, Hüllkurven, LFOs, Sequencer, Arpeggiator, 8-Bit-Oszillatoren, Filterboards)
- `Source/ShruthiBank.*`, `ShruthiBankData.h` – 128 Werksprogramme und Patch-Dekodierung (92-Byte-Format)
- `Source/ShruthiData.h` – Wavetables und Tabellen der Original-Firmware
- `Source/PluginProcessor.*` – Parameter (alle Patch-Werte automatisierbar), MIDI, Host-Tempo, Zustand
- `Source/PluginEditor.*` + `Resources/index.html` – Bedienoberfläche (WebView, identisch zur Web-Version)

## Selbst bauen (optional)
```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j 8
```
Benötigt Xcode-Kommandozeilenwerkzeuge und CMake ≥ 3.22.

## Presets
128 Werks-Presets der Shruthi-1-Firmware und 228 Community-Patches aus dem Mutable-Instruments-Forum (gesammelt in https://github.com/joegiralt/ambika-shruthi-instruments). Die Urheber stehen in den Kategorienamen.

## Lizenz
GPL v3.0 – siehe `LICENSE`. Werksdaten aus der Shruthi-1-Firmware von Émilie Gillet / Mutable Instruments.

## Weitere Projekte in diesem Repo
- [`Volta4/`](Volta4/) – **VOLTA·4**, semimodularer Patch-Drumsynth (AU/VST3, eigener Build „Build VOLTA-4 macOS“, Release `volta4-latest`)
- [`Ritmo/`](Ritmo/) – **Ritmo**, Afro-Latin-Percussion-Machine mit 47 Rhythmen, 17 Instrumenten und DAW-Sync (AU/VST3, Release `ritmo-latest`)
- [`Contrapunkt/`](Contrapunkt/) – **Contrapunkt**, Multi-Playhead-Sequencer: ein Pattern, vier Playheads mit eigenem Tempo, Richtung und Transposition (AU/AU MIDI FX/VST3, Release `contrapunkt-latest`)
- [`Trommel8/`](Trommel8/) – **TROMMEL-8**, 8-Kanal-Analog-Drumsynth mit Step-Sequencer, 200 Genre-Presets, Mute/Solo/Random/Steplänge pro Spur und Stem-Export nach Ableton (AU/VST3, Release `trommel8-latest`)
- [`Bandecho/`](Bandecho/) – **BANDECHO**, Bandecho mit drei Wiedergabeköpfen, 12 Modi, Federhall, Bandsättigung und Wow/Flutter im Stil der klassischen Tape-Echos (AU/VST3-Effekt, Release `bandecho-latest`)
- [`Vierklang/`](Vierklang/) – **VIERKLANG**, vierstimmiger Hybrid-Synth mit Multi-Oszillator, drei Effekten, 16-Step-Sequencer und 128 Presets, Aufbau nach Art des minilogue xd (AU/VST3, Release `vierklang-latest`)
- [`Dubkammer/`](Dubkammer/) – **DUBKAMMER**, Dub-Chord-Synthesizer mit Sequencer, 200 Klängen, 200 Sequenzen, Space Echo, Tape Delay und Reverse (AU/VST3 und Web-Version, Release `dubkammer-latest`)
- [`ShruthiFM1/`](ShruthiFM1/) – **SHRUTHI-4**, die Shruthi-XT-Engine als vierstimmige Firmware für den M-VAVE FM-1, als .rfm1 für RemoteFM1 (Release `shruthi-fm1-latest`)
- [`Traube/`](Traube/) – **Traube**, generativer Akkord-Sequencer mit eingebautem Synth, MIDI-Ausgang und MIDI-Clips per Ziehen (AU/VST3, Release `traube-latest`)
- [`Schwingwerk/`](Schwingwerk/) – **SCHWINGWERK**, Physical-Modelling-Synth mit zwei gekoppelten Objekten (Saite, Stab, Platte, Fell, Rohr, Glocke, Glas), 48 Klängen, Arpeggiator und Effekten (AU/VST3 und Web-Version, Release `schwingwerk-latest`)
- [`Wucht/`](Wucht/) – **WUCHT**, Kick- und Bass-Synth mit gemeinsamem Root Key, Sequencer bis 128 Steps, 200 Klängen und 200 Sequenzen, 8 Pattern-Slots, 4 Automation Lanes, 4 LFOs und Audio-Export für Kick und Bass einzeln (AU/VST3 und Web-Version, Release `wucht-latest`)
- [`Tiefgang/`](Tiefgang/) – **TIEFGANG**, Bassline-Generator mit eingebautem Synth: 12 Stile, 8 Takes, Lock für Rhythmus und Noten, 18 Klänge, MIDI und Audio per Ziehen (AU/VST3 und Web-Version, Release `tiefgang-latest`)
- [`Glutkasten/`](Glutkasten/) – **GLUTKASTEN**, Groovebox mit 9 Drum-, 2 Synth- und 1 Slice-Spur, 200 Sound- und 200 Sequencer-Presets (AU/VST3 und Web-Version, Release `glutkasten-latest`)
- [`Schwarm/`](Schwarm/) – **Schwarm**, Granular-Synthesizer mit 4 Layern, FM, eigenen Samples, 2 LFOs und 12 Presets (AU/VST3, Release `schwarm-latest`)
- [`Scherben/`](Scherben/) – **Scherben**, Granular-Effekt mit Tonfeld, zwei Effektplätzen, Freeze, 4 LFOs und 16 Presets (AU/VST3-Effekt, Release `scherben-latest`)
- [`Kernschlag/`](Kernschlag/) – **KERNSCHLAG 8**, 8-Spur-Drummachine mit Sequencer, Locks, Morph und vielen Würfeln (AU/VST3 und Web-Version, Release `kernschlag-latest`)
- [`Fernweh/`](Fernweh/) – **FERNWEH**, Mehr-Engine-Synth mit 13 Engines, 1020 Klängen, Grid-Sequencer, Sampler und Vierspur-Tape (AU/VST3 und Web-Version, Release `fernweh-latest`)
- [`Kreuzblende/`](Kreuzblende/) – **KREUZBLENDE**, 8-Spur-Performance-Sampler mit Parameter-Locks, 16 Szenen und Crossfader, 512 Sets und 384 Klängen (AU/VST3 und Browser-Version, Release `kreuzblende-latest`)
- [`Schlagfertig/`](Schlagfertig/) – **SCHLAGFERTIG**, Groovebox und Sampler mit 4 Gruppen à 12 Pads, 320 Projekten, 720 Klängen, 6 Send- und 12 Punch-in-Effekten (AU/VST3 und Web-Version, Release `schlagfertig-latest`)
- [`Hammerwerk/`](Hammerwerk/) – **HAMMERWERK**, 12-Spur-Drum-Maschine mit 40 Klangmaschinen, Parameter-Locks, Szenen, Makros, 576 Kits und 1280 Klängen (AU/VST3 und Browser-Version, Release `hammerwerk-latest`)
- [`Oberton/`](Oberton/) – **OBERTON**, FM-Groovebox mit 16 Spuren, vier Klangmaschinen, Sequencer mit Locks bis 128 Steps, 1050 Sounds und 128 Grooves (AU/VST3 und Browser-Version, Release `oberton-latest`)
- [`Kabelbaum/`](Kabelbaum/) – **KABELBAUM**, modulares Rack im West-Coast-Stil mit 18 Modulen, 528 fertig verkabelten Presets in 27 Genres und Zufallsracks (AU/VST3 und Browser-Version, Release `kabelbaum-latest`)
- [`Hundertwerk/`](Hundertwerk/) – **HUNDERTWERK**, modulares Rack nur mit Modulen nach Art der 100er-Serie: 28 Module, 192 fertig verkabelte Presets in sechs Stilen, RANDOM, HOST-Sync, Audio- und MIDI-Export (AU/VST3 und Browser-Version, Release `hundertwerk-latest`)
- [`Eigensinn/`](Eigensinn/) – **EIGENSINN**, West-Coast-Synth mit Komplexoszillator, Low Pass Gate, Cycler und Sequenz, 2048 Presets, Master Random und Random je Sektion (AU/VST3 und Browser-Version, Release `eigensinn-latest`)
- [`Sammelsurium/`](Sammelsurium/) – **SAMMELSURIUM**, modulares Rack mit über 1500 Open-Source-Modulen (Mutable Instruments, Befaco, Benjolin, Drums und mehr), 592 Presets in 37 Genres, 16-Kanal-Mixer und Export einzelner Spuren per Ziehen (AU/VST3 und Browser-Version, Release `sammelsurium-latest`)
- [`Doppelrungler/`](Doppelrungler/) – **DOPPELRUNGLER**, patchbarer Doppel-Synth nach dem Prinzip von Rob Hordijks Benjolin: zwei Einheiten, 29 Ausgänge, 16 Eingänge, 34 Presets und Zufallspatches (AU/VST3 und Browser-Version, Release `doppelrungler-latest`)
- [`Sandbank/`](Sandbank/) – **SANDBANK**, vierstimmiger Wavetable-/FM-Synth mit animierter 12-Band-Filterbank, 15-Spur-Sequencer und 2048 Presets, Master Random und Random je Sektion (AU/VST3 und Browser-Version, Release `sandbank-latest`)
