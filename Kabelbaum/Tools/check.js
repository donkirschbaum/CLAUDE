// Rendert alle Presets und 10 frische Zufallsracks je Stil und meldet Ausreisser. Aufruf: node check.js kern.wasm
const fs=require('fs');const {M}=require('./modules.js');globalThis.M=M;const G=require('./gen.js'),C=require('./core.js'),B=require('./presets.json');
const mod=new WebAssembly.Module(fs.readFileSync(process.argv[2])),k=new C.Kern(mod,48000),q=new C.Kern(mod,24000),db=x=>+(20*Math.log10(x)).toFixed(1);let bad=0;
const look=(P,t)=>{const bar=240/P.bpm,[L,R]=k.render(G.toText(P),bar*4,48000),m=C.measure(L.subarray(Math.floor(bar*48000)),R.subarray(Math.floor(bar*48000)),48000),ok=!m.bad&&Math.abs(db(m.rms)+14.4)<2.5&&m.pk<=1&&m.dc<.02&&m.lo<.98&&m.hi>.0015;if(!ok){bad++;console.log('AUFFAELLIG',t,db(m.rms),'dB',m)}return db(m.rms)};
for(const s in B){const a=B[s].map(([n,seed,w,v])=>{const P=G.generate(s,seed,w);P.mods.find(m=>m.k==='summe').p[36]=v;return look(P,s+' '+n)}),z=[];let weg=0;
 for(let i=0;z.length<10&&i<40;i++){const P=G.generate(s,(i+1)*104729,[0,.35,.7,1][i%4]),bar=240/P.bpm,[L,R]=q.render(G.toText(P),bar*3,24000),n=Math.floor(bar*24000),m=C.measure(L.subarray(n),R.subarray(n),24000);if(m.bad||m.rms<.004||m.dc>.02||m.flux<.08||m.lo<.25||m.lo>.975){weg++;continue}const x=P.mods.find(o=>o.k==='summe');x.p[36]=Math.min(1,Math.max(.1,x.p[36]*Math.sqrt(C.TARGET/m.rms)));z.push(look(P,s+' Zufall '+i))}
 console.log(s,'Presets',a.length,'von',Math.min(...a),'bis',Math.max(...a),'dB; Zufall von',Math.min(...z),'bis',Math.max(...z),'dB, verworfen',weg)}
console.log(bad?bad+' auffaellig':'Alles in Ordnung');process.exit(bad?1:0);
