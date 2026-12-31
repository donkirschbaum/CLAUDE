const $ = id => document.getElementById(id);
const el = (tag, cls, text) => { const e = document.createElement(tag); if (cls) e.className = cls; if (text != null) e.textContent = text; return e; };
const clamp = (v, a, b) => Math.min(b, Math.max(a, v));
const bytes = b64 => Uint8Array.from(atob(b64), c => c.charCodeAt(0));
const JUCE = window.__JUCE__ && window.__JUCE__.backend;
const DIE = '<svg viewBox="0 0 16 16" aria-hidden="true"><rect x="1" y="1" width="14" height="14" rx="3" fill="none" stroke="currentColor" stroke-width="1.6"/><g fill="currentColor"><circle cx="5" cy="5" r="1.5"/><circle cx="11" cy="5" r="1.5"/><circle cx="8" cy="8" r="1.5"/><circle cx="5" cy="11" r="1.5"/><circle cx="11" cy="11" r="1.5"/></g></svg>';
const ID = {}, USER = 72;
let BANK, PAR, SRC, scratch, io;
const S = { v: [], smp: 0, name: '', cat: '', idx: 0, lock: false, user: null, host: false, hasHost: false };
let view = new Float32Array(30), data = null, dataFor = -1, lastStart = 0;

let toastTimer; const toast = t => { $('toast').textContent = t; $('toast').classList.add('show'); clearTimeout(toastTimer); toastTimer = setTimeout(() => $('toast').classList.remove('show'), 2600); };
const val = id => Recipes.toValue(ID[id], S.v[ID[id]]);

// ---------- Verbindung: im Plugin JUCE, im Browser AudioWorklet ----------
const toB64 = u8 => { let s = ''; for (let i = 0; i < u8.length; i += 32768) s += String.fromCharCode.apply(null, u8.subarray(i, i + 32768)); return btoa(s); };
const toI16 = f => { const o = new Int16Array(f.length); for (let i = 0; i < f.length; i++) o[i] = clamp(Math.round(f[i] * 32767), -32768, 32767); return o; };
const toF32 = i => { const o = new Float32Array(i.length); for (let k = 0; k < i.length; k++) o[k] = i[k] / 32767; return o; };

const nativeIO = () => {
  const send = m => JUCE.emitEvent('ui', m), wait = {};
  JUCE.addEventListener('nat', m => {
    if (m.s) { view = Float32Array.from(m.s); S.hasHost = !!m.h; }
    if (m.v) { m.v.forEach((x, i) => { if (Math.abs(x - S.v[i]) > 1e-5 && drag !== i) { S.v[i] = x; paint(i); } }); }
    if (m.st) restore(m.st);
    if (m.list) { userNames = m.list; drawList(); }
    if (m.got) { const f = wait[m.got]; delete wait[m.got]; if (f) f(m.data ? JSON.parse(m.data) : null); }
  });
  return { native: true, send,
    source: i => send({ t: 'src', i }),
    sample: u => { const b = new Uint8Array(toI16(u.data).buffer); send({ t: 'ub', rate: u.rate, name: u.name }); for (let i = 0; i < b.length; i += 48000) send({ t: 'uc', d: toB64(b.subarray(i, i + 48000)) }); send({ t: 'ue' }); },
    host: on => send({ t: 'host', on: on ? 1 : 0 }),
    put: (n, d) => send({ t: 'put', n, d: JSON.stringify(d) }), del: n => send({ t: 'del', n }), list: () => send({ t: 'list' }),
    get: n => new Promise(r => { wait[n] = r; send({ t: 'get', n }); }), start: () => send({ t: 'ready' }), resume() {} };
};

