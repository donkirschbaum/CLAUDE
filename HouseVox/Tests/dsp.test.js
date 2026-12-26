const assert = require('assert'), fs = require('fs'), path = require('path');
const src = f => fs.readFileSync(path.join(__dirname, '../Web/src', f), 'utf8');
const DSP = require('../Web/src/dsp.js');
const { buildPhrases, TRACKS } = new Function(src('data.js') + src('tracks.js') + 'return {buildPhrases,TRACKS};')();
const sr = 48000;
const tone = (f, sec) => Float32Array.from({ length: sr * sec }, (_, i) => 0.5 * Math.sin(2 * Math.PI * f * i / sr));
const freq = x => { let n = 0; for (let i = 2000; i < x.length - 2000; i++) if (x[i - 1] <= 0 && x[i] > 0) n++; return n / ((x.length - 4000) / sr); };

assert.equal(buildPhrases().length, 200); assert.equal(new Set(buildPhrases().map(p => p.text)).size, 200);
assert.equal(TRACKS.length, 100); assert.ok(TRACKS.every(t => t.length === 3));

const x = tone(220, 1);
let y = DSP.pitchSpeed(x, 12, 1, sr); assert.ok(Math.abs(y.length - x.length) < 100); assert.ok(Math.abs(freq(y) - 440) < 8, 'pitch ' + freq(y));
y = DSP.pitchSpeed(x, 0, 2, sr); assert.ok(Math.abs(y.length - x.length / 2) < 100); assert.ok(Math.abs(freq(y) - 220) < 5, 'speed ' + freq(y));

// vier "Woerter" mit Pausen -> Grenzen muessen in den Pausen liegen
const words = new Float32Array(sr * 2); for (let w = 0; w < 4; w++) words.set(tone(200, 0.38), w * sr / 2);
const m = DSP.wordMarkers(words, sr, 'jack that body now'); assert.equal(m.length, 4);
for (let i = 1; i < 4; i++) assert.ok(m[i] > (i - 1) * sr / 2 + sr * 0.36 && m[i] < i * sr / 2 + sr * 0.03, 'marker ' + i + ' ' + m[i] / sr);
assert.equal(DSP.onsets(words, sr).length, 4);

