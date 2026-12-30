# 128 Grooves: 16 Stile x 8. Schlagmuster von Hand je Stil, Harmonien aus Stufenfolgen, Melodien aus Motiven auf Akkordtönen.
import json, math, os, random, subprocess
from params import T, G
os.chdir(os.path.dirname(os.path.abspath(__file__))); B = json.load(open('/tmp/snd.json', encoding='utf-8')); SND = B['snd']; CATS = B['cats']; TI = {p['id']: i for i, p in enumerate(T)}; IDS = [p['id'] for p in T]; DEF = {p['id']: p['d'] for p in T}
SC = dict(min=[0, 2, 3, 5, 7, 8, 10], dor=[0, 2, 3, 5, 7, 9, 10], phr=[0, 1, 3, 5, 7, 8, 10], maj=[0, 2, 4, 5, 7, 9, 11], mix=[0, 2, 4, 5, 7, 9, 10]); SCI = dict(maj=1, min=2, dor=3, phr=4, mix=5)
F4 = 'X...X...X...X...'
# x leise, X laut, o Geist (Chance), r Retrig, - leer: immer 16 oder 32 Zeichen
S = {
 'Techno': dict(bpm=(130, 138), sw=(0, .1), k=[F4, 'X...X...X...X..x', 'X...X...X..xX...'], s=['................', '....o.......o..o'], c=['....X.......X...', '................'], h=['..X...X...X...X.', 'x.Xxx.Xxx.Xxx.Xx', 'xxXxxxXxxxXxxxXx'], o=['..X...X...X...X.', '..........X.....'], p=['...x..x....x..x.', '.x..x..x.x..x..o', '......x..o....x.'], q=['x.......x..o....', '...o......x.....'], b=['roll', 'off', 'pulse'], pr=['i', 'i i VI i'], sc=['phr', 'min'], ch='Stab & Chord', cr=['x..x..x.........', '......x.........', 'x.....x...x.....'], ld=['Arp & Sequence', 'Growl & Acid'], act='kchopqbsd', dtm=5),
 'Peak Time': dict(bpm=(136, 145), sw=(0, 0), k=[F4], s=['................', '....o.......o..r'], c=['....X.......X...'], h=['xxXxxxXxxxXxxxXx', 'x.X.x.X.x.X.x.X.'], o=['..X...X...X...X.'], p=['x..x..x.x..x..x.', '..x..x....x..x..'], q=['..............r.', '....x..o....x...'], b=['roll', 'off'], pr=['i', 'i i VI VII'], sc=['min', 'phr'], ch='Stab & Chord', cr=['x..x..x..x..x...', 'x.....x.....x...'], ld=['Lead', 'Growl & Acid'], act='kchopqbsla', dtm=5),
 'Dub Techno': dict(bpm=(116, 126), sw=(.05, .2), k=[F4], s=['................'], c=['............o...', '....x.......x...'], h=['..x...x...x...x.', '..x..ox...x..ox.'], o=['..x...x...x...x.', '......x.......x.'], p=['...o......x.....', '.......x....o...'], q=['.....o.......x..'], b=['deep', 'pulse'], pr=['i', 'i i iv i'], sc=['min', 'dor'], ch='Stab & Chord', cr=['...x............', '..x.......x.....', '......x.....o...'], ld=['Texture & Drone'], act='kchopbstd', dtm=5),
 'House': dict(bpm=(120, 127), sw=(.1, .3), k=[F4, 'X...X...X...X.x.'], s=['................', '.......o........'], c=['....X.......X...'], h=['x.x.x.x.x.x.x.x.', 'xx.xxx.xxx.xxx.x'], o=['..X...X...X...X.'], p=['x..x..x...x.x...', '..x..x.x..x..x..'], q=['...x..x.........', '..........x..x..'], b=['house', 'off'], pr=['i VII VI VII', 'i iv i v', 'i III VII iv'], sc=['min', 'dor'], ch='Keys', cr=['x..x..x...x..x..', '..x..x....x.x...', 'x..x...x..x.....'], ld=['Pluck', 'Lead'], act='kchopqbsv', dtm=5),
 'Deep House': dict(bpm=(118, 123), sw=(.2, .4), k=[F4], s=['.......o......o.'], c=['....X.......X...'], h=['..x...x...x...x.', 'x.xxx.x.x.xxx.x.'], o=['..x...x...x...x.'], p=['...x..x..x......', 'x.....x..x..x...'], q=['.x....x...o.....'], b=['house', 'deep'], pr=['i iv', 'i VI iv v', 'i III iv v'], sc=['dor', 'min'], ch='Keys', cr=['..x.....x.......', 'x.....x.........', '...x......x.....'], ld=['Bell & Mallet', 'Pluck'], act='kchopbsvt', dtm=5),
 'UK Garage': dict(bpm=(130, 135), sw=(.35, .55), k=['X.........X.....', 'X.....x...X.....', 'X.........X..x..'], s=['....X.......X...'], c=['....x.......x...', '................'], h=['x.xxx.x.x.xxx.x.', '..x..xx...x..xx.'], o=['..x.......x.....', '..............x.'], p=['.......x.x......', '...x..x......x.x'], q=['.x.....o..x.....', '......x....x....'], b=['garage', 'deep'], pr=['i VI', 'i iv VII III'], sc=['min', 'dor'], ch='Vocal & Organ', cr=['x..x.....x..x...', '..x..x.....x....'], ld=['Pluck', 'Bell & Mallet'], act='kschopqbvm', dtm=5),
 'Electro': dict(bpm=(122, 134), sw=(0, .05), k=['X.....X...X.....', 'X..X......X..X..', 'X.....X..X......'], s=['....X.......X...'], c=['....x.......x...'], h=['xxxxxxxxxxxxxxxx', 'x.xxx.xxx.xxx.xx'], o=['..............X.', '......x.......x.'], p=['...x..x...x.....', 'x..x..x..x..x...'], q=['.......r........', '...........x..x.'], b=['electro', 'roll'], pr=['i', 'i VI', 'i VII VI v'], sc=['phr', 'min'], ch='Strings', cr=['X...............'], ld=['Arp & Sequence', 'Lo-Fi & Glitch'], act='kschopqbna', dtm=4),
 'Drum and Bass': dict(bpm=(170, 176), sw=(0, .1), k=['X.........X.....', 'X.....x...X.....', 'X..x......X..x..'], s=['....X.......X...', '....X..o.o..X..o'], c=['................'], h=['x.x.x.x.x.x.x.x.', 'xxx.xxx.xxx.xxx.'], o=['..............x.', '......x.........'], p=['...o..x....o..x.', '.......x.o......'], q=['.x....o......x..'], b=['reese', 'garage'], pr=['i VI', 'i i VI VII'], sc=['min', 'phr'], ch='Pad', cr=['X...............'], ld=['Bell & Mallet', 'Lead'], act='kshopqbtm', dtm=5),
 'Breakbeat': dict(bpm=(126, 140), sw=(.1, .25), k=['X.X.......X..x..', 'X.....X.X.X.....', 'X..X..x...X.....'], s=['....X..o.o..X...', '....X..o....X..o'], c=['................', '............x...'], h=['x.x.x.x.x.x.x.x.', 'x.xxx.x.x.xxx.xx'], o=['......x.........', '..............x.'], p=['..x..x....x..x..', '.......x...x....'], q=['.........o......'], b=['garage', 'electro'], pr=['i VII', 'i iv VI v'], sc=['dor', 'min'], ch='Stab & Chord', cr=['x..x............', '......x..x......'], ld=['Growl & Acid', 'Lead'], act='kschopqbsd', dtm=5),
 'Hip Hop': dict(bpm=(82, 96), sw=(.3, .55), k=['X......x..X.....', 'X..x......X.x...', 'X.....x.x.X.....'], s=['....X.......X...', '....X..o....X.o.'], c=['............o...'], h=['x.x.x.x.x.x.x.x.', 'x.xxx.x.x.x.x.xx'], o=['..............x.', '......x.........'], p=['.......x........', '..x.......x..x..'], q=['...........x....'], b=['deep', 'garage'], pr=['i iv', 'i VI III VII', 'i v'], sc=['dor', 'min'], ch='Keys', cr=['x.....x...x.....', 'x..x............', '..x.....x.......'], ld=['Lo-Fi & Glitch', 'Bell & Mallet'], act='kshopbvf', dtm=6),
 'Trap': dict(bpm=(136, 150), sw=(0, .05), k=['X.....x.........', 'X..x..........x.', 'X.........x..x..'], s=['........X.......'], c=['........X.......'], h=['x.x.x.r.x.x.x.x.', 'x.x.x.x.x.rrx.x.', 'x.xrx.x.x.x.r.r.'], o=['............x...', '....x...........'], p=['...x......x.....', '......x.......x.'], q=['..............o.'], b=['sub'], pr=['i VI', 'i i VI v'], sc=['phr', 'min'], ch='Pad', cr=['X...............'], ld=['Bell & Mallet', 'Pluck'], act='kschopbtm', dtm=5),
 'Synthwave': dict(bpm=(96, 116), sw=(0, 0), k=[F4, 'X.....X.X.......'], s=['....X.......X...'], c=['................', '....x.......x...'], h=['x.x.x.x.x.x.x.x.', 'xxxxxxxxxxxxxxxx'], o=['..x...x...x...x.', '..............x.'], p=['..............xx', '............x.x.'], q=['..........x.....'], b=['octave', 'pulse8'], pr=['i VI III VII', 'VI VII i i', 'i VII VI VII'], sc=['min'], ch='Strings', cr=['X...............'], ld=['Lead', 'Brass & Reed'], act='kschopbnla', dtm=5),
 'Ambient': dict(bpm=(68, 92), sw=(0, .2), k=['................', 'x...............'], s=['................'], c=['................'], h=['................', '......o.......o.'], o=['................'], p=['.....o......o...', '..o......o......'], q=['.........o......'], b=['drone'], pr=['i VI III VII', 'i iv', 'I V vi IV', 'I IV'], sc=['min', 'maj', 'dor'], ch='Pad', cr=['X...............'], ld=['Bell & Mallet', 'Keys'], act='phqbtmdf', dtm=7),
 'IDM': dict(bpm=(96, 160), sw=(0, .3), k=['X..x..x...X..x..', 'X......X..x....x', 'X.x....X...x....'], s=['....X..x.....X..', '......X..o..X..r'], c=['...........o....', '................'], h=['xrx.xx.rxx.xrx.x', 'x.xxr.x.xrx.xx.r'], o=['.....x........x.', '................'], p=['.x.xo..x.xo.x..x', 'x..rx..x..x.o.x.'], q=['..o..x...o.x..r.', '...r....x....o..'], b=['garage', 'electro'], pr=['i VI III VII', 'i v iv VI', 'I iii IV vi'], sc=['min', 'maj', 'dor'], ch='Texture & Drone', cr=['X...............'], ld=['Lo-Fi & Glitch', 'Bell & Mallet', 'Pluck'], act='kshopqbdmf', dtm=5),
 'Trance': dict(bpm=(134, 142), sw=(0, 0), k=[F4], s=['................'], c=['....X.......X...'], h=['x.X.x.X.x.X.x.X.', 'xxXxxxXxxxXxxxXx'], o=['..X...X...X...X.'], p=['...x..x...x..x..'], q=['..............x.'], b=['offroll', 'off'], pr=['i VI III VII', 'i VI iv v', 'VI VII i i'], sc=['min'], ch='Strings', cr=['X...............'], ld=['Arp & Sequence', 'Lead'], act='kchopbnla', dtm=5),
 'Downtempo': dict(bpm=(78, 104), sw=(.15, .4), k=['X.......x.X.....', 'X.....X...x.....'], s=['....X.......X...'], c=['............o...'], h=['x.x.x.x.x.x.x.x.', '..x...x...x..xx.'], o=['..............x.'], p=['..x..x..x..x....', 'x..x..o...x..x..'], q=['.......x......o.', '...x............'], b=['deep', 'house'], pr=['i VI III VII', 'i iv VI v', 'i III'], sc=['dor', 'min'], ch='Keys', cr=['x.......x.......', 'x.....x.........'], ld=['Pluck', 'Strings', 'Vocal & Organ'], act='kshopqbvtm', dtm=6)}
