import {boot} from './host.mjs';import * as S from '../shared/spec.mjs';import * as P from '../shared/presets.mjs';
let bad=0,lev=[],clip=0,quiet=[];const names=new Set();
for(const list of[P.GLOBAL_PRESETS,P.SEQ_PRESETS]){const u=new Set(list.map(p=>p.name));console.log('count',list.length,'unique names',u.size)}
const sig=new Set();
for(const q of P.GLOBAL_PRESETS){const pr=P.globalPreset(q.i,q.k),h=boot();for(const[k,v]of Object.entries(pr.g)){if(!S.GP.find(p=>p.id===k)||!isFinite(v))throw Error(q.name+k);h.g(k,v)}
 pr.tr.forEach((t,n)=>{h.engine(n,t.engine);for(const[k,v]of Object.entries(t.p)){if(!S.TP.find(p=>p.id===k)||!isFinite(v))throw Error(q.name+k+v);h.set(n,k,v)}for(const k of S.SEQ_IDS)h.set(n,k,t[k]);const u=new Uint32Array(h.m.memory.buffer,h.m.steps()+n*256,64);t.steps.forEach((s,i)=>u[i]=s);if(t.steps.length!==t.len)throw Error('len '+q.name+n)});
 sig.add(JSON.stringify(pr.tr.map(t=>t.p)));
 h.m.play(1,0);const o=h.render(48000*4,1);let e=0,p=0;for(const v of o[0]){if(!isFinite(v))bad++;e+=v*v;p=Math.max(p,Math.abs(v))}const d=10*Math.log10(e/o[0].length);lev.push(d);if(d>-11||d<-21)quiet.push(q.name+d.toFixed(0)+'['+[0,1,2,3,4,5].map(t=>(10*Math.log10(o[2+t*2].reduce((a,v)=>a+v*v,0)/192000)).toFixed(0)+pr.tr[t].engine+pr.tr[t].p.e1t).join()+','+(10*Math.log10(o[14].reduce((a,v)=>a+v*v,0)/192000)).toFixed(0)+']\n');if(d<-36)quiet.push(q.name+d.toFixed(0));if(p>.96)clip++;
 for(let t=0;t<6;t++){let e=0;for(const v of o[2+t*2])e+=v*v;if(e<1e-3)quiet.push(`${q.name} t${t+1} silent`)}}
lev.sort((a,b)=>a-b);console.log({bad,clip,distinctSounds:sig.size,min:lev[0],med:lev[100],max:lev[199]});console.log(quiet.join(', '));
const sq=new Set(P.SEQ_PRESETS.map(q=>JSON.stringify(P.seqPreset(q.i,q.k).tr)));console.log('distinct sequences',sq.size);
if(bad||clip||sig.size!==200||sq.size!==200)process.exit(1);
