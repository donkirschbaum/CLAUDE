#!/bin/bash
# DUBKAMMER Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere DUBKAMMER ..."
rm -rf "$DEST/VST3/DUBKAMMER.vst3" "$DEST/Components/DUBKAMMER.component"
cp -R "DUBKAMMER.vst3" "$DEST/VST3/"
cp -R "DUBKAMMER.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/DUBKAMMER.vst3" "$DEST/Components/DUBKAMMER.component" 2>/dev/null

if [ -d "DUBKAMMER.app" ]; then
  rm -rf "/Applications/DUBKAMMER.app"
  cp -R "DUBKAMMER.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/DUBKAMMER.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/DUBKAMMER.vst3"
echo "  AU:   $DEST/Components/DUBKAMMER.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "DUBKAMMER findest du unter Plug-Ins > donkirschbaum > DUBKAMMER (Instrument)."
