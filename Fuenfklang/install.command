#!/bin/bash
# Installiert Fuenfklang fuer den aktuellen Benutzer
cd "$(dirname "$0")" || exit 1
P="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$P/Components" "$P/VST3"
rm -rf "$P/Components/Fuenfklang.component" "$P/VST3/Fuenfklang.vst3"
cp -R Fuenfklang.component "$P/Components/" || exit 1
cp -R Fuenfklang.vst3 "$P/VST3/" || exit 1
xattr -dr com.apple.quarantine "$P/Components/Fuenfklang.component" "$P/VST3/Fuenfklang.vst3" 2>/dev/null
killall -9 AudioComponentRegistrar 2>/dev/null
echo "Fertig. Bitte die DAW neu starten."
