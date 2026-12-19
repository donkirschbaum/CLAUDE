// Measures each engine at a medium-strong open stroke and writes the trims back into shared/spec.mjs
import {boot} from './host.mjs';import * as S from '../shared/spec.mjs';import {readFileSync,writeFileSync} from 'node:fs';
const T={};for(const n of Object.keys(S.ENGINES).slice(0,-1)){const h=boot();h.engine(0,n);h.set(0,'a_gain',0);h.set(0,'a_human',0);h.set(0,'srev',0);h.m.trigger(0,.8,0,0);const o=h.render(24000,1),x=o[2];let p=0,e=0;for(let i=0;i<x.length;i++){p=Math.max(p,Math.abs(x[i]));if(i<4800)e+=x[i]**2}
const r=10*Math.log10(e/4800),role=S.ENGINES[n].role,tgt=[-13,-15,-16,-20,-21,-24][role];T[n]=+Math.min(tgt-r,20*Math.log10([.85,.8,.75,.6,.5,.45][role]/p)).toFixed(1)}
const f=new URL('../shared/spec.mjs',import.meta.url);writeFileSync(f,readFileSync(f,'utf8').replace(/export const TRIM = .*;/,'export const TRIM = '+JSON.stringify(T)+';'));console.log(JSON.stringify(T));