const webIO = mod => {
  const ctx = new (window.AudioContext || window.webkitAudioContext)({ latencyHint: 'interactive' }); let post = null, queue = [], db = null, mem = {};
  const send = m => { if (post) post(m); else queue.push(m); };
  const onView = v => { view = v; };
  (async () => {
    let node; const code = Core.toString() + `;registerProcessor('sg',class extends AudioWorkletProcessor{constructor(o){super();this.c=new Core(new WebAssembly.Module(o.processorOptions.wasm),sampleRate,640);this.n=0;this.port.onmessage=e=>this.c.msg(e.data)}process(i,o){this.c.run(o[0][0],o[0][1]);if((this.n+=128)>sampleRate/30){this.n=0;const v=this.c.view();this.port.postMessage(v,[v.buffer])}return true}})`;
    try {
      if (!ctx.audioWorklet) throw 0; const add = u => Promise.race([ctx.audioWorklet.addModule(u), new Promise((_, n) => setTimeout(n, 4000))]);
      try { await add(URL.createObjectURL(new Blob([code], { type: 'text/javascript' }))); } catch { await add('data:text/javascript;base64,' + btoa(code)); }
      node = new AudioWorkletNode(ctx, 'sg', { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { wasm: WASM } }); node.port.onmessage = e => onView(e.data); node.onprocessorerror = () => toast('Audio stopped. Please reload the page.');
      post = m => node.port.postMessage(m); window.audioMode = 'worklet';
    } catch {
      const c = new Core(mod, ctx.sampleRate, 400); node = ctx.createScriptProcessor(1024, 0, 2); node.onaudioprocess = e => { c.run(e.outputBuffer.getChannelData(0), e.outputBuffer.getChannelData(1)); onView(c.view()); }; post = m => c.msg(m); window.audioMode = 'script';
    }
    node.connect(ctx.destination); window.audioNode = node; window.audioCtx = ctx; queue.forEach(post); queue = [];
  })();
  // Eigene Presets: IndexedDB, sonst nur fuer diese Sitzung
  const open = new Promise(r => { try { const q = indexedDB.open('streugut', 1); q.onupgradeneeded = () => q.result.createObjectStore('p'); q.onsuccess = () => r(db = q.result); q.onerror = () => r(null); } catch { r(null); } });
  const store = async (mode, f) => { await open; if (!db) return null; return new Promise(r => { const q = f(db.transaction('p', mode).objectStore('p')); q.onsuccess = () => r(q.result); q.onerror = () => r(null); }); };
  const list = async () => { const k = await store('readonly', s => s.getAllKeys()); userNames = (k || Object.keys(mem)).filter(n => n[0] !== '_').sort(); drawList(); };
  // Host-Taste im Browser: folgt einer MIDI-Clock
  let ticks = 0, last = 0, bpm = 0, playing = false, on = false;
  const clock = () => send({ t: 'clock', on: on && S.hasHost ? 1 : 0, play: playing ? 1 : 0, ppq: ticks / 24, bpm: bpm || 120 });
  const midi = e => {
    const [a, b, c] = e.data, t = e.timeStamp || performance.now();
    if (a === 0xF8) { if (last && t - last < 130) { const x = 60000 / 24 / (t - last); bpm = bpm ? bpm + (x - bpm) * .06 : x; S.hasHost = bpm > 20 && bpm < 400; } last = t; if (playing) ticks++; if (ticks % 6 === 0) clock(); return; }
    if (a === 0xFA) { ticks = 0; playing = true; clock(); } else if (a === 0xFB) { playing = true; } else if (a === 0xFC) { playing = false; clock(); }
    const k = a & 0xF0; if (k === 0x90 && c) { io.resume(); send({ t: 'n', k: b, v: c / 127 }); } else if (k === 0x80 || k === 0x90) send({ t: 'n', k: b, v: 0 });
    else if (k === 0xE0) send({ t: 'bend', v: ((c << 7 | b) - 8192) / 8192 }); else if (k === 0xB0) { if (b === 1) send({ t: 'wheel', v: c / 127 }); else if (b === 64) send({ t: 'sus', v: c > 63 ? 1 : 0 }); else if (b === 120 || b === 123) send({ t: 'panic' }); }
  };
  let asked = false; const askMidi = () => { if (asked || !navigator.requestMIDIAccess) return; asked = true; navigator.requestMIDIAccess().then(m => { const hook = () => m.inputs.forEach(i => i.onmidimessage = midi); hook(); m.onstatechange = hook; }).catch(() => {}); };
  return { native: false, send,
    source: i => { const d = i === USER ? S.user && S.user.data : sourceData(i); if (d) send({ t: 'buf', data: d, rate: i === USER ? S.user.rate : 44100 }); },
    sample: () => io.source(USER),
    host: x => { on = x; clock(); if (x) { askMidi(); if (!S.hasHost) toast(navigator.requestMIDIAccess ? 'Waiting for MIDI clock from your DAW' : 'This browser has no MIDI. Use the plugin for DAW sync.'); } },
    put: async (n, d) => { mem[n] = d; await store('readwrite', s => s.put(d, n)); list(); }, del: async n => { delete mem[n]; await store('readwrite', s => s.delete(n)); list(); }, list,
    get: async n => await store('readonly', s => s.get(n)) || mem[n] || null, start() { list(); }, resume() { if (ctx.state !== 'running') ctx.resume(); askMidi(); } };
};

// ---------- Klangquelle ----------
const sourceData = i => i === USER ? S.user && S.user.data : scratch.source(i);
const setSource = (i, tell = true) => {
  if (i === USER && !S.user) i = 0; S.smp = i; if (dataFor !== i || i === USER) { data = sourceData(i); dataFor = i; peaks = null; }
  if (tell) io.source(i); const s = $('src'); if (S.user && !s.querySelector('option[value="72"]')) { const o = el('option', '', ''); o.value = USER; s.prepend(o); } if (S.user) s.querySelector('option[value="72"]').textContent = S.user.name; s.value = i;
};
// WAV liest STREUGUT selbst (16/24/32 Bit, Float), alles andere der Decoder des Systems
const readWav = buf => {
  const d = new DataView(buf), id = o => String.fromCharCode(d.getUint8(o), d.getUint8(o + 1), d.getUint8(o + 2), d.getUint8(o + 3)); if (buf.byteLength < 44 || id(0) !== 'RIFF' || id(8) !== 'WAVE') return null;
  let f = 0, ch = 0, rate = 0, bits = 0; for (let o = 12; o + 8 <= buf.byteLength;) {
    const n = d.getUint32(o + 4, true), b = o + 8; if (id(o) === 'fmt ') { f = d.getUint16(b, true); ch = d.getUint16(b + 2, true); rate = d.getUint32(b + 4, true); bits = d.getUint16(b + 14, true); if (f === 65534) f = d.getUint16(b + 24, true); }
    if (id(o) === 'data' && ch) {
      const w = bits / 8, get = f === 3 && bits === 32 ? q => d.getFloat32(q, true) : f !== 1 ? null : bits === 16 ? q => d.getInt16(q, true) / 32768 : bits === 24 ? q => (d.getInt8(q + 2) << 16 | d.getUint16(q, true)) / 8388608 : bits === 32 ? q => d.getInt32(q, true) / 2147483648 : null; if (!get) return null;
      const len = Math.floor(Math.min(n, buf.byteLength - b) / w / ch), c = Array.from({ length: ch }, () => new Float32Array(len)); for (let i = 0; i < len; i++) for (let k = 0; k < ch; k++) c[k][i] = get(b + (i * ch + k) * w);
      return { length: len, numberOfChannels: ch, sampleRate: rate, getChannelData: k => c[k] };
    } o = b + n + (n & 1);
  } return null;
};
const loadFile = async file => {
  if (!file) return; try {
    const buf = await file.arrayBuffer(), C = window.OfflineAudioContext || window.webkitOfflineAudioContext, a = readWav(buf) || await Promise.race([new C(1, 1, 44100).decodeAudioData(buf), new Promise((_, r) => setTimeout(r, 15000))]), n = Math.min(a.length, a.sampleRate * 60), m = new Float32Array(n);
    for (let c = 0; c < a.numberOfChannels; c++) { const d = a.getChannelData(c); for (let i = 0; i < n; i++) m[i] += d[i] / a.numberOfChannels; } let pk = 1e-5; for (const x of m) pk = Math.max(pk, Math.abs(x)); for (let i = 0; i < n; i++) m[i] *= .8 / pk;
    remember(); S.user = { name: file.name.replace(/\.[^.]+$/, '').slice(0, 40), rate: a.sampleRate, data: m }; dataFor = -1; if (io.native) { io.sample(S.user); setSource(USER, false); } else setSource(USER); toast(a.length > n ? 'Loaded the first 60 seconds' : 'Sample loaded'); touched();
  } catch { toast('This file could not be read. Try WAV, AIFF, MP3 or FLAC.'); }
};

