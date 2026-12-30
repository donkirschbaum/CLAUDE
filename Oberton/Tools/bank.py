# Baut Tools/bank.json: Kandidaten würfeln, messen, aussortieren, Pegel angleichen, benennen. Danach Grooves (grooves.py).
import json, math, os, random, subprocess, sys
import numpy as np
from params import T
from sounds import C, CATS, DRUM, NOUN, BRIGHT, FAST, SLOW
os.chdir(os.path.dirname(os.path.abspath(__file__))); PER = 50; OVER = 7; IDS = [p['id'] for p in T]; DEF = {p['id']: p['d'] for p in T}; TP = {p['id']: p for p in T}
subprocess.run('clang++ -std=c++17 -O3 -ffast-math -fno-finite-math-only measure.cpp -o /tmp/measure', shell=True, check=True); rng = random.Random(20261230)
def draw(r):
    o = {}
    for k, v in r.items():
        if isinstance(v, list): v = rng.choice(v)
        elif isinstance(v, tuple): v = v[0] * (v[1] / v[0]) ** rng.random() if len(v) == 3 else v[0] + (v[1] - v[0]) * rng.random()
        p = TP[k]; v = min(p['max'], max(p['min'], v)); o[k] = int(v) if p['k'] in 'cib' else float('%.3g' % v)
    return {k: v for k, v in o.items() if v != DEF[k]}
NOTES = {'Bass': [36], 'Growl & Acid': [36], 'Pad': [48, 55, 63], 'Strings': [48, 55, 63], 'Stab & Chord': [48, 55, 60, 63], 'Texture & Drone': [48], 'Bell & Mallet': [72], 'Arp & Sequence': [48, 55, 60]}
def measure(items):
    inp = ''
    for c, s in items:
        n = NOTES.get(c, [60]); h, d = (.1, 1.6) if c in DRUM else (2, 3) if c in ('Pad', 'Strings', 'Texture & Drone') else (.7, 1.8)
        inp += f"{len(n)} {h} {d} {' '.join(map(str, n))} " + ' '.join(str(s.get(i, DEF[i])) for i in IDS) + '\n'
    L = inp.strip().split('\n'); k = len(L) // 2 + 1; ps = [subprocess.Popen('/tmp/measure', stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) for _ in (0, 1)]
    import threading; out = [None, None]
    def run(i): out[i] = ps[i].communicate('\n'.join(L[i * k:(i + 1) * k]) + '\n')[0]
    th = [threading.Thread(target=run, args=(i,)) for i in (0, 1)]; [t.start() for t in th]; [t.join() for t in th]
    return np.array([[float(x) for x in l.split()] for l in (out[0] + out[1]).strip().split('\n')])
def main():
    bank = []; used = set(); rep = []
    for ci, c in enumerate(CATS):
        cand = [draw(C[c][i % len(C[c])]) for i in range(PER * OVER)]; m = measure([(c, s) for s in cand]); ok = [i for i in range(len(cand)) if m[i][1] > .012 and m[i][2] < 3 and np.isfinite(m[i]).all()]
        tgt = {'Hat': .07, 'Cymbal': .07, 'Percussion': .12, 'Kick': .24, 'Bass': .15, 'Growl & Acid': .14, 'Clap': .13}.get(c, .17 if c in DRUM else .125)
        need = tgt / m[:, 1 if c in DRUM else 0]; ok = [i for i in ok if .49 * need[i] < 1 and m[i][2] * need[i] < .95]; F = m[:, 3:47].copy(); lv = 20 * np.log10(m[:, 1:2] + 1e-9); F = np.maximum(F - lv, -45)       # lautstärkeunabhängig
        pick = [min(ok, key=lambda i: np.abs(F[i] - np.median(F[ok], 0)).sum())]; dist = np.sqrt(((F[ok] - F[pick[0]]) ** 2).mean(1))
        while len(pick) < PER: j = int(np.argmax(dist)); pick.append(ok[j]); rep.append(float(dist[j])); dist = np.minimum(dist, np.sqrt(((F[ok] - F[ok[j]]) ** 2).mean(1)))
        cen = m[:, 47]; order = sorted(pick, key=lambda i: cen[i]); rank = {i: k / (PER - 1) for k, i in enumerate(order)}; e = {i: F[i][-3] for i in pick}; eo = sorted(pick, key=lambda i: e[i]); er = {i: k / (PER - 1) for k, i in enumerate(eo)}; nouns = NOUN[c].split(); rng.shuffle(nouns)
        out = []
        for k, i in enumerate(pick):
            s = cand[i]; lev = .7 * math.sqrt(tgt / m[i][1 if c in DRUM else 0]); pk = m[i][2] * (lev / .7) ** 2; lev *= min(1, math.sqrt(.85 / pk)); s['lev'] = round(min(1, max(.1, lev)), 3)
            opts = [BRIGHT[max(0, min(14, round(rank[i] * 14) + d))] for d in (0, 1, -1, 2, -2)]
            if er[i] < .25: opts = [FAST[int(er[i] * 23) % 6]] + opts
            elif er[i] > .8: opts = [SLOW[int(er[i] * 97) % 6]] + opts
            nm = next((f'{a} {n}' for q in range(12) for n in [nouns[(k + q) % 12]] for a in opts if f'{a} {n}' not in used), None); assert nm; used.add(nm); out.append([nm, ci, s])
        out.sort(key=lambda x: x[0]); bank += out; print('%-16s %3d gültig von %d, kleinster Abstand %.1f dB' % (c, len(ok), len(cand), min(rep[-(PER - 1):])), flush=True)
    chk = measure([(CATS[s[1]], s[2]) for s in bank]); v = 20 * np.log10(np.where([CATS[s[1]] in DRUM for s in bank], chk[:, 1], chk[:, 0]) + 1e-9)
    for ci, c in enumerate(CATS): q = v[ci * PER:(ci + 1) * PER]; print('  %-16s Pegel %.1f bis %.1f dB' % (c, q.min(), q.max()))
    json.dump(dict(cats=CATS, snd=bank), open('/tmp/snd.json', 'w'), ensure_ascii=False)
main()
