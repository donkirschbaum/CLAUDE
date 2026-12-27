#!/bin/bash
# Scherben Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere Scherben ..."
rm -rf "$DEST/VST3/Scherben.vst3" "$DEST/Components/Scherben.component"
cp -R "Scherben.vst3" "$DEST/VST3/"
cp -R "Scherben.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/Scherben.vst3" "$DEST/Components/Scherben.component" 2>/dev/null

if [ -d "Scherben.app" ]; then
  rm -rf "/Applications/Scherben.app"
  cp -R "Scherben.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/Scherben.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/Scherben.vst3"
echo "  AU:   $DEST/Components/Scherben.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "Scherben findest du unter Plug-Ins > donkirschbaum > Scherben (Audio-Effekt)."
