// DOPPELRUNGLER - Oberflaeche. Laeuft im Browser (AudioWorklet) und im Plugin (JUCE-WebView).
const $ = q => document.querySelector(q), NS = 'http://www.w3.org/2000/svg';
const el = (tag, at = {}, parent, text) => { const e = document.createElementNS(NS, tag); for (const k in at) e.setAttribute(k, at[k]); if (text != null) e.textContent = text; if (parent) parent.appendChild(e); return e; };
const host = window.__JUCE__ && window.__JUCE__.backend, bytes = Uint8Array.from(atob(WASM), c => c.charCodeAt(0));
const TAB = new Kern(new WebAssembly.Module(bytes), 24000).table(), P = makePatch(TAB), { ix } = P;
let V = P.blank().v, C = P.blank().c, name = '', user = [], tint = {}, undo = [], send = () => {}, node = null, ctx = null, pick = null;
let sayTimer = 0; const say = (t, ms = 3500) => { $('#say').textContent = t; clearTimeout(sayTimer); sayTimer = setTimeout(() => { $('#say').textContent = ''; }, ms); };
const emit = m => host ? host.emitEvent('ui', m) : send(m);

/* ---------- Aufbau der Frontplatte ---------- */
// Einheit 480 x 640, Mitte 200 x 640 (Hochformat: 480 x 300)
const knobs = [['f1', 'FREQ', 62, 112, 28], ['r1', 'RUNGLER', 140, 112, 19], ['x1', 'CROSS', 206, 112, 19], ['f2', 'FREQ', 302, 112, 28], ['r2', 'RUNGLER', 380, 112, 19], ['x2', 'CROSS', 446, 112, 19],
  ['c1', 'CV 1', 206, 190, 15], ['c2', 'CV 2', 446, 190, 15],
  ['cut', 'CUTOFF', 62, 285, 28], ['res', 'RESONANCE', 142, 285, 19], ['rcut', 'RUNGLER', 212, 285, 19], ['sweep', 'SWEEP', 280, 285, 19], ['ccut', 'CV', 346, 285, 19], ['level', 'LEVEL', 428, 285, 24]];
const switches = [['g1', 78, 200], ['g2', 318, 200], ['mode', 78, 390], ['loop', 186, 390]];
const inLabel = { CV1: 'CV 1', CV2: 'CV 2', CLK: 'CLOCK', DATA: 'DATA', FIN: 'FILTER', CVF: 'CUTOFF', VCA: 'VCA' }, outLabel = { TRI1: 'TRI 1', PUL1: 'PULSE 1', TRI2: 'TRI 2', PUL2: 'PULSE 2', XOR: 'XOR', RUN: 'RUNG', INV: '\u2212RUNG', BIT8: 'BIT 8', PWM: 'PWM', LP: 'LP', BP: 'BP', HP: 'HP' };
// Mitte: [id, Name, Radius, quer x, y, hoch x, y]
const midKnobs = [['ab', 'A TO B', 19, 55, 112, 48, 62], ['ba', 'B TO A', 19, 145, 112, 114, 62], ['spread', 'SPREAD', 19, 52, 200, 180, 62], ['volume', 'VOLUME', 28, 140, 200, 252, 62], ['tempo', 'TEMPO', 15, 38, 296, 322, 62], ['att1', 'ATT 1', 15, 100, 296, 382, 62], ['att2', 'ATT 2', 15, 162, 296, 440, 62]];
const midJacks = [['i', 'ATT1', 'IN 1', 32, 474, 268, 168], ['o', 'ATT1', 'OUT 1', 78, 474, 322, 168], ['i', 'ATT2', 'IN 2', 124, 474, 376, 168], ['o', 'ATT2', 'OUT 2', 170, 474, 430, 168], ['o', 'NOTE', 'NOTE', 40, 542, 268, 238], ['o', 'GATE', 'GATE', 100, 542, 322, 238], ['o', 'CLOCK', 'CLOCK', 160, 542, 376, 238]];

