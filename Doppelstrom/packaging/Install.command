#!/bin/bash
# Kopiert Doppelstrom in den Plug-in-Ordner des Benutzers
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
set -e
mkdir -p "$DEST/VST3" "$DEST/Components"
rm -rf "$DEST/VST3/Doppelstrom.vst3" "$DEST/Components/Doppelstrom.component"
cp -R Doppelstrom.vst3 "$DEST/VST3/"
cp -R Doppelstrom.component "$DEST/Components/"
xattr -dr com.apple.quarantine "$DEST/VST3/Doppelstrom.vst3" "$DEST/Components/Doppelstrom.component" 2>/dev/null || true
killall -9 AudioComponentRegistrar 2>/dev/null || true
echo "Fertig. DAW neu starten und Plug-ins neu scannen."
