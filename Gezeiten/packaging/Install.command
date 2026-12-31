#!/bin/bash
# GEZEITEN Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere GEZEITEN ..."
rm -rf "$DEST/VST3/GEZEITEN.vst3" "$DEST/Components/GEZEITEN.component"
cp -R "GEZEITEN.vst3" "$DEST/VST3/"
cp -R "GEZEITEN.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/GEZEITEN.vst3" "$DEST/Components/GEZEITEN.component" 2>/dev/null

if [ -d "GEZEITEN.app" ]; then
  rm -rf "/Applications/GEZEITEN.app"
  cp -R "GEZEITEN.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/GEZEITEN.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/GEZEITEN.vst3"
echo "  AU:   $DEST/Components/GEZEITEN.component"
echo ""
echo "DAW neu starten und Plugins neu suchen lassen."
echo "Du findest GEZEITEN unter Plug-Ins > donkirschbaum > GEZEITEN (Audio-Effekt)."