// ---------- Verlauf ----------
const past = [], future = [];
const snap = () => ({ v: S.v.slice(), smp: S.smp, name: S.name, cat: S.cat, idx: S.idx, user: S.user });
const remember = () => { past.push(snap()); if (past.length > 100) past.shift(); future.length = 0; buttons(); };
const back = s => { S.name = s.name; S.cat = s.cat; S.idx = s.idx; S.v = s.v.slice(); const swap = s.smp === USER && s.user !== S.user; S.user = s.user || S.user; if (swap) { dataFor = -1; if (io.native) io.sample(S.user); } pushAll(); setSource(s.smp); title(); };
const undo = () => { if (past.length) { future.push(snap()); back(past.pop()); buttons(); } }, redo = () => { if (future.length) { past.push(snap()); back(future.pop()); buttons(); } };
const buttons = () => { $('undo').disabled = !past.length; $('redo').disabled = !future.length; $('undo').style.opacity = past.length ? 1 : .4; $('redo').style.opacity = future.length ? 1 : .4; };

// ---------- Presets ----------
const B64 = {}; 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_'.split('').forEach((c, i) => B64[c] = i);
let userNames = [], favs = new Set(), filter = 'All', nGlobal = 0;
const unpack = s => { const o = []; for (let i = 0; i < s.length; i += 2) o.push((B64[s[i]] * 64 + B64[s[i + 1]]) / 4095); return o; };
const catOf = i => BANK.cats[Math.floor(i / BANK.per)];
const pushAll = () => { io.send({ t: 'all', v: S.v }); PAR.forEach((_, i) => paint(i)); saveUi(); };
const saveUi = () => { if (io.native) io.send({ t: 'ui', s: JSON.stringify({ name: S.name, cat: S.cat, idx: S.idx, lock: S.lock }) }); };
const title = () => { $('name').querySelector('b').textContent = S.name; $('name').querySelector('i').textContent = S.cat; saveUi(); if ($('browser').classList.contains('open')) markList(); };
const touched = () => { if (S.name && !S.name.endsWith(' *') ) { S.name += ' *'; title(); } };
const apply = (p, name, cat, idx) => { for (let i = 0; i < nGlobal; i++) if (p.v[i] != null) S.v[i] = p.v[i]; S.name = name; S.cat = cat; if (idx != null) S.idx = idx; pushAll(); if (!S.lock) setSource(p.smp); title(); };
const loadFactory = i => { remember(); const b = BANK.presets[i]; apply({ v: unpack(b[2]), smp: b[1] }, b[0], catOf(i), i); };
const loadUser = async n => { const d = await io.get(n); if (!d) return toast('This preset could not be opened'); remember(); if (d.user) { S.user = { name: d.user.name, rate: d.user.rate, data: toF32(new Int16Array(bytes(d.user.data).buffer)) }; dataFor = -1; if (io.native && !S.lock) io.sample(S.user); } apply(d, n, 'User'); };
const matches = () => { const q = $('q').value.trim().toLowerCase(), out = []; if (filter === 'User') userNames.forEach(n => out.push(['u', n])); else { if (filter === 'All' || filter === 'Favorites') userNames.forEach(n => (filter === 'All' || favs.has(n)) && out.push(['u', n])); BANK.presets.forEach((b, i) => { if (filter === 'All' || filter === catOf(i) || filter === 'Favorites' && favs.has(b[0])) out.push([i, b[0]]); }); } return q ? out.filter(x => x[1].toLowerCase().includes(q)) : out; };
const open1 = x => x[0] === 'u' ? loadUser(x[1]) : loadFactory(x[0]);
const step = d => { const m = matches(); if (!m.length) return; const base = S.name.replace(/ \*$/, ''); let k = m.findIndex(x => x[1] === base); if (k < 0) k = m.findIndex(x => x[0] === S.idx) - (d > 0 ? 1 : 0); open1(m[((k + d) % m.length + m.length) % m.length]); };
const drawCats = () => { const c = $('cats'); c.textContent = ''; [['All', BANK.presets.length + userNames.length], ['Favorites', favs.size], ['User', userNames.length], ...BANK.cats.map(n => [n, BANK.per])].forEach(([n, k]) => { const b = el('button', filter === n ? 'on' : '', n); b.append(el('small', '', k)); b.onclick = () => { filter = n; $('list').scrollTop = 0; drawList(); }; c.append(b); }); };
const drawList = () => {
  if (!BANK || !$('browser').classList.contains('open')) return; drawCats(); const L = $('list'), f = document.createDocumentFragment(); L.textContent = '';
  const m = matches(); m.forEach(x => { const d = el('div', 'pr'), b = el('button', '', x[1]), s = el('button', 'star' + (favs.has(x[1]) ? ' y' : ''), '★'); d.dataset.n = x[1]; b.onclick = () => open1(x); s.title = 'Favorite'; s.setAttribute('aria-label', 'Favorite ' + x[1]); s.onclick = () => { favs.has(x[1]) ? favs.delete(x[1]) : favs.add(x[1]); s.classList.toggle('y'); io.put('_favorites', { list: [...favs] }); drawCats(); }; d.append(b, s); if (x[0] === 'u') { const r = el('button', 'star', '×'); r.title = 'Delete preset'; r.setAttribute('aria-label', 'Delete ' + x[1]); let sure = false; r.onclick = () => { if (sure) io.del(x[1]); else { sure = true; r.textContent = '?'; r.title = 'Click again to delete'; toast('Click again to delete this preset'); } }; d.append(r); } f.append(d); });
  if (!m.length) f.append(el('p', '', filter === 'User' ? 'No saved presets yet. Use Save to keep your own sounds here.' : filter === 'Favorites' ? 'No favorites yet. Click a star next to a preset.' : 'Nothing found. Try another name.')); L.append(f); markList();
};
const markList = () => { const n = S.name.replace(/ \*$/, ''); document.querySelectorAll('.pr').forEach(d => d.classList.toggle('cur', d.dataset.n === n)); };