const svg = $('#panel'), jacks = [], draw = {}, leds = {}; let scope = null, cableLayer = null, tall = null, metalURL = '';
function metal() { // gebuerstetes Aluminium, einmal gerechnet
  const c = document.createElement('canvas'); c.width = c.height = 256; const g = c.getContext('2d'); g.fillStyle = '#c3c5c2'; g.fillRect(0, 0, 256, 256);
  for (let i = 0; i < 1500; i++) { const y = Math.floor(Math.random() * 256), w = 40 + Math.random() * 216, x = Math.random() * 256; g.fillStyle = Math.random() < .5 ? `rgba(255,255,255,${Math.random() * .13})` : `rgba(40,44,42,${Math.random() * .07})`; g.fillRect(x, y, w, 1); g.fillRect(x - 256, y, w, 1); }
  return c.toDataURL('image/png');
}
function build() {
  svg.textContent = ''; jacks.length = 0; for (const k in draw) delete draw[k]; for (const k in leds) delete leds[k]; tint = {}; pick = null;
  const W = tall ? 512 : 1220, H = tall ? 1600 : 660; svg.setAttribute('viewBox', `0 0 ${W} ${H}`);
  const d = el('defs', {}, svg);
  d.innerHTML = `<pattern id="alu" width="256" height="256" patternUnits="userSpaceOnUse"><image href="${metalURL = metalURL || metal()}" width="256" height="256"/></pattern>
<linearGradient id="sheen" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".34"/><stop offset=".45" stop-color="#fff" stop-opacity="0"/><stop offset="1" stop-color="#1c211f" stop-opacity=".2"/></linearGradient>
<linearGradient id="wood" x1="0" x2="1"><stop offset="0" stop-color="#4a2413"/><stop offset=".3" stop-color="#7c4324"/><stop offset=".55" stop-color="#673419"/><stop offset=".8" stop-color="#85492a"/><stop offset="1" stop-color="#432010"/></linearGradient>
<radialGradient id="kb" cx=".38" cy=".3" r=".8"><stop offset="0" stop-color="#55585a"/><stop offset=".45" stop-color="#242628"/><stop offset="1" stop-color="#0a0b0c"/></radialGradient>
<linearGradient id="kt" x1="0" y1="0" x2=".8" y2="1"><stop offset="0" stop-color="#3a3d3f"/><stop offset="1" stop-color="#131415"/></linearGradient>
<linearGradient id="nut" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fbfbf8"/><stop offset=".5" stop-color="#a3a6a4"/><stop offset="1" stop-color="#5e6260"/></linearGradient>`;
  // Holzwangen und Platte
  const rim = tall ? 11 : 24; el('rect', { x: 0, y: 0, width: W, height: H, rx: 5, fill: 'url(#wood)' }, svg);
  for (let i = 0; i < 9; i++) for (const x0 of [0, W - rim]) el('path', { d: `M${x0 + rim * (i + .5) / 9} 0q${(i % 3) * 2 - 2} ${H / 3} 0 ${H / 2}t0 ${H / 2}`, stroke: '#2c1409', 'stroke-opacity': .28, fill: 'none' }, svg);
  el('rect', { x: rim, y: 4, width: W - rim * 2, height: H - 8, rx: 2, fill: 'url(#alu)' }, svg); el('rect', { x: rim, y: 4, width: W - rim * 2, height: H - 8, rx: 2, fill: 'url(#sheen)', stroke: '#50554f' }, svg);
  const ox = tall ? 16 : 30;
  unit('A', 0, ox, 10); if (tall) { middle(ox, 656); unit('B', 1, ox, 956); } else { middle(ox + 480, 10); unit('B', 1, ox + 680, 10); }
  for (const x of [rim + 12, W - rim - 12]) for (const y of [16, H - 16]) { el('circle', { cx: x, cy: y, r: 6, fill: 'url(#nut)', stroke: '#444' }, svg); el('path', { d: `M${x - 4} ${y - 2}L${x + 4} ${y + 2}`, stroke: '#333', 'stroke-width': 1.8 }, svg); }
  cableLayer = el('g', { id: 'cables', class: $('#dim').getAttribute('aria-pressed') === 'true' ? 'thin' : '' }, svg); el('g', { id: 'tip' }, svg);
  TAB.forEach((_, i) => show(i)); cables();
}
const line = (g, d) => el('path', { d, stroke: '#1b1c1c', 'stroke-width': 1.4, fill: 'none' }, g);
const text = (g, x, y, t, size = 13, cls = '') => el('text', { x, y, 'font-size': size, class: cls }, g, t);
function unit(U, n, x, y) {
  const g = el('g', { transform: `translate(${x} ${y})` }, svg);
  text(g, 240, 40, U, 40, 'cap'); text(g, 100, 42, 'OSCILLATOR 1', 17, 'cap'); text(g, 380, 42, 'OSCILLATOR 2', 17, 'cap');
  line(g, 'M22 54H212M268 54H458M240 60V236M22 242H458M22 428H458M22 345H458');
  for (const [id, label, kx, ky, r] of knobs) knob(g, U + '_' + id, label, kx, ky, r);
  for (const [id, kx, ky] of switches) toggle(g, U + '_' + id, kx, ky);
  text(g, 352, 370, 'SHIFT REGISTER', 12); const bits = []; for (let i = 0; i < 8; i++) bits.push(led(g, 264 + i * 25, 388, 6)); leds[U] = { bits, o1: led(g, 142, 200, 5), o2: led(g, 382, 200, 5) };
  line(g, 'M383 400V405H445V400'); text(g, 414, 419, 'RUNGLER', 11);
  UIN.forEach((j, i) => jack(g, 'i', U + '.' + j, inLabel[j], 44 + i * 65.3, 474, x, y));
  el('rect', { x: 14, y: 500, width: 452, height: 134, rx: 7, fill: '#1b1c1c' }, g);
  UOUT.forEach((j, i) => jack(g, 'o', U + '.' + j, outLabel[j], 50 + (i % 6) * 76, 542 + Math.floor(i / 6) * 66, x, y, true));
}
function middle(x, y) {
  const g = el('g', { transform: `translate(${x} ${y})` }, svg), t = tall;
  if (t) line(g, 'M8 4H472M8 296H472'); else { line(g, 'M4 14V626M196 14V626'); text(g, 100, 36, 'DOPPEL', 27, 'cap'); text(g, 100, 60, 'RUNGLER', 27, 'cap'); }
  for (const [id, label, r, a, b, c, d] of midKnobs) knob(g, id, label, t ? c : a, t ? d : b, r);
  const s = t ? [18, 132, 218, 138] : [14, 352, 172, 72]; el('rect', { x: s[0], y: s[1], width: s[2], height: s[3], rx: 5, fill: '#0d1512', stroke: '#1b1c1c', 'stroke-width': 3 }, g); scope = { s, p: el('path', { stroke: '#8ff0b2', 'stroke-width': 1.8, fill: 'none', 'stroke-linejoin': 'round' }, g) };
  if (t) { el('path', { d: 'M300 188H344V141H300ZM408 188H452V141H408ZM246 258H398V211H246Z', fill: '#1b1c1c', stroke: '#1b1c1c', 'stroke-width': 10, 'stroke-linejoin': 'round' }, g); }
  else { el('path', { d: 'M58 494H98V445H58ZM150 494H190V445H150ZM16 562H184V513H16Z', fill: '#1b1c1c', stroke: '#1b1c1c', 'stroke-width': 8, 'stroke-linejoin': 'round' }, g); text(g, 100, 602, 'after an idea by', 13); text(g, 100, 619, 'Rob Hordijk', 13); }
  for (const [k, id, label, a, b, c, d] of midJacks) jack(g, k, id, label, t ? c : a, t ? d : b, x, y, k === 'o');
}
function led(g, x, y, r) { el('circle', { cx: x, cy: y, r: r + 1.6, fill: '#26221f' }, g); el('circle', { cx: x, cy: y, r, fill: '#5a1712' }, g); return el('circle', { cx: x, cy: y, r, fill: '#ff4b2e', opacity: 0 }, g); }

