#!/bin/bash
# Baut Web/index.html (eine Datei) aus page.html, Schriften und WebAssembly.
# Braucht Python 3 und clang mit WebAssembly (Ubuntu: wasi-libc libc++-18-dev-wasm32 libclang-rt-18-dev-wasm32) oder wasi-sdk (WASI=/pfad).
set -e; cd "$(dirname "$0")"; T=$(mktemp -d); CX="${WASI:+$WASI/bin/}clang++"
c++ -std=c++17 -O1 ../Tools/dump.cpp -o "$T/dump"; "$T/dump" > "$T/data.json"
"$CX" --target=wasm32-wasi -std=c++17 -O3 -msimd128 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -fno-threadsafe-statics -mexec-model=reactor -Wl,--strip-all -Wl,-z,stack-size=524288 glue.cpp -o "$T/s.wasm"
python3 - "$T" <<'PY'
import base64, sys, json
t = sys.argv[1]; b = lambda p: base64.b64encode(open(p, 'rb').read()).decode()
s = open('page.html', encoding='utf-8').read(); d = json.dumps(json.load(open(t + '/data.json')), separators=(',', ':'))
for k, v in {'%%F1%%': b('fonts/barlow-semi-condensed-latin-500-normal.woff2'), '%%F2%%': b('fonts/barlow-semi-condensed-latin-700-normal.woff2'), '%%DATA%%': d, '%%WASM%%': b(t + '/s.wasm')}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
assert s.isascii(), [c for c in s if ord(c) > 127][:9]
open('index.html', 'w').write(s); print('index.html', len(s) // 1024, 'KB')
PY
