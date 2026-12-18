#!/bin/bash
# VIERKLANG Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere VIERKLANG ..."
rm -rf "$DEST/VST3/VIERKLANG.vst3" "$DEST/Components/VIERKLANG.component"
cp -R "VIERKLANG.vst3" "$DEST/VST3/"
cp -R "VIERKLANG.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/VIERKLANG.vst3" "$DEST/Components/VIERKLANG.component" 2>/dev/null

if [ -d "VIERKLANG.app" ]; then
  rm -rf "/Applications/VIERKLANG.app"
  cp -R "VIERKLANG.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/VIERKLANG.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/VIERKLANG.vst3"
echo "  AU:   $DEST/Components/VIERKLANG.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "VIERKLANG findest du unter Plug-Ins > donkirschbaum > VIERKLANG (Instrument)."