/* ---------- Regler ---------- */
const fmt = i => { const p = TAB[i], v = V[i]; if (p.pick) return p.opt[v]; if (p.id === 'tempo') return Math.round(v) + ' BPM'; if (/_f[12]$/.test(p.id)) { const f = (V[i + 4] ? 16 : .08) * 2 ** (v * 9.6); return f < 10 ? f.toFixed(2) + ' Hz' : f < 1000 ? f.toFixed(f < 100 ? 1 : 0) + ' Hz' : (f / 1000).toFixed(2) + ' kHz'; } return Math.round(v * 100) + ' %'; };
const turn = i => { const p = TAB[i]; return -135 + 270 * (V[i] - p.lo) / (p.hi - p.lo); };
function put(i, v, tell = true) { V[i] = P.clean(i, v); show(i); if (tell) emit({ t: 'set', i, v: V[i] }); }
function show(i) { const d = draw[TAB[i].id]; if (d) d(); if (TAB[i].id === 'power') power(); }
function access(g, i) { g.setAttribute('tabindex', 0); g.setAttribute('role', 'slider'); g.setAttribute('aria-label', TAB[i].name); g.setAttribute('aria-valuemin', TAB[i].lo); g.setAttribute('aria-valuemax', TAB[i].hi); g.dataset.id = TAB[i].id; }
function knob(p, id, label, x, y, r) {
  const i = ix[id], a = TAB[i], g = el('g', { class: 'k', transform: `translate(${x} ${y})` }, p); access(g, i); let ticks = '';
  for (let k = 0; k <= 10; k++) { const w = (-135 + 27 * k) * Math.PI / 180, l = k % 5 ? 3 : 6; ticks += `M${Math.sin(w) * (r + 5)} ${-Math.cos(w) * (r + 5)}L${Math.sin(w) * (r + 5 + l)} ${-Math.cos(w) * (r + 5 + l)}`; }
  el('path', { d: ticks, stroke: '#1b1c1c', 'stroke-width': 1.5 }, g); el('ellipse', { cx: 2, cy: 5, rx: r + 2, ry: r + 1, fill: '#000', opacity: .3 }, g);
  el('circle', { r: r + 1, fill: 'url(#kb)' }, g); const top = el('g', {}, g); let grip = ''; for (let k = 0; k < 24; k++) { const w = k * Math.PI / 12; grip += `M${Math.sin(w) * r * .84} ${Math.cos(w) * r * .84}L${Math.sin(w) * r} ${Math.cos(w) * r}`; }
  el('path', { d: grip, stroke: '#000', 'stroke-opacity': .55, 'stroke-width': 1.6 }, top); el('circle', { r: r * .76, fill: 'url(#kt)' }, g); const mark = el('path', { d: `M0 ${-r * .3}V${-r + 1}`, stroke: '#f6f4ec', 'stroke-width': r > 20 ? 3.4 : 2.8, 'stroke-linecap': 'round' }, g);
  el('circle', { class: 'f', r: Math.max(r + 5, 25) }, g); text(p, x, y + r + 20, label, 12.5);
  draw[id] = () => { const t = `rotate(${turn(i)})`; top.setAttribute('transform', t); mark.setAttribute('transform', t); g.setAttribute('aria-valuenow', V[i]); g.setAttribute('aria-valuetext', fmt(i)); };
  let y0 = 0, x0 = 0, v0 = 0; const span = a.hi - a.lo;
  g.addEventListener('pointerdown', e => { if (e.button) return; e.preventDefault(); g.focus({ preventScroll: true }); g.setPointerCapture(e.pointerId); mark_undo(); y0 = e.clientY; x0 = e.clientX; v0 = V[i]; emit({ t: 'grab', i, v: 1 }); tip(g, i); });
  g.addEventListener('pointermove', e => { if (!g.hasPointerCapture(e.pointerId)) return; const k = e.shiftKey ? 1400 : 210; put(i, v0 + ((y0 - e.clientY) + (e.clientX - x0) * .35) / k * span); if (e.shiftKey !== g.fine) { g.fine = e.shiftKey; y0 = e.clientY; x0 = e.clientX; v0 = V[i]; } tip(g, i); });
  const end = () => { emit({ t: 'grab', i, v: 0 }); tip(); store(); }; g.addEventListener('pointerup', end); g.addEventListener('pointercancel', end);
  g.addEventListener('dblclick', () => { put(i, a.def); store(); });
  g.addEventListener('wheel', e => { if (tall) return; e.preventDefault(); put(i, V[i] - Math.sign(e.deltaY) * span * (e.shiftKey ? .004 : .02)); tip(g, i, 700); store(); }, { passive: false });
  g.addEventListener('keydown', e => { const s = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 }[e.key]; if (!s) return; e.preventDefault(); put(i, V[i] + s * span * (e.shiftKey ? .002 : .01)); tip(g, i, 900); store(); });
}
let tipTimer = 0; function tip(g, i, ms) { const t = $('#tip'); clearTimeout(tipTimer); t.textContent = ''; if (!g) return; const m = g.getCTM(), s = svg.getCTM().inverse().multiply(m), s1 = fmt(i), w = s1.length * 8.4 + 18; const q = el('g', { transform: `translate(${s.e} ${s.f - 58})`, 'pointer-events': 'none' }, t); el('rect', { x: -w / 2, y: -15, width: w, height: 26, rx: 4, fill: '#14201e' }, q); text(q, 0, 3.5, s1, 16, 'inv'); if (ms) tipTimer = setTimeout(() => tip(), ms); }
function toggle(p, id, x, y) {
  const i = ix[id], a = TAB[i], n = a.opt.length, w = n === 3 ? 58 : 42, g = el('g', { class: 's', transform: `translate(${x} ${y})` }, p); access(g, i);
  a.opt.forEach((t, k) => text(p, x - w / 2 + 10 + k * (w - 20) / (n - 1) + (n === 2 ? (k ? 9 : -9) : 0), y - 18, t.toUpperCase(), 12));
  el('rect', { x: -w / 2, y: -10, width: w, height: 20, rx: 10, fill: '#101111', stroke: 'url(#nut)', 'stroke-width': 3 }, g); const b = el('circle', { r: 8, fill: 'url(#nut)', stroke: '#333' }, g); el('rect', { class: 'f', x: -w / 2 - 8, y: -24, width: w + 16, height: 46, rx: 8 }, g);
  draw[id] = () => { b.setAttribute('cx', -w / 2 + 10 + V[i] * (w - 20) / (n - 1)); g.setAttribute('aria-valuenow', V[i]); g.setAttribute('aria-valuetext', a.opt[V[i]]); };
  const go = s => { mark_undo(); put(i, (V[i] + s + n) % n); store(); }; g.addEventListener('click', () => go(1)); g.addEventListener('keydown', e => { if (e.key === ' ' || e.key === 'Enter' || e.key === 'ArrowRight') { e.preventDefault(); go(1); } else if (e.key === 'ArrowLeft') { e.preventDefault(); go(-1); } });
}