// ---------- Zufall ----------
const seed = () => crypto.getRandomValues(new Uint32Array(1))[0];
const masterRandom = () => {
  remember(); const c = Math.floor(Math.random() * Recipes.CATS.length), cat = Recipes.CATS[c]; let p, m, n = 0;
  do { p = Recipes.make(c, seed()); if (S.lock) p.smp = S.smp; const u = p.smp === USER; scratch.sample(u ? S.user.data : scratch.source(p.smp), u ? S.user.rate : 44100); m = Recipes.autolevel(scratch, p, cat.name === 'Basses', 1.6); } while ((m.rms < .001 || m.gain > 5.8) && ++n < 6);
  const r = a => a[Math.floor(Math.random() * a.length)]; apply(p, r(cat.a.split(' ')) + ' ' + r(cat.n.split(/[ |]/)), 'Random ' + cat.name);
};
const sectionRandom = g => { remember(); const o = Recipes.section(g, seed()); for (const i in o) { S.v[i] = o[i]; paint(+i); io.send({ t: 'p', i: +i, v: o[i] }); } touched(); };

// ---------- Regler ----------
const show = i => { const p = PAR[i], v = Recipes.toValue(i, S.v[i]); if (p.c) return p.c.split('|')[Math.round(v)]; const a = Math.abs(v); if (p.u === '%') return Math.round(v * 100) + ' %'; if (p.u === 'ms') return a >= 1000 ? (v / 1000).toFixed(2) + ' s' : (a < 10 ? v.toFixed(1) : Math.round(v)) + ' ms'; if (p.u === 'Hz') return a >= 1000 ? (v / 1000).toFixed(1) + ' kHz' : (a < 10 ? v.toFixed(2) : Math.round(v)) + ' Hz'; if (p.u === 'st') return (v > 0 && p.min < 0 ? '+' : '') + (p.k === 4 ? v : v.toFixed(1)) + ' st'; if (p.u === 'ct') return Math.round(v) + ' ct'; if (p.u === 'x') return v.toFixed(2) + ' x'; if (p.k === 4) return '' + v; const q = Math.round(v * 100); return (q > 0 ? '+' : '') + (q || 0) + ' %'; };
const painters = []; const paint = i => { for (const f of painters[i] || []) f(); }; const bindPaint = (i, f) => { (painters[i] = painters[i] || []).push(f); };
let drag = -1;
const setParam = (i, n, mark = true) => { S.v[i] = clamp(n, 0, 1); paint(i); io.send({ t: 'p', i, v: S.v[i] }); if (mark && PAR[i].g !== 'global') touched(); };
const arc = (a, b) => { const p = t => { const w = (t * 270 - 225) * Math.PI / 180; return (21 + 17 * Math.cos(w)).toFixed(2) + ' ' + (21 + 17 * Math.sin(w)).toFixed(2); }; if (a > b) [a, b] = [b, a]; if (b - a < .002) b = a + .002; return `M${p(a)}A17 17 0 ${(b - a) * 270 > 180 ? 1 : 0} 1 ${p(b)}`; };
const knob = (label, pick) => {
  const d = el('div', 'k'); d.tabIndex = 0; d.setAttribute('role', 'slider'); d.innerHTML = `<svg viewBox="0 0 42 42"><path d="${arc(0, 1)}" fill="none" stroke="#aebcc3" stroke-width="4"/><path class="v" fill="none" stroke="#12191d" stroke-width="4"/><circle cx="21" cy="21" r="12" fill="#12191d"/><path class="p" stroke="#ffd21c" stroke-width="3" stroke-linecap="round"/></svg><span></span><em></em>`;
  const [arcV, ptr] = [d.querySelector('.v'), d.querySelector('.p')], sp = d.querySelector('span'), em = d.querySelector('em'), idx = typeof pick === 'function' ? pick : () => pick;
  const draw = () => { const i = idx(), p = PAR[i], n = S.v[i], bi = p.min < 0, w = (n * 270 - 225) * Math.PI / 180; arcV.setAttribute('d', arc(bi ? .5 : 0, n)); ptr.setAttribute('d', `M${21 + 4 * Math.cos(w)} ${21 + 4 * Math.sin(w)}L${21 + 10 * Math.cos(w)} ${21 + 10 * Math.sin(w)}`); sp.textContent = label; em.textContent = show(i); d.setAttribute('aria-label', p.name); d.setAttribute('aria-valuetext', show(i)); d.setAttribute('aria-valuenow', n.toFixed(3)); };
  const stepOf = i => { const p = PAR[i]; return p.k >= 4 ? 1 / (p.max - p.min) : .01; };
  let y0, n0, id; d.onpointerdown = e => { if (e.button) return; e.preventDefault(); d.focus({ preventScroll: true }); remember(); id = idx(); drag = id; y0 = e.clientY - e.clientX; n0 = S.v[id]; d.setPointerCapture(e.pointerId); if (io.native) io.send({ t: 'grab', i: id, on: 1 }); };
  d.onpointermove = e => { if (drag !== id || id == null) return; const y = e.clientY - e.clientX; n0 += (y0 - y) / (e.shiftKey ? 1400 : 190); y0 = y; n0 = clamp(n0, 0, 1); const s = PAR[id].k >= 4 ? stepOf(id) : 0; setParam(id, s ? Math.round(n0 / s) * s : n0); };
  d.onpointerup = d.onpointercancel = () => { if (id != null && io.native) io.send({ t: 'grab', i: id, on: 0 }); drag = -1; id = null; };
  d.ondblclick = () => setParam(idx(), PAR[idx()].def); d.addEventListener('wheel', e => { e.preventDefault(); const i = idx(); setParam(i, S.v[i] - Math.sign(e.deltaY) * stepOf(i)); }, { passive: false });
  d.onkeydown = e => { const k = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 }[e.key]; if (k) { e.preventDefault(); e.stopPropagation(); const i = idx(); setParam(i, S.v[i] + k * stepOf(i)); } }; d.title = 'Double-click to reset'; d.draw = draw; return d;
};
const toggle = (b, id) => { const i = ID[id], f = () => { b.classList.toggle('on', S.v[i] > .5); b.setAttribute('aria-pressed', S.v[i] > .5); }; b.onclick = () => { if (PAR[i].g !== 'global') remember(); setParam(i, S.v[i] > .5 ? 0 : 1); }; bindPaint(i, f); return b; };
const menu = (s, id) => { const i = ID[id], p = PAR[i], c = p.c.split('|'); s.textContent = ''; c.forEach((t, k) => { const o = el('option', '', t); o.value = k; s.append(o); }); s.setAttribute('aria-label', p.name); s.onchange = () => { if (p.g !== 'global') remember(); setParam(i, s.value / (c.length - 1)); s.blur(); }; bindPaint(i, () => s.value = Math.round(S.v[i] * (c.length - 1))); return s; };

