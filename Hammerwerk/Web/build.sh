#!/bin/bash
# Baut Web/index.html (eine Datei, laeuft per Doppelklick und im Plugin). Braucht Node, Python 3 und: pip install ziglang
set -e; cd "$(dirname "$0")"; node ../Tools/build.js; T=$(mktemp -d); W="${1:-$T/h.wasm}"
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -msimd128 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$W"
python3 - "$W" <<'PY'
import base64, sys
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode(); r = lambda p: open(p, encoding='utf-8').read()
js = lambda s: ''.join(c if ord(c) < 128 else '\\u%04x' % ord(c) for c in s)
s = r('page.html'); assert s.isascii()
for k, v in {'%%F1%%': b('fonts/sofia-sans-extra-condensed-latin-800-normal.woff2'), '%%F2%%': b('fonts/sofia-sans-semi-condensed-latin-500-normal.woff2'), '%%F3%%': b('fonts/sofia-sans-semi-condensed-latin-700-normal.woff2'), '/*PARAMS*/': js(r('../Tools/params.js')), '/*BANK*/': js(r('../Tools/bank.js')), '/*LEVELS*/': r('../Tools/levels.json'), '/*WASM*/': b(sys.argv[1]), '/*APP*/': js(r('app.js'))}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
open('index.html', 'w').write(s); print('index.html', len(s) // 1024, 'KB')
PY
