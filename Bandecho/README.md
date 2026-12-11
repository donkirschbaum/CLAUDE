# BANDECHO – Tape-Echo-Plugin (AU/VST3)

Bandschleifen-Echo mit drei Wiedergabeköpfen und Federhall für Ableton Live auf dem Mac (Apple Silicon und Intel). Klanglich angelehnt an die klassischen Tape-Echo-Geräte der 70er Jahre wie das Roland RE-201 Space Echo – eine eigenständige Nachbildung, nicht mit Roland verbunden.

![BANDECHO](docs/screenshot.png)

## Plugin bekommen
Jeder Push in `Bandecho/` baut das Plugin automatisch über GitHub Actions:
- **Releases** → `bandecho-latest` → `BANDECHO-macOS.zip` herunterladen, oder
- **Actions** → letzter Lauf „Build BANDECHO macOS (AU + VST3)“ → Artifact `BANDECHO-macOS`.

ZIP entpacken, Rechtsklick auf `Install.command` → Öffnen. Details und Bedienung: [`INSTALLIEREN.txt`](INSTALLIEREN.txt).

## Was drin steckt
- **Bandschleife mit 3 Wiedergabeköpfen** (Abstand 1 : 2 : 3), **12 Modi** wie beim Original-Wahlschalter (Einzelköpfe, Kombinationen, mit/ohne Hall, nur Hall)
- **Repeat Rate** als Bandgeschwindigkeit mit trägem Motor → Tonhöhen-Gleiten beim Drehen
- **Intensity** bis in die Selbstoszillation, weich begrenzt durch Bandsättigung
- **Aufnahmekopf** mit Pre-Emphasis und asymmetrischer Sättigung, **Bandverluste** pro Wiederholung
- **Wow & Flutter**, **Tape Age** (Höhenverlust, Rauschen, Leiern)
- **Federhall** aus zwei Federn mit Allpass-Dispersion (das typische „Boing“)
- **Bass/Treble** im Echoweg, auch in der Rückkopplung
- Extras: Stereo-Spread der Köpfe, Dry-Regler für Return-Spuren, Tempo-Sync, 9 Presets

## Aufbau
- `Source/BandechoEngine.h` – komplette DSP ohne JUCE (Bandschleife, Köpfe, Sättigung, Gleichlauf, Federhall, EQ)
- `Source/PluginProcessor.*` – Parameter, Presets, Host-Tempo, Zustand
- `Source/PluginEditor.*` – Oberfläche (Bandfenster, VU-Meter, Regler)
- `Tests/EngineTest.cpp` – prüft Kopfzeiten, Modi, Abklingen und Stabilität bei voller Intensität

## Selbst bauen (optional)
```
cd Bandecho
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j 8
```
Benötigt Xcode-Kommandozeilenwerkzeuge und CMake ≥ 3.22.
