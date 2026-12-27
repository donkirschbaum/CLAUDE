#!/bin/bash
# Pulswerk Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere Pulswerk ..."
rm -rf "$DEST/VST3/Pulswerk.vst3" "$DEST/Components/Pulswerk.component"
cp -R "Pulswerk.vst3" "$DEST/VST3/"
cp -R "Pulswerk.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/Pulswerk.vst3" "$DEST/Components/Pulswerk.component" 2>/dev/null

if [ -d "Pulswerk.app" ]; then
  rm -rf "/Applications/Pulswerk.app"
  cp -R "Pulswerk.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/Pulswerk.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/Pulswerk.vst3"
echo "  AU:   $DEST/Components/Pulswerk.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "Pulswerk findest du unter Plug-Ins > donkirschbaum > Pulswerk (Audio-Effekt)."
