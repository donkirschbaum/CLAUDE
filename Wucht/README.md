# WUCHT – Kick- und Bass-Synthesizer

Kick Engine und Bass Engine mit gemeinsamem Root Key, Sequencer bis 128 Steps und 200 Klängen mit eigenen Sequenzen. AU, VST3 und Standalone für macOS (Apple Silicon und Intel) sowie eine Web-Version.

**Download:** [WUCHT-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/wucht-latest/WUCHT-macOS.zip) · [WUCHT-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/wucht-latest/WUCHT-Web.html)

![WUCHT](docs/screenshot.png)

- **Kick Engine:** Körper, Sub, zweistufige Tonhöhen-Hüllkurve, FM, 6 Klick-Typen, Rauschen, Tok, 5 Verzerrer, Filter, EQ, Kompressor, Rumble
- **Bass Engine:** 2 Oszillatoren mit Unison, Sync und Ringmodulation, Sub, FM, Wavefolder, 7 Filter (Ladder, Acid, Vowel ...), Glide, Verzerrer, Chorus, Phaser, Ducking durch die Kick
- **Sequencer:** Kick und Bass getrennt, je 1 bis 128 Steps, Velocity, Note, Länge, Chance, Roll, Shift und Slide pro Step, 8 Slots
- **Modulation:** 4 Automation Lanes und 4 LFOs, frei belegbar
- **Random:** einzeln, gemeinsam und Master
- **DAW:** Host-Sync, Einzelausgänge für Kick und Bass, WAV per Ziehen auf die Spur

Bedienung und Installation: [INSTALLIEREN.txt](INSTALLIEREN.txt)

## Aufbau
- `Source/Engine.h` – Klangkern, eine Quelle für Plugin und Browser
- `Tools/params.py`, `Tools/bank.py` – alle Parameter und die Werksbank; `Tools/build.py` erzeugt daraus `Params.h`, `Bank.h`, `data.json`
- `Tools/levels.json` – Pegelabgleich: `./engine-test levels > Tools/levels.json`
- `Web/page.html`, `Web/build.sh` – Oberfläche; ergibt `Web/index.html`, die auch im Plugin läuft
- `Tests/` – Klangkern und Plugin-Hülle
