# TIEFGANG

Bassline-Generator mit eingebautem Bass-Synth, als VST3/AU/Standalone für den Mac und als Web-Version. Eigenständige Entwicklung mit eigenem Klangkern, eigenen Stilen und eigener Oberfläche.

![TIEFGANG](docs/screenshot.png)

- 12 Stile, 9 Tonleitern, 7 Grundtonfolgen, 1, 2 oder 4 Takte
- 8 Takes, Lock für Rhythmus und Noten, Vary, Undo
- 18 Klänge: 6 Wellenformen, 24-dB-Filter, Wobble, Drive, mono-sichere Breite, Echo, Duck
- Noten direkt bearbeiten, MIDI und WAV in die DAW ziehen, MIDI-Ausgang für andere Synths

**Download:** [TIEFGANG-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/tiefgang-latest/TIEFGANG-macOS.zip) · [Web-Version](https://github.com/donkirschbaum/CLAUDE/releases/download/tiefgang-latest/TIEFGANG-Web.html) · Anleitung in `INSTALLIEREN.txt`

## Aufbau
- `Source/Engine.h` – Generator, Sequencer, Synth, MIDI- und Audio-Export (derselbe Code im Plugin und im Browser)
- `Source/Plugin*` – JUCE-Hülle, zeigt `Web/index.html` in einer WebView
- `Web/page.html` – Oberfläche, `Web/build.sh` baut daraus `index.html`
- `Tests/` – Tests für Klangkern und Plugin-Hülle

Schrift: Alegreya Sans (SIL Open Font License, `Web/fonts/`).
