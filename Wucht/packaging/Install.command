#!/bin/bash
# WUCHT Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere WUCHT ..."
rm -rf "$DEST/VST3/WUCHT.vst3" "$DEST/Components/WUCHT.component"
cp -R "WUCHT.vst3" "$DEST/VST3/"
cp -R "WUCHT.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/WUCHT.vst3" "$DEST/Components/WUCHT.component" 2>/dev/null

if [ -d "WUCHT.app" ]; then
  rm -rf "/Applications/WUCHT.app"
  cp -R "WUCHT.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/WUCHT.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/WUCHT.vst3"
echo "  AU:   $DEST/Components/WUCHT.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "WUCHT findest du unter Plug-Ins > donkirschbaum > WUCHT (Instrument)."