/* ---------- Buchsen und Kabel ---------- */
const COLORS = ['#e23b2e', '#f2b632', '#2f7fd6', '#f3f1ea', '#3aa86a', '#ef7fa8', '#222426', '#e8792b'], has = (o, i) => (C[i] >>> o) & 1;
function jack(p, kind, id, label, x, y, ox, oy, dark) {
  const n = (kind === 'o' ? OUTS : INS).indexOf(id), g = el('g', { class: 'j', transform: `translate(${x} ${y})`, tabindex: 0, role: 'button', 'aria-label': (kind === 'o' ? 'Output ' : 'Input ') + id.replace('.', ' ') }, p);
  g.dataset.jack = kind + ':' + id; el('circle', { r: 15, fill: 'url(#nut)', stroke: dark ? '#000' : '#4c504e' }, g); el('circle', { r: 10.5, fill: '#8d918f', stroke: '#444' }, g); el('circle', { r: 7.4, fill: '#050606' }, g); el('circle', { class: 'f', r: 19 }, g); text(p, x, y - 21, label, 12.5, dark ? 'inv' : '');
  const j = { kind, n, id, g, x: x + ox, y: y + oy }; jacks.push(j);
  g.addEventListener('pointerdown', e => grabJack(e, j)); g.addEventListener('dblclick', () => { mark_undo(); if (kind === 'i') C[n] = 0; else C = C.map(m => (m & ~(1 << n)) >>> 0); pickJack(null); patched(); });
  g.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); tapJack(j); } else if (e.key === 'Delete' || e.key === 'Backspace') { mark_undo(); if (kind === 'i') C[n] = 0; else C = C.map(m => (m & ~(1 << n)) >>> 0); patched(); } });
}
const at = (kind, n) => jacks.find(j => j.kind === kind && j.n === n), pt = e => { const r = new DOMPoint(e.clientX, e.clientY).matrixTransform(svg.getScreenCTM().inverse()); return r; };
const near = (p, kind) => { let b = null, d = 34; for (const j of jacks) if (j.kind === kind) { const q = Math.hypot(j.x - p.x, j.y - p.y); if (q < d) { d = q; b = j; } } return b; };
const plugColor = (o, i) => { const k = o + ':' + i; if (!(k in tint)) tint[k] = COLORS[(o * 3 + i) % COLORS.length]; return tint[k]; };
function cord(a, b, color, into) {
  const dist = Math.hypot(a.x - b.x, a.y - b.y), sag = Math.min(150, 26 + dist * .22), d = `M${a.x} ${a.y}C${a.x + (b.x - a.x) * .15} ${a.y + sag} ${b.x - (b.x - a.x) * .15} ${b.y + sag} ${b.x} ${b.y}`;
  el('path', { d, transform: 'translate(3 7)', stroke: '#000', 'stroke-opacity': .25, 'stroke-width': 7, fill: 'none', 'stroke-linecap': 'round' }, into);
  el('path', { d, stroke: '#0c0d0d', 'stroke-width': 8, fill: 'none', 'stroke-linecap': 'round' }, into); el('path', { d, stroke: color, 'stroke-width': 6, fill: 'none', 'stroke-linecap': 'round' }, into); el('path', { d, transform: 'translate(-1 -1.4)', stroke: '#fff', 'stroke-opacity': .35, 'stroke-width': 1.4, fill: 'none' }, into);
  for (const q of [a, b]) { el('circle', { cx: q.x, cy: q.y, r: 9.5, fill: color, stroke: '#0c0d0d', 'stroke-width': 1.5 }, into); el('circle', { cx: q.x, cy: q.y, r: 4, fill: '#fff', 'fill-opacity': .55 }, into); }
}
function cables(loose) { cableLayer.textContent = ''; C.forEach((m, i) => { for (let o = 0; o < OUTS.length; o++) if (has(o, i)) cord(at('o', o), at('i', i), plugColor(o, i), cableLayer); }); if (loose) cord(loose.a, loose.b, loose.color, cableLayer); }
function patched() { cables(); emit({ t: 'patch', c: C }); store(); }
const title = j => j.id.replace('.', ' ');
function connect(a, b) { const o = a.kind === 'o' ? a : b, i = a.kind === 'o' ? b : a; if (o.kind === i.kind) return; C[i.n] = (C[i.n] | (1 << o.n)) >>> 0; say(title(o) + ' into ' + title(i)); }
function pickJack(j) { pick = j; for (const q of jacks) { q.g.classList.toggle('pick', q === j); q.g.classList.toggle('hint', !!j && q.kind !== j.kind); } }
function tapJack(j) {
  if (!pick || pick.kind === j.kind) { const same = pick === j; pickJack(same ? null : j); if (!same) say('Now tap ' + (j.kind === 'o' ? 'an input' : 'an output')); return; }
  mark_undo(); const o = pick.kind === 'o' ? pick : j, i = pick.kind === 'o' ? j : pick; if (has(o.n, i.n)) { C[i.n] = (C[i.n] & ~(1 << o.n)) >>> 0; say('Unplugged'); } else connect(o, i); pickJack(null); patched();
}
function grabJack(e, j) {
  if (e.button) return; e.preventDefault(); j.g.focus({ preventScroll: true }); j.g.setPointerCapture(e.pointerId); const s = pt(e); let from = null, color = '', before = null;
  const move = ev => {
    const p = pt(ev); if (!from) {
      if (Math.hypot(p.x - s.x, p.y - s.y) < 9) return; before = snap(); from = j; color = COLORS[Math.floor(Math.random() * COLORS.length)];
      if (j.kind === 'i' && C[j.n]) { const o = 31 - Math.clz32(C[j.n]); color = plugColor(o, j.n); C[j.n] = (C[j.n] & ~(1 << o)) >>> 0; from = at('o', o); emit({ t: 'patch', c: C }); } // Kabel aus dem Eingang ziehen
      pickJack(null); for (const q of jacks) q.g.classList.toggle('hint', q.kind !== from.kind);
    }
    const n = near(p, from.kind === 'o' ? 'i' : 'o'); cables({ a: from, b: n || p, color });
  };
  const stop = ev => {
    j.g.removeEventListener('pointermove', move); j.g.removeEventListener('pointerup', stop); j.g.removeEventListener('pointercancel', stop); if (!from) { if (ev.type === 'pointerup') tapJack(j); return; }
    const n = near(pt(ev), from.kind === 'o' ? 'i' : 'o'); push(before); if (n && ev.type === 'pointerup') { connect(from, n); tint[from.kind === 'o' ? from.n + ':' + n.n : n.n + ':' + from.n] = color; } pickJack(null); patched();
  };
  j.g.addEventListener('pointermove', move); j.g.addEventListener('pointerup', stop); j.g.addEventListener('pointercancel', stop);
}

