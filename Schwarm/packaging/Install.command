#!/bin/bash
# Schwarm Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere Schwarm ..."
rm -rf "$DEST/VST3/Schwarm.vst3" "$DEST/Components/Schwarm.component"
cp -R "Schwarm.vst3" "$DEST/VST3/"
cp -R "Schwarm.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/Schwarm.vst3" "$DEST/Components/Schwarm.component" 2>/dev/null

if [ -d "Schwarm.app" ]; then
  rm -rf "/Applications/Schwarm.app"
  cp -R "Schwarm.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/Schwarm.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/Schwarm.vst3"
echo "  AU:   $DEST/Components/Schwarm.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "Schwarm findest du unter Plug-Ins > donkirschbaum > Schwarm (Instrument)."
