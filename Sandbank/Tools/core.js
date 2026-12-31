// Huelle um den Klangkern (WebAssembly) - laeuft im Browser, im AudioWorklet und in Node
class Kern{
 constructor(mod,sr){const f=()=>0,w=new Proxy({},{get:()=>f}),x=this.x=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:w,env:w}).exports;if(x._initialize)x._initialize();x.init(sr);this.n=x.count()}
 f(p,n){return new Float32Array(this.x.memory.buffer,p,n)}
 set(i,v){this.x.set(i,v)} all(v){for(let i=0;i<this.n;i++)this.x.set(i,v[i])}
 pat(d){const x=this.x;for(let i=0;i<d.length;i++)x.put(i,d[i])}
 run(L,R,n,a,b){const x=this.x;if(a){this.f(x.inl(),n).set(a);this.f(x.inr(),n).set(b||a)}x.useIn(a?1:0);x.run(n);L.set(this.f(x.outl(),n));R.set(this.f(x.outr(),n))}
 meters(){return this.f(this.x.meters(),172).slice()}
 desc(){const x=this.x,p=x.desc(),m=new Uint8Array(x.memory.buffer);let e=p;while(m[e])e++;const[a,w,t]=new TextDecoder().decode(m.slice(p,e)).split('#').length>3?(s=>{const j=s.lastIndexOf('#'),i=s.lastIndexOf('#',j-1);return[s.slice(0,i),s.slice(i+1,j),s.slice(j+1)]})(new TextDecoder().decode(m.slice(p,e))):['','',''];
  return{par:a.trim().split('\n').map(l=>{const[id,sec,name,lo,hi,def,kind,opt]=l.split('\t');return{id,sec,name,lo:+lo,hi:+hi,def:+def,kind:+kind,opt}}),waves:w.split('|').slice(0,-1),types:t.split('|').slice(0,-1)}}
}
