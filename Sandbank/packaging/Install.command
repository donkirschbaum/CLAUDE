#!/bin/bash
# SANDBANK Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing SANDBANK ..."
rm -rf "$DEST/VST3/SANDBANK.vst3" "$DEST/Components/SANDBANK.component"
cp -R "SANDBANK.vst3" "$DEST/VST3/"
cp -R "SANDBANK.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/SANDBANK.vst3" "$DEST/Components/SANDBANK.component" 2>/dev/null

if [ -d "SANDBANK.app" ]; then
  rm -rf "/Applications/SANDBANK.app"
  cp -R "SANDBANK.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/SANDBANK.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/SANDBANK.vst3"
echo "  AU:   $DEST/Components/SANDBANK.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "Find SANDBANK under Plug-Ins > donkirschbaum > SANDBANK (Instrument)."
