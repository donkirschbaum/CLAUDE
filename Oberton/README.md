# OBERTON

FM-Groovebox mit 16 Spuren. Browser-Version und Plugin für Mac (VST3, AU, Standalone) und Windows (VST3, Standalone) teilen sich Klangkern, Presets und Oberfläche. Eigenständige Entwicklung im Geist moderner FM-Grooveboxen: Klangkern, Oberfläche, Sounds und Grooves sind neu geschrieben, es besteht keine Verbindung zu einem Hersteller.

![Oberton](docs/screenshot.png)

- **Vier Klangmaschinen je Spur**: Operator (4-Operator-FM, 10 Verschaltungen), Strike (Drums), Duo Wave (zwei Wellenform-Oszillatoren), Flock (sieben verstimmte Stimmen)
- **24 Stimmen**, 8 Filterstellungen mit Kammfiltern, 3 LFOs, Arpeggiator, Drive, Bitcrush und Downsampling je Spur
- **Sequencer**: 8 Patterns, bis 128 Steps je Spur, eigene Länge und Geschwindigkeit, Akkorde, Locks, Chance, Bedingungen, Retrig, Mikro-Timing, Fill, Ketten, Aufnahme
- **Piano Roll** mit allen 128 Tönen, Mute und Solo je Spur, **Random All** für ein komplett neues Projekt
- **Audio je Spur**: A-Knopf auf eine Audiospur der DAW ziehen (nahtloser Loop, 24 Bit)
- **Effekte**: Chorus, Delay, Hall, Master-Drive, Kompressor, Klangregler
- **1050 Sounds** in 21 Kategorien, **128 Grooves** in 16 Stilen, pegelgleich gemessen, dazu eigene und gewürfelte

## Bekommen
- **Mac**: [OBERTON-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/oberton-latest/OBERTON-macOS.zip), dann `INSTALLIEREN.txt` folgen
- **Windows** (64 Bit): [OBERTON-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/oberton-latest/OBERTON-Windows.zip), dann `Install.bat` starten
- **Browser**: `OBERTON-Web.html` aus demselben Release laden und öffnen

## Aufbau
- `Source/Engine.h` Klangkern, `Source/Plugin*` Plugin-Hülle
- `Tools/params.py` alle Regler, `Tools/sounds.py` Klangrezepte, `Tools/bank.py` misst Kandidaten und wählt die verschiedensten aus, `Tools/grooves.py` baut die Grooves, `Tools/build.py` erzeugt `Params.h` und `data.json`
- `Web/page.html` Oberfläche, `Web/build.sh` baut `Web/index.html`
- `Tests/` Prüfung von Klangkern und Plugin-Hülle

Lizenz: GPL v3.0. Schriften: Krona One und Archivo Narrow (SIL OFL). Plugin-Rahmen: [JUCE](https://juce.com).
