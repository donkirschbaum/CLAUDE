# Ritmo – Afro-Latin Percussion Machine (AU / VST3 / Standalone)

Begleit-Percussion für die DAW: 47 Rhythmen in 6 Stilen (Son & Salsa, Rumba, Afro & Afrika, Karibik, Brasil, Peru & Welt), 17 Instrumente, 8 Klang-Kits, Fill, Intensität/Jam, Random, Editor und Mixer. Alle Klänge werden live synthetisiert.

## Download
Release **[ritmo-latest](../../releases/tag/ritmo-latest)** → `Ritmo-macOS.zip` (Apple Silicon und Intel). Installation siehe `INSTALLIEREN.txt`.

## Host-Sync
Der Host-Knopf (Standard im Plugin) koppelt Start/Stopp und Tempo an die DAW; der Rhythmus läuft taktgenau zur Song-Position. ‹ › schalten zum vorherigen/nächsten Rhythmus, während der Wiedergabe am Taktende.

## Aufbau
- `Source/RitmoEngine.*` – Klangerzeugung und Sequencer (ohne JUCE, mit `Tests/EngineTest.cpp` testbar)
- `Source/PluginProcessor.*` – Host-Sync, MIDI-Noten, Zustand
- `Source/PluginEditor.*` + `Resources/index.html` – Oberfläche (WebView, dieselbe Seite wie die Web-Version)

## Selbst bauen
```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j 8
```
