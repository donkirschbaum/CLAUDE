#!/bin/bash
# Baut Web/index.html (eine einzige Datei). Braucht Python 3 und: pip install ziglang
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$T/g.wasm"
python3 - "$T/g.wasm" <<'PY'
import base64, sys
s = open('page.html', encoding='utf-8').read(); assert s.count('%%WASM%%') == 1
s = s.replace('%%WASM%%', base64.b64encode(open(sys.argv[1], 'rb').read()).decode())
open('index.html', 'w', encoding='utf-8').write(s); print('index.html', len(s) // 1024, 'KB')
PY
