#!/bin/bash
# Baut Web/index.html (eine einzige Datei, läuft per Doppelklick). Braucht Python 3 und: pip install ziglang
set -e; cd "$(dirname "$0")"; python3 ../Tools/params.py; T=$(mktemp -d)
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -mexec-model=reactor -Wl,--strip-all glue.cpp -o "$T/k.wasm"
python3 - "$T/k.wasm" <<'PY'
import base64, sys
s = open('page.html', encoding='utf-8').read()
for k, v in {'/*PARAMS*/': open('params.js', encoding='utf-8').read(), '/*WASM*/': base64.b64encode(open(sys.argv[1], 'rb').read()).decode(), '/*APP*/': open('app.js', encoding='utf-8').read()}.items():
    assert s.count(k) == 1, k; s = s.replace(k, v)
open('index.html', 'w', encoding='utf-8').write(s); print('index.html', len(s) // 1024, 'KB')
PY