/* ---------- Zustand, Presets, Rueckgaengig ---------- */
const snap = () => ({ v: V.slice(), c: C.slice(), name }), push = s => { undo.push(s); if (undo.length > 60) undo.shift(); }, mark_undo = () => push(snap());
const keep = ['volume', 'power']; // bleiben beim Presetwechsel stehen
function apply(s, label) { const v = s.v.slice(); for (const k of keep) v[ix[k]] = V[ix[k]]; V = v; C = s.c.slice(); name = label; tint = {}; pickJack(null); TAB.forEach((_, i) => show(i)); cables(); emit({ t: 'all', v: V, c: C }); names(); store(); }
const all = () => P.list.concat(user.map(u => ({ ...u, group: 'My patches' })));
function names() { const s = $('#name'), list = all(); s.textContent = ''; let grp = null, last = ''; if (!list.some(p => p.name === name)) { const o = document.createElement('option'); o.textContent = name || 'Untitled'; o.value = ''; s.appendChild(o); } list.forEach((p, i) => { if (p.group !== last) { grp = document.createElement('optgroup'); grp.label = last = p.group; s.appendChild(grp); } const o = document.createElement('option'); o.value = i; o.textContent = p.name; grp.appendChild(o); }); const k = list.findIndex(p => p.name === name); s.value = k < 0 ? '' : k; }
function step(d) { const l = all(), k = l.findIndex(p => p.name === name), n = k < 0 ? (d > 0 ? 0 : l.length - 1) : (k + d + l.length) % l.length; mark_undo(); apply(l[n], l[n].name); }
const valid = s => s && Array.isArray(s.v) && s.v.length === TAB.length && Array.isArray(s.c) && s.c.length === INS.length ? { v: s.v.map((x, i) => P.clean(i, +x)), c: s.c.map(m => (Number(m) & ((1 << OUTS.length) - 1)) >>> 0), name: String(s.name || '').slice(0, 40) } : null;
let storeTimer = 0; function store() { if (host) emit({ t: 'info', s: name }); clearTimeout(storeTimer); storeTimer = setTimeout(() => { try { localStorage.setItem('doppelrungler', JSON.stringify(snap())); } catch (_) {} }, 300); }
function readUser(text) { try { user = JSON.parse(text).map(valid).filter(s => s && s.name); } catch (_) { user = []; } }
function saveUser(n) { user = user.filter(u => u.name !== n).concat({ ...snap(), name: n }); name = n; const s = JSON.stringify(user); if (host) emit({ t: 'user', s }); else try { localStorage.setItem('doppelrungler-user', s); } catch (_) { say('This browser does not keep patches.'); } names(); store(); say(n + ' saved'); }

