# GEZEITEN

Stereo-Filter-Effekt mit Step-Sequencer (VST3, AU, Standalone) für macOS und Windows.

![Oberfläche](docs/screenshot.png)

- zwei Multimode-Filter (Tiefpass, Bandpass, Hochpass, Kerbe) mit getrennter Güte und Resonanz, 2x Oversampling, stimmstabile Eigenschwingung
- fünf Verschaltungen: stereo, seriell, parallel, zwei mit Rückkopplung, auch durch den Effekt
- je Filter ein LFO mit 64 Formen, Hüllkurve und Hüllkurvenfolger
- Sequencer mit 32 Steps, 7 Spuren und 8 Patterns, synchron zum Host
- 15 Effekte vor oder nach dem Filter, Rausch- und Metallquelle, VCA mit Sättigung
- XY-Pad mit Aufnahme in die Steps
- 256 Presets in 16 Stilen, Zufall gesamt und je Bereich

GEZEITEN ist ein eigenständiges Plugin mit eigenem Code und eigener Gestaltung. Die Idee „zwei Filter plus Sequencer plus rückgekoppelter Effekt“ ist von Hardware-Filterboxen inspiriert; es besteht keine Verbindung zu deren Herstellern.

Bauen: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`

Klangtest: `c++ -std=c++17 -O3 -ISource Tests/EngineTest.cpp -o engine-test && ./engine-test`

Schrift: Familjen Grotesk (SIL Open Font License, siehe `Fonts`).
