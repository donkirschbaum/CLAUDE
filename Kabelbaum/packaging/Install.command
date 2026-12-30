#!/bin/bash
# KABELBAUM Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere KABELBAUM ..."
rm -rf "$DEST/VST3/KABELBAUM.vst3" "$DEST/Components/KABELBAUM.component"
cp -R "KABELBAUM.vst3" "$DEST/VST3/"
cp -R "KABELBAUM.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/KABELBAUM.vst3" "$DEST/Components/KABELBAUM.component" 2>/dev/null

if [ -d "KABELBAUM.app" ]; then
  rm -rf "/Applications/KABELBAUM.app"
  cp -R "KABELBAUM.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/KABELBAUM.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/KABELBAUM.vst3"
echo "  AU:   $DEST/Components/KABELBAUM.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "KABELBAUM findest du unter Plug-Ins > donkirschbaum > KABELBAUM (Instrument)."