BASS = {'roll': ('.xxx.xxx.xxx.xxx', '0', .8), 'off': ('..X...X...X...X.', '0', 1.2), 'pulse': ('X..x..x.x..x..x.', '0 0 0 7 0 0', .8), 'deep': ('X......x..x.....', '0 0 4', 2.5), 'house': ('X..x..x...x.x...', '0 0 7 0 6', 1.2), 'garage': ('X..x......x..x..', '0 7 0 2', 1.6), 'electro': ('X..x..x.x...x.x.', '0 0 7 0 2 7', .9), 'reese': ('X.........x.....', '0 0', 7), 'sub': ('X.....x...x.....', '0 0 0', 3.5), 'octave': ('x.x.x.x.x.x.x.x.', '0 7 0 7', 1.2), 'pulse8': ('xxxxxxxxxxxxxxxx', '0', .8), 'drone': ('X...............', '0', 15.5), 'offroll': ('.xxx.xxx.xxx.xxx', '0 0 0 0 7 0', .8)}
DEG = {'i': 0, 'ii': 1, 'iii': 2, 'iv': 3, 'v': 4, 'vi': 5, 'vii': 6}
NAMES = {'Techno': 'Iron Lung|Tunnel Nine|Pressure Hull|Night Shift|Steel Garden|Relay Room|Zero Hour|Black Lacquer', 'Peak Time': 'Red Line|Full Tilt|Overpass|Strobe Lake|Fever Grid|High Voltage|Adrenal|Last Exit', 'Dub Techno': 'Low Tide|Fog Signal|Harbor Wall|Slow Rust|Under Ice|Grey Channel|Wet Concrete|Drift Buoy', 'House': 'Corner Shop|Sunday Vinyl|Open Window|Mirror Ball|Brick Lane|Hot Pavement|Good Company|Roof Party', 'Deep House': 'Velvet Rope|Late Checkout|Soft Focus|Olive Tree|Blue Room|Slow Pour|Side Street|Candle Hour', 'UK Garage': 'Two Step Up|Night Bus|Shuffle Card|Wet Road|Side Mirror|Corner Kick|Hoodline|Top Deck', 'Electro': 'Robot Lunch|Wire Dance|Chrome City|Circuit Bend|Sub Orbit|Arcade War|Laser Print|Signal Man', 'Drum and Bass': 'Jet Stream|Undertow|Glass Runner|Hollow Point|Rapid Eye|Storm Drain|Liquid Sun|Black Ice', 'Breakbeat': 'Loose Bolt|Crate Digger|Kickflip|Rusty Chain|Funk Drill|Backspin|Paper Tiger|Loud Shoes', 'Hip Hop': 'Dusty Sleeve|Cold Coffee|Stoop Talk|Old Receipt|Head Nod|Window Seat|Loose Change|Tape Deck', 'Trap': 'Gold Tooth|Midnight Lot|Frostbite|Tinted Glass|Heavy Coat|Snake Eyes|Marble Floor|Cold Chain', 'Synthwave': 'Coastal Drive|Neon Palm|Sunset Grid|Turbo Love|Video Rental|Midnight Mall|Chrome Heart|Night Cruise', 'Ambient': 'First Snow|Still Water|Paper Moon|Long Exposure|Cloud Atlas Room|Moss Garden|Pale Morning|Tide Pool', 'IDM': 'Broken Abacus|Ant Colony|Folding Chair|Bit Orchard|Odd Socks|Tiny Machines|Crooked Clock|Static Bloom', 'Trance': 'Open Sky|Solar Wind|Northern Star|Skyline|Aurora Gate|Silver Coast|Infinite Blue|Daybreaker', 'Downtempo': 'Slow Boat|Warm Stone|Paper Lantern|River Bend|Dust and Honey|Siesta|Quiet Engine|Far Shore'}
NAMES['Ambient'] = NAMES['Ambient'].replace('Cloud Atlas Room', 'Cloud Chamber')
rng = random.Random(7)
def snd(cat, f=None):
    ci = CATS.index(cat); c = [i for i, s in enumerate(SND) if s[1] == ci and (f is None or f({**DEF, **s[2]}))]; assert c, cat; return rng.choice(c)
