#!/bin/bash
# Baut Web/index.html (eine Datei, laeuft per Doppelklick und im Plugin). Braucht Node, Python 3 und: pip install ziglang
# ./build.sh presets  waehlt vorher die Presets neu aus; level  gleicht nur die Pegel an; fast  ohne Messung
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$T/k.wasm"
[ "$1" = presets ] && node ../Tools/bank.js "$T/k.wasm"
[ "$1" = level ] && node ../Tools/level.js "$T/k.wasm"
[ "$1" = fast ] || node ../Tools/check.js "$T/k.wasm"; cp "$T/k.wasm" /tmp/sandbank.wasm; [ -f page.html ] || exit 0
python3 - "$T/k.wasm" <<'PY'
import base64, sys
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode(); r = lambda p: open(p, encoding='utf-8').read()
js = lambda s: ''.join(c if ord(c) < 128 else '\\u%04x' % ord(c) for c in s)
s = r('page.html'); assert s.isascii()
for k, v in {'%%F1%%': b('fonts/asap-condensed-500.woff2'), '%%F2%%': b('fonts/asap-condensed-700.woff2'), '/*CORE*/': js(r('../Tools/core.js')), '/*GEN*/': js(r('../Tools/gen.js')), '/*BANK*/': js(r('../Tools/presets.json')), '/*WASM*/': b(sys.argv[1]), '/*APP*/': js(r('app.js'))}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
open('index.html', 'w').write(s); print('index.html', len(s) // 1024, 'KB')
PY
