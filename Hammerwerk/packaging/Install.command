#!/bin/bash
# HAMMERWERK Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere HAMMERWERK ..."
rm -rf "$DEST/VST3/HAMMERWERK.vst3" "$DEST/Components/HAMMERWERK.component"
cp -R "HAMMERWERK.vst3" "$DEST/VST3/"
cp -R "HAMMERWERK.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/HAMMERWERK.vst3" "$DEST/Components/HAMMERWERK.component" 2>/dev/null

if [ -d "HAMMERWERK.app" ]; then
  rm -rf "/Applications/HAMMERWERK.app"
  cp -R "HAMMERWERK.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/HAMMERWERK.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/HAMMERWERK.vst3"
echo "  AU:   $DEST/Components/HAMMERWERK.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "HAMMERWERK findest du unter Plug-Ins > donkirschbaum > HAMMERWERK (Instrument)."
