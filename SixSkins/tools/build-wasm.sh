#!/bin/sh
# Compiles the DSP core to WebAssembly. Needs: pip install ziglang
cd "$(dirname "$0")/.." && mkdir -p build
python3 -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -O3 -ffast-math -msimd128 -fno-exceptions -fno-rtti -s -o build/core.wasm core/wasm.cpp
