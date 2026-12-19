#!/bin/bash
# SCHWINGWERK Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installiere SCHWINGWERK ..."
rm -rf "$DEST/VST3/SCHWINGWERK.vst3" "$DEST/Components/SCHWINGWERK.component"
cp -R "SCHWINGWERK.vst3" "$DEST/VST3/"
cp -R "SCHWINGWERK.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/SCHWINGWERK.vst3" "$DEST/Components/SCHWINGWERK.component" 2>/dev/null

if [ -d "SCHWINGWERK.app" ]; then
  rm -rf "/Applications/SCHWINGWERK.app"
  cp -R "SCHWINGWERK.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/SCHWINGWERK.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Fertig!"
echo "  VST3: $DEST/VST3/SCHWINGWERK.vst3"
echo "  AU:   $DEST/Components/SCHWINGWERK.component"
echo ""
echo "Ableton neu starten und Plug-Ins neu scannen lassen."
echo "SCHWINGWERK findest du unter Plug-Ins > donkirschbaum > SCHWINGWERK (Instrument)."
