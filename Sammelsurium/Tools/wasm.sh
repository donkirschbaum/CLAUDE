#!/bin/bash
# links the browser engine: wasm.sh <build dir with libsam.a>
set -e; cd "$(dirname "$0")/.."; B=$1
X=_malloc,_free,$(grep -oE 'sam_[a-z]+\(' Engine/sam.h | sort -u | sed 's/^/_/;s/(//' | grep -v describe | paste -sd,)
emcc -O2 -msimd128 -Wl,--gc-sections $B/libsam.a -o $B/engine.js -sEXPORTED_FUNCTIONS=$X -sEXPORTED_RUNTIME_METHODS=stringToUTF8,lengthBytesUTF8,UTF8ToString -sMODULARIZE=1 -sEXPORT_NAME=SamModule -sENVIRONMENT=web,worker -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=134217728 -sTOTAL_STACK=1048576 -sINVOKE_RUN=0 --no-entry -sFILESYSTEM=1 -sFORCE_FILESYSTEM=1 -sTEXTDECODER=0 -sERROR_ON_UNDEFINED_SYMBOLS=1
ls -la $B/engine.*