/* ---------- Ton im Browser ---------- */
const PROC = `registerProcessor('doppelrungler',class extends AudioWorkletProcessor{constructor(o){super();this.k=new Kern(new WebAssembly.Module(o.processorOptions.b),sampleRate);this.n=0;this.rec=false;this.port.onmessage=e=>{if(e.data.t==='rec')this.rec=e.data.v;else this.k.message(e.data)}}process(i,o){const L=o[0][0],R=o[0][1]||L;this.k.run(L,R);if(this.rec)this.port.postMessage({a:L.slice(),b:R.slice()});if((this.n+=L.length)>1400){this.n=0;this.port.postMessage(this.k.meters())}return true}});`;
let alive = false, recording = null; const got = m => { alive = true; if (m.a) { if (recording) recording.push(m); } else meters(m); }, feed = () => send({ t: 'all', v: V, c: C });
async function plain() { // Ersatz, wenn der Browser kein AudioWorklet zulaesst
  if (node) try { node.disconnect(); } catch (_) {}
  const k = new Kern(await WebAssembly.compile(bytes), ctx.sampleRate), n = node = ctx.createScriptProcessor(2048, 0, 2);
  n.onaudioprocess = e => { const L = e.outputBuffer.getChannelData(0), R = e.outputBuffer.getChannelData(1); k.run(L, R); if (recording) got({ a: L.slice(), b: R.slice() }); got(k.meters()); };
  send = m => k.message(m); n.connect(ctx.destination); feed();
}
async function start() {
  try { if (navigator.audioSession) navigator.audioSession.type = 'playback'; } catch (_) {}
  ctx = new (window.AudioContext || window.webkitAudioContext)({ latencyHint: 'interactive' }); const resumed = ctx.resume();
  try {
    if (!ctx.audioWorklet) throw 0; const src = 'const Kern=' + Kern.toString() + ';' + PROC, add = u => Promise.race([ctx.audioWorklet.addModule(u), new Promise((_, no) => setTimeout(() => no(Error('timeout')), 3000))]);
    try { await add(URL.createObjectURL(new Blob([src], { type: 'text/javascript' }))); } catch (_) { await add('data:text/javascript;base64,' + btoa(src)); }
    const nd = node = new AudioWorkletNode(ctx, 'doppelrungler', { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { b: bytes } }); let swapped = false; const swap = () => { if (!swapped) { swapped = true; plain().catch(fail); } };
    nd.onprocessorerror = swap; nd.port.onmessage = e => { if (!swapped) got(e.data); }; send = m => nd.port.postMessage(m); nd.connect(ctx.destination); feed(); setTimeout(() => { if (!alive && ctx.state === 'running') swap(); }, 2500);
  } catch (_) { await plain(); }
  await resumed;
}
const fail = () => { say('No sound: this browser blocks audio here.', 8000); };
let on = false, busy = false;
function power() { const b = $('#power'); if (host) { const v = V[ix.power]; b.textContent = v === 2 ? 'With DAW' : v ? 'On' : 'Off'; b.classList.toggle('on', v > 0); b.setAttribute('aria-pressed', v > 0); } else { b.textContent = on ? 'Stop' : 'Start'; b.classList.toggle('on', on); b.setAttribute('aria-pressed', on); } }
$('#power').onclick = async () => { if (host) { put(ix.power, (V[ix.power] + 1) % 3); store(); return; } if (busy) return; busy = true; on = !on; power(); say(''); try { if (!ctx) await start(); else await (on ? ctx.resume() : ctx.suspend()); } catch (_) { fail(); on = false; power(); } busy = false; if (!on) meters(null); };

