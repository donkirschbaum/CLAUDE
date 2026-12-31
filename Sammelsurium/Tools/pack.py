#!/usr/bin/env python3
"""samples.pack: WSTD-Drums one-shots (CC0) as 16 bit and the Befaco spring impulse response (GPL). usage: pack.py <src> <out>"""
import sys,glob,os,struct,array
SRC,OUT=sys.argv[1:3]; PL=SRC+'/Cardinal/plugins/'; o=bytearray()
def add(p,k,b): q=p.encode(); o.extend(struct.pack('<H',len(q))+q+bytes([k])+struct.pack('<I',len(b))+b)
for f in sorted(glob.glob(PL+'WSTD-Drums/res/samples/**/*.raw',recursive=True)):
    a=array.array('f',open(f,'rb').read()[:os.path.getsize(f)//4*4]); add(os.path.relpath(f,PL),1,array.array('h',[max(-32767,min(32767,round(x*32767))) if x==x else 0 for x in a]).tobytes())
f=PL+'Befaco/res/SpringReverbIR.f32'; add(os.path.relpath(f,PL),0,open(f,'rb').read())
open(OUT,'wb').write(o); print(len(o)//1024,'KB')
