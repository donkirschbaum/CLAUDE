import { load } from './gw_node.mjs';
const { x, P, idx, render } = await load(); const ok = (c, m) => { console.log ((c ? 'ok   ' : 'FAIL ') + m); if (!c) process.exitCode = 1; };
const fresh = () => { x.gw_init (48000); x.gw_reset(); }; const set = (o, k = 0) => { for (const i in o) x.gw_set (k, idx[i], o[i]); }; const rms = a => Math.sqrt (a.reduce ((s, v) => s + v * v, 0) / a.length);
const goertzel = (a, f) => { let r = 0, i = 0; for (let n = 0; n < a.length; n++) { const w = .5 - .5 * Math.cos (2 * Math.PI * n / a.length); r += a[n] * w * Math.cos (2 * Math.PI * f * n / 48000); i += a[n] * w * Math.sin (2 * Math.PI * f * n / 48000); } return 4 * Math.hypot (r, i) / a.length; };
const dry = { r_mix: 0, f_cut: 20000, f_drv: 0, f_res: 0, velo: 0, f_key: 0 };
console.log (P.length, 'Parameter je Ebene');
fresh(); set ({ ...dry, o1_ta: 19, o1_pa: 0 }); x.gw_on (0, 69, 1); let [L] = render (48000); let t = L.slice (24000);
ok (goertzel (t, 440) > .05, 'A4 klingt bei 440 Hz: ' + goertzel (t, 440).toFixed (3)); ok (goertzel (t, 466.2) < goertzel (t, 440) / 100, 'kein Nachbarton');
x.gw_off (0, 69); [L] = render (96000 * 2); ok (rms (L.slice (-4800)) < 1e-4, 'Note endet nach Note-Off');
// Alle Gelände und Wege: Ton da, endlich
let bad = []; for (let g = 0; g < 28; g++) for (let w = 0; w < 18; w++) { x.gw_reset(); set ({ o1_ta: g, o1_pa: w }); x.gw_on (0, 57, 1); const [l] = render (6000); const r = rms (l.slice (3000)); if (!(r > .003 && r < .6)) bad.push ([g, w, r]); }
ok (!bad.length, '28 × 18 Kombinationen hörbar ' + JSON.stringify (bad.slice (0, 5)));
// Aliasing: harter Sägezahn auf C8
fresh(); set ({ ...dry, o1_ta: 22, o1_pa: 3, o1_sync: 2.5 }); x.gw_on (0, 108, 1); [L] = render (48000); t = L.slice (24000); const f0 = 4186.01; const h = goertzel (t, f0); let al = 0; for (let f = 300; f < 23000; f += 97) { const d = Math.abs (f / f0 - Math.round (f / f0)) * f0; if (d > 60) al = Math.max (al, goertzel (t, f)); } ok (20 * Math.log10 (al / h) < -50, 'Alias bei C8: ' + (20 * Math.log10 (al / h)).toFixed (1) + ' dB');
// Klangsteuerung wirkt
const diff = (a, b, o = {}) => { const run = q => { fresh(); set ({ ...dry, ...o, ...q }); x.gw_on (0, 50, .8); x.gw_on (0, 57, .8); return render (48000)[0]; }; const A = run (a), B = run (b); return rms (A.map ((v, i) => v - B[i])) / (rms (A) + 1e-9); };
const base = { o2_lvl: .5, uni: 3, f_cut: 2000, mac1: 1, mac2: 1, o1_pm: .3, o1_tm: .3, o2_tm: .3, o2_pm: .3, mo_mix: .5, d_mix: .5, r_mix: .5, nlvl: .2, l1_rate: 3, f_env: .3, sub1: .1 };
const dead = []; P.forEach ((p, i) => { if (/^(s\d+_|m\d_|l[123]_|e3|a_|c_|q_|on$|klo|khi|chan|e._r|bend|velo|vmode|glide|mac)/.test (p.id)) return; const v = p.curve === 2 ? (p.def === p.mx ? p.mn : p.id === 'd_sync' ? 5 : p.def + 1) : p.def > (p.mn + p.mx) / 2 ? p.mn + (p.mx - p.mn) * .1 : p.mn + (p.mx - p.mn) * .8; if (p.id === 'd_time' ? diff ({ d_sync: 0 }, { d_sync: 0, d_time: .8 }, base) < .001 : diff ({}, { [p.id]: v }, base) < .001) dead.push (p.id); }); ok (!dead.length, 'alle Klangregler wirken ' + dead);
const md = []; for (let d = 1; d < 28; d++) if (diff ({}, { m1_src: 12, m1_dst: d, m1_amt: .4 }, base) < .001) md.push (d); ok (!md.length, 'alle 27 Modulationsziele wirken ' + md);
// Arpeggio und Sequenzer
const onsets = o => { fresh(); x.gw_glob (1, 120); set ({ ...dry, e1_d: .05, e1_s: 0, e1_r: .02, c_gate: .3, ...o }); x.gw_on (0, 60, 1); x.gw_on (0, 64, 1); x.gw_on (0, 67, 1); const [l] = render (96000); let c = 0, e = 0; for (let i = 0; i < l.length; i += 480) { const r = rms (l.slice (i, i + 480)); if (r > .02 && r > e * 2.5) c++; e = r; } return c; };
const n1 = onsets ({ a_mode: 1, c_rate: 7 }); ok (n1 === 8, 'Arpeggio 1/8 bei 120 BPM: 8 Töne in 2 s, gezählt ' + n1);
const n2 = onsets ({ q_on: 1, q_len: 4, c_rate: 7, s2_p: -25 }); ok (n2 === 6, 'Sequenz mit Pause: 6 Töne, gezählt ' + n2);
// Volllast
fresh(); for (let k = 0; k < 4; k++) set ({ on: 1, uni: 7, o2_lvl: .8, o1_tm: .5, o2_tm: .5, o1_spin: .5, o2_spin: .7, r_mix: .4, d_mix: .3, mo_mix: .5, r_shim: .4 }, k); for (let i = 0; i < 8; i++) x.gw_on (0, 40 + i * 5, 1); let t0 = performance.now(); let [a, b] = render (48000 * 4); const cpu = (performance.now() - t0) / 40; ok (cpu < 95, 'Volllast 32 Noten × 7 Unisono × 4 Effektketten: ' + cpu.toFixed (0) + ' % eines Kerns (WASM)');
ok (a.every (Number.isFinite) && Math.max (...[0, 1, 2, 3].map (i => a.slice (i * 48000, i * 48000 + 48000).reduce ((m, v) => Math.max (m, Math.abs (v)), 0))) <= .991, 'Ausgang endlich und unter 0 dBFS');
// Schimmer-Hall darf sich nicht aufschaukeln
fresh(); set ({ r_mix: 1, r_shim: 1, r_dec: 30, r_size: 1, r_damp: 0, d_mix: 1, d_fb: .95 }); x.gw_on (0, 60, 1); render (48000); x.gw_off (0, 60); const r1 = rms (render (96000)[0]); render (48000 * 40); const r2 = rms (render (96000)[0]); ok (r2 < r1, `Schimmer klingt ab: ${r1.toFixed (3)} → ${r2.toFixed (3)} nach 40 s`);
