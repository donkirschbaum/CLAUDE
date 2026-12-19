#!/bin/bash
# TIEFGANG Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere TIEFGANG ..."
rm -rf "$DEST/VST3/TIEFGANG.vst3" "$DEST/Components/TIEFGANG.component"
cp -R "TIEFGANG.vst3" "$DEST/VST3/"
cp -R "TIEFGANG.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/TIEFGANG.vst3" "$DEST/Components/TIEFGANG.component" 2>/dev/null

if [ -d "TIEFGANG.app" ]; then
  rm -rf "/Applications/TIEFGANG.app"
  cp -R "TIEFGANG.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/TIEFGANG.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/TIEFGANG.vst3"
echo "  AU:   $DEST/Components/TIEFGANG.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "TIEFGANG findest du unter Plug-Ins > donkirschbaum > TIEFGANG (Instrument)."
