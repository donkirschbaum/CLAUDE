#!/bin/bash
# HOUSE VOX Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"
echo "Installiere HOUSE VOX ..."
rm -rf "$DEST/VST3/HOUSE VOX.vst3" "$DEST/Components/HOUSE VOX.component"
cp -R "HOUSE VOX.vst3" "$DEST/VST3/"
cp -R "HOUSE VOX.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/HOUSE VOX.vst3" "$DEST/Components/HOUSE VOX.component" 2>/dev/null
if [ -d "HOUSE VOX.app" ]; then
  rm -rf "/Applications/HOUSE VOX.app"
  cp -R "HOUSE VOX.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/HOUSE VOX.app" 2>/dev/null
fi
killall -9 AudioComponentRegistrar 2>/dev/null
echo ""
echo "Fertig! DAW neu starten und Plug-Ins neu scannen. HOUSE VOX ist ein Instrument."
