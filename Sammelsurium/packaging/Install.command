#!/bin/bash
# SAMMELSURIUM Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing SAMMELSURIUM ..."
rm -rf "$DEST/VST3/SAMMELSURIUM.vst3" "$DEST/Components/SAMMELSURIUM.component"
cp -R "SAMMELSURIUM.vst3" "$DEST/VST3/"
cp -R "SAMMELSURIUM.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/SAMMELSURIUM.vst3" "$DEST/Components/SAMMELSURIUM.component" 2>/dev/null

if [ -d "SAMMELSURIUM.app" ]; then
  rm -rf "/Applications/SAMMELSURIUM.app"
  cp -R "SAMMELSURIUM.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/SAMMELSURIUM.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/SAMMELSURIUM.vst3"
echo "  AU:   $DEST/Components/SAMMELSURIUM.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "Find SAMMELSURIUM under Plug-Ins > donkirschbaum > SAMMELSURIUM (Instrument)."
