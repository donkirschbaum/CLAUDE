#!/bin/bash
# KERNSCHLAG Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere KERNSCHLAG ..."
rm -rf "$DEST/VST3/KERNSCHLAG.vst3" "$DEST/Components/KERNSCHLAG.component"
cp -R "KERNSCHLAG.vst3" "$DEST/VST3/"
cp -R "KERNSCHLAG.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/KERNSCHLAG.vst3" "$DEST/Components/KERNSCHLAG.component" 2>/dev/null

if [ -d "KERNSCHLAG.app" ]; then
  rm -rf "/Applications/KERNSCHLAG.app"
  cp -R "KERNSCHLAG.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/KERNSCHLAG.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/KERNSCHLAG.vst3"
echo "  AU:   $DEST/Components/KERNSCHLAG.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "KERNSCHLAG findest du unter Plug-Ins > donkirschbaum > KERNSCHLAG (Instrument)."
