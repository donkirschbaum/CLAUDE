#!/usr/bin/env python3
# Erzeugt Source/Params.h, Source/Bank.h und Web/data.json aus params.py und bank.py (Pegelabgleich: levels.json)
import json, os, random, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from params import *
from bank import *
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
BY = {p[1]: p for p in FLAT}; IX = {i: n for n, i in enumerate(IDS)}; KEY = {n: i for i, n in enumerate(NOTES.split('|'))}
LEV = json.load(open('Tools/levels.json')) if os.path.exists('Tools/levels.json') else {}
num = lambda v: f'{v:.6g}' + ('' if re.search('[.e]', f'{v:.6g}') else '.') + 'f'

def fit(i, v):
    g, _, n, k, a, b, d, info = BY[i]; v = max(a, min(b, v)); return int(round(v)) if k in 'icb' else float(f'{v:.4g}')

def bass(t):                                                     # Text -> [[Schritt, vel, note, len, chance, roll, slide, shift], ...]
    out, n = [], 0
    for w in t.split():
        m = re.fullmatch(r'\.(\d*)', w)
        if m: n += int(m[1] or 1); continue
        m = re.fullmatch(r"(-?\d+)([!'_=,~*]*)", w); assert m, (w, t); f = m[2]
        out.append([n, 1 if '!' in f else .5 if "'" in f else .82, int(m[1]), 4 if '=' in f else 1.8 if '_' in f else .4 if ',' in f else .75, 1, 2 if '*' in f else 1, int('~' in f), 0]); n += 1
    L = 32 if n > 18 else 16                                     # lange Noten dürfen optisch Pausen mitzählen
    return [e for e in out if e[0] < L], L

def kick(t): return [[i, {'x': 1, 'o': .7, '-': .38, 'r': .9}[c], 0, 1, 1, 2 if c == 'r' else 1, 0, 0] for i, c in enumerate(t) if c != '.']

def vary(ev, kind, r):                                           # musikalische Abwandlung eines Taktes: A bleibt erkennbar
    ev = [e[:] for e in ev]
    if kind == 'fill':
        used = {e[0] for e in ev}; free = [s for s in (15, 14, 13, 11) if s not in used]
        if free: ev.append([free[0], .6, r.choice([0, 3, -2, 12]), .6, 1, 1, 0, 0])
        if len(ev) > 2: e = r.choice([e for e in ev if e[0] >= 6] or ev); e[2] = e[2] + r.choice([12, -2, 3, 7]) if abs(e[2]) < 6 else e[2] - 12 if e[2] > 5 else e[2] + 12
    if kind == 'answer':
        late = [e for e in ev if e[0] >= 8]
        for e in late[-2:]: e[2] += r.choice([-2, 3, 5]) if abs(e[2]) < 8 else 0
    if kind == 'thin' and len(ev) > 3: ev.remove(r.choice(ev[1:]))
    return sorted(ev)

