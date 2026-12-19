#!/bin/bash
# Baut Web/index.html (eine einzige Datei) aus page.html, data.json, Schriften und WebAssembly.
# Braucht Python 3 und zig als C++-Compiler:  pip install ziglang
set -e; cd "$(dirname "$0")"; python3 ../Tools/build.py; T=$(mktemp -d)
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -msimd128 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$T/d.wasm"
python3 - "$T/d.wasm" <<'PY'
import base64, sys
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode()
s = open('page.html', encoding='utf-8').read(); w = b(sys.argv[1])
for k, v in {'%%F1%%': b('fonts/unbounded-latin-800-normal.woff2'), '%%F2%%': b('fonts/hanken-grotesk-latin-500-normal.woff2'), '%%F3%%': b('fonts/hanken-grotesk-latin-700-normal.woff2'), '%%DATA%%': open('data.json', encoding='utf-8').read(), '%%WASM%%': w}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
assert s.isascii(), [c for c in s if ord(c) > 127][:9]   # reines ASCII, damit keine WebView die Zeichen falsch deutet
open('index.html', 'w', encoding='utf-8').write(s); print('index.html', len(s) // 1024, 'KB, wasm', len(w) * 3 // 4096, 'KB')
PY
