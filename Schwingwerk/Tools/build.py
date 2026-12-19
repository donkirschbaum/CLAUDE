#!/usr/bin/env python3
"""Erzeugt Source/Params.h, Source/Bank.h und Web/data.json aus params.py, bank.txt und levels.json."""
import json,os,sys
H=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(H); sys.path.insert(0,H)
from params import P
IX={p[1]:i for i,p in enumerate(P)}; assert len(IX)==len(P)
lev=json.load(open(H+"/levels.json")) if os.path.exists(H+"/levels.json") else {}
cats,snd=[],[]
for ln in open(H+"/bank.txt",encoding="utf-8"):
    ln=ln.strip()
    if not ln or ln[0]=="#": continue
    if ln[0]=="@": cats.append(ln[1:]); continue
    n,o=ln.split("|"); v=[float(p[5]) for p in P]
    for t in o.split():
        k,x=t.split("="); x=float(x); p=P[IX[k]]; assert p[3]<=x<=p[4],(n,t); v[IX[k]]=x
    for g in "ab":                                        # Stäbe haben bei 22 % einen Knoten, darum mittig anschlagen
        if v[IX[g+"typ"]] in (1,2) and g+"hit=" not in o: v[IX[g+"hit"]]=.46
    v[IX["lev"]]=lev.get(n,0); snd.append([n,len(cats)-1,v])
assert len({s[0] for s in snd})==len(snd)
q=lambda s:'"'+s+'"'; f=lambda x:repr(float(x))+"f"
with open(R+"/Source/Params.h","w") as h:
    h.write("// Erzeugt von Tools/build.py\n#pragma once\nnamespace sw {\nstruct PInfo { const char* group; const char* id; const char* name; float min, max, def; char kind; const char* info; };\nconstexpr int NP = %d;\nenum { %s };\nstatic const PInfo kParams[NP] = {\n"%(len(P),", ".join("p"+p[1] for p in P)))
    for p in P: h.write("  { %s, %s, %s, %s, %s, %s, '%s', %s },\n"%(q(p[0]),q(p[1]),q(p[2]),f(p[3]),f(p[4]),f(p[5]),p[6],q(p[7])))
    h.write("};\n}\n")
with open(R+"/Source/Bank.h","w") as h:
    h.write("// Erzeugt von Tools/build.py\n#pragma once\n#include \"Params.h\"\nnamespace sw {\nstruct Sound { const char* name; int cat; float v[NP]; };\nconstexpr int NSOUND = %d;\nstatic const Sound kSounds[NSOUND] = {\n"%len(snd))
    for n,c,v in snd: h.write("  { %s, %d, { %s } },\n"%(q(n),c,", ".join(f(x) for x in v)))
    h.write("};\n}\n")
json.dump({"P":[list(p) for p in P],"cats":cats,"snd":snd},open(R+"/Web/data.json","w"),separators=(",",":"))
print(len(P),"Regler,",len(snd),"Klaenge")