def st(vel, ln=1, mic=0, chn=1, cnd=0, rtg=0, rvl=0, notes=(), lk=()): return [round(vel, 2), round(ln, 2), round(mic, 3), chn, cnd, rtg, rvl, list(notes), [list(x) for x in lk]]
def drum(p, bars, human=.02, late=0, lkf=None):
    o = {}
    for b in range(bars):
        for i, c in enumerate((p * 2)[:16]):
            k = b * 16 + i
            if c == '.': continue
            v = {'X': .95, 'x': .68, 'o': .45, 'r': .7}[c]; v = max(.2, min(1, v + rng.uniform(-.06, .06))); o[k] = st(v, 1, late + rng.uniform(-human, human) if human and i % 4 else 0, .5 if c == 'o' else 1, 0, rng.choice([2, 3, 4]) if c == 'r' else 0, rng.choice([-.6, .6]) if c == 'r' else 0, (), lkf(i, k) if lkf else ())
    return o
def make(style, idx):
    y = S[style]; rng.seed(f'{style}{idx}'); sc = rng.choice(y['sc']); scale = SC[sc]; root = rng.choice([33, 35, 36, 38, 40, 41, 31]); pr = rng.choice(y['pr']).split(); bpm = rng.randint(*y['bpm']); sw = round(rng.uniform(*y['sw']), 2); act = set(y['act']); four = y['k'][0] == F4
    def pit(d, base): return base + 12 * (d // 7) + scale[d % 7]
    dg = [DEG[c.lower()] for c in pr]; roots = [d - 7 if d > 3 else d for d in dg]
    long_h = lambda s: s['pnd'] > .16 and s['mach'] == 1; short_h = lambda s: (s['pnd'] < .08 and s['mach'] == 1) or (s['mach'] == 0 and s['ad'] < .07)
    kf = (lambda s: s['pbd'] < .62) if style not in ('Trap', 'Hip Hop', 'Dub Techno') else None; amb = style == 'Ambient'
    tr = [snd('Kick', kf), snd('Snare'), snd('Clap', lambda s: s['pnd'] < .45), snd('Hat', short_h), snd('Hat', long_h), snd('Cymbal'), snd('Percussion'), snd('Percussion'), snd('Zap & Noise'), None, None, None, None, None, snd('Texture & Drone'), None]
    bn = rng.choice(y['b']); acid = style in ('Techno', 'Peak Time', 'Electro', 'Drum and Bass') and rng.random() < .45; tr[9] = snd('Growl & Acid' if acid else 'Bass', lambda s: (s['mach'] != 3 or bn in ('reese', 'drone')) and s['sdt' if s['mach'] == 3 else 'vel'] <= (1 if bn == 'reese' else .8)); tr[10] = snd(y['ch'] if y['ch'] != 'Pad' else 'Stab & Chord'); tr[11] = snd(y['ch'] if y['ch'] in ('Strings', 'Pad') else 'Pad'); lc = rng.choice(y['ld']); tr[12] = snd(lc); tr[13] = snd('Pluck'); tr[15] = snd('Keys')
    bars = 4 if len(pr) > 1 or act & set('lmat') else 2; per = max(1, bars // len(pr)); chord_at = lambda b: dg[(b // per) % len(dg)]; pats = []
    LV = dict(zip(range(16), [1.05, .72, .66, .42, .45, .5, .5, .45, .45, 1.15, .5, .7, .72, .6, .5, .62])); motif = None; crh = rng.choice(y['cr']); brh, bdeg, bl = BASS[bn]; bdeg = [int(x) for x in bdeg.split()]; sel = {r: rng.choice(y[r]) for r in 'kscho'}; sel['p'], sel['q'] = rng.choice(y['p']), rng.choice(y['q'])
    mrh = rng.choice(['x..x..x.x..x....', 'x...x.x...x.x...', '..x..x..x.....x.', 'x.....x.....x...', 'x.xx..x..x.x....']) if not amb else rng.choice(['x.......x.....x.', '....x.......x...', 'x.....x.........']); mot = [rng.choice([0, 2, 4, 4, 6, 7, 9]) for _ in range(9)]
    for v in range(2):
        P = [[16, 4, {}] for _ in range(16)]; late = .06 if style in ('Hip Hop', 'Downtempo') else 0; hu = 0 if four and style not in ('House', 'Deep House') else .03
        def put(i, d, n): P[i] = [n * 16, 4, d]
        if 'k' in act: put(0, drum(sel['k'], 2, 0), 2)
        if 's' in act: put(1, drum(sel['s'], 2, hu, late), 2)
        if 'c' in act: put(2, drum(sel['c'], 2, 0, late), 2)
        if 'h' in act: put(3, drum(sel['h'], 2, hu, 0, lambda i, k: [('pnd', round(rng.uniform(.03, .11), 3))] if rng.random() < .22 and SND[tr[3]][2].get('mach') == 1 else ()), 2)
        if 'o' in act: put(4, drum(sel['o'], 1, 0), 1)
        if 'p' in act: d = drum(sel['p'], 1, hu, 0, lambda i, k: [('tun', rng.choice([-5, -3, 2, 4, 7]))] if rng.random() < .35 else ()); put(6, d, 1)
        if 'q' in act: put(7, drum(sel['q'], 1, hu), 1); P[7][0] = rng.choice([16, 16, 12, 14]) if style in ('Techno', 'IDM', 'Dub Techno', 'Electro') else 16
        P[8] = [64, 4, {0: st(.7, 4, cnd=11), 56: st(.6, 4, chn=.5)}]; P[5] = [64, 4, {0: st(.75, 8, cnd=rng.choice([1, 11]))}] if act & {'k'} else P[5]
        # Bass
        d = {}
        for b in range(bars):
            r = pit(roots[(b // per) % len(roots)], root); q = 0
            for i, c in enumerate(brh):
                if c == '.': continue
                g = bdeg[q % len(bdeg)]; q += 1; n = r + (12 if g == 7 else 0) if g in (0, 7) else pit(roots[(b // per) % len(roots)] + g, root); lk = [('cut', round(min(20000, {**DEF, **SND[tr[9]][2]}['cut'] * rng.choice([.6, 1.5, 2.2]))))] if rng.random() < .25 else []; d[b * 16 + i] = st(.9 if c == 'X' else .75, bl, notes=[n], lk=lk)
            if v and b == bars - 1 and bn not in ('drone', 'sub', 'reese'): d[b * 16 + 14] = st(.85, 1, notes=[r + 12]); d[b * 16 + 15] = st(.7, 1, notes=[pit(roots[(b // per) % len(roots)] + 4, root)])
        if 'b' in act: P[9] = [bars * 16, 4, d]
        # Akkorde: enge Lage, Stimmführung zum vorigen Akkord
        prev = None; vo = []
        for b in range(bars):
            dd = chord_at(b); tones = [pit(dd + t, 0) + root % 12 for t in ([0, 2, 4, 6] if style in ('House', 'Deep House', 'Hip Hop', 'Downtempo', 'Dub Techno', 'UK Garage') else [0, 2, 4])]; best = None
            for inv in range(len(tones)):
                x = [t + (12 if k < inv else 0) for k, t in enumerate(tones)]; s0 = 60 - round((sum(x) / len(x)) / 12) * 0; x = sorted(x); sh = round((58 - sum(x) / len(x)) / 12) * 12; x = [t + sh for t in x]; cost = abs(sum(x) / len(x) - 58) if prev is None else sum(abs(a - c) for a, c in zip(x, prev)) + .3 * abs(sum(x) / len(x) - 58)
                if best is None or cost < best[0]: best = (cost, x)
            prev = best[1]; vo.append(prev)
        if act & set('sv') and y['ch'] not in ('Pad', 'Strings', 'Texture & Drone'): P[10] = [bars * 16, 4, {b * 16 + i: st(.8 if c != 'o' else .55, rng.choice([1, 1.5, 2]) if style != 'Deep House' else 3, chn=.5 if c == 'o' else 1, notes=vo[b]) for b in range(bars) for i, c in enumerate(crh) if c != '.'}]
        if act & set('tn'): P[11] = [bars * 16, 4, {b * 16: st(.7, 16 * per if per * 16 <= 64 else 64, notes=vo[b]) for b in range(0, bars, per)}]
        # Melodie: Motiv aus Akkordtönen, zweite Hälfte variiert
        if act & set('lma'):
            d = {}; arp = {**DEF, **SND[tr[12]][2]}['arm'] > 0; mlen = 1.5 if lc != 'Lead' else 2.5
            if arp: d = {b * 16: st(.75, 15.5, notes=[n + (0 if min(vo[b]) > 52 else 12) for n in vo[b]]) for b in range(bars)}
            else:
                for b in range(bars):
                    q = 0
                    for i, c in enumerate(mrh):
                        if c == '.': continue
                        dg_ = mot[q % len(mot)] + (rng.choice([-2, 0, 2]) if b % 4 == 3 else 0); q += 1; dg_ = max(0, dg_)
                        if b % 2 == 1 and rng.random() < (.35 if v == 0 else .15): continue
                        n = pit(chord_at(b) % 7 + dg_, 0) + root % 12; n += 12 * round((74 - n) / 12) if abs(n - 74) > 9 else 0; d[b * 16 + i] = st(rng.uniform(.6, .85), mlen, notes=[n])
            P[12] = [bars * 16, 4, d]
        if act & set('da') or style in ('IDM', 'Trance'):
            d = {}; tn = sorted({n + o for n in vo[0] for o in (0, 12)}); ln = rng.choice([16, 12, 14, 10]) if style in ('IDM', 'Techno', 'Ambient', 'Dub Techno') else 16
            for i in range(ln):
                if rng.random() < (.55 if not amb else .25): d[i] = st(rng.uniform(.5, .8), .8, chn=rng.choice([1, 1, .6]), notes=[rng.choice(tn) + (12 if rng.random() < .15 else 0)])
            if len(pr) == 1 or style == 'Ambient' or ln == 16 and bars == 4:
                if ln == 16 and len(pr) > 1: d = {b * 16 + i: st(x[0], x[1], chn=x[3], notes=[min((n for k in vo[b] for n in (k, k + 12)), key=lambda n: abs(n - x[7][0]))]) for b in range(bars) for i, x in d.items()}; ln = bars * 16
                P[13] = [ln, 4, d]
        if act & {'d'} and style in ('Dub Techno', 'Ambient', 'IDM'): P[14] = [64, 4, {0: st(.6, 60, notes=[root + 12])}]
        if 'f' in act: P[15] = [bars * 16, 4, {b * 16 + rng.choice([0, 6, 10]): st(.6, 3, chn=.8, notes=vo[b][-2:]) for b in range(bars)}]
        if v:   # Variation B: Fills und zusätzliche Bewegung
            if 'k' in act and P[0][2]: P[0][2].pop(28, None) if four else None; P[0][2][30] = st(.7)
            if 's' in act or 'c' in act: i = 1 if 's' in act and P[1][2] else 2; P[i][0] = 32; P[i][2].update({29: st(.6, chn=.8), 31: st(.65, rtg=rng.choice([2, 3]), rvl=.6)})
            P[3][2].update({k: st(.5, chn=.6) for k in range(1, 32, 4) if k not in P[3][2]}) if P[3][2] else None
        pats.append(P)
    g = dict(bpm=bpm, swg=sw, key=root % 12, scl=SCI[sc], dtm=y['dtm'], dfb=round(rng.uniform(.3, .6) + (.12 if style == 'Dub Techno' else 0), 2), dlp=rng.choice([2500, 4000, 6000]), rdk=round({'Ambient': 9, 'Dub Techno': 5, 'IDM': 4}.get(style, 2) * rng.uniform(.7, 1.3), 1), rdm=rng.choice([4000, 6000, 9000]), mdr=round(rng.uniform(.02, .25), 2), cmp=round(rng.uniform(.2, .5), 2))
    return dict(n=NAMES[style].split('|')[idx], c=style, g=g, t=[[tr[i], round(LV[i], 2)] for i in range(16)], p=pats)
def clean(k):
    for P in k['p']:
        for t in P: t[2] = [[s] + x for s, x in sorted(t[2].items()) if s < t[0]]
    return k
def text(k, sec, pat=1):
    o = [str(sec)] + [str(k['g'].get(p['id'], p['d'])) if p['id'] != 'pat' else str(pat) for p in G]
    for i, (s, lv) in enumerate(k['t']):
        q = {**DEF, **SND[s][2]}; q['lev'] *= math.sqrt(lv); o += [str(q[x]) for x in IDS]
    n = 0; ev = []
    for pi, P in enumerate(k['p']):
        for t in P: o += [str(t[0]), str(t[1])]
        for ti, t in enumerate(P):
            for s, v, l, m, c, cd, r, rv, nt, lk in t[2]: f = [1, v, l, m, c, cd, r, rv, len(nt)] + (nt + [0] * 6)[:6] + [len(lk)] + sum([[TI[a], b] for a, b in lk], []); f += [0] * (32 - len(f)); ev.append(' '.join(map(str, [pi, ti, s] + f))); n += 1
    return ' '.join(o) + f' {n}\n' + '\n'.join(ev) + '\n'
if __name__ == '__main__':
    subprocess.run('clang++ -std=c++17 -O3 -ffast-math -fno-finite-math-only kit.cpp -o /tmp/kit', shell=True, check=True); K = [clean(make(s, i)) for s in S for i in range(8)]
    for rnd in range(3):
        r = subprocess.run('/tmp/kit', input=''.join(text(k, 12) for k in K), capture_output=True, text=True, check=True).stdout.strip().split('\n'); R = [[float(x) for x in l.split()] for l in r]; db = [20 * math.log10(x[0] + 1e-9) for x in R]; print('Pegel %.1f .. %.1f dB, Begrenzer max %d, Stimmen max %d' % (min(db), max(db), max(x[2] for x in R), max(x[3] for x in R)))
        if rnd < 2:
            for k, d in zip(K, db): f = 10 ** ((({'Ambient': -19}.get(k['c'], -15.5)) - d) / 20 * .9); m = max(x[1] for x in k['t']); k['t'] = [[a, round(min(b * f, 1.9), 3)] for a, b in k['t']]
    st_ = {}
    for k, x in zip(K, R): st_.setdefault(k['c'], []).append(x[4:])
    for s, v in st_.items(): print('%-14s' % s, ' '.join('%4.0f' % (20 * math.log10(sum(a[i] for a in v) / 8 + 1e-4)) for i in range(16)))
    json.dump(dict(cats=CATS, snd=SND, styles=list(S), kits=K), open('bank.json', 'w', encoding='utf-8'), ensure_ascii=False, separators=(',', ':'))
