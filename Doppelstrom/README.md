# Doppelstrom

Stereo-Effekt (VST3 für Mac und Windows, zusätzlich AU für Mac): zwei Tiefpassfilter
und ein digitales Delay in einem gemeinsamen Feedback-Netz.

![Doppelstrom](docs/screenshot.png)

Der Signalaufbau ist von Hardware wie dem Jomox T-Resonator inspiriert. Klangengine,
Name und Oberfläche sind eigenständig. Das Projekt steht in keiner Verbindung zu Jomox,
und der Klang wurde nicht an einem Gerät abgeglichen.

## Regler

| Regler | Funktion |
|---|---|
| Drive | Eingangspegel; bestimmt auch, wie leicht der LFO neu startet |
| Env < LFO | links: LFO, vom Hüllkurvenfolger geöffnet; rechts: freier LFO |
| LFO Rate | 0,15 bis 22 Hz |
| Cutoff | Grenzfrequenz, 24 dB/Oktave |
| Howl < Res | rechts: Resonanz bis zur Selbstoszillation; links: tiefes Bassheulen |
| Mod Depth | Stärke und Richtung der Cutoff-Modulation |
| Delay In | Delay-Anteil in das Filter, positiv oder invertiert |
| Delay Fb | Filterausgang zurück in das Delay |
| Cross | Ausgang eines Filters in das andere, positiv oder invertiert |
| FM | ein Filter moduliert die Grenzfrequenz des anderen |

**Sync:** Der Schalter unter dem LFO stellt die Rate von Hz auf Notenwerte (8/1 bis 1/64, auch
punktiert und triolisch); der LFO folgt dabei der Songposition. Der Schalter neben dem
Delay-Programm stellt Twin Delay und die lange Zeit von Long + Short auf Notenwerte
(1/64 bis 1/1). Passt eine Zeit nicht in 4 Sekunden, wird sie halbiert.

**Würfel:** je einer für A, B und die Mitte (Cross, FM, Delay-Programm); "Random" oben würfelt
alles außer Mix, Output, Limiter und Bypass.

**Presets:** 10 Starter und 1024 weitere in 16 Kategorien, erzeugt mit `Tools/MakeBank.cpp`
aus einem Rezept je Kategorie und automatisch auf Pegel und Ähnlichkeit geprüft.

Delay-Programme: Chorus + Reverb, Flanger + Reverb, Pipes 4, Pipes 6, Twin Delay
(bis 0,5 s), Long + Short (bis 1 s), Reverb Small, Reverb Large.

Installation: siehe [INSTALLIEREN.txt](INSTALLIEREN.txt).

## Selbst bauen

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

## Lizenz

Das Plugin nutzt [JUCE 8](https://juce.com), das unter AGPLv3 oder einer JUCE-Lizenz steht.
Wer das Plugin weitergibt, muss eine der beiden Lizenzen einhalten.
