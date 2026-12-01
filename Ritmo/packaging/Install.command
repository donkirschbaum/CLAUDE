#!/bin/bash
# Ritmo Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere Ritmo ..."
rm -rf "$DEST/VST3/Ritmo.vst3" "$DEST/Components/Ritmo.component"
cp -R "Ritmo.vst3" "$DEST/VST3/"
cp -R "Ritmo.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/Ritmo.vst3" "$DEST/Components/Ritmo.component" 2>/dev/null

if [ -d "Ritmo.app" ]; then
  rm -rf "/Applications/Ritmo.app"
  cp -R "Ritmo.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/Ritmo.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/Ritmo.vst3"
echo "  AU:   $DEST/Components/Ritmo.component"
echo ""
echo "DAW neu starten und Plug-Ins neu scannen lassen."
echo "Ritmo findest du unter Plug-Ins > donkirschbaum > Ritmo (Instrument)."
