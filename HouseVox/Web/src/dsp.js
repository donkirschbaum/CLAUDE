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

  // Kanal-Vocoder: Sprache moduliert einen Akkord
  const CHORDS = { mono: [0], oct: [-12, 0], fifth: [0, 7], min7: [0, 3, 7, 10], min9: [0, 3, 7, 10, 14], maj7: [0, 4, 7, 11] };
  const or = (v, d) => v == null ? d : v;
  const blend = (dry, wet, mix) => { if (mix < 1) for (let i = 0; i < wet.length; i++) wet[i] = dry[i] * (1 - mix) + wet[i] * mix; return wet; };

  function vocoder(x, sr, o) {
    const n = x.length, car = new Float32Array(n), wave = or(o.wave, 'saw');
    const notes = CHORDS[o.chord] || CHORDS.min7, spread = or(o.detune, .35) * 0.2;
    for (const iv of notes) for (const det of [-spread, spread]) {
      const f = 440 * Math.pow(2, (o.note + iv + det - 69) / 12); let ph = (det + iv * 0.13 + 1) % 1;
      for (let i = 0; i < n; i++) {
        ph += f / sr; if (ph >= 1) ph -= 1;
        const v = wave === 'square' ? (ph < .5 ? .7 : -.7) : wave === 'pulse' ? (ph < .15 ? 1.4 : -.25) : 2 * ph - 1;
        car[i] += v / (notes.length * 2);
      }
    }
    let seed = 7;
    const noise = new Float32Array(n);
    for (let i = 0; i < n; i++) { seed = (seed * 16807) % 2147483647; noise[i] = seed / 1073741823 - 1; }
    const out = new Float32Array(n), B = Math.round(or(o.bands, 22)), q = or(o.q, 6), air = or(o.noise, .35) * 2.8;
    const att = Math.exp(-1 / (sr * or(o.attack, .003))), rel = Math.exp(-1 / (sr * (0.008 + o.smooth * 0.08)));
    const ratio = Math.pow(2, (o.shift || 0) / 12), comp = Math.sqrt(22 / B);
    for (let b = 0; b < B; b++) {
      const f = 110 * Math.pow(7500 / 110, b / (B - 1)), hi = f > 4500;
      const m = biquad(biquad(x, sr, 'bp', f, q), sr, 'bp', f, q);
      let source = car;
      if (hi) { source = new Float32Array(n); for (let i = 0; i < n; i++) source[i] = car[i] * (1 - or(o.noise, .35)) + noise[i] * air; }
      const c = biquad(biquad(source, sr, 'bp', f * ratio, q), sr, 'bp', f * ratio, q);
      let env = 0;
      for (let i = 0; i < n; i++) {
        const r = Math.abs(m[i]), k = r > env ? att : rel; env = r + k * (env - r);
        out[i] += c[i] * env * (hi ? 6 : 14) * comp;
      }
    }
    return out;
  }

  function onepole(x, sr, freq, high) {
    const k = 1 - Math.exp(-2 * Math.PI * freq / sr), y = new Float32Array(x.length); let z = 0;
    for (let i = 0; i < x.length; i++) { z += k * (x[i] - z); y[i] = high ? x[i] - z : z; }
    return y;
  }

  function drive(x, sr, o) {
    const amt = o.amount, g = 1 + amt * 14, bias = or(o.bias, 0) * 0.6, type = or(o.type, 'soft');
    const shape = v => type === 'hard' ? clamp(v, -.6, .6) / .6
      : type === 'fold' ? Math.sin(v * 1.6)
      : type === 'tube' ? (v > 0 ? 1 - Math.exp(-v) : -.7 * (1 - Math.exp(v * 1.4)))
      : Math.tanh(v);
    const norm = Math.max(.2, Math.abs(shape(g * 0.5))) * 2, off = shape(bias * g * .3);
    let y = new Float32Array(x.length);
    for (let i = 0; i < x.length; i++) y[i] = (shape((x[i] + bias * .3) * g) - off) / norm;
    if (or(o.tone, 16000) < 15900) y = onepole(y, sr, o.tone);
    return blend(x, y, or(o.mix, amt));
  }

  function crush(x, o) {
    const step = Math.pow(2, 1 - or(o.bits, 8)), hold = Math.max(1, Math.round(or(o.down, 3))), y = new Float32Array(x.length);
    for (let i = 0; i < x.length; i++) y[i] = i % hold ? y[i - 1] : Math.round(x[i] / step) * step;
    return blend(x, y, or(o.mix, 1));
  }

  // Filter mit taktsynchronem LFO; Koeffizienten werden alle 32 Samples neu gesetzt
  function filter(x, sr, o, beat, period) {
    const n = x.length, y = new Float32Array(n), stages = or(o.slope, 24) === 12 ? 1 : 2;
    const depth = or(o.lfoDepth, 0) * 3, lfo = beat * or(o.lfoRate, 4) * sr, pre = 1 + or(o.drive, 0) * 6;
    const q = 0.707 + o.res * (stages === 2 ? 6 : 10);
    const z = [[0, 0], [0, 0]]; let b0, b1, b2, a1, a2;
    for (let i = 0; i < n; i++) {
      if (i % 32 === 0) {
        const t = period ? i % period : i;
        const freq = o.cutoff * Math.pow(2, depth * Math.sin(2 * Math.PI * t / lfo));
        const w = 2 * Math.PI * clamp(freq, 20, sr * 0.45) / sr, c = Math.cos(w), al = Math.sin(w) / (2 * q), a0 = 1 + al;
        if (o.type === 'hp') { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; }
        else if (o.type === 'bp') { b0 = al; b1 = 0; b2 = -al; }
        else if (o.type === 'notch') { b0 = 1; b1 = -2 * c; b2 = 1; }
        else { b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
      }
      let v = pre > 1 ? Math.tanh(x[i] * pre) / Math.sqrt(pre) : x[i];
      for (let k = 0; k < stages; k++) { // transponierte Direktform II, stabil bei Modulation
        const s = z[k], out = b0 * v + s[0];
        s[0] = b1 * v - a1 * out + s[1]; s[1] = b2 * v - a2 * out; v = out;
      }
      y[i] = v;
    }
    return blend(x, y, or(o.mix, 1));
  }

  function chorus(L, R, sr, o) {
    const base = or(o.time, 12) / 1000, fb = or(o.fb, 0), width = or(o.width, 1);
    [L, R].forEach((c, ch) => {
      const buf = c.slice(), dry = c.slice();
      for (let i = 0; i < c.length; i++) {
        const d = Math.max(2, sr * (base + base * 0.5 * o.depth * Math.sin(2 * Math.PI * o.rate * i / sr + ch * 2 * width)));
        const p = i - d, j = Math.floor(p), f = p - j;
        const wet = (buf[j] || 0) * (1 - f) + (buf[j + 1] || 0) * f;
        buf[i] = dry[i] + wet * fb;
        c[i] = dry[i] + o.mix * wet;
      }
    });
  }

  // Tempo-synchrones Delay. mode: 'digital' | 'pingpong' | 'tape'
  function delay(L, R, sr, mode, time, o) {
    const n = L.length, bl = new Float32Array(n), br = new Float32Array(n);
    const dl = Math.max(2, Math.round(time * sr));
    const dr = mode === 'digital' ? Math.max(2, Math.round(dl * (1 - or(o.spread, 0) * .5))) : dl;
    const kh = 1 - Math.exp(-2 * Math.PI * or(o.hicut, mode === 'tape' ? 2500 : 16000) / sr);
    const kl = 1 - Math.exp(-2 * Math.PI * or(o.locut, 20) / sr);
    const wow = mode === 'tape' ? sr * 0.004 * or(o.wow, .35) : 0, sat = mode === 'tape' ? 1 + or(o.sat, .3) * 3 : 0;
    const width = mode === 'pingpong' ? or(o.width, 1) : 1, duck = or(o.duck, 0), dk = Math.exp(-1 / (sr * .12));
    let hl = 0, hr = 0, ll = 0, lr = 0, env = 0;
    const read = (buf, p, i) => { if (p < 0 || p >= i - 1) return 0; const j = Math.floor(p), f = p - j; return buf[j] * (1 - f) + buf[j + 1] * f; };
    for (let i = 0; i < n; i++) {
      const w = wow ? wow * Math.sin(2 * Math.PI * 0.8 * i / sr) : 0;
      let yl = read(bl, i - dl + w, i), yr = read(br, i - dr + w, i);
      hl += kh * (yl - hl); hr += kh * (yr - hr); ll += kl * (hl - ll); lr += kl * (hr - lr);
      yl = hl - ll; yr = hr - lr;
      if (sat) { yl = Math.tanh(yl * sat) / Math.sqrt(sat); yr = Math.tanh(yr * sat) / Math.sqrt(sat); }
      if (mode === 'pingpong') { bl[i] = (L[i] + R[i]) * 0.5 + yr * o.fb; br[i] = yl * o.fb; }
      else { bl[i] = L[i] + yl * o.fb; br[i] = R[i] + yr * o.fb; }
      env = Math.max(Math.abs(L[i]), Math.abs(R[i]), env * dk);
      const g = o.mix * (1 - duck * Math.min(1, env * 4)), mid = (yl + yr) / 2;
      L[i] += (mid + (yl - mid) * width) * g; R[i] += (mid + (yr - mid) * width) * g;
    }
  }

  // Freeverb mit Predelay, Low-/High-Cut und Breite
  function reverb(L, R, sr, o) {
    const combs = [1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617], alls = [556, 441, 341, 225];
    const fb = 0.7 + o.size * 0.28, d1 = o.damp * 0.4, n = L.length;
    const pre = Math.round(sr * or(o.predelay, 0) / 1000);
    const input = new Float32Array(n);
    for (let i = pre; i < n; i++) input[i] = (L[i - pre] + R[i - pre]) * 0.015;
    const wets = [0, 1].map(ch => {
      let wet = new Float32Array(n);
      for (const len of combs) {
        const buf = new Float32Array(Math.round((len + ch * 23) * sr / 44100)); let p = 0, st = 0;
        for (let i = 0; i < n; i++) { const v = buf[p]; st = v * (1 - d1) + st * d1; buf[p] = input[i] + st * fb; wet[i] += v; if (++p === buf.length) p = 0; }
      }
      for (const len of alls) {
        const buf = new Float32Array(Math.round((len + ch * 23) * sr / 44100)); let p = 0;
        for (let i = 0; i < n; i++) { const v = buf[p], u = wet[i]; wet[i] = v - u; buf[p] = u + v * 0.5; if (++p === buf.length) p = 0; }
      }
      if (or(o.locut, 20) > 25) wet = onepole(wet, sr, o.locut, true);
      if (or(o.hicut, 16000) < 15900) wet = onepole(wet, sr, o.hicut);
      return wet;
    });
    const width = or(o.width, 1), g = o.mix * 2.2;
    for (let i = 0; i < n; i++) {
      const mid = (wets[0][i] + wets[1][i]) / 2;
      L[i] += (mid + (wets[0][i] - mid) * width) * g; R[i] += (mid + (wets[1][i] - mid) * width) * g;
    }
  }

  // Granulator. x ist mit Periode n periodisch; die Koerner laufen am Loop-Ende wieder an den Anfang
  const SCALES = { free:null, oct:[0], fifth:[0, 7], minor:[0, 2, 3, 5, 7, 8, 10], major:[0, 2, 4, 5, 7, 9, 11] };
  function granulator(x, sr, o, beat, n) {
    const L = new Float32Array(n), R = new Float32Array(n);
    let seed = (Math.round(o.seed || 1) % 2147483646) + 1;
    const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
    for (let i = 0; i < 3; i++) rnd();
    const size = Math.max(64, Math.round(sr * o.size / 1000)), sync = +o.sync || 0;
    const hop = Math.max(32, Math.round(sync ? beat * sync * sr : sr / o.density));
    const scale = SCALES[o.scale], bar = beat * 4 * sr;
    const snap = semi => {
      if (!scale) return semi;
      let best = 0, d = 1e9;
      for (let oct = -4; oct <= 4; oct++) for (const v of scale) { const c = oct * 12 + v; if (Math.abs(c - semi) < d) { d = Math.abs(c - semi); best = c; } }
      return best;
    };
    const norm = 1 / Math.sqrt(Math.max(1, size / hop * .6));
    for (let t = 0; t < n; t += hop) {
      const jitter = (rnd() - .5) * 2 * o.spray, semi = o.pitch + snap((rnd() - .5) * 2 * o.pitchRand);
      const rev = rnd() < o.reverse, pan = (rnd() - .5) * o.spread;
      const rate = Math.pow(2, semi / 12) * (rev ? -1 : 1);
      let start = o.mode === 'freeze' ? o.position * n + jitter * bar * .25
        : o.mode === 'scan' ? o.position * n + t * o.scan + jitter * bar * .25
        : t - o.position * bar - Math.abs(jitter) * bar * .5;
      if (rev) start += size * Math.abs(rate);
      const gl = Math.cos((pan + .5) * Math.PI / 2) * 1.414 * norm, gr = Math.sin((pan + .5) * Math.PI / 2) * 1.414 * norm;
      for (let k = 0; k < size; k++) {
        const u = k / size;
        const w = o.shape === 'tri' ? 1 - Math.abs(2 * u - 1) : o.shape === 'perc' ? Math.min(1, u * 40) * Math.pow(1 - u, 2.5)
          : o.shape === 'square' ? Math.min(1, u * 25, (1 - u) * 25) : .5 - .5 * Math.cos(2 * Math.PI * u);
        let q = (start + k * rate) % n; if (q < 0) q += n;
        const j = Math.floor(q), f = q - j, v = (x[j] * (1 - f) + x[(j + 1) % n] * f) * w, at = (t + k) % n;
        L[at] += v * gl; R[at] += v * gr;
      }
    }
    return [L, R];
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
      if (c.len) { // Block im Raster gestaucht/gedehnt: Laenge anpassen, Tonhoehe bleibt
        const want = Math.max(64, Math.round(c.len * st)), fit = new Float32Array(want);
        fit.set(stretch(seg, clamp(want / seg.length, .125, 8), sr).subarray(0, want));
        seg = fit;
      }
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
    if (fx.drive.on) x = drive(x, sr, fx.drive);
    if (fx.crush.on) x = crush(x, fx.crush);
    const beat = 60 / bpm;
    if (fx.filter.on) x = filter(x, sr, fx.filter, beat, n);
    const L = x, R = x.slice();
    if (fx.grain && fx.grain.on && fx.grain.mix > 0) {
      const g = granulator(L, sr, fx.grain, beat, n), m = fx.grain.mix;
      [L, R].forEach((c, ch) => { for (let i = 0; i < c.length; i++) c[i] = c[i] * (1 - m) + g[ch][i % n] * m; });
    }
    if (fx.chorus.on) chorus(L, R, sr, fx.chorus);
    for (const [key, mode] of [['delay', 'digital'], ['pingpong', 'pingpong'], ['tape', 'tape']]) {
      const d = fx[key]; if (d.on && d.mix > 0) delay(L, R, sr, mode, beat * d.div, d);
    }
    if (fx.reverb.on && fx.reverb.mix > 0) reverb(L, R, sr, fx.reverb);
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

  return { clamp, resample, stretch, pitchSpeed, biquad, vocoder, granulator, filter, drive, crush, delay, reverb, chorus, trim, wordMarkers, onsets, stepSamples, loopSamples, renderDry, renderLoop, wav, CHORDS };
})();
if (typeof module !== 'undefined') module.exports = DSP;
