#!/bin/bash
# Kolben Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components" "$DEST/CLAP"

echo "Installiere Kolben ..."
rm -rf "$DEST/VST3/Kolben.vst3" "$DEST/Components/Kolben.component"
cp -R "Kolben.vst3" "$DEST/VST3/"
cp -R "Kolben.component" "$DEST/Components/"
rm -rf "$DEST/CLAP/Kolben.clap"
cp -R "Kolben.clap" "$DEST/CLAP/"
xattr -dr com.apple.quarantine "$DEST/VST3/Kolben.vst3" "$DEST/Components/Kolben.component" "$DEST/CLAP/Kolben.clap" 2>/dev/null


# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/Kolben.vst3"
echo "  AU:   $DEST/Components/Kolben.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "Kolben findest du unter Plug-Ins > Kolben Audio > Kolben (Instrument)."
