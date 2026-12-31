// Erzeugt Web/bank.json: 16 Kategorien zu je 80 Presets, jedes gerendert und eingepegelt
import fs from 'node:fs'; import { root, Recipes, core, spec } from './lib.mjs';
const PER = 80, B64 = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_';
const nPreset = spec.params.findIndex(p => p.g === 'global'), used = new Set(), bank = []; let rejected = 0; const why = {};
const sources = spec.sources.map((_, i) => core.source(i));
Recipes.CATS.forEach((cat, c) => {
  const r = Recipes.rng(c * 7717 + 3), A = cat.a.split(' '), N = [...new Set(cat.n.replace('Music Box|Icebox', 'Music-Box').split(' ').map(s => s.replace('-', ' ')))];
  const combos = A.flatMap(a => N.map(n => a + ' ' + n)); for (let i = combos.length - 1; i > 0; i--) { const j = Math.floor(r.u() * (i + 1)); [combos[i], combos[j]] = [combos[j], combos[i]]; }
  const names = combos.filter(n => !used.has(n)).slice(0, PER).sort(); names.forEach(n => used.add(n)); let seed = c * 100003 + 11;
  // Quellen gleichmaessig verteilen: hoechstens so oft wie noetig dieselbe
  const count = {}; const list = [];
  for (let k = 0, tries = 0; k < PER; ) {
    if (++tries > PER * 12) throw Error("Rezept findet nicht genug Klaenge: " + cat.name);
    const p = Recipes.make(c, seed++); core.sample(sources[p.smp], 44100);
    const m = Recipes.autolevel(core, p, cat.name === 'Basses'), reason = !(m.rms > .0012) ? 'leise' : m.gain >= 5.8 ? 'Pegel' : m.peak / m.rms > 22 ? 'Spitzen' : (count[p.smp] || 0) >= 24 ? 'Quelle' : '';
    if (reason) { rejected++; why[reason] = (why[reason] || 0) + 1; continue; }
    count[p.smp] = (count[p.smp] || 0) + 1; list.push(p); k++;
  }
  list.forEach((p, k) => { const q = p.v.slice(0, nPreset).map(x => Math.round(x * 4095)); bank.push([names[k], p.smp, q.map(x => B64[x >> 6] + B64[x & 63]).join('')]); });
  console.log(cat.name.padEnd(12), names.length, 'Quellen:', Object.keys(count).length, names.slice(0, 3).join(', '));
});
fs.writeFileSync(root + '/Web/bank.json', JSON.stringify({ per: PER, cats: Recipes.CATS.map(c => c.name), presets: bank }));
console.log(bank.length, 'Presets,', new Set(bank.map(b => b[0])).size, 'Namen,', new Set(bank.map(b => b[2])).size, 'verschieden, verworfen', rejected, why);
