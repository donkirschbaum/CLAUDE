#!/bin/bash
# Klangkern als WebAssembly.  Braucht: pip install ziglang
set -e; cd "$(dirname "$0")"; mkdir -p ../build-web
python3 -m ziglang c++ -target wasm32-wasi -std=c++17 -O3 -msimd128 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -Wno-misleading-indentation -mexec-model=reactor -Wl,--strip-all glue.cpp -o ../build-web/core.wasm
ls -la ../build-web/core.wasm
