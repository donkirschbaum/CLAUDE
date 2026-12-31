#!/bin/bash
# DOPPELRUNGLER Installer - kopiert die Plugins in deinen Benutzer-Plugin-Ordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components"

echo "Installing DOPPELRUNGLER ..."
rm -rf "$DEST/VST3/DOPPELRUNGLER.vst3" "$DEST/Components/DOPPELRUNGLER.component"
cp -R "DOPPELRUNGLER.vst3" "$DEST/VST3/"
cp -R "DOPPELRUNGLER.component" "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/DOPPELRUNGLER.vst3" "$DEST/Components/DOPPELRUNGLER.component" 2>/dev/null

if [ -d "DOPPELRUNGLER.app" ]; then
  rm -rf "/Applications/DOPPELRUNGLER.app"
  cp -R "DOPPELRUNGLER.app" "/Applications/" && xattr -dr com.apple.quarantine "/Applications/DOPPELRUNGLER.app" 2>/dev/null
fi

# Audio-Unit-Cache auffrischen, damit die DAW das AU sofort findet
killall -9 AudioComponentRegistrar 2>/dev/null

echo ""
echo "Done!"
echo "  VST3: $DEST/VST3/DOPPELRUNGLER.vst3"
echo "  AU:   $DEST/Components/DOPPELRUNGLER.component"
echo ""
echo "Restart your DAW and rescan plug-ins."
echo "Find DOPPELRUNGLER under Plug-Ins > donkirschbaum > DOPPELRUNGLER (Instrument)."
