#!/bin/bash
# Baut Web/index.html (eine Datei) aus page.html, data.json, Schriften und WebAssembly. Braucht Python 3 und wasi-sdk (WASI=/pfad).
set -e; cd "$(dirname "$0")"; python3 ../Tools/build.py; T=$(mktemp -d)
"${WASI:-/opt/wasi}/bin/clang++" --target=wasm32-wasip1 -std=c++17 -O3 -msimd128 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$T/d.wasm"
python3 - "$T/d.wasm" <<'PY'
import base64, sys
b = lambda p: base64.b64encode(open(p, 'rb').read()).decode()
s = open('page.html', encoding='utf-8').read(); w = b(sys.argv[1])
for k, v in {'%%F1%%': b('fonts/big-shoulders-display-latin-800-normal.woff2'), '%%F2%%': b('fonts/familjen-grotesk-latin-500-normal.woff2'), '%%F3%%': b('fonts/familjen-grotesk-latin-700-normal.woff2'), '%%DATA%%': open('data.json').read(), '%%WASM%%': w}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
assert s.isascii(), [c for c in s if ord(c) > 127][:9]
open('index.html', 'w').write(s); print('index.html', len(s) // 1024, 'KB')
PY
