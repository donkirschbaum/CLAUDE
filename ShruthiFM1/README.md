# SHRUTHI-4 – Shruthi XT als FM-1-Firmware

Die Klangerzeugung des Shruthi-XT-Plugins (`../Source/ShruthiEngine.*`) als Firmware für den M-VAVE FM-1, vierstimmig. Die Engine ist eine Zeile-für-Zeile-Übersetzung nach C und klingt Sample für Sample wie das Plugin (geprüft bei jedem Build: `tests/compare.py`).

## Firmware bekommen
Jeder Push baut sie über GitHub Actions („Build SHRUTHI-4 for the FM-1“) und legt sie in den Release **`shruthi-fm1-latest`**:

- **`SHRUTHI-4-x.y.z.rfm1`** für RemoteFM1: in der iOS-App unter *Firmware > Add firmware…* hinzufügen (oder in den Firmware-Ordner der App legen). Auf dem FM-1 muss dafür die RemoteFM1-Firmware laufen; es dient dann als Bedienfeld, der Klang kommt aus dem iPhone/iPad.
- Dieselbe Datei läuft auch auf [remotefm1.com](https://remotefm1.com/): Datei auf die Seite ziehen.

## Bedienung
| Taste | Seiten (Taste nochmal oder ALGO: nächste Seite) |
|---|---|
| HOME | PLAY: Cutoff, Resonanz, Amp-Attack, Amp-Release |
| EDIT | OSC 1 · OSC 2 · MIXER · FILTER |
| FX | BOARD (8 Filterboards) · BOARD 2 |
| ENV | ENV 1 · ENV 2 |
| LFO | LFO 1 · LFO 2 |
| SEL | MATRIX (12 Zeilen) · OP 1 · OP 2 |
| GLO | VOICES (1–4 Stimmen, Tastatur-Oktave, Portamento, Legato) · SYSTEM (Feinstimmung, Raga-Skalen, Lo-Fi, Farbe) |
| ARP | ARP (Modus Keys/Arp/Seq, Richtung, Umfang, Pattern) · CLOCK (Tempo, Teiler, Groove) |
| SEQ | STEPS (Schritt, Note, Gate, Control) · SEQUENCE (Länge, Velocity, Modus, Tempo) |

- **K1–K4**: die vier Werte der Seite. **SELECT**: alle Seiten der Reihe nach.
- **PRESET**: Programme – U01–U32 (eigene), dann die 128 Werksprogramme des Shruthi-1 und 228 aus der Community.
- **SAVE**: Speicherplatz mit PRESET wählen, SAVE nochmal bestätigt; jede andere Taste bricht ab.
- **PLAY**: Hold (in Keys) bzw. Jam/Latch (in Arp und Seq). **REC**: Step-Aufnahme, die Tasten schreiben die Schritte.
- **OCT− / OCT+**: Oktave der Tastatur. Tastendruck wird zu Aftertouch.
- MIDI-Eingang: Noten, Pitchbend, Modwheel (CC 1), Breath (CC 2), Pedal (CC 4), CC A/B (CC 16/17), Program Change.

Im Arp- und Seq-Modus spielt der Shruthi einstimmig wie das Original, im Keys-Modus vierstimmig.

## Aufbau
- `app/dsp/shr.c` – Engine (aus dem Plugin) und 4-Stimmen-Verteilung, `shr_data.h`/`shr_bank.h` – Tabellen und Programme
- `app/app.c` – Bedienung, Bildschirm, Speicher
- Plattform: [fm1-base](https://github.com/charlesvestal/fm1-base) (MPL-2.0), im Build auf einen festen Stand geholt

## Selbst bauen
```
git clone https://github.com/charlesvestal/fm1-base base   # Stand: siehe Workflow
git -C base submodule update --init
python3 base/tools/build.py app --host     # Simulator: app/build/host/shruthi4_host tests/sim.txt out
python3 base/tools/build.py app --rfm1     # braucht Emscripten (emcc)
```

## Lizenz
GPL v3.0 oder später (`COPYING`). Werksdaten aus der Shruthi-1-Firmware von Émilie Gillet / Mutable Instruments. fm1-base und felucca-bsp: MPL-2.0.
