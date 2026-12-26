# HOUSE VOX

House-Vocal-Generator und Chopper: Browser-Version und AU/VST3-Plugin für macOS, beide mit derselben Oberfläche.

## Funktionen
- Textfeld, 28 frei erfundene Stimm-Charaktere (synthetisch, Englisch, gesprochen - kein Gesang), 200 fertige Phrasen
- Zwei Stimm-Engines: **Sofort** (eSpeak/meSpeak, offline, robotisch) und **Natürlich** (Kokoro, Download)
- „In den Editor laden“: erzeugt die Phrase und setzt direkt die Wort-Slices
- Optional ElevenLabs mit eigenem API-Key (kostenpflichtiger Dienst)
- Granulator (Live/Freeze/Scan), Zufallsknopf je Effekt
- Slices im Raster stauchen und dehnen (Tonhöhe bleibt)
- Tune und Speed unabhängig voneinander
- CHOP: ein Slice pro Wort (geschätzt, frei verschiebbar), beliebig viele weitere Slices
- Loop-Raster: verschieben, duplizieren, reverse, pitch, mute, shuffle
- 1/2/4/8 Takte, Master-BPM, Host-Sync (Plugin: Songposition der DAW, Browser: MIDI-Clock)
- Vocoder, Distort, Crush, Filter, Delay, Ping-Pong, Tape Echo, Chorus, Reverb
- Eigene oder lizenzierte Acapellas laden (bis 30 s)
- Export: Ziehen in die DAW (Plugin), WAV speichern (Browser)

Echte Sänger werden nicht nachgebildet. [Referenzliste mit 100 House-Vocals](docs/100-house-vocals.md) (nur Titel und Namen).

## Browser-Version
`Web/index.html` in Chrome oder Edge öffnen. Die Offline-Stimme steckt in der Datei (`Web/vendor/mespeak.bundle.js`: meSpeak 2.0.2 / eSpeak, GPL). Nur bei „Natürlich“ wird Kokoro-82M (Apache 2.0, ca. 90 MB) von Hugging Face geladen; die Bibliothek kommt von jsDelivr.

## Plugin
GitHub → **Actions** → „Build HOUSE VOX macOS“ → letzter Lauf → unter **Artifacts** `HouseVox-macOS` laden. Anleitung: `INSTALLIEREN.txt`.

Hinweise: Bei aktivem HOST SYNC läuft der Loop mit dem DAW-Transport (ohne MIDI-Noten). Gezogene Loops liegen in `~/Music/HouseVox`.

## Entwickeln
```
./Web/build.sh                  # Web/index.html aus Web/src bauen
node Tests/dsp.test.js          # Audio-Engine testen
cmake -B build -DHV_TESTS=ON && cmake --build build --config Release
```
