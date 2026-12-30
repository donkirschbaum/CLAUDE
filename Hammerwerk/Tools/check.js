// Rendert alle Werksklaenge und Kits, misst Pegel und schreibt levels.json. Aufruf: node Tools/check.js hammerwerk.wasm [schreiben]
const fs=require('fs'),B=require('./bank.js');const w=fs.readFileSync(process.argv[2]);const wr=process.argv[3]==='schreiben';const old=fs.existsSync(__dirname+'/levels.json')?JSON.parse(fs.readFileSync(__dirname+'/levels.json')):null;
const stub=new Proxy({},{get:()=>()=>0});const mod=new WebAssembly.Module(w);const mk=()=>{const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:stub}).exports;e._initialize&&e._initialize();e.init(48000);return e;};
let e=mk();const F=(p,n)=>new Float32Array(e.memory.buffer,p,n);
function load(k,q){F(e.params(),B.NP).set(k.p);const P=k.pats[q];new Uint32Array(e.memory.buffer,e.steps(0),832).set(P.s);new Uint8Array(e.memory.buffer,e.lens(0),13).set(P.l);new Uint8Array(e.memory.buffer,e.spds(0),13).set(P.r);const L=F(e.lockbuf(),P.k.length*3);P.k.forEach((x,i)=>L.set(x,i*3));e.pend(0,P.m,P.k.length);}
function run(sec){const N=sec*48000/480|0;let pk=0,s=0,win=[],nan=false,x=0;for(let i=0;i<N;i++){e.run(480);const a=F(e.outl(),480),b=F(e.outr(),480);let q=0;for(let j=0;j<480;j++){const v=(a[j]+b[j])*.5;pk=Math.max(pk,Math.abs(a[j]),Math.abs(b[j]));q+=v*v;}if(!(q>=0))nan=true;win.push(q/480);}return{pk,nan,win,rms:Math.sqrt(win.reduce((a,b)=>a+b,0)/win.length)};}
module.exports={mk,B};
if(require.main===module){let bad=0;
 {const d=B.TPAR.map(x=>x[4]),lo=[];const M=B.MPAR.map(x=>x[4]);M[B.MI.dst]=0;M[B.MI.cmx]=0;B.SOUNDS.forEach((s,i)=>{const p=F(e.params(),B.NP);for(let t=0;t<12;t++)p.set(d,t*B.NT);p.set(M,12*B.NT);p.set(B.sound(i),0);e.panic();e.play(0,1,0);const r=run(.35);if(r.nan||r.pk<.04||r.pk>.99){bad++;lo.push(s.n+' '+B.MACHINES[s.m][0]+' '+r.pk.toFixed(3));}});console.log(B.SOUNDS.length,'Klaenge, auffaellig:',lo.length,lo.slice(0,20).join(' | '));}
 const lev=[],odd=[];let seen=new Set(),nl=0;
 for(let i=0;i<B.NKIT;i++){const k=B.kit(i,wr?null:old);const key=JSON.stringify(k.pats[0].s);seen.add(key);nl=Math.max(nl,...k.pats.map(p=>p.k.length));if(k.p.some(x=>!isFinite(x))){odd.push(i+' NaN');bad++;}e.panic();load(k,0);e.ctl(1,0,0,0);const r=run(6);e.ctl(0,0,0,0);const l=20*Math.log10(r.rms);lev.push(l);if(r.nan||l<-40){bad++;odd.push(i+' '+l.toFixed(1));}}
 const s=[...lev].sort((a,b)=>a-b);console.log(B.NKIT,'Kits, verschieden:',seen.size,'RMS min/median/max',s[0].toFixed(1),s[s.length>>1].toFixed(1),s[s.length-1].toFixed(1),'dB, Locks max',nl,odd.join(' | '));
 if(wr){const g=lev.map(l=>Math.round(100*Math.min(1.78,Math.max(.25,10**((-15-l)/20)))));fs.writeFileSync(__dirname+'/levels.json',JSON.stringify(g));console.log('levels.json geschrieben',Math.min(...g),Math.max(...g));}
 process.exit(bad?1:0);}
