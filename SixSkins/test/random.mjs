import {boot} from './host.mjs';import * as S from '../shared/spec.mjs';import * as P from '../shared/presets.mjs';
let bad=0,sil={},hot=0;for(let k=0;k<600;k++){const n=Object.keys(S.ENGINES)[k%29],h=boot();h.engine(0,n);for(const[a,b]of Object.entries(P.randomSound(n)))h.set(0,a,b);h.m.trigger(0,.9,0,k%4);const x=h.render(24000,1)[2];let p=0;for(const v of x){if(!isFinite(v))bad++;p=Math.max(p,Math.abs(v))}if(p<.02)sil[n]=(sil[n]??0)+1;if(p>4)hot++}console.log('random',{bad,hot,sil});
// timing: engine events vs the expected grid, swing, tempo
const h=boot();h.g('gamt',0);h.engine(0,'Clave');h.set(0,'a_human',0);const u=new Uint32Array(h.m.memory.buffer,h.m.steps(),64);for(let i=0;i<16;i++)u[i]=P.pack({...P.blank(),on:true});h.g('bpm',120);h.m.play(1,0);let t=[];for(let b=0;b<400;b++){h.m.render(512,0);const e=new Int32Array(h.m.memory.buffer,h.m.events(),h.m.event_count()*6);for(let i=0;i<e.length;i+=6)t.push(b*512+e[i+1])}
console.log('events',t.length,'max grid error (samples)',Math.max(...t.map((x,i)=>Math.abs(x-i*6000))));
if(bad||hot)process.exit(1);
