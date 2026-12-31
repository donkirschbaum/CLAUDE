#!/usr/bin/env python3
"""CREDITS.md from the catalogue and the plugin manifests. usage: credits.py <src>"""
import json,glob,sys,os,collections
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));SRC=sys.argv[1];C=json.load(open(H+'/Web/catalogue.json'));M={}
for f in glob.glob(SRC+'/Cardinal/plugins/*/plugin.json')+glob.glob(SRC+'/extra/*/plugin.json'):
    j=json.load(open(f,encoding='utf-8')); M[j['slug']]=(j.get('brand') or j.get('name'),j.get('author',''),j.get('license',''),j.get('sourceUrl') or '')
n=collections.Counter(m['p'] for m in C); o=['# Credits','','SAMMELSURIUM as a whole is free software under GPL-3.0 (two collections are GPL-3.0-only). It is an independent project and not affiliated with VCV, DISTRHO or any maker named here; names only say whose open-source code a module runs. Panels, names of the native modules, presets and artwork are original; no panel graphics of the listed projects are included.','','Engine: VCV Rack (GPL-3.0-or-later, Andrew Belt) in the headless adaptation by DISTRHO Cardinal (GPL-3.0-or-later, Filipe Coelho). Also: JUCE 8 (AGPLv3), Jansson (MIT), libsamplerate (BSD-2), SpeexDSP (BSD-3), pffft (BSD-like), SIMDe (MIT), DPF (ISC), WSTD-Drums samples (CC0), Archivo Narrow and Rubik Mono One (OFL 1.1). Exact source commits: `Tools/versions.json`.','','| Collection | Modules | Author | License | Source |','|---|---|---|---|---|']
for s,k in sorted(n.items(),key=lambda x:x[0].lower()):
    if s=='Sammelsurium': continue
    b,a,l,u=M[s]; o.append(f'| {b} | {k} | {a} | {l} | {u} |')
open(H+'/CREDITS.md','w').write('\n'.join(o)+'\n'); print(len(o))
