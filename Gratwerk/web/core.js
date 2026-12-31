// Läuft im AudioWorklet und, falls der nicht verfügbar ist, im Hauptthread
function gwCore (exports, sr) {
  const x = exports; x.gw_init (sr); let n = 0;
  return {
    x,
    msg (m) {
      switch (m[0]) {
        case 'set': x.gw_set (m[1], m[2], m[3]); break;
        case 'bulk': for (let i = 0; i < m[2].length; i++) x.gw_set (m[1], i, m[2][i]); break;
        case 'glob': x.gw_glob (m[1], m[2]); break;
        case 'on': x.gw_on (m[1], m[2], m[3]); break;
        case 'off': x.gw_off (m[1], m[2]); break;
        case 'ctl': x.gw_ctl (m[1], m[2], m[3]); break;
        case 'panic': x.gw_panic(); break;
        case 'user': new Uint8Array (x.memory.buffer, x.gw_img(), 65536).set (m[2]); x.gw_user (m[1]); break;
      }
    },
    fill (L, R) { const p = x.gw_render (L.length); L.set (new Float32Array (x.memory.buffer, p, L.length)); if (R) R.set (new Float32Array (x.memory.buffer, x.gw_right(), L.length)); },
    state () { const s = []; for (let k = 0; k < 4; k++) s.push ({ l: x.gw_level (k), on: x.gw_live (k), st: x.gw_step (k), key: Array.from (new Float32Array (x.memory.buffer, x.gw_snap (k), 26)) }); return s; }
  };
}
