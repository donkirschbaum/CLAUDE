#!/bin/bash
# KNURR Installer - copies the plug-ins into your user plug-in folder
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing KNURR ..."
rm -rf "$DEST/VST3/KNURR.vst3" "$DEST/Components/KNURR.component"
cp -R "KNURR.vst3" "$DEST/VST3/"
cp -R "KNURR.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/KNURR.vst3" "$DEST/Components/KNURR.component" 2>/dev/null

if [ -d "KNURR.app" ]; then
  rm -rf "/Applications/KNURR.app"
  cp -R "KNURR.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/KNURR.app" 2>/dev/null
fi

# refresh the Audio Unit cache so the DAW finds the AU right away
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/KNURR.vst3"
echo "  AU:   $DEST/Components/KNURR.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "Find KNURR under Plug-Ins > donkirschbaum > KNURR (Instrument)."
