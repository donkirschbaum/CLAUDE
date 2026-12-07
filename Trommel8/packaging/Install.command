#!/bin/bash
# TROMMEL-8 Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere TROMMEL-8 ..."
rm -rf "$DEST/VST3/TROMMEL-8.vst3" "$DEST/Components/TROMMEL-8.component"
cp -R "TROMMEL-8.vst3" "$DEST/VST3/"
cp -R "TROMMEL-8.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/TROMMEL-8.vst3" "$DEST/Components/TROMMEL-8.component" 2>/dev/null

if [ -d "TROMMEL-8.app" ]; then
  rm -rf "/Applications/TROMMEL-8.app"
  cp -R "TROMMEL-8.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/TROMMEL-8.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/TROMMEL-8.vst3"
echo "  AU:   $DEST/Components/TROMMEL-8.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "TROMMEL-8 findest du unter Plug-Ins > donkirschbaum > TROMMEL-8 (Instrument)."
