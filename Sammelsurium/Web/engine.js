/* Runs the WebAssembly engine: inside the AudioWorklet (live), a Worker (rendering) or, as a fallback, on the page. GPL-3.0-or-later. */
const SamHost = {
  async boot(wasm, pack, sr) {
    const M = await SamModule({ instantiateWasm: (imp, cb) => { (wasm instanceof WebAssembly.Module ? WebAssembly.instantiate(wasm, imp) : WebAssembly.instantiate(wasm, imp).then(r => r.instance)).then(i => cb(i)); return {}; }, print() {}, printErr() {} });
    const str = s => { const n = M.lengthBytesUTF8(s) + 1, p = M._malloc(n); M.stringToUTF8(s, p, n); return p; }, S = (s, f) => { const p = str(s); try { return f(p); } finally { M._free(p); } };
    S('/res', p => M._sam_root(p));
    if (pack && pack.length) { const p = M._malloc(pack.length); M.HEAPU8.set(pack, p); M._sam_pack(p, pack.length); M._free(p); }
    const h = M._sam_create(sr), tmp = M._malloc(4 * 1024), buf = M._sam_buffer(h) >> 2;
    const e = { M, h, watch: [], last: {},
      load: p => S(JSON.stringify(p), q => M._sam_load(h, q)),
      op(a) { const [t, i, j, k, l, m] = a; switch (t) {
        case 'load': e.last = {}; return e.load(i);
        case 'add': return S(j, p => S(k, q => M._sam_add(h, i, p, q)));
        case 'del': delete e.last[i]; return M._sam_remove(h, i);
        case 'cab': return M._sam_cable(h, i, j, k, l, m);
        case 'unc': return M._sam_uncable(h, i);
        case 'par': if (e.last[i]) e.last[i][j] = k; return M._sam_param(h, i, j, k);
        case 'act': return M._sam_action(h, i, j);
        case 'set': return S(j, p => M._sam_setstate(h, i, p));
        case 'tr': return M._sam_transport(h, i, j, -1);
        case 'tmp': return M._sam_tempo(h, i, j, k, l, m);
        case 'midi': return M._sam_midi(h, i, j, k);
        case 'watch': e.watch = i; } },
      state: id => M.UTF8ToString(M._sam_state(h, id)),
      block() { M._sam_block(h, 128); return M.HEAPF32.subarray(buf, buf + 34 * 128); },
      lights() { const o = {}; for (const id of e.watch) { const n = M._sam_lights(h, id, tmp, 160); if (n) o[id] = Array.from(M.HEAPF32.subarray(tmp >> 2, (tmp >> 2) + n), x => Math.round(x * 50) / 50); } return o; },
      changed(ids) { const o = {}; for (const id of ids) { const n = M._sam_params(h, id, tmp, 1000), v = M.HEAPF32.subarray(tmp >> 2, (tmp >> 2) + n), l = e.last[id]; if (!l) { e.last[id] = Array.from(v); continue; } let d = null; for (let i = 0; i < n; i++) if (Math.abs(l[i] - v[i]) > 1e-5 * (1 + Math.abs(v[i]))) { l[i] = v[i]; (d = d || []).push([i, v[i]]); } if (d) o[id] = d; } return o; },
      meters: () => { const o = []; for (let c = 0; c < 34; c += 2) o.push(Math.max(M._sam_meter(h, c), M._sam_meter(h, c + 1))); return o; } };
    return e;
  }
};
if (typeof AudioWorkletProcessor !== 'undefined') registerProcessor('sam', class extends AudioWorkletProcessor {
  constructor() { super(); this.q = []; this.n = 0; this.ids = []; this.t = 0; this.port.onmessage = ({ data: d }) => { if (d.boot) SamHost.boot(d.boot, d.pack, sampleRate).then(e => { this.e = e; for (const a of this.q) this.run(a); this.q = []; this.port.postMessage({ ready: 1 }); }, x => this.port.postMessage({ err: String(x) })); else if (this.e) this.run(d); else this.q.push(d); }; }
  run(d) { try { if (d.ops) for (const a of d.ops) { const r = this.e.op(a); if (a[0] === 'load' && r) this.port.postMessage({ bad: r }); } if (d.state) { const o = {}; for (const id of d.state) o[id] = this.e.state(id); this.port.postMessage({ state: o, k: d.k }); } if (d.all) this.ids = d.all; } catch (x) { this.dead(x); } }
  dead(x) { this.e = null; this.port.postMessage({ dead: String(x) }); }
  process(_, [out]) { const e = this.e; if (!e) return true; try { const b = e.block(); out[0].set(b.subarray(0, 128)); if (out[1]) out[1].set(b.subarray(128, 256)); if (++this.n % 12 === 0) { const m = { p: e.meters(), l: e.lights() }; if (this.n % 48 === 0) m.c = e.changed(this.ids); this.port.postMessage(m); } } catch (x) { this.dead(x); } return true; }
});
if (typeof WorkerGlobalScope !== 'undefined' && self instanceof WorkerGlobalScope) self.onmessage = async ({ data: d }) => { try {
  const sr = d.sr, e = await SamHost.boot(d.wasm, d.pack, sr); e.load(d.patch); e.op(['tr', d.patch.bpm, 1]); const len = Math.round(240 / d.patch.bpm * d.bars * sr), chans = d.channels, buf = [0, ...chans.map(c => c + 1)].map((c, i) => new Float32Array(i ? len : len * 2)); let at = -len, last = 0;
  while (at < len) { const b = e.block(); if (at + 128 > 0) for (let k = 0; k < 128; k++) { const n = at + k; if (n < 0 || n >= len) continue; buf[0][n * 2] = b[k]; buf[0][n * 2 + 1] = b[128 + k]; for (let c = 0; c < chans.length; c++) { const o = (2 + 2 * chans[c]) * 128 + k; buf[c + 1][n] = b[o]; } } at += 128; const p = Math.floor((at + len) / len * 50); if (p !== last) { last = p; self.postMessage({ p }); } }
  const wav = (f, i) => { const nc = i ? 1 : 2; const n = f.length, v = new DataView(new ArrayBuffer(44 + n * 3)), w = (o, s) => [...s].forEach((c, i) => v.setUint8(o + i, c.charCodeAt(0))); w(0, 'RIFF'); v.setUint32(4, 36 + n * 3, true); w(8, 'WAVEfmt '); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, nc, true); v.setUint32(24, sr, true); v.setUint32(28, sr * 3 * nc, true); v.setUint16(32, 3 * nc, true); v.setUint16(34, 24, true); w(36, 'data'); v.setUint32(40, n * 3, true); for (let i = 0, o = 44; i < n; i++, o += 3) { const x = Math.max(-8388608, Math.min(8388607, Math.round(f[i] * 8388607))); v.setUint8(o, x & 255); v.setInt16(o + 1, x >> 8, true); } return v.buffer; };
  const r = buf.map(wav); self.postMessage({ wavs: r }, r); } catch (x) { self.postMessage({ err: String(x) }); } };