def sequence(cat, n, name, kp, bp, r):
    b, L = bass(bp); st = STYLE[cat]; bars = {0: 1, 1: 2, 2: 2, 3: 4, 4: 2}[n % 5]
    if n in (7, 14): bars = 8
    if L == 32: bars = max(1, bars // 2)
    ks, bs = [], []; kinds = {1: [''], 2: ['', 'fill'], 4: ['', 'thin', '', 'fill'], 8: ['', 'thin', '', 'answer', '', 'thin', 'answer', 'fill']}[bars]
    K = [kp] * len(kinds); 
    if bars > 1: K[-1] = st['k'][(st['k'].index(kp) + 1 + n % 3) % len(st['k'])]
    for i, k in enumerate(kinds):
        for e in (vary(b, k, r) if k else [x[:] for x in b]): e[0] += i * L; bs.append(e)
        for j in range(L // 16):
            for e in kick(K[i]): e[0] += i * L + j * 16; ks.append(e)
    if cat in ('Rominimal', 'Deep House', 'Tribal'):             # Ghost Notes sitzen leicht neben dem Raster und fallen mal weg
        for e in bs + ks:
            if e[1] < .6: e[7] = round(r.uniform(-.06, .16), 2); e[4] = r.choice([1, .85, .7])
    N = bars * L; klen = N
    if cat == 'Rominimal' and n % 4 == 1: blen = 12 if N == 16 else N - 4       # Polymetrik
    elif cat in ('Techno', 'Tribal') and n % 7 == 5 and N == 16: blen = 12
    else: blen = N
    bs = [e for e in bs if e[0] < blen]; lanes = []
    def lane(t, vals, smooth=1): lanes.append([IX[t], len(vals), smooth, 1, [round(v, 3) for v in vals]])
    norm = lambda i, v: __import__('math').log(v / BY[i][4]) / __import__('math').log(BY[i][5] / BY[i][4])
    if cat == 'Acid': lo, hi = norm('bcut', r.uniform(180, 260)), norm('bcut', r.uniform(700, 1500)); M = r.choice([32, 64]); lane('bcut', [lo + (hi - lo) * (.5 - .5 * __import__('math').cos(2 * 3.14159 * i / M)) for i in range(M)])
    if cat in ('Dub', 'Dub Techno') and n % 2 == 0: p = r.choice([7, 11, 14, 15]); lane('bdly', [r.choice([.5, .65]) if i % 16 == p else 0 for i in range(16 if n % 4 else 32)], 0)
    if cat == 'Tech House' and n % 3 == 0: lane('bfde', [norm('bfde', v) for v in r.choices([70, 110, 160, 260], k=16)], 0)
    if cat == 'Rominimal' and n % 3 != 1: lane('bcut', [norm('bcut', v) for v in r.choices([260, 380, 520, 900], k=r.choice([7, 11, 13, 5]))], 0)
    if cat == 'Tribal' and n % 3 == 0: lane('ktkf', [norm('ktkf', v) for v in r.choices([180, 220, 270, 330], k=r.choice([8, 6, 12]))], 0)
    if cat in ('Techno', 'Hard Techno') and n % 3 == 1: M = 64; lane('bcut', [norm('bcut', 220) + (norm('bcut', 1300) - norm('bcut', 220)) * i / M for i in range(M)])
    if cat == 'Electro' and n % 4 == 2: lane('bres', [r.choice([.2, .35, .6]) for _ in range(8)], 0)
    sw = round(r.uniform(*st['sw']), 2); bpm = r.randint(*st['bpm'])
    if cat == 'Dub' and kp.startswith('....'): bpm = r.randint(138, 148)
    if cat == 'Dub' and not kp.startswith('....'): bpm = r.randint(118, 128)
    return dict(n=name, c=CATS.index(cat), bpm=bpm, sw=sw, kl=klen, bl=blen, kr=2, br=2, k=ks, b=bs, l=lanes)

JIT = dict(kdec=(.82, 1.22, 1), kpd1=(.8, 1.3, 1), kpd2=(.8, 1.25, 1), kpa1=(-5, 5, 0), kpa2=(-3, 3, 0), kclp=(.7, 1.45, 1), kcll=(.75, 1.25, 1), kdrv=(.8, 1.2, 1), bcut=(.75, 1.4, 1), bfde=(.75, 1.4, 1), benv=(-.5, .5, 0), bres=(.8, 1.15, 1), bade=(.8, 1.25, 1), bdrv=(.75, 1.25, 1), bpw=(-.08, .08, 0), bo2f=(-2, 2, 0), bdkr=(.8, 1.3, 1))
def sound(cat, n, name, key, k, b, r):
    s = {}; s.update(KICKS[k]); s.update(BASSES[b]); s.update({a: v for a, v in STYLE[cat]['common'].items() if a not in BASSES[b]})
    for i, (a, z, mul) in JIT.items():
        if i in s or i in ('bcut', 'bfde', 'bdkr'): v = s.get(i, BY[i][6]); s[i] = v * r.uniform(a, z) if mul else v + r.uniform(a, z)
    s['root'] = KEY[key]
    def lfo(m, t, sh, dv, dp, rt=1, hz=None):
        s.update({f'l{m}on': 1, f'l{m}tg': IX[t], f'l{m}sh': sh, f'l{m}dv': dv, f'l{m}dp': dp, f'l{m}rt': rt})
        if hz: s.update({f'l{m}sy': 0, f'l{m}hz': hz, f'l{m}rt': 0})
    if b == 'warble': lfo(1, 'bcut', 0, r.choice([6, 7, 9]), r.uniform(.25, .4))
    if b in ('reese', 'widereese', 'drone'): lfo(1, 'bcut', 0, r.choice([0, 1, 2]), r.uniform(.2, .35)); s['bphm'] = r.choice([0, .25, .4])
    if b == 'vowel': lfo(1, 'bcut', 5, 9, .5)
    if cat == 'Rominimal': lfo(2, r.choice(['bpw', 'bfol', 'bo2l', 'bres']), 6, r.choice([2, 3]), .18); lfo(3, r.choice(['kclp', 'kcll', 'ktkl']), 5, 11, .12)
    if cat == 'Dub Techno': lfo(2, r.choice(['bcut', 'krut', 'dton']), 0, r.choice([0, 1]), .18); s['bdly'] = round(r.choice([0, .12, .22]), 2)
    if cat == 'Dub': lfo(2, 'dton', 0, 1, .25); s['bdly'] = 0
    if cat == 'Acid' and n % 2: lfo(1, 'bres', 1, 2, .12)
    if cat == 'Techno' and n % 2: lfo(2, 'bcut', 6, 3, .15)
    if cat == 'Electro' and n % 2: lfo(1, 'bpw', 1, 3, .4)
    if cat == 'Tribal': lfo(2, 'kvol', 6, 11, .05); lfo(3, 'ktkf', 5, 11, .1)
    L = LEV.get(name)
    if L: s['kvol'], s['bvol'] = L
    return dict(n=name, c=CATS.index(cat), p={IX[a]: fit(a, v) for a, v in sorted(s.items(), key=lambda x: IX[x[0]]) if fit(a, v) != BY[a][6]})

snd, seq = [], []
for cat in CATS:
    rows = [x for x in BANK[cat].strip().split('\n') if x.strip()]; assert len(rows) == 20, (cat, len(rows))
    for n, row in enumerate(rows):
        name, key, k, b, kp, bp = [x.strip() for x in row.split(';')]; r = random.Random(name)
        snd.append(sound(cat, n, name, key, k, b, r)); ks = STYLE[cat]['k']; seq.append(sequence(cat, n, name, ks[int(kp) % len(ks)], bp, r))
assert len({s['n'] for s in snd}) == 200
assert len({json.dumps([q['k'], q['b']]) for q in seq}) == 200 and len({json.dumps(s['p']) for s in snd}) == 200

with open('Source/Params.h', 'w') as f:
    f.write('// Automatisch erzeugt von Tools/build.py – nicht von Hand ändern.\n#pragma once\nnamespace wucht {\nstruct Param { const char* id; const char* group; const char* name; char kind; float min, max, def; const char* info; bool mod; };\n')
    f.write(f'enum {{ {", ".join("p" + i for i in IDS)}, NP }};\nstatic constexpr int LFOP = 9, MAXSTEP = {MAXSTEP}, FIELDS = {FIELDS}, NLANE = {NLANE}, NSLOT = {NSLOT}, OK_ = {OK_}, OB_ = {OB_}, OL_ = {OL_}, PATN = {PATN};\n')
    f.write(f'static const float kStepDef[FIELDS] = {{ {", ".join(num(v) for v in STEPDEF)} }};\nstatic const Param kParams[NP] = {{\n')
    for g, i, n, k, a, b, d, info in FLAT: f.write(f'  {{ "{i}", "{g}", "{n}", \'{k}\', {num(a)}, {num(min(b, len(IDS) - 1) if i.endswith("tg") else b)}, {num(d)}, "{info}", {"false" if i in NOMOD else "true"} }},\n')
    f.write('};\n}\n')
with open('Source/Bank.h', 'w') as f:
    f.write('// Automatisch erzeugt von Tools/build.py – nicht von Hand ändern.\n#pragma once\n#include "Engine.h"\nnamespace wucht {\nstatic constexpr int NBANK = 200;\nstruct Set { short p; float v; };\nstruct Hit { unsigned char s; float v[7]; };\nstruct LaneP { short t, len, smooth; float v[64]; };\nstruct SoundP { const char* name; int cat, n; const Set* s; };\nstruct SeqP { const char* name; int cat; float bpm, sw; int kl, bl, nk; const Hit* k; int nb; const Hit* b; int nl; const LaneP* l; };\n')
    f.write(f'static const char* const kCats[{len(CATS)}] = {{ {", ".join(chr(34) + c + chr(34) for c in CATS)} }};\n')
    hit = lambda e: f'{{{e[0]},{{{",".join(num(x) for x in e[1:])}}}}}'
    for i, (s, q) in enumerate(zip(snd, seq)):
        f.write(f'static const Set S{i}[] = {{{",".join(f"{{{p},{num(v)}}}" for p, v in s["p"].items())}}};\nstatic const Hit K{i}[] = {{{",".join(map(hit, q["k"]))}}};\nstatic const Hit B{i}[] = {{{",".join(map(hit, q["b"]))}}};\n')
        if q['l']: f.write(f'static const LaneP L{i}[] = {{{",".join(f"{{{t},{n},{sm},{{{chr(44).join(num(x) for x in v)}}}}}" for t, n, sm, on, v in q["l"])}}};\n')
    f.write('static const SoundP kSounds[NBANK] = {\n' + ''.join(f'  {{"{s["n"]}",{s["c"]},{len(s["p"])},S{i}}},\n' for i, s in enumerate(snd)) + '};\n')
    f.write('static const SeqP kSeqs[NBANK] = {\n' + ''.join(f'  {{"{q["n"]}",{q["c"]},{num(q["bpm"])},{num(q["sw"])},{q["kl"]},{q["bl"]},{len(q["k"])},K{i},{len(q["b"])},B{i},{len(q["l"])},{"L%d" % i if q["l"] else "nullptr"}}},\n' for i, q in enumerate(seq)) + '};\n')
    f.write('''// Klang laden: Tempo, Host, Slot, Mute/Solo, Swing und Summenpegel bleiben stehen
inline bool keeps(int i) { return i == pbpm || i == phost || i == pslot || i == pgtun || i == pswng || (i >= pkmut && i <= pbsol) || i == pmvol || i == pmdjf; }
inline void loadSound(float* P, int n) { for (int i = 0; i < NP; ++i) if (! keeps(i)) P[i] = kParams[i].def; for (int i = 0; i < kSounds[n].n; ++i) P[kSounds[n].s[i].p] = kSounds[n].s[i].v; }
inline void loadSeq(float* P, float* pat, int n) {
    const auto& q = kSeqs[n]; Engine::blank(pat); P[pbpm] = q.bpm; P[pswng] = q.sw; pat[0] = (float) q.kl; pat[1] = (float) q.bl;
    for (int t = 0; t < 2; ++t) for (int i = 0; i < (t ? q.nb : q.nk); ++i) { const Hit& h = (t ? q.b : q.k)[i]; float* s = pat + (t ? OB_ : OK_) + h.s * FIELDS; s[0] = 1; std::copy(h.v, h.v + 7, s + 1); }
    for (int l = 0; l < q.nl; ++l) { float* h = pat + 8 + l * 4; h[0] = q.l[l].t; h[1] = q.l[l].len; h[2] = q.l[l].smooth; for (int i = 0; i < q.l[l].len; ++i) pat[OL_ + l * MAXSTEP + i] = q.l[l].v[i]; }
}
}
''')
json.dump(dict(p=[[i, g, n, k, a, min(b, len(IDS) - 1) if i.endswith('tg') else b, d, info, 0 if i in NOMOD else 1] for g, i, n, k, a, b, d, info in FLAT], cats=CATS, snd=[[s['n'], s['c'], [x for kv in s['p'].items() for x in kv]] for s in snd], seq=[[q['n'], q['c'], q['bpm'], q['sw'], q['kl'], q['bl'], q['k'], q['b'], q['l']] for q in seq]), open('Web/data.json', 'w'), separators=(',', ':'))
print(len(IDS), 'Parameter,', len(snd), 'Klänge,', len(seq), 'Sequenzen; Längen', sorted({q['kl'] for q in seq}))
