#!/bin/bash
# Baut Web/index.html (eine einzige Datei) aus page.html + WebAssembly. Benötigt emscripten.
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
em++ -std=c++17 -O3 -fno-exceptions -fno-rtti -s STANDALONE_WASM=1 -s ALLOW_MEMORY_GROWTH=1 -s INITIAL_MEMORY=33554432 --no-entry glue.cpp -o "$T/vk.wasm"
python3 - "$T/vk.wasm" <<'PY'
import base64, sys
w = base64.b64encode(open(sys.argv[1], 'rb').read()).decode()
open('index.html', 'w').write(open('page.html').read().replace('%%WASM%%', w)); print('wasm', len(w) * 3 // 4, 'Byte')
PY
