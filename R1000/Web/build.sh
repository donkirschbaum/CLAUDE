#!/bin/bash
# Builds Web/index.html (one file: runs with a double click and inside the plugin). Needs Node, Python 3 and: pip install ziglang
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$T/k.wasm"; cp "$T/k.wasm" /tmp/r1000.wasm
node ../Tools/check.js "$T/k.wasm" $1; [ -f page.html ] || exit 0
python3 - "$T/k.wasm" <<'PY'
import base64, sys
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode(); r = lambda p: open(p, encoding='utf-8').read()
js = lambda s: ''.join(c if ord(c) < 128 else '\\u%04x' % ord(c) for c in s)
s = r('page.html'); assert s.isascii()
for k, v in {'%%F1%%': b('fonts/saira-semi-condensed-latin-500-normal.woff2'), '%%F2%%': b('fonts/saira-semi-condensed-latin-700-normal.woff2'), '/*CORE*/': js(r('../Tools/core.js')), '/*GEN*/': js(r('../Tools/gen.js')), '/*WASM*/': b(sys.argv[1]), '/*APP*/': js(r('app.js'))}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
open('index.html', 'w').write(s); print('index.html', len(s) // 1024, 'KB')
PY
