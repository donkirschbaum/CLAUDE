#!/usr/bin/env python3
"""Erzeugt Web/data.json (Parameter, Klaenge, Sequenzen) und Tools/presets.txt (fuer den Pegeltest)."""
import re, json, os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
src = open('../Source/Params.h', encoding='utf-8').read()
D = [dict(id=a, n=b, lo=float(c.rstrip('f')), hi=float(d.rstrip('f')), d=float(e.rstrip('f')), c=f) for a, b, c, d, e, f in
     re.findall(r'\{"(\w+)","([^"]+)",([-.\df]+),([-.\df]+),([-.\df]+),"([^"]*)"\}', src)]
assert len(D) == 64, len(D)
ids = {p['id']: i for i, p in enumerate(D)}
grab = lambda name, w: [re.findall(r'"([^"]*)"', x) for x in re.findall(r'\{((?:"[^"]*",?){%d})\}' % w, re.search(name + r'.*?= \{(.*?)\};', src, re.S).group(1))]
macros, fx = grab('macroNames', 4), grab('fxNames', 2); assert len(macros) == 13 and len(fx) == 9
SOUND = [p['id'] for p in D[:ids['tln']]]
base = {p['id']: p['d'] for p in D}

def T(name, p, cat):
    g, bass, kit = p.get, cat == 'Bass', cat == 'Drums'
    def add(k, x): p[k] = p[k] + x
    if name == 'Close': p['f1m'] *= .25; p['f2m'] *= .15; p['wid'] = .15; add('rel', -.1)
    if name == 'Wide':
        p['wid'] = 1
        if p['f1t'] in (0, 6): p.update(f1t=3, f1a=.22, f1b=.75, f1m=.55)
        add('f2m', .02 if bass else .1); add('m2', .1 if p['eng'] in (0, 3, 5) else 0)
    if name == 'Night': p['cut'] = min(p['cut'], .85) * .8; add('low', 3); add('hig', -4); add('rel', .06)
    if name == 'Bright': add('cut', .16); add('hig', 4); add('low', -2); add('res', .05)
    if name == 'Tape': p.update(f1t=6, f1a=.55, f1b=.5, f1m=.9); add('hig', -2)
    if name == 'Dust': p.update(f1t=5, f1a=.42, f1b=.3, f1m=.45); add('drv', .3); p['cut'] = min(p['cut'], .85)
    if name == 'Dance':
        if kit: p.update(f1t=1, f1a=.62, f1b=.3, f1m=.12); add('drv', .2); add('low', 3)
        elif bass: p.update(seq=2, srt=3, sgt=.5); add('dec', -.08); add('fen', .1)
        else: p.update(seq=1, srt=3, sgt=.45, sdr=2, soc=2, voi=0, atk=min(p['atk'], .12), rel=min(p['rel'], .45), f1t=1, f1a=.5, f1b=.45, f1m=.25)
    if name == 'Dream':
        if not kit: add('atk', .1 if bass else .28); add('rel', .15)
        p.update(f2t=2, f2a=.88, f2b=.4, f2m=.2 if bass else .55); add('hig', -2)
    if name == 'Broken': p.update(l2t=5, l2s=4, l2r=.55, l2d=.55, f1t=5, f1a=.6, f1b=.45, f1m=.35); add('drv', .2); add('res', .1)
    if name == 'Small': p['fty'] = 2; p['cut'] = .62; p['res'] = .12; p['fen'] = 0; p['f2m'] *= .5; p['low'] = 0; add('oct', 0 if bass or kit else 1)
    if name == 'Huge':
        if not kit: p['voi'] = 3; p['rel'] = min(p['rel'], .6)
        add('drv', .2); add('low', 3); p['wid'] = 1; add('f2m', .03 if bass else .15)
TREAT = 'Plain Close Wide Night Bright Tape Dust Dance Dream Broken Small Huge'.split()
lev = json.load(open('levels.json')) if os.path.exists('levels.json') else {}
P = []
for line in open('bank.txt', encoding='utf-8'):
    line = line.strip()
    if not line or line[0] == '#': continue
    n, cat, e, m, rest = line.split('|'); r = dict(base); r.update(eng=float(e), zip_=0); del r['zip_']
    for i, v in enumerate(m.split()): r['m%d' % (i + 1)] = float(v)
    for kv in rest.split(): k, v = kv.split('='); assert k in ids, k; r[k] = float(v)
    for t in TREAT:
        p = dict(r); T(t, p, cat); nm = n if t == 'Plain' else n + ' / ' + t
        for k in p: d = D[ids[k]]; p[k] = round(max(d['lo'], min(d['hi'], p[k])), 3)
        p['vol'] = round(max(-36, min(18, -6 + lev.get(nm, 0))), 1)
        P.append([nm, cat, {str(ids[k]): p[k] for k in SOUND if p[k] != D[ids[k]]['d']}])
assert len({x[0] for x in P}) == len(P)
# Sequenzen: 12 Rhythmen x 10 Melodieformen
RH = [('Sleepers','x...x...x...x...',3,0),('Gallop','x.xxx.xxx.xxx.xx',3,0),('Offbeat','..x...x...x...x.',3,0),('Tresillo','x..x..x.x..x..x.',3,0),('Rolling','xxxxxxxxxxxxxxxx',3,0),('Shuffle','x.xx.xx.x.xx.xx.',3,.35),
      ('Broken','x..x.x...xx.x..x',3,.15),('Clave','x..x..x...x.x...',3,0),('Long Haul','x~~~..x~x~~~..x.',1,0),('Sparse','x.....x....x....',3,0),('Triplet','x.xx.xx.xx.x',4,0),('Seven','x.x.x..x.x.x..',3,0)]
ME = [('Root',[0]),('Octaves',[0,12]),('Fifths',[0,7,12,7]),('Minor Walk',[0,3,7,10]),('Major Walk',[0,4,7,9]),('Dorian',[0,2,3,7,9,10]),('Descent',[12,10,7,5,3,0]),('Phrygian',[0,1,0,5,3,1]),('Pentatonic',[0,3,5,7,10,12]),('Question',[0,0,7,5,0,10])]
S = []
for rn, r, rate, sw in RH:
    for mn, m in ME:
        st, k = [], 0
        for i in range(16):
            ch = r[i] if i < len(r) else '.'
            if ch != '.':
                pit = m[k % len(m)] if ch == 'x' else st[-1][1]; st.append([1, pit, .95 if i % 4 == 0 else .7, 0])
                k += ch == 'x'
            else: st.append([0, 0, .7, 0])
        for i in range(15):
            if i + 1 < len(r) and r[i + 1] == '~': st[i][3] = 1
        S.append([rn + ' / ' + mn, dict(srt=rate, ssw=sw, sln=len(r), sgt=.6), st])
json.dump(dict(p=D, macros=macros, fx=fx, presets=P, seqs=S), open('../Web/data.json', 'w'), separators=(',', ':'))
with open('presets.txt', 'w') as f:
    for n, c, q in P: f.write('%s|%s|%s\n' % (n, c, ' '.join('%s=%g' % kv for kv in q.items())))
print(len(P), 'Klaenge,', len(S), 'Sequenzen')
