#!/bin/bash
# Baut Web/index.html (eine einzige Datei) aus page.html, Schriften und WebAssembly.  Braucht: pip install ziglang
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -msimd128 -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$T/k.wasm"
python3 - "$T/k.wasm" <<'PY'
import base64, sys, re
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode()
s = open('page.html', encoding='utf-8').read(); w = b(sys.argv[1])
head, js = s.split('<script>', 1)
head = ''.join(c if ord(c) < 128 else '&#%d;' % ord(c) for c in head); js = ''.join(c if ord(c) < 128 else '\\u%04x' % ord(c) for c in js); s = head + '<script>' + js
for k, v in {'%%F1%%': b('fonts/unbounded-latin-700-normal.woff2'), '%%F2%%': b('fonts/figtree-latin-500-normal.woff2'), '%%F3%%': b('fonts/figtree-latin-700-normal.woff2'), '%%WASM%%': w}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
assert s.isascii(); open('index.html', 'w', encoding='utf-8').write(s); print('index.html', len(s) // 1024, 'KB, wasm', len(w) * 3 // 4096, 'KB')
PY
