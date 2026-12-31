// Klangkern als WebAssembly plus Parametertabelle
class Kern{constructor(mod,sr){const w=()=>0;this.x=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>w})}).exports;if(this.x._initialize)this.x._initialize();this.x.init(sr);this.L=this.x.outl();this.R=this.x.outr();this.n=this.x.count()}
 f(p,n){return new Float32Array(this.x.memory.buffer,p,n)}
 load(v){for(let i=0;i<this.n;i++)this.x.set(i,v[i])}
 run(l,r,n){this.x.run(n);l.set(this.f(this.L,n));r.set(this.f(this.R,n))}
 // Sequenz als nahtlose Schleife rendern: zweiter Durchlauf enthaelt die Ausklaenge
 loop(v,bars,sr){this.x.init(sr);this.load(v);this.x.play(0);this.x.kill();this.x.play(1);const n=Math.round(240/v[this.bpmAt]*bars*sr),L=new Float32Array(n),R=new Float32Array(n);this.x.host(0,v[this.bpmAt]);for(let i=0;i<2*n;){const m=Math.min(480,2*n-i,i<n?n-i:2*n);this.x.run(m);if(i>=n){L.set(this.f(this.L,m),i-n);R.set(this.f(this.R,m),i-n)}i+=m}this.x.play(0);this.x.host(-1,0);return{L,R,sr}}
 meters(){return Array.from(this.f(this.x.meters(),136))}
 table(){const a=this.x.desc(),u=new Uint8Array(this.x.memory.buffer);let e=a,s='';while(u[e])s+=String.fromCharCode(u[e++]);return s.trim().split('\n').map((q,i)=>{const[id,sec,name,lo,hi,def,kind,opt]=q.split('\t');return{i,id,sec,name,lo:+lo,hi:+hi,def:+def,kind:+kind,opt:+kind===3?opt.split('|'):null,unit:opt}})}}
