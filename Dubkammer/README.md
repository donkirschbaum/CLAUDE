# DUBKAMMER

Dub-Chord-Synthesizer mit Sequencer und eingebauter Effektkette. Web-Version und Mac-Plugin (VST3, AU, Standalone) teilen sich Klangkern, Presets und Oberfläche.

![Dubkammer](docs/screenshot.png)

- **Akkorde**: 26 Akkordtypen auf einer Taste, mit Umkehrung, vier Lagen, Strum und Grundton im Bass, 24 Stimmen
- **Klang**: zwei Oszillatoren mit 7 Wellen, Sub, Rauschen, 5 Filtertypen, zwei Hüllkurven, zwei LFOs
- **Effekte**: Space Echo mit drei Köpfen und Federhall, Tape Delay, Reverse, Hall mit Shimmer und Freeze, Drive, Phaser, Chorus, Auto-Pan/Tremolo, Pump, Lo-Fi, Dub-Filter (LP, HP, BP), Kompressor
- **200 Klänge und 200 Sequenzen** in 10 Kategorien, eins zu eins zugeordnet und frei tauschbar
- **Sequencer**: bis 64 Schritte, je Schritt Ton, Akkord, Anschlag, Länge (bis 64 Schritte), Zufall, Echo-Wurf und Reverse
- **Modulation**: optionale Spuren für Velocity und Step Length, ein Balken je Step, eigene Länge von 1 bis 64 Steps
- **Global**: Tune +/- 24 Halbtöne und Step Length für alle Steps
- **Random**: für Sequenz, Sound-Engine, Effekte oder alles zusammen, automatisch pegelgleich
- **MIDI Map**: jeder Regler, Schalter, Step und Modulations-Balken lässt sich auf einen Controller legen
- **Host-Schalter**: Tempo, Start und Position der DAW, im Browser per MIDI-Clock
- **Audio-Export**: nahtloser Loop oder mit Ausklang, im Plugin direkt auf die Spur ziehen, im Browser als WAV

## Bekommen
- **Windows**: `DUBKAMMER-Windows.zip` aus demselben Release (VST3 + Standalone, Windows 10/11)
- **Mac**: Release [`dubkammer-latest`](https://github.com/donkirschbaum/CLAUDE/releases/tag/dubkammer-latest), dann `INSTALLIEREN.txt` folgen
- **Browser**: `DUBKAMMER-Web.html` aus demselben Release laden und öffnen

## Aufbau
- `Source/Engine.h` Klangkern, `Source/Plugin*` Plugin-Hülle
- `Tools/params.py`, `Tools/bank.txt` alle Regler und Presets als Text; `Tools/build.py` erzeugt daraus `Params.h`, `Bank.h`, `data.json`
- `Web/page.html` Oberfläche, `Web/build.sh` baut `Web/index.html`
- `Tests/` Prüfung aller Presets und der Plugin-Hülle

Lizenz: GPL v3.0. Schriften: Saira Stencil One und Barlow (SIL OFL). Plugin-Rahmen: [JUCE](https://juce.com).
