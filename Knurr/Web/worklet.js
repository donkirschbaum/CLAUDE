class Knurr extends AudioWorkletProcessor{
  constructor(o){ super(); const wasi=new Proxy({},{get:()=>()=>0});
    const inst=new WebAssembly.Instance(new WebAssembly.Module(o.processorOptions.wasm),{wasi_snapshot_preview1:wasi,env:wasi});
    const x=this.x=inst.exports; if(x._initialize)x._initialize(); x.k_init(sampleRate); this.c=0;
    this.port.onmessage=e=>{ const m=e.data; const b=x.memory.buffer;
      if(m.t==='p') new Float32Array(b,x.k_params(),x.k_np())[m.i]=m.v;
      else if(m.t==='all'){ new Float32Array(b,x.k_params(),x.k_np()).set(m.p); new Uint32Array(b,x.k_steps(),32).set(m.s); }
      else if(m.t==='s') new Uint32Array(b,x.k_steps(),32).set(m.s);
      else if(m.t==='on') x.k_on(m.n,m.v); else if(m.t==='off') x.k_off(m.n); else if(m.t==='panic') x.k_alloff(); }; }
  process(_,out){ const o=out[0],n=o[0].length,x=this.x; x.k_process(n); const b=x.memory.buffer; o[0].set(new Float32Array(b,x.k_l(),n)); if(o[1])o[1].set(new Float32Array(b,x.k_r(),n));
    if(++this.c%6===0){ const s=new Float32Array(b,x.k_state(),4); this.port.postMessage([s[0],s[1],s[2],s[3]]); } return true; } }
registerProcessor('knurr',Knurr);