/* ---------- Aufnahme ---------- */
const downloads = !host && window.claude && window.claude.use ? window.claude.use('downloads').catch(() => null) : null;
function wav(parts, rate) { let n = 0; for (const p of parts) n += p.a.length; const d = new DataView(new ArrayBuffer(44 + n * 6)), s = (o, t) => { for (let i = 0; i < t.length; i++) d.setUint8(o + i, t.charCodeAt(i)); }; s(0, 'RIFF'); d.setUint32(4, 36 + n * 6, true); s(8, 'WAVEfmt '); d.setUint32(16, 16, true); d.setUint16(20, 1, true); d.setUint16(22, 2, true); d.setUint32(24, rate, true); d.setUint32(28, rate * 6, true); d.setUint16(32, 6, true); d.setUint16(34, 24, true); s(36, 'data'); d.setUint32(40, n * 6, true); let o = 44; const w = x => { x = Math.round(Math.max(-1, Math.min(1, x)) * 8388607); d.setUint8(o++, x & 255); d.setUint8(o++, x >> 8 & 255); d.setUint8(o++, x >> 16 & 255); }; for (const p of parts) for (let i = 0; i < p.a.length; i++) { w(p.a[i]); w(p.b[i]); } return new Blob([d], { type: 'audio/wav' }); }
$('#rec').onclick = async () => {
  const b = $('#rec'); if (!recording) { if (!on) $('#power').click(); recording = []; send({ t: 'rec', v: true }); const w = setInterval(() => { if (node && recording) { send({ t: 'rec', v: true }); clearInterval(w); } }, 200); b.classList.add('on'); b.textContent = 'Stop rec'; return; }
  const parts = recording; recording = null; send({ t: 'rec', v: false }); b.classList.remove('on'); b.textContent = 'Record'; if (!parts.length) { say('Nothing recorded.'); return; }
  const blob = wav(parts, ctx.sampleRate), file = 'Doppelrungler ' + (name || 'patch').replace(/[^\w -]/g, '') + '.wav';
  try { const d = downloads && await Promise.race([downloads, new Promise(r => setTimeout(() => r(null), 4000))]); if (d) await d.save({ filename: file, data: blob }); else { const l = document.createElement('a'); l.href = URL.createObjectURL(blob); l.download = file; l.click(); setTimeout(() => URL.revokeObjectURL(l.href), 60000); } say(file); } catch (_) { say('The recording was not saved.'); }
};

