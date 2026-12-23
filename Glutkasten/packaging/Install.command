#!/bin/bash
# GLUTKASTEN Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere GLUTKASTEN ..."
rm -rf "$DEST/VST3/GLUTKASTEN.vst3" "$DEST/Components/GLUTKASTEN.component"
cp -R "GLUTKASTEN.vst3" "$DEST/VST3/"
cp -R "GLUTKASTEN.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/GLUTKASTEN.vst3" "$DEST/Components/GLUTKASTEN.component" 2>/dev/null

if [ -d "GLUTKASTEN.app" ]; then
  rm -rf "/Applications/GLUTKASTEN.app"
  cp -R "GLUTKASTEN.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/GLUTKASTEN.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/GLUTKASTEN.vst3"
echo "  AU:   $DEST/Components/GLUTKASTEN.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "GLUTKASTEN findest du unter Plug-Ins > donkirschbaum > GLUTKASTEN (Instrument)."
