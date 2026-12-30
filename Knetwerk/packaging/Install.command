#!/bin/bash
# KNETWERK Installer - copies the plug-ins to your user plug-in folder
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing KNETWERK ..."
rm -rf "$DEST/VST3/KNETWERK.vst3" "$DEST/Components/KNETWERK.component"
cp -R "KNETWERK.vst3" "$DEST/VST3/"
cp -R "KNETWERK.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/KNETWERK.vst3" "$DEST/Components/KNETWERK.component" 2>/dev/null

if [ -d "KNETWERK.app" ]; then
  rm -rf "/Applications/KNETWERK.app"
  cp -R "KNETWERK.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/KNETWERK.app" 2>/dev/null
fi

# refresh the Audio Unit cache
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/KNETWERK.vst3"
echo "  AU:   $DEST/Components/KNETWERK.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "Find KNETWERK under Plug-Ins > donkirschbaum > KNETWERK (Instrument)."
