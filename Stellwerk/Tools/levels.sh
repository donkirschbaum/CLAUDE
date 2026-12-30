#!/bin/bash
# Pegelausgleich neu messen, wenn Klangkern oder Presets geaendert wurden
set -e; cd "$(dirname "$0")"; T=$(mktemp -d); J=${J:-2}
printf '#pragma once\n#include <cstdint>\nnamespace sw { inline const uint16_t soundLv[4096] = {}; inline const uint16_t setLv[4096] = {}; }\n' > ../Source/Levels.h
c++ -std=c++17 -O3 -ffast-math -fno-finite-math-only levels.cpp -o $T/l; for i in $(seq 0 $((J-1))); do $T/l $i $J $T/$i.txt & done; wait
python3 - $T/*.txt <<'PY'
import sys,math
S={};T={}
for f in sys.argv[1:]:
    for l in open(f):
        a=l.split(); (S if a[0]=='S' else T)[int(a[1])]=(float(a[2]),float(a[3]))
def tab(D,target,lo,hi): return [round(100*min(hi,max(lo,target/max(1e-5,D[i][0])))) for i in range(len(D))]
s=tab(S,.12,.15,1.77); t=tab(T,.17,.25,1.7)
open('../Source/Levels.h','w').write('#pragma once\n// Erzeugt von Tools/levels.sh\n#include <cstdint>\nnamespace sw {\ninline const uint16_t soundLv[] = {'+','.join(map(str,s))+'};\ninline const uint16_t setLv[] = {'+','.join(map(str,t))+'};\n}\n')
print('Sounds',len(s),'still:',[i for i,x in S.items() if x[0]<.004][:40],'defekt:',[i for i,x in S.items() if x[1]>9]); print('Sets',len(t),'still:',[i for i,x in T.items() if x[0]<.02],'defekt:',[i for i,x in T.items() if x[1]>9])
import statistics as q; print('Sounds RMS',min(x[0] for x in S.values()),q.median(x[0] for x in S.values()),max(x[0] for x in S.values())); print('Sets RMS',min(x[0] for x in T.values()),q.median(x[0] for x in T.values()),max(x[0] for x in T.values()))
PY
