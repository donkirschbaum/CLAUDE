#!/usr/bin/env python3
"""Erzeugt Source/Params.h, Source/Bank.h und Web/data.json aus params.py, bank.txt und levels.json."""
import json, os, sys
H=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(H); sys.path.insert(0,H)
from params import *
D={p[1]:p[5] for p in P}; LO={p[1]:p[3] for p in P}; HI={p[1]:p[4] for p in P}; CN=[c[0] for c in CHORDS]
def opts(s):
    d={}
    for t in s.split():
        k,v=t.split("="); d[k]=float(v)
        if k!="g": assert k in D, k; assert LO[k]<=d[k]<=HI[k], (k,v)
    return d
lev=json.load(open(H+"/levels.json")) if os.path.exists(H+"/levels.json") else {}
cats,snd,seq=[],[],[]
ALIAS={"Einzelton":"Single Note","Quinte":"Fifth","Oktave":"Octave","Dur":"maj","Quarten":"Quartal"}
for ln in open(H+"/bank.txt",encoding="utf-8"):
    ln=ln.rstrip("\n")
    if not ln or ln[0]=="#": continue
    f=ln.split("|")
    if ln[0]=="@": cats.append(f[0][1:]); cb,cs=opts(f[1]),opts(f[2]); continue
    n,o,qn,qo,rh,no,ch=f; ci=len(cats)-1
    s={**cb,**opts(o)}; s["cut"]=round(min(18000,s["cut"]*1.45),1); s["lev"]=lev.get(n,0.0); snd.append((n,ci,s))
    q={**cs,**opts(qo)}; gate=q.pop("g",.8); q["sle"]=len(rh); assert len(rh) in (12,16,32),(qn,len(rh))
    notes=[int(x) for x in no.split()]; cho=[CN.index(ALIAS.get(c,c)) for c in ch.split()] if ch.split() else [-1]
    # "m7 offen" enthält ein Leerzeichen und wird in bank.txt nicht benutzt
    steps=[[0,0,-1,.8,gate,0,0,1] for _ in range(32)]; k=0; last=None
    for i,c in enumerate(rh):
        if c=="-":
            assert last is not None,qn; steps[last][4]=round(i-last+1-.05,2)
        elif c!=".":
            steps[i]=[1,notes[k%len(notes)],cho[k%len(cho)],{"x":.8,"X":1,"o":.45,"T":.9,"R":.8}[c],gate,int(c=="T"),int(c=="R"),1]; k+=1; last=i
        else: last=None if c=="." else last
    seq.append((qn,ci,q,steps))
for L in (snd,seq): assert len(L)==200,len(L); assert len({x[0] for x in L})==200,[x[0] for x in L if [y[0] for y in L].count(x[0])>1]
assert len({json.dumps(x[2:]) for x in seq})==200; 
assert len({json.dumps([x[1],{k:v for k,v in x[2].items() if k!="lev"}]) for x in snd})==200
c=lambda v:("%.6g"%v)+("f" if "." in "%.6g"%v or "e" in "%.6g"%v else ".f")
with open(R+"/Source/Params.h","w",encoding="utf-8") as f:
    f.write("// Automatisch erzeugt von Tools/build.py – nicht von Hand ändern.\n#pragma once\nnamespace dub {\nstruct Param { const char *id, *name, *group; float min, max, def; char kind; const char* info; };\nenum Pid {\n"+", ".join("p"+i for i in IDS)+", NP };\nstatic const Param kParams[NP] = {\n")
    for p in P: f.write('    {"%s", "%s", "%s", %s, %s, %s, \'%s\', "%s"},\n'%(p[1],p[2],p[0],c(p[3]),c(p[4]),c(p[5]),p[6],p[7]))
    f.write("};\nstatic constexpr int NSOUND = %d, NSEQP = %d, SEQ0 = %d;  // erst Klang-, dann Sequenz-, dann globale Werte\nstruct Chord { const char* name; int n; int iv[6]; };\nstatic constexpr int NCHORD = %d;\nstatic const Chord kChords[NCHORD] = {\n"%(len(SOUND),len(SEQ),len(SOUND),len(CHORDS)))
    for n,iv in CHORDS: f.write('    {"%s", %d, {%s}},\n'%(n,len(iv),", ".join(map(str,iv))))
    f.write("};\n}\n")
SI=[p[1] for p in SOUND]; QI=[p[1] for p in SEQ]
with open(R+"/Source/Bank.h","w",encoding="utf-8") as f:
    f.write('// Automatisch erzeugt von Tools/build.py – nicht von Hand ändern.\n#pragma once\n#include "Params.h"\nnamespace dub {\nstatic constexpr int NBANK = 200;\nstruct Set { int p; float v; };\nstruct SoundPreset { const char* name; int cat; int n; const Set* set; };\nstruct SeqStep { float v[8]; };\nstruct SeqPreset { const char* name; int cat; float p[NSEQP]; SeqStep s[32]; };\n')
    f.write("static const char* const kCats[%d] = {%s};\n"%(len(cats),", ".join('"%s"'%x for x in cats)))
    for i,(n,ci,s) in enumerate(snd): f.write("static const Set kS%d[] = {%s};\n"%(i,", ".join("{p%s, %s}"%(k,c(v)) for k,v in s.items())))
    f.write("static const SoundPreset kSounds[NBANK] = {\n"); [f.write('    {"%s", %d, %d, kS%d},\n'%(n,ci,len(s),i)) for i,(n,ci,s) in enumerate(snd)]; f.write("};\nstatic const SeqPreset kSeqs[NBANK] = {\n")
    for n,ci,q,st in seq: f.write('    {"%s", %d, {%s}, {%s}},\n'%(n,ci,", ".join(c(q.get(k,D[k])) for k in QI),",".join("{{%s}}"%",".join(c(x) for x in s) for s in st[:int(q["sle"])])))
    f.write("};\n}\n")
json.dump(dict(params=[list(p) for p in P],nsound=len(SI),nseq=len(QI),chords=CHORDS,cats=cats,sounds=[[n,ci,s] for n,ci,s in snd],seqs=[[n,ci,q,[[i]+s[1:] for i,s in enumerate(st) if s[0]]] for n,ci,q,st in seq]),open(R+"/Web/data.json","w",encoding="utf-8"),ensure_ascii=False,separators=(",",":"))
print(len(snd),"Sounds",len(seq),"Sequenzen",len(P),"Parameter")