for (const bars of [1, 2, 4, 8]) {
  const o = { sr, bpm: 124, bars, choke: true };
  const dry = DSP.renderDry(words, [{ id: 1, a: 0, b: words.length }], [{ slice: 1, step: 0 }], o);
  assert.equal(dry.length, DSP.loopSamples(124, bars, sr));
}
const o = { sr, bpm: 124, bars: 2, choke: true };
const dry = DSP.renderDry(words, [{ id: 1, a: 0, b: sr / 2 }], [{ slice: 1, step: 4, rev: true, semi: 3 }, { slice: 1, step: 31 }], o);
const all = {
  vocoder:{on:true,mix:1,smooth:.3,shift:0,note:45,chord:'min7'}, drive:{on:true,amount:.5}, crush:{on:true,bits:6,down:4,mix:1},
  filter:{on:true,type:'lp',cutoff:3000,res:.8}, delay:{on:true,mix:.3,fb:.5,div:.75}, pingpong:{on:true,mix:.3,fb:.5,div:.5},
  tape:{on:true,mix:.3,fb:.6,div:1}, chorus:{on:true,mix:.5,rate:1,depth:.5}, reverb:{on:true,mix:.3,size:.7,damp:.4}
};
const t = Date.now(), [L, R] = DSP.renderLoop(dry, all, o);
console.log('alle Effekte, 2 Takte:', Date.now() - t, 'ms');
assert.equal(L.length, dry.length); assert.ok(L.every(Number.isFinite) && R.every(Number.isFinite));
const peak = L.reduce((a, v) => Math.max(a, Math.abs(v)), 0); assert.ok(peak > 0.3 && peak <= 0.9, 'peak ' + peak);
const w = DSP.wav(L, R, sr); assert.equal(w.length, 44 + L.length * 6);
fs.writeFileSync('/tmp/hv_test.wav', w);
// jeder neue Regler muss den Klang veraendern
const off = { vocoder:{on:false,mix:0}, drive:{on:false}, crush:{on:false}, filter:{on:false}, delay:{on:false}, pingpong:{on:false}, tape:{on:false}, chorus:{on:false}, reverb:{on:false} };
// mit Rauschanteil, damit auch die Zischlaut-Baender etwas zu tun haben
let seed = 3; const src2 = dry.map(v => v + (v ? ((seed = seed * 16807 % 2147483647) / 2147483647 - .5) * .3 : 0));
const run = (name, extra) => DSP.renderLoop(src2, Object.assign({}, off, { [name]: Object.assign({}, all[name], extra) }), o);
const changes = {
  vocoder:{bands:10,q:12,noise:.9,detune:1,attack:.04,wave:'square',smooth:.9,shift:7},
  drive:{type:'fold',amount:.9,tone:1000,bias:.8,mix:.3}, crush:{bits:3,down:20,mix:.3},
  filter:{type:'notch',slope:12,cutoff:500,res:0,drive:.8,lfoDepth:.8,mix:.4},
  delay:{locut:800,hicut:1500,spread:.8,duck:1,fb:.1,div:.25}, pingpong:{locut:800,hicut:1500,width:0,duck:1},
  tape:{wow:1,sat:1,locut:800,hicut:8000,duck:1}, chorus:{time:28,fb:.8,width:0,rate:4,depth:1},
  reverb:{predelay:120,locut:1500,hicut:1000,width:0,size:.1,damp:1}
};
for (const [name, params] of Object.entries(changes)) {
  const base = run(name, {});
  for (const [k, v] of Object.entries(params)) {
    const extra = { [k]: v }; if (name === 'filter' && k === 'lfoDepth') extra.lfoRate = 1;
    const out = run(name, extra);
    let diff = 0; for (let c = 0; c < 2; c++) for (let i = 0; i < out[c].length; i++) diff = Math.max(diff, Math.abs(out[c][i] - base[c][i]));
    assert.ok(diff > 0.005, name + '.' + k + ' ohne Wirkung: ' + diff);
    assert.ok(out[0].every(Number.isFinite) && out[1].every(Number.isFinite), name + '.' + k);
  }
}
// Dehnen/Stauchen: Laenge folgt c.len, Tonhoehe bleibt
for (const steps of [2, 8]) {
  const t1 = tone(220, .5), d = DSP.renderDry(t1, [{ id:1, a:0, b:t1.length }], [{ slice:1, step:0, len:steps }], o);
  const end = d.reduce((a, v, i) => Math.abs(v) > .01 ? i : a, 0), want = steps * DSP.stepSamples(124, sr);
  assert.ok(Math.abs(end - want) < sr * .03, 'len ' + end / want);
  assert.ok(Math.abs(freq(d.slice(0, Math.round(want))) - 220) < 8, 'pitch');
}
// Granulator: jeder Regler wirkt, Ergebnis bleibt sauber
const grain = { on:true, mix:1, mode:'live', size:80, density:20, position:0, spray:.2, scan:.5, pitch:0, pitchRand:5, scale:'free', reverse:0, spread:.6, shape:'hann', sync:0, seed:1 };
const gr = extra => DSP.renderLoop(src2, Object.assign({}, off, { grain:Object.assign({}, grain, extra) }), o);
for (const [k, v, base] of [['mix',.3],['mode','freeze'],['size',300],['density',50],['position',.4],['spray',1],['scan',1.7,{mode:'scan'}],['pitch',12],['pitchRand',12],['scale','oct'],['reverse',1],['spread',0],['shape','perc'],['sync',1],['seed',99]]) {
  const a = gr(base), b = gr(Object.assign({}, base, { [k]:v }));
  assert.ok(b[0].every(Number.isFinite) && b[1].every(Number.isFinite), 'grain ' + k);
  assert.ok(a[0].some((x, i) => Math.abs(x - b[0][i]) > .005), 'grain ' + k + ' ohne Wirkung');
}
console.log('DSP-Tests bestanden');
