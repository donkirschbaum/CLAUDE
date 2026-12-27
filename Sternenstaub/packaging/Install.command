#!/bin/bash
# Sternenstaub Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere Sternenstaub ..."
rm -rf "$DEST/VST3/Sternenstaub.vst3" "$DEST/Components/Sternenstaub.component"
cp -R "Sternenstaub.vst3" "$DEST/VST3/"
cp -R "Sternenstaub.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/Sternenstaub.vst3" "$DEST/Components/Sternenstaub.component" 2>/dev/null

if [ -d "Sternenstaub.app" ]; then
  rm -rf "/Applications/Sternenstaub.app"
  cp -R "Sternenstaub.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/Sternenstaub.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/Sternenstaub.vst3"
echo "  AU:   $DEST/Components/Sternenstaub.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "Sternenstaub findest du unter Plug-Ins > donkirschbaum > Sternenstaub (Audio-Effekt)."
