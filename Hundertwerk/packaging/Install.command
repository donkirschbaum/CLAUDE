#!/bin/bash
# HUNDERTWERK installer - copies the plugins to your user plugin folder
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing HUNDERTWERK ..."
rm -rf "$DEST/VST3/HUNDERTWERK.vst3" "$DEST/Components/HUNDERTWERK.component"
cp -R "HUNDERTWERK.vst3" "$DEST/VST3/"
cp -R "HUNDERTWERK.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/HUNDERTWERK.vst3" "$DEST/Components/HUNDERTWERK.component" 2>/dev/null

if [ -d "HUNDERTWERK.app" ]; then
  rm -rf "/Applications/HUNDERTWERK.app"
  cp -R "HUNDERTWERK.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/HUNDERTWERK.app" 2>/dev/null
fi

# Refresh the Audio Unit cache so the DAW finds the plugin at once
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/HUNDERTWERK.vst3"
echo "  AU:   $DEST/Components/HUNDERTWERK.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "You will find HUNDERTWERK under Plug-Ins > donkirschbaum > HUNDERTWERK (Instrument)."
