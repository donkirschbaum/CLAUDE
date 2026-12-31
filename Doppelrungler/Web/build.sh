#!/bin/bash
# Baut Web/index.html (eine Datei, laeuft per Doppelklick und im Plugin). Braucht Node, Python 3 und: pip install ziglang
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$T/k.wasm"
[ "$1" = quick ] || node ../Tools/check.js "$T/k.wasm"
python3 - "$T/k.wasm" <<'PY'
import base64, sys
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode(); r = lambda p: open(p, encoding='utf-8').read()
s = r('page.html')
for k, v in {'%%F1%%': b('fonts/barlow-semi-condensed-latin-600-normal.woff2'), '%%F2%%': b('fonts/barlow-condensed-latin-700-normal.woff2'), '/*CORE*/': r('core.js'), '/*BANK*/': r('presets.js'), '/*PATCH*/': r('patch.js'), '/*WASM*/': b(sys.argv[1]), '/*APP*/': r('app.js')}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
assert s.isascii(); open('index.html', 'w').write(s); print('index.html', len(s) // 1024, 'KB')
PY
