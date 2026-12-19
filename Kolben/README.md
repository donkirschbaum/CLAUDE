# Kolben

Kick-Synthesizer mit 200 Presets: Sinus/Rechteck-Oszillator, Pitch-Hüllkurve, schneller LFO, Attack-Impuls, Rauschen und Sättigung. VST3, AU und CLAP, dazu eine Web-Version in `web/index.html`.

Eigenständige Entwicklung nach dem Prinzip analoger Kick-Synthesizer, ohne Verbindung zu einem Hersteller.

Die Mac-Version baut `.github/workflows/build-kolben.yml` und legt sie unter dem Release `kolben-latest` ab.

Selbst bauen: im Ordner `Kolben`

    git clone --recursive https://github.com/DISTRHO/DPF.git
    make TARGETS="vst3 clap au"

Presets stehen in `presets/presets.txt`. Nach Änderungen:

    g++ -O2 -o bp presets/build.cpp && ./bp presets/presets.txt src/Presets.hpp presets/presets.js.txt

Framework: DPF (ISC). Schrift: Barlow Condensed (OFL 1.1). Lizenztexte in `LIZENZEN/`.
