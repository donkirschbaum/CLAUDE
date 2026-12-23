# GLUTKASTEN

Eigenständige Groovebox im Stil der klassischen Röhren-Sampler (AU/VST3, Standalone und Web-Version). Alle Klänge werden selbst berechnet; kein Bezug zu Korg, keine Korg-Daten.

![Oberfläche](docs/screenshot.png)

- 9 Drum-Spuren, 2 Synth-Spuren, 1 Slice-Spur, bis 128 Steps, Akzent, Roll, Swing, Motion (Filter)
- 200 Sound-Presets und 200 Sequencer-Presets in 10 Stilen
- Root Key, Scale, Global Tune, BPM, Host Sync, Random All / Seq / Part
- Tube Drive, Delay, Reverb, Chorus, Decimator, eigene Samples

Nicht enthalten: Audio-Aufnahme/Resampling, Time-Stretch, Song-Modus, Arpeggiator.

`Source/Model.h` Parameter, Presets, Zufall · `Source/Engine.h` Klang und Sequencer · `Web/page.html` Oberfläche (`bash Web/build.sh` baut `index.html`) · `Tests/` Prüfungen
