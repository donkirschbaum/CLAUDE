// Reglertabelle, Buchsen, Presets und Zufallspatches. Laeuft auf der Seite und in Node.
const UOUT = ['TRI1','PUL1','TRI2','PUL2','XOR','RUN','INV','BIT8','PWM','LP','BP','HP'], UIN = ['CV1','CV2','CLK','DATA','FIN','CVF','VCA'];
const OUTS = [...UOUT.map(n => 'A.' + n), ...UOUT.map(n => 'B.' + n), 'ATT1', 'ATT2', 'NOTE', 'GATE', 'CLOCK'];
const INS = [...UIN.map(n => 'A.' + n), ...UIN.map(n => 'B.' + n), 'ATT1', 'ATT2'];
function makePatch(TAB) {
  const ix = Object.fromEntries(TAB.map((p, i) => [p.id, i]));
  const clean = (i, v) => { const p = TAB[i]; v = Number.isFinite(v) ? Math.min(p.hi, Math.max(p.lo, v)) : p.def; return p.pick ? Math.round(v) : v; };
  const blank = () => ({ v: TAB.map(p => p.def), c: INS.map(() => 0) });
  function parse([name, knobs, cables]) {
    const s = blank(); s.name = name;
    for (const part of knobs.split(' ').filter(Boolean)) {
      const [k, v] = part.split('='), ids = k in ix ? [k] : ['A_' + k, 'B_' + k];
      for (const id of ids) { if (!(id in ix)) throw Error('Unbekannter Regler ' + id); s.v[ix[id]] = clean(ix[id], +v); }
    }
    for (const part of cables.split(' ').filter(Boolean)) {
      const [a, b] = part.split('>'), o = OUTS.indexOf(a), i = INS.indexOf(b); if (o < 0 || i < 0) throw Error('Unbekanntes Kabel ' + part);
      s.c[i] = (s.c[i] | (1 << o)) >>> 0;
    }
    return s;
  }
  function random(rnd = Math.random) {
    const s = blank(), r = (a, b) => a + (b - a) * rnd(), odds = p => rnd() < p, put = (id, v) => { s.v[ix[id]] = clean(ix[id], v); }, plug = (a, b) => { const i = INS.indexOf(b); s.c[i] = (s.c[i] | (1 << OUTS.indexOf(a))) >>> 0; };
    const clocked = odds(.35);
    for (const u of ['A', 'B']) {
      const w = u === 'A' ? 'B' : 'A', fast = !clocked && odds(.3);
      put(u + '_f1', r(.12, .75)); put(u + '_g2', fast ? 1 : 0); put(u + '_f2', fast ? r(.2, .8) : r(.4, .85));
      put(u + '_r1', r(0, 1) ** 1.3); put(u + '_r2', r(0, .8) ** 1.5); put(u + '_x1', r(0, 1) ** 2); put(u + '_x2', r(0, .8) ** 2);
      put(u + '_c1', r(-1, 1)); put(u + '_c2', r(-1, 1)); put(u + '_ccut', r(-.8, .8));
      put(u + '_cut', r(.38, .8)); put(u + '_res', r(.2, .95)); put(u + '_rcut', r(0, .9)); put(u + '_sweep', r(0, .6)); put(u + '_level', r(.6, .8));
      put(u + '_mode', odds(.6) ? 0 : odds(.7) ? 1 : 2); put(u + '_loop', odds(.25) ? 1 : 0);
      if (clocked) plug('CLOCK', u + '.CLK'); else if (odds(.15)) plug(w + '.' + ['PUL2', 'XOR'][odds(.5) ? 1 : 0], u + '.CLK');
      if (odds(.3)) plug(w + '.' + ['XOR', 'BIT8', 'PUL1'][Math.floor(r(0, 3))], u + '.DATA');
      const mod = ['RUN', 'INV', 'TRI1', 'TRI2', 'BP'];
      for (const d of ['CV1', 'CV2', 'CVF']) if (odds(.3)) plug((odds(.7) ? w : u) + '.' + mod[Math.floor(r(0, 5))], u + '.' + d);
      if (odds(.15)) { plug(w + '.BP', u + '.FIN'); plug(u + '.PWM', u + '.FIN'); }
    }
    if (odds(.3)) plug(clocked ? 'CLOCK' : 'A.XOR', 'B.VCA'); else if (odds(.25)) plug('B.BIT8', 'A.VCA');
    put('ab', odds(.5) ? r(0, .8) : 0); put('ba', odds(.5) ? r(0, .8) : 0); put('spread', r(.4, 1)); put('tempo', Math.round(r(85, 160)));
    return s;
  }
  return { ix, clean, blank, parse, random, list: PRESETS.flatMap(([group, a]) => a.map(p => ({ group, ...parse(p) }))) };
}
