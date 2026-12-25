// Reine DSP-Funktionen auf Float32Arrays - laufen identisch im Browser, im Plugin und im Node-Test.
const DSP = (() => {
  const clamp = (v, a, b) => Math.max(a, Math.min(b, v));

  function resample(x, ratio) { // ratio = Lesegeschwindigkeit (2 = eine Oktave hoeher, halb so lang)
    const n = Math.max(1, Math.floor(x.length / ratio)), y = new Float32Array(n);
    for (let i = 0; i < n; i++) {
      const p = i * ratio, j = Math.floor(p), f = p - j;
      const a = x[j - 1] || 0, b = x[j] || 0, c = x[j + 1] || 0, d = x[j + 2] || 0;
      y[i] = b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
    }
    return y;
  }

  // WSOLA-Zeitdehnung: factor 2 = doppelt so lang, Tonhoehe bleibt
  function stretch(x, factor, sr) {
    if (Math.abs(factor - 1) < 0.005 || x.length < 64) return x.slice();
    const N = Math.floor(sr * 0.04) & ~1, H = N / 2, S = Math.floor(sr * 0.008);
    const outLen = Math.max(1, Math.round(x.length * factor));
    const y = new Float32Array(outLen + N), w = new Float32Array(outLen + N);
    const win = new Float32Array(N);
    for (let i = 0; i < N; i++) win[i] = 0.5 - 0.5 * Math.cos(2 * Math.PI * (i + 0.5) / N);
    let prev = 0;
    for (let o = 0, k = 0; o < outLen; o += H, k++) {
      const target = Math.round(o / factor);
      let best = target;
      if (k > 0) {
        const want = prev + H; let bestScore = -Infinity;
        for (let d = -S; d <= S; d += 2) {
          const c = target + d; if (c < 0) continue;
          let dot = 0, e = 1e-9;
          for (let i = 0; i < H; i += 4) { const a = x[c + i] || 0; dot += a * (x[want + i] || 0); e += a * a; }
          const score = dot / Math.sqrt(e);
          if (score > bestScore) { bestScore = score; best = c; }
        }
      }
      for (let i = 0; i < N; i++) { const g = k === 0 && i < H ? 1 : win[i]; y[o + i] += (x[best + i] || 0) * g; w[o + i] += g; }
      prev = best;
    }
    const out = new Float32Array(outLen);
    for (let i = 0; i < outLen; i++) out[i] = w[i] > 1e-6 ? y[i] / w[i] : 0;
    return out;
  }

  // Tonhoehe (Halbtoene) und Tempo unabhaengig voneinander
  function pitchSpeed(x, semi, speed, sr) {
    const r = Math.pow(2, semi / 12);
    const s = stretch(x, r / speed, sr);
    return Math.abs(r - 1) < 1e-4 ? s : resample(s, r);
  }

  function biquad(x, sr, type, freq, q = 0.707) {
    const w = 2 * Math.PI * clamp(freq, 20, sr * 0.45) / sr, c = Math.cos(w), a = Math.sin(w) / (2 * q);
    let b0, b1, b2;
    if (type === 'lp') { b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; }
    else if (type === 'hp') { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; }
    else { b0 = a; b1 = 0; b2 = -a; }
    const a0 = 1 + a, a1 = -2 * c / a0, a2 = (1 - a) / a0; b0 /= a0; b1 /= a0; b2 /= a0;
    const y = new Float32Array(x.length); let x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    for (let i = 0; i < x.length; i++) {
      const v = b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
      x2 = x1; x1 = x[i]; y2 = y1; y1 = v; y[i] = v;
    }
    return y;
  }

  // Kanal-Vocoder: Sprache moduliert einen Saegezahn-Akkord
  const CHORDS = { mono: [0], oct: [-12, 0], fifth: [0, 7], min7: [0, 3, 7, 10], min9: [0, 3, 7, 10, 14], maj7: [0, 4, 7, 11] };
  function vocoder(x, sr, o) {
    const n = x.length, car = new Float32Array(n);
    const notes = CHORDS[o.chord] || CHORDS.min7;
    for (const iv of notes) for (const det of [-0.07, 0.07]) {
      const f = 440 * Math.pow(2, (o.note + iv + det - 69) / 12); let ph = (det + iv * 0.13 + 1) % 1;
      for (let i = 0; i < n; i++) { ph += f / sr; if (ph >= 1) ph -= 1; car[i] += (2 * ph - 1) / (notes.length * 2); }
    }
    let seed = 7;
    const noise = new Float32Array(n);
    for (let i = 0; i < n; i++) { seed = (seed * 16807) % 2147483647; noise[i] = seed / 1073741823 - 1; }
    const out = new Float32Array(n), B = o.bands || 22;
    const att = Math.exp(-1 / (sr * 0.003)), rel = Math.exp(-1 / (sr * (0.008 + o.smooth * 0.08)));
    for (let b = 0; b < B; b++) {
      const f = 110 * Math.pow(7500 / 110, b / (B - 1));
      const m = biquad(biquad(x, sr, 'bp', f, 6), sr, 'bp', f, 6);
      const c = biquad(biquad(f > 4500 ? noise : car, sr, 'bp', f * Math.pow(2, (o.shift || 0) / 12), 6), sr, 'bp', f * Math.pow(2, (o.shift || 0) / 12), 6);
      let env = 0;
      for (let i = 0; i < n; i++) {
        const r = Math.abs(m[i]), k = r > env ? att : rel; env = r + k * (env - r);
        out[i] += c[i] * env * (f > 4500 ? 5 : 14);
      }
    }
    return out;
  }

  function drive(x, amt) {
    const g = 1 + amt * 14, norm = Math.tanh(g * 0.5) * 2, y = new Float32Array(x.length);
    for (let i = 0; i < x.length; i++) y[i] = x[i] * (1 - amt) + Math.tanh(x[i] * g) / norm * amt;
    return y;
  }
  function crush(x, amt) {
    const step = Math.pow(2, -(12 - amt * 8)), hold = 1 + Math.floor(amt * 7), y = new Float32Array(x.length);
    for (let i = 0; i < x.length; i++) y[i] = i % hold ? y[i - 1] : Math.round(x[i] / step) * step;
    return y;
  }

  function chorus(L, R, sr, mix, rate, depth) {
    [L, R].forEach((c, ch) => {
      const dry = c.slice();
      for (let i = 0; i < c.length; i++) {
        const d = sr * (0.012 + 0.006 * depth * Math.sin(2 * Math.PI * rate * i / sr + ch * 2));
        const p = i - d, j = Math.floor(p), f = p - j;
        c[i] = dry[i] + mix * ((dry[j] || 0) * (1 - f) + (dry[j + 1] || 0) * f);
      }
    });
  }

  // Tempo-synchrones Delay. mode: 'digital' | 'pingpong' | 'tape'
  function delay(L, R, sr, mode, time, fb, mix) {
    const d = Math.max(1, Math.round(time * sr)), n = L.length;
    const bl = new Float32Array(n), br = new Float32Array(n);
    let lpl = 0, lpr = 0;
    for (let i = 0; i < n; i++) {
      let wow = 0;
      if (mode === 'tape') wow = Math.round(sr * 0.0015 * Math.sin(2 * Math.PI * 0.8 * i / sr));
      const j = i - d + wow;
      let yl = j >= 0 && j < i ? bl[j] : 0, yr = j >= 0 && j < i ? br[j] : 0;
      if (mode === 'tape') { lpl += 0.28 * (yl - lpl); lpr += 0.28 * (yr - lpr); yl = Math.tanh(lpl * 1.3); yr = Math.tanh(lpr * 1.3); }
      if (mode === 'pingpong') { bl[i] = (L[i] + R[i]) * 0.5 + yr * fb; br[i] = yl * fb; }
      else { bl[i] = L[i] + yl * fb; br[i] = R[i] + yr * fb; }
      L[i] += yl * mix; R[i] += yr * mix;
    }
  }

  // Freeverb
  function reverb(L, R, sr, mix, size, damp) {
    const combs = [1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617], alls = [556, 441, 341, 225];
    const fb = 0.7 + size * 0.28, d1 = damp * 0.4, n = L.length;
    const input = new Float32Array(n);
    for (let i = 0; i < n; i++) input[i] = (L[i] + R[i]) * 0.015;
    [L, R].forEach((c, ch) => {
      const wet = new Float32Array(n);
      for (const len of combs) {
        const buf = new Float32Array(Math.round((len + ch * 23) * sr / 44100)); let p = 0, st = 0;
        for (let i = 0; i < n; i++) { const o = buf[p]; st = o * (1 - d1) + st * d1; buf[p] = input[i] + st * fb; wet[i] += o; if (++p === buf.length) p = 0; }
      }
      for (const len of alls) {
        const buf = new Float32Array(Math.round((len + ch * 23) * sr / 44100)); let p = 0;
        for (let i = 0; i < n; i++) { const o = buf[p], v = wet[i]; wet[i] = o - v; buf[p] = v + o * 0.5; if (++p === buf.length) p = 0; }
      }
      for (let i = 0; i < n; i++) c[i] += wet[i] * mix * 2.2;
    });
  }

  function rms(x, a, b) { let s = 0; a = Math.max(0, a); b = Math.min(x.length, b); for (let i = a; i < b; i++) s += x[i] * x[i]; return Math.sqrt(s / Math.max(1, b - a)); }

  function trim(x, sr) {
    let a = 0, b = x.length;
    while (a < b && Math.abs(x[a]) < 0.008) a++;
    while (b > a && Math.abs(x[b - 1]) < 0.008) b--;
    return b - a < 64 ? x : x.slice(Math.max(0, a - (sr * 0.005 | 0)), Math.min(x.length, b + (sr * 0.03 | 0)));
  }

  // Wortgrenzen: nach Wortlaenge schaetzen, dann zum leisesten Punkt in der Naehe schieben
  function wordMarkers(x, sr, text) {
    const words = text.trim().split(/\s+/).filter(w => /[\p{L}\p{N}]/u.test(w));
    if (words.length < 2) return [0];
    const weights = words.map(w => w.replace(/[^\p{L}\p{N}]/gu, '').length + 1.5 + (/[,.!?;:]$/.test(w) ? 2 : 0));
    const total = weights.reduce((a, b) => a + b, 0), out = [0], win = sr * 0.01 | 0;
    let acc = 0, peak = 1e-9;
    for (let i = 0; i < x.length; i += win) peak = Math.max(peak, rms(x, i, i + win));
    for (let k = 0; k < words.length - 1; k++) {
      acc += weights[k];
      const guess = acc / total * x.length, span = Math.min(sr * 0.14, x.length / words.length * 0.6);
      let best = guess, score = Infinity;
      for (let p = guess - span; p <= guess + span; p += win / 2) {
        const s = rms(x, p - win / 2 | 0, p + win / 2 | 0) / peak + 0.25 * Math.abs(p - guess) / span;
        if (s < score) { score = s; best = p; }
      }
      const min = out[out.length - 1] + Math.min(sr * 0.05, x.length / words.length / 2);
      out.push(Math.round(clamp(best, min, x.length - 1)));
    }
    return out;
  }

  // Transienten fuer geladene Audiodateien
  function onsets(x, sr) {
    const hop = sr * 0.01 | 0, env = [];
    for (let i = 0; i < x.length; i += hop) env.push(rms(x, i, i + hop));
    const max = Math.max(1e-9, ...env), out = [0];
    for (let i = 2; i < env.length; i++) {
      const rise = env[i] - (env[i - 1] + env[i - 2]) / 2;
      if (rise > max * 0.14 && (i * hop - out[out.length - 1]) > sr * 0.18) out.push((i - 1) * hop);
    }
    return out;
  }

  const stepSamples = (bpm, sr) => sr * 60 / bpm / 4;
  const loopSamples = (bpm, bars, sr) => Math.round(sr * bars * 240 / bpm);

  // phrase: Float32Array, slices: [{id,a,b}], clips: [{slice,step,semi,rev,mute,gain}]
  function renderDry(phrase, slices, clips, o) {
    const { sr, bpm, bars, choke } = o, n = loopSamples(bpm, bars, sr), st = stepSamples(bpm, sr);
    const out = new Float32Array(n), map = new Map(slices.map(s => [s.id, s]));
    const list = clips.filter(c => !c.mute && map.has(c.slice) && c.step < bars * 16).sort((p, q) => p.step - q.step);
    list.forEach((c, i) => {
      const s = map.get(c.slice);
      let seg = phrase.slice(s.a, s.b);
      if (c.rev) seg.reverse();
      if (c.semi) seg = pitchSpeed(seg, c.semi, 1, sr);
      const start = Math.round(c.step * st);
      let len = seg.length;
      if (choke) {
        const next = list.slice(i + 1).find(d => d.step > c.step);
        const gap = next ? Math.round(next.step * st) - start : (list.length > 1 ? Math.round(list[0].step * st) + n - start : n);
        len = Math.min(len, gap);
      }
      len = Math.min(len, n);
      const f = Math.min(sr * 0.004, len / 2), g = c.gain == null ? 1 : c.gain;
      for (let k = 0; k < len; k++) {
        const env = Math.min(1, k / f, (len - 1 - k) / f);
        out[(start + k) % n] += seg[k] * env * g; // Ueberhang laeuft an den Loop-Anfang
      }
    });
    return out;
  }

  // Komplette Effektkette. Zweimal hintereinander rechnen und die zweite Haelfte nehmen = nahtlose Fahnen.
  function renderLoop(dry, fx, o) {
    const { sr, bpm } = o, n = dry.length;
    let x = new Float32Array(n * 2); x.set(dry); x.set(dry, n);
    if (fx.vocoder.on && fx.vocoder.mix > 0) {
      const v = vocoder(x, sr, fx.vocoder), m = fx.vocoder.mix;
      for (let i = 0; i < x.length; i++) x[i] = x[i] * (1 - m) + v[i] * m;
    }
    if (fx.drive.on) x = drive(x, fx.drive.amount);
    if (fx.crush.on) x = crush(x, fx.crush.amount);
    if (fx.filter.on) x = biquad(biquad(x, sr, fx.filter.type, fx.filter.cutoff, 0.707), sr, fx.filter.type, fx.filter.cutoff, 0.7 + fx.filter.res * 9);
    const L = x, R = x.slice(), beat = 60 / bpm;
    if (fx.chorus.on) chorus(L, R, sr, fx.chorus.mix, fx.chorus.rate, fx.chorus.depth);
    for (const [key, mode] of [['delay', 'digital'], ['pingpong', 'pingpong'], ['tape', 'tape']]) {
      const d = fx[key]; if (d.on && d.mix > 0) delay(L, R, sr, mode, beat * d.div, d.fb, d.mix);
    }
    if (fx.reverb.on && fx.reverb.mix > 0) reverb(L, R, sr, fx.reverb.mix, fx.reverb.size, fx.reverb.damp);
    const l = L.slice(n), r = R.slice(n);
    let peak = 0;
    for (let i = 0; i < n; i++) peak = Math.max(peak, Math.abs(l[i]), Math.abs(r[i]));
    const g = (peak > 0.001 ? Math.min(8, 0.89 / peak) : 1) * (o.master == null ? 1 : o.master);
    for (let i = 0; i < n; i++) { l[i] *= g; r[i] *= g; }
    return [l, r];
  }

  function wav(L, R, sr) { // 24 Bit Stereo
    const n = L.length, b = new ArrayBuffer(44 + n * 6), v = new DataView(b), u = new Uint8Array(b);
    const str = (o, s) => { for (let i = 0; i < s.length; i++) v.setUint8(o + i, s.charCodeAt(i)); };
    str(0, 'RIFF'); v.setUint32(4, 36 + n * 6, true); str(8, 'WAVEfmt '); v.setUint32(16, 16, true);
    v.setUint16(20, 1, true); v.setUint16(22, 2, true); v.setUint32(24, sr, true); v.setUint32(28, sr * 6, true);
    v.setUint16(32, 6, true); v.setUint16(34, 24, true); str(36, 'data'); v.setUint32(40, n * 6, true);
    let p = 44;
    for (let i = 0; i < n; i++) for (const c of [L, R]) {
      const s = Math.round(clamp(c[i], -1, 1) * 8388607);
      u[p++] = s & 255; u[p++] = (s >> 8) & 255; u[p++] = (s >> 16) & 255;
    }
    return u;
  }

  return { clamp, resample, stretch, pitchSpeed, biquad, vocoder, drive, crush, delay, reverb, chorus, trim, wordMarkers, onsets, stepSamples, loopSamples, renderDry, renderLoop, wav, CHORDS };
})();
if (typeof module !== 'undefined') module.exports = DSP;
