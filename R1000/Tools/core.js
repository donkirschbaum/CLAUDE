// WASM wrapper, used by the page, the audio thread and the tools
class Kern{constructor(mod,sr){const wasi=new Proxy({},{get:()=>()=>0});this.i=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:wasi,env:wasi});this.x=this.i.exports;if(this.x._initialize)this.x._initialize();this.x.init(sr);this.sr=sr;this.np=0}
 f(p,n){return new Float32Array(this.x.memory.buffer,p,n)}u(p,n){return new Uint8Array(this.x.memory.buffer,p,n)}
 get P(){return this.f(this.x.params(),this.np||600)}get S(){return this.u(this.x.mem(),this.x.memsize())}
 run(L,R,n){this.x.run(n);L.set(this.f(this.x.outl(),n));R.set(this.f(this.x.outr(),n))}
 meters(){return this.f(this.x.meters(),64).slice()}
 text(p){const b=new Uint8Array(this.x.memory.buffer);let e=p,s='';while(b[e])s+=String.fromCharCode(b[e++]);return s}
 table(){const [a,b,c,d]=this.text(this.x.desc()).split('#\n'),row=l=>{const q=l.split('\t');return{id:q[0],sec:q[1],name:q[2],lo:+q[3],hi:+q[4],def:+q[5],kind:+q[6],opt:q[7].includes('|')?q[7].split('|'):null,unit:q[7].includes('|')?'':q[7]}},rows=s=>s.trim().split('\n').map(row);return{t:rows(a),m:rows(b),fac:c.trim().split('\n').map(l=>{const q=l.split('\t');return{cat:q[0],name:q[1]}}),def:d.trim().split(' ').map(Number)}}
 sample(t,s){if(!s){this.x.alloc(t,0,1);this.x.commit(t,48000);return}const n=s.l.length;const p=this.x.alloc(t,n,s.r?2:1);this.f(p,n).set(s.l);if(s.r)this.f(this.x.allocr(t),n).set(s.r);this.x.commit(t,s.sr)}
 factory(i){const p=this.x.fac(i);return{l:this.f(p,this.x.facn()).slice(),r:null,sr:48000}}
 morph(v){if(v)this.f(this.x.target(),v.length).set(v);this.x.settarget(v?1:0)}
 result(){const n=this.x.rlen();return{l:this.f(this.x.rl(),n).slice(),r:this.f(this.x.rr(),n).slice()}}
 midi(o){const p=this.x.rmidi(o);return this.u(p,this.x.rmidin()).slice()}}