/* ---------- Anzeige ---------- */
const glow = {}; let peak = 0;
function meters(m) {
  if (!m) { scope.p.setAttribute('d', ''); return; } peak = m[0];
  ['A', 'B'].forEach((U, k) => { const l = leds[U]; l.bits.forEach((b, i) => b.setAttribute('opacity', (m[1 + k] >> i) & 1)); [['o1', 3], ['o2', 4]].forEach(([q, o]) => { const key = U + q; glow[key] = (glow[key] || 0) * .4 + (m[o + k * 2] * .5 + .5) * .6; l[q].setAttribute('opacity', glow[key].toFixed(2)); }); });
  const [x, y, w, h] = scope.s; let d = ''; for (let i = 0; i < 128; i++) d += (i ? 'L' : 'M') + (x + 4 + (w - 8) * i / 127).toFixed(1) + ' ' + (y + h / 2 - Math.max(-1, Math.min(1, m[8 + i] * 1.4)) * (h / 2 - 5)).toFixed(1); scope.p.setAttribute('d', d);
}

/* ---------- Kopfzeile, Tasten, MIDI ---------- */
$('#name').onchange = e => { const p = all()[+e.target.value]; if (p && e.target.value !== '') { mark_undo(); apply(p, p.name); } }; $('#prev').onclick = () => step(-1); $('#next').onclick = () => step(1);
let count = 0; $('#random').onclick = () => { mark_undo(); apply(P.random(), 'Random ' + ++count); }; $('#unplug').onclick = () => { mark_undo(); C = C.map(() => 0); pickJack(null); patched(); };
$('#undo').onclick = () => { const s = undo.pop(); if (s) apply(s, s.name); else say('Nothing to undo'); };
$('#dim').onclick = () => { const b = $('#dim'), v = b.getAttribute('aria-pressed') !== 'true'; b.setAttribute('aria-pressed', v); cableLayer.classList.toggle('thin', v); };
$('#help').onclick = () => $('#info').showModal(); $('[data-close]').onclick = () => $('#info').close(); $('#save').onclick = () => { $('#newname').value = P.list.some(p => p.name === name) ? name + ' 2' : name; $('#saver').showModal(); $('#newname').select(); };
$('#saver').onclose = () => { const n = $('#newname').value.trim(); if ($('#saver').returnValue === 'ok' && n) { if (P.list.some(p => p.name === n)) say('That name belongs to a built-in preset.'); else saveUser(n); } $('#saver').returnValue = ''; };
const KEYS = 'awsedftgyhujk', held = new Set(), note = (n, v) => emit({ t: 'note', n, v });
addEventListener('keydown', e => { if (e.target.closest('input,dialog')) return; const k = e.key.toLowerCase(); if ((e.ctrlKey || e.metaKey) && k === 'z') { e.preventDefault(); $('#undo').click(); return; } if (e.ctrlKey || e.metaKey || e.altKey) return; if (k === 'escape') pickJack(null); if (e.target.closest('select')) return; const n = KEYS.indexOf(k); if (k.length === 1 && n >= 0 && !e.repeat) { held.add(k); note(60 + n, .8); } });
addEventListener('keyup', e => { const k = e.key.toLowerCase(); if (held.delete(k)) note(60 + KEYS.indexOf(k), 0); }); addEventListener('blur', () => { for (const k of held) note(60 + KEYS.indexOf(k), 0); held.clear(); });
if (!host && navigator.requestMIDIAccess) { const midi = () => navigator.requestMIDIAccess().then(a => { const hook = () => { for (const i of a.inputs.values()) i.onmidimessage = e => { const [s, n, v] = e.data; if ((s & 240) === 144) note(n, v / 127); else if ((s & 240) === 128) note(n, 0); }; }; hook(); a.onstatechange = hook; }).catch(() => {}); $('#power').addEventListener('click', midi, { once: true }); }
function fit() { const h = innerHeight - $('header').offsetHeight, t = innerWidth < 760 || innerWidth / h < 1.05; document.body.classList.toggle('tall', t); if (t !== tall) { tall = t; build(); } }
addEventListener('resize', fit);

/* ---------- Start ---------- */
const first = P.list.find(p => p.name === 'Clocked pair');
if (host) {
  $('#rec').hidden = true; $('#clockhelp').textContent = 'Sixteenth notes. Follows the DAW while it plays, otherwise the Tempo knob.'; fit(); names();
  host.addEventListener('nat', o => {
    if (o.user != null) { readUser(o.user); names(); }
    if (o.all) { V = o.all.map((v, i) => P.clean(i, v)); C = o.c.map(m => m >>> 0); name = o.name || 'Untitled'; undo = []; tint = {}; TAB.forEach((_, i) => show(i)); cables(); names(); }
    if (o.p) for (const [i, v] of o.p) put(i, v, false); if (o.m) meters(o.m); if (o.say) say(o.say);
  });
  emit({ t: 'ready' });
} else {
  try { readUser(localStorage.getItem('doppelrungler-user') || '[]'); } catch (_) {} let s = null; try { s = valid(JSON.parse(localStorage.getItem('doppelrungler'))); } catch (_) {} if (!s) s = first;
  V = s.v.slice(); C = s.c.slice(); name = s.name; V[ix.power] = 1; fit(); names(); power(); say('Press Start for sound', 9000);
}
window.drTest = { get V() { return V; }, get C() { return C; }, get name() { return name; }, get peak() { return peak; }, get on() { return on; }, ix, INS, OUTS, wav, at };
