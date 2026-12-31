// Lädt den Klangkern in Node: für Preset-Bau und Tests
import fs from 'node:fs';
export async function load (sr = 48000) {
  const { instance } = await WebAssembly.instantiate (fs.readFileSync (new URL ('../web/gratwerk.wasm', import.meta.url)), {}); const x = instance.exports, M = () => x.memory.buffer;
  x.gw_init (sr); const str = p => { const u = new Uint8Array (M(), p); let e = 0; while (u[e]) e++; return new TextDecoder().decode (u.slice (0, e)); };
  const defs = g => Array.from ({ length: g ? x.gw_ng() : x.gw_np() }, (_, i) => ({ id: str (x.gw_def (g, i, 0)), name: str (x.gw_def (g, i, 1)), group: str (x.gw_def (g, i, 2)), unit: str (x.gw_def (g, i, 3)), opts: str (x.gw_def (g, i, 4)).split ('|').filter (Boolean), mn: x.gw_num (g, i, 0), mx: x.gw_num (g, i, 1), def: x.gw_num (g, i, 2), curve: x.gw_num (g, i, 3) }));
  const P = defs (0), G = defs (1), idx = Object.fromEntries (P.map ((p, i) => [p.id, i]));
  const render = n => { const L = new Float32Array (n), R = new Float32Array (n); for (let o = 0; o < n; o += 1024) { const k = Math.min (1024, n - o), p = x.gw_render (k); L.set (new Float32Array (M(), p, k), o); R.set (new Float32Array (M(), x.gw_right(), k), o); } return [L, R]; };
  return { x, P, G, idx, render };
}
export const norm = (d, v) => { v = Math.min (d.mx, Math.max (d.mn, v)); return d.curve === 1 ? Math.log (v / d.mn) / Math.log (d.mx / d.mn) : (v - d.mn) / (d.mx - d.mn); };
