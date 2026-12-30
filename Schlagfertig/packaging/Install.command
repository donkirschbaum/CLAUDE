#!/bin/bash
# SCHLAGFERTIG Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere SCHLAGFERTIG ..."
rm -rf "$DEST/VST3/SCHLAGFERTIG.vst3" "$DEST/Components/SCHLAGFERTIG.component"
cp -R "SCHLAGFERTIG.vst3" "$DEST/VST3/"
cp -R "SCHLAGFERTIG.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/SCHLAGFERTIG.vst3" "$DEST/Components/SCHLAGFERTIG.component" 2>/dev/null

if [ -d "SCHLAGFERTIG.app" ]; then
  rm -rf "/Applications/SCHLAGFERTIG.app"
  cp -R "SCHLAGFERTIG.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/SCHLAGFERTIG.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/SCHLAGFERTIG.vst3"
echo "  AU:   $DEST/Components/SCHLAGFERTIG.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "SCHLAGFERTIG findest du unter Plug-Ins > donkirschbaum > SCHLAGFERTIG (Instrument)."
