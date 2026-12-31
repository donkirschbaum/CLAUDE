#!/bin/sh
# Baut web/gratwerk.wasm. Braucht nur clang und lld.
cd "$(dirname "$0")/.." && clang++ --target=wasm32 -O3 -std=c++17 -msimd128 -ffast-math -fno-exceptions -fno-rtti -nostdlib -fvisibility=hidden \
 -Wl,--no-entry -Wl,--export-dynamic -Wl,-z,stack-size=131072 -Wl,--strip-all -o web/gratwerk.wasm engine/wasm.cpp && ls -l web/gratwerk.wasm
