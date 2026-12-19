#!/bin/bash
# Six Skins Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere Six Skins ..."
rm -rf "$DEST/VST3/Six Skins.vst3" "$DEST/Components/Six Skins.component"
cp -R "Six Skins.vst3" "$DEST/VST3/"
cp -R "Six Skins.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/Six Skins.vst3" "$DEST/Components/Six Skins.component" 2>/dev/null

if [ -d "Six Skins.app" ]; then
  rm -rf "/Applications/Six Skins.app"
  cp -R "Six Skins.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/Six Skins.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/Six Skins.vst3"
echo "  AU:   $DEST/Components/Six Skins.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "Six Skins findest du unter Plug-Ins > donkirschbaum > Six Skins (Instrument)."
