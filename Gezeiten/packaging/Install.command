#!/bin/bash
# GEZEITEN installer - copies the plug-ins to your user plug-in folder
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing GEZEITEN ..."
rm -rf "$DEST/VST3/GEZEITEN.vst3" "$DEST/Components/GEZEITEN.component"
cp -R "GEZEITEN.vst3" "$DEST/VST3/"
cp -R "GEZEITEN.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/GEZEITEN.vst3" "$DEST/Components/GEZEITEN.component" 2>/dev/null

if [ -d "GEZEITEN.app" ]; then
  rm -rf "/Applications/GEZEITEN.app"
  cp -R "GEZEITEN.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/GEZEITEN.app" 2>/dev/null
fi

# refresh the Audio Unit cache so the DAW finds the AU right away
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/GEZEITEN.vst3"
echo "  AU:   $DEST/Components/GEZEITEN.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "Find GEZEITEN under Plug-Ins > donkirschbaum > GEZEITEN (audio effect)."