const L = n => ({ g: 'lfo' + n, t: 'LFO ' + n, sync: `l${n}sync`, w: 4, sel: [['Target', `l${n}tgt`], ['Shape', `l${n}shape`]], k: [['Rate', `l${n}rate`, `l${n}div`], ['Amount', `l${n}amt`]] });
const LAYOUT = {
  r1: [{ g: 'grain', t: 'Grain', sync: 'gsync', w: 7, k: [['Position', 'pos'], ['Spray', 'spray'], ['Density', 'density', 'gdiv'], ['Size', 'size'], ['Scan', 'scan'], ['Shape', 'shape'], ['Skew', 'skew']] }, { g: 'scatter', t: 'Scatter', w: 6, k: [['Pitch', 'pspray'], ['Octave', 'ospray'], ['Pan', 'panspray'], ['Level', 'lspray'], ['Reverse', 'reverse'], ['Jitter', 'jitter']] }, { g: 'pitch', t: 'Pitch', w: 5, k: [['Tune', 'tune'], ['Fine', 'fine'], ['Glide', 'glide'], ['Sub', 'sub'], ['Sub Oct', 'suboct']] }],
  r2: [{ g: 'filter', t: 'Filter', w: 6, k: [['Type', 'ftype'], ['Cutoff', 'cutoff'], ['Reso', 'reso'], ['Drive', 'fdrive'], ['Env', 'fenv'], ['Key', 'fkey']] }, { g: 'amp', t: 'Amp Envelope', w: 6, k: [['Attack', 'a1'], ['Decay', 'd1'], ['Sustain', 's1'], ['Release', 'r1'], ['Velocity', 'vel'], ['Level', 'level']] }, { g: 'mod', t: 'Mod Envelope', w: 7, sel: [['Target', 'e2tgt']], k: [['Attack', 'a2'], ['Decay', 'd2'], ['Sustain', 's2'], ['Release', 'r2'], ['Amount', 'e2amt']] }],
  r3: [L(1), L(2), L(3), { g: 'wheel', t: 'Mod Wheel', w: 3, sel: [['Target', 'whtgt']], k: [['Amount', 'whamt']] }],
  r4: [{ g: 'arp', t: 'Arpeggiator', on: 'arp', w: 7.4, sel: [['Mode', 'arpmode']], k: [['Rate', 'arpdiv'], ['Octaves', 'arpoct'], ['Gate', 'arpgate'], ['Swing', 'arpswing'], ['Chance', 'arpprob']] }, { g: 'fx', t: 'Color', w: 3, k: [['Drive', 'drive'], ['Crush', 'crush'], ['Chorus', 'chorus']] }, { g: 'delay', t: 'Delay', sync: 'dsync', w: 4, k: [['Mix', 'dmix'], ['Feedback', 'dfb'], ['Time', 'dtime', 'ddiv'], ['Tone', 'dtone']] }, { g: 'reverb', t: 'Reverb', w: 3, k: [['Mix', 'rmix'], ['Size', 'rsize'], ['Tone', 'rtone']] }],
};
const build = () => {
  for (const row in LAYOUT) for (const s of LAYOUT[row]) {
    const sec = el('section'), head = el('div'), body = el('div', 'ks'); sec.style.flex = s.w + ' 1 0'; sec.dataset.g = s.g; head.append(el('h2', '', s.t)); if (s.on) head.append(toggle(el('button', '', 'On'), s.on)); if (s.sync) { const b = toggle(el('button', '', 'Sync'), s.sync); b.title = 'Lock to BPM'; head.append(b); }
    const die = el('button', 'die'); die.innerHTML = DIE; die.title = 'Random ' + s.t; die.setAttribute('aria-label', 'Random ' + s.t); die.onclick = () => sectionRandom(s.g); head.append(die);
    if (s.sel) { const c = el('div', 'sel'); s.sel.forEach(([t, id]) => { if (s.sel.length < 2) c.append(el('small', '', t)); c.append(menu(el('select'), id)); }); body.append(c); }
    s.k.forEach(([t, a, b]) => { const ia = ID[a], ib = ID[b], k = knob(t, b ? () => S.v[ID[s.sync]] > .5 ? ib : ia : ia); bindPaint(ia, k.draw); if (b) { bindPaint(ib, k.draw); bindPaint(ID[s.sync], k.draw); } body.append(k); });
    sec.append(head, body); $(row).append(sec);
  }
  toggle($('scaleon'), 'scaleon'); toggle($('hold'), 'hold'); menu($('root'), 'root'); menu($('scale'), 'scale');
  $('vol').oninput = e => setParam(ID.volume, +e.target.value); bindPaint(ID.volume, () => $('vol').value = S.v[ID.volume]); ['scaleon', 'root', 'scale'].forEach(k => bindPaint(ID[k], markKeys));
  $('bpm').onchange = e => { const v = clamp(parseFloat(e.target.value) || 120, 40, 240); setParam(ID.bpm, Recipes.toNorm(ID.bpm, v)); e.target.blur(); }; bindPaint(ID.bpm, showBpm);
};
const synced = () => S.host && S.hasHost;
const showBpm = () => { const b = $('bpm'); b.disabled = synced(); if (document.activeElement !== b) b.value = +(synced() ? view[1] : val('bpm')).toFixed(1); };

