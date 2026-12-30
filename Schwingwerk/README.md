# SCHWINGWERK

Physical-Modelling-Synthesizer: Zwei schwingende Objekte sind durch eine Feder verbunden und werden mit einem Schlägel oder mit Rauschen angeregt. Web-Version, Mac-Plugin (VST3, AU, Standalone) und Windows-Plugin (VST3, Standalone) teilen sich Klangkern, Klänge und Oberfläche.

![Schwingwerk](docs/screenshot.png)

- **Neun Objekte**: Saite, Stab, Marimbastab, Platte, Fell, offenes und gedecktes Rohr, Glocke, Glas, je bis 48 Teiltöne
- **Echte Kopplung**: Die Feder wirkt in beide Richtungen und wird je Sample ohne Verzögerung gelöst, dadurch bei jeder Einstellung stabil. Der Grundton wird nachgestimmt
- **Anregung**: Schlägel mit Härte, Anschlaggeräusch und Wirbel, dazu Rauschen mit Farbe, Dichte und Hüllkurve
- **48 Klänge** in 8 Kategorien, pegelgleich, dazu Random und eigene Klänge
- **Arpeggiator** im Takt der DAW, Drive, Klangregler, Chorus, Pingpong-Delay, Hall, 12 Stimmen

Eigenständige Entwicklung. Klangkern, Klänge und Oberfläche sind neu geschrieben.

## Bekommen
- **Mac**: Release [`schwingwerk-latest`](https://github.com/donkirschbaum/CLAUDE/releases/tag/schwingwerk-latest), dann `INSTALLIEREN.txt` folgen
- **Windows**: `SCHWINGWERK-Windows.zip` aus demselben Release, dann `INSTALLIEREN.txt` folgen
- **Browser**: `SCHWINGWERK-Web.html` aus demselben Release laden und öffnen

## Aufbau
- `Source/Engine.h` Klangkern, `Source/Plugin*` Plugin-Hülle
- `Tools/params.py`, `Tools/bank.txt` alle Regler und Klänge als Text; `Tools/build.py` erzeugt daraus `Params.h`, `Bank.h`, `data.json`; `Tools/levels.sh` gleicht die Pegel an
- `Web/page.html` Oberfläche, `Web/build.sh` baut `Web/index.html`
- `Tests/` Prüfung von Klangkern und Plugin-Hülle

Lizenz: GPL v3.0. Schrift: Jost (SIL OFL). Plugin-Rahmen: [JUCE](https://juce.com).
