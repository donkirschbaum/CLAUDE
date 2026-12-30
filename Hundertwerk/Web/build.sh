#!/bin/bash
# Builds Web/index.html (one file, opens with a double click and runs in the plugin). Needs Node, Python 3 and: pip install ziglang
set -e; cd "$(dirname "$0")"; node ../Tools/start.js; T=$(mktemp -d); W="${1:-$T/k.wasm}"
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$W"
python3 - "$W" <<'PY'
import base64, sys
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode(); r = lambda p: open(p, encoding='utf-8').read()
js = lambda s: ''.join(c if ord(c) < 128 else '\\u%04x' % ord(c) for c in s)
s = r('page.html'); assert s.isascii()
for k, v in {'%%F1%%': b('fonts/barlow-condensed-latin-700-normal.woff2'), '%%F2%%': b('fonts/barlow-semi-condensed-latin-500-normal.woff2'), '%%F3%%': b('fonts/barlow-semi-condensed-latin-600-normal.woff2'), '/*MODULES*/': js(r('../Tools/modules.js')), '/*GEN*/': js(r('../Tools/gen.js')), '/*CORE*/': js(r('../Tools/core.js')), '/*BANK*/': js(r('../Tools/presets.json')), '/*WASM*/': b(sys.argv[1]), '/*APP*/': js(r('app.js'))}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
open('index.html', 'w').write(s); print('index.html', len(s) // 1024, 'KB')
PY