// ---------- Klaviatur ----------
let octave = 0; const keyEls = {}, mouseNotes = {}, pcNotes = {};
const drawKeys = () => { const kb = $('kb'), lo = 36 + octave * 12, whites = document.body.classList.contains('m') ? 15 : 29; kb.textContent = ''; for (const k in keyEls) delete keyEls[k]; let x = 0; for (let k = lo; x < whites && k < 128; k++) { const b = [1, 3, 6, 8, 10].includes(k % 12), d = el('div', b ? 'b' : 'w'), w = 100 / whites; d.style.width = (b ? w * .62 : w) + '%'; d.style.left = (b ? x * w - w * .31 : x * w) + '%'; d.dataset.k = k; if (k % 12 === 0) d.append(el('u', '', 'C' + (k / 12 - 2))); if (!b) x++; kb.append(d); keyEls[k] = d; } markKeys(); };
const SC = [0xAB5, 0x5AD, 0x6AD, 0x5AB, 0xAD5, 0x6B5, 0x56B, 0x9AD, 0xAAD, 0x295, 0x4A9, 0x4E9, 0x555, 0xB6D, 0x9CD, 0x5B3, 0x18D, 0x4A3, 0x9B3, 0x81];
const markKeys = () => { const on = val('scaleon') > .5, r = val('root'), m = SC[val('scale')]; for (const k in keyEls) { const s = ((k - r) % 12 + 12) % 12; keyEls[k].classList.toggle('off', on && !(m >> s & 1)); keyEls[k].classList.toggle('root', on && s === 0); } };
const play = (k, v) => { io.resume(); io.send({ t: 'n', k, v }); };
const setupKeys = () => {
  const kb = $('kb'), at = e => { const t = document.elementFromPoint(e.clientX, e.clientY); return t && t.dataset && t.dataset.k ? +t.dataset.k : null; }, vel = (e, k) => { const r = keyEls[k].getBoundingClientRect(); return clamp(.35 + .6 * (e.clientY - r.top) / r.height, .2, 1); };
  kb.onpointerdown = e => { const k = at(e); if (k == null) return; e.preventDefault(); kb.setPointerCapture(e.pointerId); mouseNotes[e.pointerId] = k; play(k, vel(e, k)); };
  kb.onpointermove = e => { if (!(e.pointerId in mouseNotes)) return; const k = at(e), o = mouseNotes[e.pointerId]; if (k == null || k === o) return; if (o >= 0) play(o, 0); mouseNotes[e.pointerId] = k; play(k, vel(e, k)); };
  kb.onpointerup = kb.onpointercancel = e => { const o = mouseNotes[e.pointerId]; delete mouseNotes[e.pointerId]; if (o >= 0) play(o, 0); };
  const M = 'KeyA KeyW KeyS KeyE KeyD KeyF KeyT KeyG KeyY KeyH KeyU KeyJ KeyK KeyO KeyL KeyP'.split(' '), typing = () => /INPUT|SELECT/.test(document.activeElement.tagName) && document.activeElement.type !== 'range';
  addEventListener('keydown', e => { if (e.key === 'Escape') closeAll(); if (e.repeat || e.metaKey || e.ctrlKey || e.altKey || typing()) { if ((e.metaKey || e.ctrlKey) && e.code === 'KeyZ' && !typing()) { e.preventDefault(); e.shiftKey ? redo() : undo(); } return; } const i = M.indexOf(e.code); if (i >= 0) { const k = 60 + octave * 12 + i; pcNotes[e.code] = k; play(k, .8); } else if (e.key === 'ArrowLeft') step(-1); else if (e.key === 'ArrowRight') step(1); });
  addEventListener('keyup', e => { if (e.code in pcNotes) { play(pcNotes[e.code], 0); delete pcNotes[e.code]; } }); addEventListener('blur', () => { for (const c in pcNotes) { play(pcNotes[c], 0); delete pcNotes[c]; } });
};

