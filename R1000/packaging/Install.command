#!/bin/bash
# R1000 Installer - copies the plug-ins to your user plug-in folder
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing R1000 ..."
rm -rf "$DEST/VST3/R1000.vst3" "$DEST/Components/R1000.component"
cp -R "R1000.vst3" "$DEST/VST3/"
cp -R "R1000.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/R1000.vst3" "$DEST/Components/R1000.component" 2>/dev/null

if [ -d "R1000.app" ]; then
  rm -rf "/Applications/R1000.app"
  cp -R "R1000.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/R1000.app" 2>/dev/null
fi

# refresh the Audio Unit cache so that the DAW finds the AU at once
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/R1000.vst3"
echo "  AU:   $DEST/Components/R1000.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "Find R1000 under Plug-Ins > donkirschbaum > R1000 (Instrument)."
