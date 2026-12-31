// Prueft alle Presets und viele Zufallspatches mit dem echten Klangkern: hoerbar, begrenzt, fehlerfrei
const fs = require('fs'), path = require('path'), vm = require('vm'), W = path.join(__dirname, '../Web/');
const src = ['core.js', 'presets.js', 'patch.js'].map(f => fs.readFileSync(W + f, 'utf8')).join('\n');
const { Kern, makePatch } = vm.runInThisContext(`(()=>{${src};return{Kern,makePatch}})()`);
const mod = new WebAssembly.Module(fs.readFileSync(process.argv[2])), P = makePatch(new Kern(mod, 44100).table()); let bad = 0;
function level(s, midi) {
  const k = new Kern(mod, 44100); k.load(s.v, s.c); k.x.init(44100); if (midi) k.x.note(60, 1);
  const L = new Float32Array(512), R = new Float32Array(512); let sum = 0, peak = 0, n = 0;
  for (let i = 0; i < 345 * 3; i++) { k.run(L, R); if (i > 40) for (let j = 0; j < 512; j++) { const a = Math.max(Math.abs(L[j]), Math.abs(R[j])); sum += a * a; n++; if (!(a <= 1)) peak = 99; peak = Math.max(peak, a); } }
  return { rms: Math.sqrt(sum / n), peak };
}
for (const s of P.list) { const r = level(s, s.group.includes('MIDI')), good = r.rms > .03 && r.peak <= 1; if (!good) bad++; console.log(good ? 'ok    ' : 'FEHLER', s.name.padEnd(26), 'rms', r.rms.toFixed(3), 'peak', r.peak.toFixed(2)); }
let q = 0; for (let i = 0; i < 150; i++) { const r = level(P.random()); if (!(r.peak <= 1)) bad++; if (r.rms < .02) q++; }
console.log('Zufallspatches zu leise:', q, 'von 150'); if (q > 4) bad++; process.exit(bad ? 1 : 0);
