#!/bin/bash
# Agogik Installer - kopiert die Plugins in deinen Benutzerordner
cd "$(dirname "$0")" || exit 1
DEST="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$DEST/VST3" "$DEST/Components" "$HOME/Applications"
for f in "Agogik.component" "Agogik MIDI.component"; do
  rm -rf "$DEST/Components/$f"; cp -R "$f" "$DEST/Components/"; xattr -dr com.apple.quarantine "$DEST/Components/$f" 2>/dev/null
done
rm -rf "$DEST/VST3/Agogik.vst3"; cp -R "Agogik.vst3" "$DEST/VST3/"; xattr -dr com.apple.quarantine "$DEST/VST3/Agogik.vst3" 2>/dev/null
rm -rf "$HOME/Applications/Agogik.app"; cp -R "Agogik.app" "$HOME/Applications/"; xattr -dr com.apple.quarantine "$HOME/Applications/Agogik.app" 2>/dev/null
killall -9 AudioComponentRegistrar 2>/dev/null
echo "Fertig. DAW neu starten und Plug-ins neu scannen. Die App liegt in ~/Applications."
