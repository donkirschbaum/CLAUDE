import {boot,spec} from './host.mjs';import * as S from '../shared/spec.mjs';
const sr=48000;let bad=0;
for(const n of Object.keys(S.ENGINES).slice(0,-1)){const row=[];for(const st of [0,1,2,3]){const h=boot();h.g('glue',0);h.g('sat',0);h.set(0,'srev',0);h.engine(0,n);h.set(0,'a_human',0);h.m.trigger(0,.8,0,st);
 const o=h.render(sr*2,1),x=o[2],y=o[3];let pk=0,e=0;for(let i=0;i<x.length;i++){if(!isFinite(x[i]))bad++;pk=Math.max(pk,Math.abs(x[i]),Math.abs(y[i]));e+=x[i]*x[i]}
 let c=0,t=x.length;for(let i=0;i<x.length;i++){c+=x[i]*x[i];if(c>e*.95){t=i;break}}const sp=spec(x);let a=0,b=0,mx=0;sp.forEach((v,i)=>{a+=v*v*i;b+=v*v;if(v>sp[mx])mx=i});const hz=sr/16384;
 let loud=0;for(let i=0;i<4800;i++)loud+=x[i]*x[i];
 row.push(`${pk.toFixed(2)}/${(10*Math.log10(loud/4800)).toFixed(0)}dB f${Math.round(mx*hz)} c${Math.round(a/b*hz)} ${Math.round(t/48)}ms`)}console.log(n.padEnd(13),row.join(' | '))}
console.log('nonfinite',bad);
const h=boot();Object.keys(S.ENGINES).slice(0,6).forEach((n,t)=>{h.engine(t,n);for(const e of[1,2,3])h.set(t,`e${e}t`,[7,12,11][e-1])});const u=new Uint32Array(h.m.memory.buffer,h.m.steps(),384);for(let i=0;i<384;i++)u[i]|=1;h.m.play(1,0);const t0=performance.now();h.render(sr*10,1);console.log('cpu realtime %',((performance.now()-t0)/100).toFixed(1));
