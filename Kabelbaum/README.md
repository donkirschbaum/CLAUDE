# KABELBAUM

Modulares Rack im West-Coast-Stil: Module, Buchsen, Kabel. Jedes Preset und jedes Zufallsrack ist fertig verkabelt und spielt sofort. VST3, AU und Standalone für macOS (Apple Silicon und Intel), VST3 und Standalone für Windows (64 Bit) sowie eine Browser-Version mit demselben Klangkern.

**Download:** [KABELBAUM-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/kabelbaum-latest/KABELBAUM-macOS.zip) · [KABELBAUM-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/kabelbaum-latest/KABELBAUM-Windows.zip) · [KABELBAUM-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/kabelbaum-latest/KABELBAUM-Web.html)

![KABELBAUM](docs/screenshot.png)

- **528 Presets in 27 Genres:** House, Deep House, Progressive House, Afro House, Amapiano, Acid, Tech House, UK Garage, Tribal, Rominimal, Minimal, Techno, Hard Techno, EBM / Industrial, Hardcore, Trance, Psytrance, Dub, Dubstep, Drum & Bass, Jungle, Breakbeat, Electro, Downtempo, Ambient, IDM und Synthwave
- **Random:** baut ein neues Rack im gewählten Genre mit 23 bis 27 Modulen und rund 70 Kabeln, rendert es kurz vor und gleicht den Pegel an. Einzeln würfelbar: Rhythm, Sound, Cables, jedes Modul
- **Frei verkabelbar:** Audio, Spannung und Pulse lassen sich beliebig mischen, mehrere Kabel pro Buchse, Rückkopplung erlaubt, bis 64 Module
- **DAW:** Host-Sync, MIDI, 32 zuweisbare Automationsregler, das Rack wird im Projekt gespeichert

Bedienung und Installation: [INSTALLIEREN.txt](INSTALLIEREN.txt)

## Module
| Modul | Aufgabe | Funktionsprinzip nach |
|---|---|---|
| COMPLEX WAVE | zwei Oszillatoren, FM, AM, Wellenfaltung | 259 |
| DUAL WAVE | zwei Wellen, Sinus bis Puls | 258 |
| LOW PASS GATE | vier Fotowiderstands-Tore | 292 |
| CONTOURS | vier Hüllkurven, auch zyklisch | 281 |
| RANDOM SOURCE | Rauschen, schwankende und gestufte Zufallsspannung | 266 |
| STAGES | 16 Stufen, zwei Spannungen, zwei Pulse | 248 |
| RESONATOR | zwei Filter bis zur Eigenschwingung | 291 |
| FILTER BANK | zehn feste Bänder | 296 |
| SHIFTER | Frequenzschieber, Ringmodulator | 285 |
| ECHO | Echo im Takt | 288 |
| VOLTAGES | Abschwächer und Versatz | 256 |
| MIXER | Mischpult mit Echo- und Hallweg | 207 / 227 |
| KEYS | Tasten und MIDI | 218 |
| CLOCK, RINGS, PULSE GATE, QUANTIZER, SPRING REVERB | Takt, Schrittkreise, Chance und Wirbel, Tonleiter, Hall | Ergänzungen für Clubmusik |

## Aufbau
- `Source/Engine.h` – Klangkern und Verkabelung (C++17, ohne JUCE)
- `Source/Plugin*` – Plugin-Hülle (JUCE)
- `Tools/modules.js` – Regler, Buchsen und Frontplatten; `Tools/gen.js` – Patch-Generator der 27 Genres
- `Tools/bank.js` – wählt Presets aus gemessenen Patches; `Tools/check.js` – rendert und misst alle
- `Web/build.sh` – ergibt `Web/index.html`, die auch im Plugin läuft
- `Tests/` – Klangkern und Plugin-Hülle

Von den Funktionsprinzipien der Buchla-200-Serie angeregt. Code, Klänge, Namen und Frontplatten sind eigenständig, keine Schaltungsemulation und keine Verbindung zu Buchla. Schrift: Barlow (SIL OFL 1.1).
