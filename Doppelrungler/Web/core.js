// Huelle um den WebAssembly-Klangkern. Laeuft im AudioWorklet, auf der Seite und in Node.
class Kern {
  constructor(module, sampleRate) {
    const imports = {};
    for (const i of WebAssembly.Module.imports(module)) (imports[i.module] = imports[i.module] || {})[i.name] = () => 0;
    this.x = new WebAssembly.Instance(module, imports).exports;
    if (this.x._initialize) this.x._initialize();
    this.x.init(sampleRate);
  }
  floats(ptr, n) { return new Float32Array(this.x.memory.buffer, ptr, n); }
  table() {
    let p = this.x.desc(), s = ''; const b = new Uint8Array(this.x.memory.buffer); // erst danach lesen, der Speicher kann wachsen
    for (; b[p]; p++) s += String.fromCharCode(b[p]);
    return s.trim().split('\n').map(l => { const [id, name, lo, hi, def, kind, opt] = l.split('\t'); return { id, name, lo: +lo, hi: +hi, def: +def, pick: kind === '1', opt: opt ? opt.split('|') : [] }; });
  }
  load(values, cables) { values.forEach((v, i) => this.x.set(i, v)); cables.forEach((m, i) => this.x.patch(i, m)); }
  message(m) {
    if (m.t === 'set') this.x.set(m.i, m.v);
    else if (m.t === 'all') this.load(m.v, m.c);
    else if (m.t === 'patch') m.c.forEach((c, i) => this.x.patch(i, c));
    else if (m.t === 'note') this.x.note(m.n, m.v);
  }
  run(L, R) { const n = L.length; this.x.run(n); L.set(this.floats(this.x.outl(), n)); R.set(this.floats(this.x.outr(), n)); }
  meters() { return Array.from(this.floats(this.x.meters(), 136)); }
}
