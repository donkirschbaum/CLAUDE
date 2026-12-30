#!/bin/bash
# FERNWEH Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere FERNWEH ..."
rm -rf "$DEST/VST3/FERNWEH.vst3" "$DEST/Components/FERNWEH.component"
cp -R "FERNWEH.vst3" "$DEST/VST3/"
cp -R "FERNWEH.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/FERNWEH.vst3" "$DEST/Components/FERNWEH.component" 2>/dev/null

if [ -d "FERNWEH.app" ]; then
  rm -rf "/Applications/FERNWEH.app"
  cp -R "FERNWEH.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/FERNWEH.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/FERNWEH.vst3"
echo "  AU:   $DEST/Components/FERNWEH.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "FERNWEH findest du unter Plug-Ins > donkirschbaum > FERNWEH (Instrument)."
