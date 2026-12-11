#!/bin/bash
# BANDECHO Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere BANDECHO ..."
rm -rf "$DEST/VST3/BANDECHO.vst3" "$DEST/Components/BANDECHO.component"
cp -R "BANDECHO.vst3" "$DEST/VST3/"
cp -R "BANDECHO.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/BANDECHO.vst3" "$DEST/Components/BANDECHO.component" 2>/dev/null

if [ -d "BANDECHO.app" ]; then
  rm -rf "/Applications/BANDECHO.app"
  cp -R "BANDECHO.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/BANDECHO.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/BANDECHO.vst3"
echo "  AU:   $DEST/Components/BANDECHO.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "BANDECHO findest du unter Plug-Ins > donkirschbaum > BANDECHO (Audio-Effekt)."
