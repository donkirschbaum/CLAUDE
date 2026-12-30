#!/bin/bash
# KREUZBLENDE Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere KREUZBLENDE ..."
rm -rf "$DEST/VST3/KREUZBLENDE.vst3" "$DEST/Components/KREUZBLENDE.component"
cp -R "KREUZBLENDE.vst3" "$DEST/VST3/"
cp -R "KREUZBLENDE.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/KREUZBLENDE.vst3" "$DEST/Components/KREUZBLENDE.component" 2>/dev/null

if [ -d "KREUZBLENDE.app" ]; then
  rm -rf "/Applications/KREUZBLENDE.app"
  cp -R "KREUZBLENDE.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/KREUZBLENDE.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/KREUZBLENDE.vst3"
echo "  AU:   $DEST/Components/KREUZBLENDE.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "KREUZBLENDE findest du unter Plug-Ins > donkirschbaum > KREUZBLENDE (Instrument)."
