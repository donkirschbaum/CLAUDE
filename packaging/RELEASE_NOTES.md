## PulseForge 1.2.1 – Host-Sync, eigene Step-Längen pro Spur, Master-Random, Zurück/Vor

**Neu in 1.2.1**
- Im Sync-Modus *Host* läuft PulseForge erst, wenn Ableton spielt. Bei gestoppter DAW steht der Sequencer
  auf dem Step unter der Abspielposition und startet mit Play exakt synchron (Step 1 = Taktanfang).
  Delay- und Hall-Fahnen klingen nach dem Stoppen normal aus. *Free* und die Standalone-App laufen weiterhin frei.

**Neu in 1.2**
- **Host-Sync** mit Wahlschalter *Host / Free*:
  - *Host*: folgt Tempo und Song-Position von Ableton (Step 1 liegt auf dem Taktanfang, auch nach Loops und Sprüngen);
    bei gestoppter DAW wartet der Sequencer (ab 1.2.1).
  - *Free*: eigenes Tempo über *Free BPM* (gilt auch in der Standalone-App ohne DAW).
  - Statusanzeige oben links: SYNC PLAY/STOP, BPM, Takt.Schlag.
- **Pro Spur (Gate, Filter, Pan, Granular) eigene Drehregler** für Step-Länge (1/1 … 1/64, punktiert, triolisch)
  und Step-Anzahl (1–16) – damit sind polymetrische Patterns möglich.
- **RANDOM** würfelt alle Spuren und Module musikalisch (Euklidische Rhythmen, passende Takte, Pegelausgleich).
- **Zurück / Vor**: springt durch alle Änderungen – Random, Presets, Drehregler, gemalte Steps (bis 200 Schritte).
- Live-Sets aus 1.0/1.1 laden weiter: die alte globale Rate/Länge wird auf alle Spuren übertragen.

**Installation (empfohlen):** `PulseForge-1.2.1-macOS.pkg` herunterladen → Rechtsklick → *Öffnen* → durchklicken.
Danach Ableton Live neu starten. In Ableton: Browser → Plug-ins → donkirschbaum → PulseForge.

**Alternativ:** `.zip` entpacken → Rechtsklick auf `Install.command` → *Öffnen* (enthält auch die Standalone-App).
