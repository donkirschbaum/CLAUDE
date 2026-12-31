#!/bin/bash
# EIGENSINN Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing EIGENSINN ..."
rm -rf "$DEST/VST3/EIGENSINN.vst3" "$DEST/Components/EIGENSINN.component"
cp -R "EIGENSINN.vst3" "$DEST/VST3/"
cp -R "EIGENSINN.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/EIGENSINN.vst3" "$DEST/Components/EIGENSINN.component" 2>/dev/null

if [ -d "EIGENSINN.app" ]; then
  rm -rf "/Applications/EIGENSINN.app"
  cp -R "EIGENSINN.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/EIGENSINN.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/EIGENSINN.vst3"
echo "  AU:   $DEST/Components/EIGENSINN.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "Find EIGENSINN under Plug-Ins > donkirschbaum > EIGENSINN (Instrument)."
