#!/usr/bin/env python3
"""Turn a `make -n` dry run of the Cardinal plugin Makefile into sources.json (file -> extra flags)."""
import json,re,shlex,sys
txt=open(sys.argv[1]).read().replace('\\\n',' ')
out=[];base=None
for l in txt.splitlines():
    l=l.strip()
    if not re.match(r'(g\+\+|gcc|cc|c\+\+) ',l): continue
    t=shlex.split(l); src=t[1]
    fl=[x for i,x in enumerate(t[2:]) if x!='-c']
    if '-o' in fl:
        i=fl.index('-o'); del fl[i:i+2]
    out.append((t[0],src,fl))
from collections import Counter
cpp=[o for o in out if o[1].endswith(('.cpp','.cc'))]
c=Counter(); 
for _,_,f in cpp: c.update(set(f))
common={k for k,v in c.items() if v>len(cpp)*.9}
res=[]
SKIP=('Cardinal/','surgext','sonusmodular','unless_modules','HamptonHarmonics','plugins.cpp','ExpertSleepers')
for cc,src,f in out:
    if src.startswith(SKIP): continue
    ex=[x for x in f if x not in common and not x.startswith(('-W','-I/','-O','-m','-f')) and x not in('-pipe','-MD','-MP','-pthread')]
    d={'s':src}
    if ex: d['f']=ex
    res.append(d)
# share flag sets
sets=[];idx={}
for d in res:
    k=json.dumps(d.get('f',[]))
    if k not in idx: idx[k]=len(sets); sets.append(d.get('f',[]))
    d['f']=idx[k]
json.dump({'flagsets':sets,'files':[[d['s'],d['f']] for d in res]},open(sys.argv[2],'w'),indent=0)
print(len(res),len(sets)); print(sorted(common))
print(Counter(d['s'].split('/')[0] for d in res).most_common())