// ---------- Anzeige: jedes Korn ist ein Streukorn auf der Wellenform ----------
let peaks = null, cv, g2;
const frame = () => {
  requestAnimationFrame(frame); const dpr = Math.min(2, devicePixelRatio || 1), W = Math.round(cv.clientWidth * dpr * scale), H = Math.round(cv.clientHeight * dpr * scale); if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; peaks = null; } const u = H / 206, mid = H * .56, amp = H * .34;
  if (!peaks && data) { peaks = new Float32Array(W); const q = data.length / W; let m = 1e-4; for (let x = 0; x < W; x++) { let p = 0; for (let i = Math.floor(x * q), e = Math.floor((x + 1) * q), s = Math.max(1, Math.floor((e - i) / 60)); i < e; i += s) p = Math.max(p, Math.abs(data[i])); peaks[x] = p; m = Math.max(m, p); } for (let x = 0; x < W; x++) peaks[x] /= m; }
  const c = g2; c.fillStyle = '#141b1f'; c.fillRect(0, 0, W, H); const pos = val('pos'), spr = val('spray');
  c.fillStyle = 'rgba(255,210,28,.13)'; const bx = (pos - spr / 2) * W, bw = Math.max(2, spr * W); for (const o of [-W, 0, W]) c.fillRect(bx + o, 40 * u, bw, H);
  if (peaks) { c.fillStyle = '#50626c'; for (let x = 0; x < W; x += 1) { const h = Math.max(1, peaks[x] * amp); c.fillRect(x, mid - h, 1, h * 2); } }
  c.fillStyle = '#ffd21c'; c.fillRect(pos * W - u, 40 * u, 2 * u, H); c.fillStyle = '#dfe8ec'; for (let i = 14; i < 30; i++) if (view[i] >= 0) c.fillRect(view[i] * W - u / 2, H - 7 * u, 2 * u, 7 * u);
  const n = view[5], ps = []; for (let i = 0; i < n; i++) ps.push(view[33 + i * 4]); const mp = ps.sort((a, b) => a - b)[n >> 1] || 0; for (let i = 0; i < n; i++) { const b = 30 + i * 4, a = view[b + 1], r = (1.5 + 5.5 * Math.sqrt(a)) * u, p = view[b + 3] - mp; c.globalAlpha = clamp(.25 + a, 0, 1); c.fillStyle = p > .45 ? '#ffffff' : p < -.45 ? '#8fd0f0' : '#ffd21c'; c.beginPath(); c.arc(view[b] * W, mid + view[b + 2] * amp * .95, r, 0, 7); c.fill(); } c.globalAlpha = 1;
  $('info').textContent = `${view[2] | 0} voices   ${view[3] | 0} grains`; for (const k in keyEls) keyEls[k].classList.toggle('dn', !!(view[6 + (k >> 4)] >> (k & 15) & 1)); showBpm(); const h = $('host'); h.classList.toggle('on', S.host); h.style.opacity = S.host && !S.hasHost ? .65 : 1;
};
const setupScreen = () => {
  cv = $('wave'); g2 = cv.getContext('2d'); let on = false, y0 = 0, s0 = 0; const r = () => cv.getBoundingClientRect();
  cv.onpointerdown = e => { on = true; remember(); $('hint').hidden = true; cv.setPointerCapture(e.pointerId); y0 = e.clientY; s0 = S.v[ID.spray]; setParam(ID.pos, (e.clientX - r().left) / r().width); };
  cv.onpointermove = e => { if (!on) return; setParam(ID.pos, (e.clientX - r().left) / r().width); if (Math.abs(e.clientY - y0) > 6) setParam(ID.spray, s0 + (y0 - e.clientY - 6 * Math.sign(y0 - e.clientY)) / 200); }; cv.onpointerup = cv.onpointercancel = () => on = false;
};
let scale = 1; const fit = () => { const m = innerWidth < 860; if (m !== document.body.classList.contains('m')) { document.body.classList.toggle('m', m); drawKeys(); } scale = m ? 1 : Math.min(innerWidth / 1280, innerHeight / 800); const a = $('app'); a.style.transform = `scale(${scale})`; if (!m) { a.style.left = Math.max(0, (innerWidth - 1280 * scale) / 2) + 'px'; a.style.top = Math.max(0, (innerHeight - 800 * scale) / 2) + 'px'; } };
const closeAll = () => document.querySelectorAll('.dlg').forEach(d => d.classList.remove('open'));
const restore = st => { S.v = st.v; S.host = !!st.host; PAR.forEach((_, i) => paint(i)); try { const u = JSON.parse(st.ui || '{}'); Object.assign(S, { name: u.name || S.name, cat: u.cat || '', idx: u.idx || 0, lock: !!u.lock }); } catch {} $('lock').classList.toggle('on', S.lock); title(); if (st.user) fetch('/user.raw?' + Date.now()).then(r => r.arrayBuffer()).then(b => { S.user = { name: st.user, rate: st.rate, data: toF32(new Int16Array(b)) }; dataFor = -1; setSource(st.smp, false); }).catch(() => setSource(0, false)); else setSource(st.smp, false); window.restored = true; };

