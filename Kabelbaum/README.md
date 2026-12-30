# KABELBAUM

Modulares Rack im West-Coast-Stil: Module, Buchsen, Kabel. Jedes Preset und jedes Zufallsrack ist fertig verkabelt und spielt sofort. VST3, AU und Standalone für macOS (Apple Silicon und Intel) sowie eine Browser-Version mit demselben Klangkern.

**Download:** [KABELBAUM-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/kabelbaum-latest/KABELBAUM-macOS.zip) · [KABELBAUM-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/kabelbaum-latest/KABELBAUM-Web.html)

![KABELBAUM](docs/screenshot.png)

- **192 Presets:** je 32 für House, Dub, Techno, Tech House, Tribal und Rominimal
- **Zufall:** baut ein neues Rack im gewählten Stil mit 23 bis 27 Modulen und rund 70 Kabeln, rendert es kurz vor und gleicht den Pegel an. Einzeln würfelbar: Rhythmus, Klang, Kabel, jedes Modul
- **Frei verkabelbar:** Audio, Spannung und Pulse lassen sich beliebig mischen, mehrere Kabel pro Buchse, Rückkopplung erlaubt, bis 64 Module
- **DAW:** Host-Sync, MIDI, 32 zuweisbare Automationsregler, das Rack wird im Projekt gespeichert

Bedienung und Installation: [INSTALLIEREN.txt](INSTALLIEREN.txt)

## Module
| Modul | Aufgabe | Funktionsprinzip nach |
|---|---|---|
| KOMPLEXWELLE | zwei Oszillatoren, FM, AM, Wellenfaltung | 259 |
| DOPPELWELLE | zwei Wellen, Sinus bis Puls | 258 |
| TIEFPASSTOR | vier Fotowiderstands-Tore | 292 |
| KURVENQUELLE | vier Hüllkurven, auch zyklisch | 281 |
| ZUFALLSQUELLE | Rauschen, schwankende und gestufte Zufallsspannung | 266 |
| STUFENGANG | 16 Stufen, zwei Spannungen, zwei Pulse | 248 |
| RESONATOR | zwei Filter bis zur Eigenschwingung | 291 |
| KLANGBANK | zehn feste Bänder | 296 |
| SCHIEBER | Frequenzschieber, Ringmodulator | 285 |
| ZEITKETTE | Echo im Takt | 288 |
| SPANNUNGEN | Abschwächer und Versatz | 256 |
| SUMME | Mischpult mit Echo- und Hallweg | 207 / 227 |
| TASTFELD | Tasten und MIDI | 218 |
| TAKTGEBER, PULSRINGE, PULSWEICHE, TONRASTER, FEDERHALL | Takt, Schrittkreise, Chance und Wirbel, Tonleiter, Hall | Ergänzungen für Clubmusik |

## Aufbau
- `Source/Engine.h` – Klangkern und Verkabelung (C++17, ohne JUCE)
- `Source/Plugin*` – Plugin-Hülle (JUCE)
- `Tools/modules.js` – Regler, Buchsen und Frontplatten; `Tools/gen.js` – Patch-Generator der sechs Stile
- `Tools/bank.js` – wählt Presets aus gemessenen Patches; `Tools/check.js` – rendert und misst alle
- `Web/build.sh` – ergibt `Web/index.html`, die auch im Plugin läuft
- `Tests/` – Klangkern und Plugin-Hülle

Von den Funktionsprinzipien der Buchla-200-Serie angeregt. Code, Klänge, Namen und Frontplatten sind eigenständig, keine Schaltungsemulation und keine Verbindung zu Buchla. Schrift: Barlow (SIL OFL 1.1).
