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
  vocoder:{on:true,mix:1,smooth:.3,shift:0,note:45,chord:'min7'}, drive:{on:true,amount:.5}, crush:{on:true,amount:.5},
  filter:{on:true,type:'lp',cutoff:3000,res:.8}, delay:{on:true,mix:.3,fb:.5,div:.75}, pingpong:{on:true,mix:.3,fb:.5,div:.5},
  tape:{on:true,mix:.3,fb:.6,div:1}, chorus:{on:true,mix:.5,rate:1,depth:.5}, reverb:{on:true,mix:.3,size:.7,damp:.4}
};
const t = Date.now(), [L, R] = DSP.renderLoop(dry, all, o);
console.log('alle Effekte, 2 Takte:', Date.now() - t, 'ms');
assert.equal(L.length, dry.length); assert.ok(L.every(Number.isFinite) && R.every(Number.isFinite));
const peak = L.reduce((a, v) => Math.max(a, Math.abs(v)), 0); assert.ok(peak > 0.3 && peak <= 0.9, 'peak ' + peak);
const w = DSP.wav(L, R, sr); assert.equal(w.length, 44 + L.length * 6);
fs.writeFileSync('/tmp/hv_test.wav', w);
console.log('DSP-Tests bestanden');