// ---------- Start ----------
(async () => {
  const mod = await WebAssembly.compile(WASM); scratch = new Core(mod, 44100, 512); const spec = scratch.spec(); PAR = spec.params; SRC = spec.sources; BANK = BANKDATA; Recipes.setup(PAR); PAR.forEach((p, i) => { ID[p.id] = i; S.v[i] = p.def; }); nGlobal = PAR.findIndex(p => p.g === 'global');
  io = JUCE ? nativeIO() : webIO(mod); S.host = io.native; SRC.forEach((n, i) => { const o = el('option', '', n); o.value = i; $('src').append(o); }); $('random').innerHTML = DIE.replace('<svg', '<svg width="17" height="17"') + 'Random'; $('srnd').innerHTML = DIE;
  build(); setupKeys(); setupScreen(); fit(); drawKeys(); addEventListener('resize', fit); buttons();
  $('prev').onclick = $('bprev').onclick = () => step(-1); $('next').onclick = $('bnext').onclick = () => step(1); $('random').onclick = masterRandom; $('undo').onclick = undo; $('redo').onclick = redo;
  $('name').onclick = () => { $('browser').classList.add('open'); drawList(); const c = document.querySelector('.pr.cur'); if (c) c.scrollIntoView({ block: 'center' }); }; $('bclose').onclick = closeAll; $('q').oninput = drawList;
  $('save').onclick = () => { $('saver').classList.add('open'); $('sname').value = S.name.replace(/ \*$/, ''); $('sname').select(); }; $('scancel').onclick = closeAll; $('sname').onkeydown = e => { if (e.key === 'Enter') $('sok').click(); };
  $('sok').onclick = () => { const n = $('sname').value.replace(/[\\/:*?"<>|]/g, '').replace(/^[_.\s]+/, '').trim(); if (!n) return toast('Please enter a name'); const d = { v: S.v.slice(0, nGlobal), smp: S.smp }; if (S.smp === USER) d.user = { name: S.user.name, rate: S.user.rate, data: toB64(new Uint8Array(toI16(S.user.data).buffer)) }; io.put(n, d); S.name = n; S.cat = 'User'; title(); closeAll(); toast('Saved under User'); };
  document.querySelectorAll('.dlg').forEach(d => d.onpointerdown = e => { if (e.target === d) closeAll(); });
  const src = i => { remember(); setSource(i); touched(); }; $('src').onchange = e => { src(+e.target.value); e.target.blur(); }; $('sprev').onclick = () => src(((S.smp % 72) + 71) % 72); $('snext').onclick = () => src((S.smp + 1) % 72); $('srnd').onclick = () => src(Math.floor(Math.random() * 72)); $('lock').onclick = () => { S.lock = !S.lock; $('lock').classList.toggle('on', S.lock); saveUi(); };
  $('load').onclick = () => $('file').click(); $('file').onchange = e => { loadFile(e.target.files[0]); e.target.value = ''; }; addEventListener('dragover', e => { e.preventDefault(); document.body.classList.add('drop'); }); addEventListener('dragleave', () => document.body.classList.remove('drop')); addEventListener('drop', e => { e.preventDefault(); document.body.classList.remove('drop'); loadFile(e.dataTransfer.files[0]); });
  $('host').onclick = () => { S.host = !S.host; io.host(S.host); if (io.native && S.host && !S.hasHost) toast('No DAW tempo found'); }; $('octd').onclick = () => { octave = Math.max(-3, octave - 1); drawKeys(); }; $('octu').onclick = () => { octave = Math.min(3, octave + 1); drawKeys(); }; $('panic').onclick = () => { io.send({ t: 'panic' }); };
  $('bend').oninput = e => io.send({ t: 'bend', v: +e.target.value }); const zero = () => { $('bend').value = 0; io.send({ t: 'bend', v: 0 }); }; $('bend').onpointerup = $('bend').onpointercancel = zero; $('whl').oninput = e => io.send({ t: 'wheel', v: +e.target.value });
  io.start(); Promise.resolve(io.get('_favorites')).then(f => { if (f) favs = new Set(f.list); }); if (!io.native) { loadFactory(0); past.length = 0; buttons(); } frame(); window.ready = true;
})();
