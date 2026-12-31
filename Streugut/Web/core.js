// Klangkern-Huelle: laeuft im AudioWorklet, im Hauptthread und in Node
class Core {
  constructor(mod, rate, maxGrains) {
    const imp = {};
    for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] = imp[i.module] || {})[i.name] = () => 0;
    const x = this.x = new WebAssembly.Instance(mod, imp).exports;
    if (x._initialize) x._initialize();
    x.init(rate, maxGrains);
    this.rate = rate;
  }
  floats(ptr, n) { return new Float32Array(this.x.memory.buffer, ptr, n); }
  spec() {
    const n = this.x.spec(), b = new Uint8Array(this.x.memory.buffer, this.x.text_ptr(), n);
    let s = ''; for (const c of b) s += String.fromCharCode(c);
    const [p, names] = s.split('|{').length > 1 ? [s, ''] : [s.slice(0, s.lastIndexOf(']') + 1), s.slice(s.lastIndexOf(']') + 2)];
    return { params: JSON.parse(p), sources: names.split(';') };
  }
  source(i) { const p = this.x.source(i); return this.floats(p, this.x.source_len()).slice(); }
  useSource(i) { this.x.source(i); this.x.commit(44100); }
  sample(data, rate) { const p = this.x.alloc(data.length); this.floats(p, data.length).set(data); this.x.commit(rate); }
  msg(m) {
    const x = this.x;
    switch (m.t) {
      case 'p': x.set(m.i, m.v); break;
      case 'all': m.v.forEach((v, i) => x.set(i, v)); break;
      case 'n': x.note(m.k, m.v); break;
      case 'bend': x.bend(m.v); break;
      case 'wheel': x.wheel(m.v); break;
      case 'sus': x.sustain(m.v); break;
      case 'panic': x.panic(); break;
      case 'clock': x.transport(m.on, m.play, m.ppq, m.bpm); break;
      case 'buf': this.sample(m.data, m.rate); break;
    }
  }
  run(l, r) {
    for (let i = 0; i < l.length; i += 1024) {
      const n = Math.min(1024, l.length - i); this.x.process(n);
      l.set(this.floats(this.x.left(), n), i); r.set(this.floats(this.x.right(), n), i);
    }
  }
  view() { const n = this.x.view(); return this.floats(this.x.view_ptr(), n).slice(); }
}
