#!/bin/bash
# STREUGUT Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere STREUGUT ..."
rm -rf "$DEST/VST3/STREUGUT.vst3" "$DEST/Components/STREUGUT.component"
cp -R "STREUGUT.vst3" "$DEST/VST3/"
cp -R "STREUGUT.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/STREUGUT.vst3" "$DEST/Components/STREUGUT.component" 2>/dev/null

if [ -d "STREUGUT.app" ]; then
  rm -rf "/Applications/STREUGUT.app"
  cp -R "STREUGUT.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/STREUGUT.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/STREUGUT.vst3"
echo "  AU:   $DEST/Components/STREUGUT.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "STREUGUT findest du unter Plug-Ins > donkirschbaum > STREUGUT (Instrument)."
