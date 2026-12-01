# PulseForge

Rhythmischer, tempo-synchroner Multi-Effekt für Ableton Live (und jede andere DAW) auf dem Mac –
**Audio Unit + VST3 + Standalone, Universal Binary (Apple Silicon & Intel)**.

![PulseForge](docs/gui.png)

## Download

Fertige Builds: **[Releases](https://github.com/donkirschbaum/CLAUDE/releases?q=pulseforge)** → Release `pulseforge-v…`

- **`PulseForge-…-macOS.pkg`** (empfohlen): Rechtsklick → *Öffnen* → installiert AU + VST3 nach `/Library/Audio/Plug-Ins/`
- **`PulseForge-…-macOS.zip`**: entpacken → Rechtsklick auf `Install.command` → *Öffnen* (enthält auch die Standalone-App)

Danach Ableton Live neu starten → Plug-ins → donkirschbaum → PulseForge.

Jeder Push auf den Branch `pulseforge` baut das Plugin automatisch per GitHub Actions auf einem macOS-Runner
und veröffentlicht ein neues Release.

## Features

| Modul | Funktion |
|---|---|
| **Step-Gate** | 16 Steps, Depth, Gate-Länge, Smooth (Klickfreiheit) |
| **Step-Filter** | LP / BP / HP (TPT-SVF), Cutoff, Resonanz, Sequencer-Tiefe ±6 Oktaven, Glide |
| **Step-Pan** | 16 Steps Panorama, Depth |
| **Granular** | 16 Steps Grain-Anteil, Grain-Größe, Dichte, Pitch (±24 Halbtöne), Detune, Spray, Position, Reverse, Stereo-Spread, Freeze, Mix |
| **Character** | Drive (tanh-Sättigung), Bitcrusher, Downsampling |
| **Delay** | Tempo-synchron (1/16 … 1/2, triolisch, punktiert), Feedback, Ping-Pong |
| **Reverb** | Size, Damping, Mix |
| **Master** | Dry/Wet, Output |
| **Sequencer** | Pro Spur eigene Step-Länge (1/1 … 1/64, punktiert, triolisch) und Step-Anzahl 1–16 → Polymetrik; Swing; Random pro Spur |
| **Sync** | *Host*: folgt Tempo und Song-Position der DAW (Step 1 = Taktanfang) und läuft nur, solange die DAW spielt. *Free*: eigenes Tempo (Free BPM). Statusanzeige: PLAY/STOP, BPM, Takt.Schlag |
| **Master** | RANDOM würfelt alle Spuren und Module musikalisch; **Zurück / Vor** springt durch alle Änderungen (Random, Presets, Regler, Steps) |

Signalfluss: Drive → Crusher → Filter → Gate → Pan → Granular → Delay → Reverb → Dry/Wet.

## 200 Presets in 10 Kategorien

Basics · Trance Gates · Filter Motion · Stutter & Chop · Stereo Motion · Dub & Echo · Lo-Fi & Crush ·
Granular Clouds · Granular Glitch · Pitch Grains (je 20 Stück). Durchblättern mit **<** / **>** oder per Liste;
in Ableton auch über die Programm-Auswahl des Plugins.

Die Presets werden von `tools/gen_presets.py` erzeugt (deterministisch) und sind lautstärke-angeglichen,
damit beim Durchblättern keine Pegelsprünge entstehen.

Alle Parameter (inkl. jedes einzelnen Steps) sind in Ableton automatisierbar.
Im Sync-Modus *Host* folgt jeder Spur-Sequencer der Song-Position der DAW und steht still, solange die DAW gestoppt ist
(Delay- und Hall-Fahnen klingen dabei normal aus).
Im Modus *Free* (oder in der Standalone-App ohne DAW) gilt der Regler *Free BPM*.

## Selbst bauen

```bash
git clone -b pulseforge https://github.com/donkirschbaum/CLAUDE.git PulseForge
cd PulseForge
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DPULSEFORGE_BUILD_TESTS=ON
cmake --build build --config Release -j
```

Benötigt CMake ≥ 3.22 und Xcode Command Line Tools. JUCE 8 wird automatisch geladen.
Die fertigen Plugins liegen danach in `build/PulseForge_artefacts/Release/`.

## Tests

`tests/OfflineTest.cpp` rendert alle 200 Presets mit simuliertem 120-BPM-Host-Transport und prüft
NaN/Inf, Pegel/Stille, dass das Gate-Pattern exakt auf dem Raster schaltet und dass die
Granular-Engine bei +12 Halbtönen wirklich eine Oktave höher klingt. Dazu: Host-Sync aller 4 Spuren bei
40 zufälligen Song-Positionen/Tempi, Free-Modus, 100 Master-Random-Würfe, Zurück/Vor und die Übernahme
alter Live-Sets. Läuft in jedem CI-Build.

## Hinweis

Das Plugin ist nur ad-hoc signiert (nicht notarisiert). Der `.pkg`-Installer umgeht die Quarantäne;
`Install.command` entfernt das Quarantäne-Flag. Für eine Weitergabe an Dritte wäre eine Apple-Developer-ID-Signatur nötig.

Eigenständige Entwicklung, inspiriert vom Konzept rhythmischer Multi-Effekte; kein Code oder Design
von Drittprodukten. JUCE steht unter AGPLv3/kommerzieller Lizenz – für private Nutzung unproblematisch.
