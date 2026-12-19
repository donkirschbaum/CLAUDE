import {readFileSync} from 'node:fs';
import * as S from '../shared/spec.mjs';
export const boot=(sr=48000)=>{const m=new WebAssembly.Instance(new WebAssembly.Module(Buffer.from(readFileSync(new URL('../dist/index.html',import.meta.url),'utf8').match(/WASM64="([^"]+)/)[1],'base64'))).exports;m._initialize();m.init(sr);
 const P=()=>new Float32Array(m.memory.buffer,m.params(),S.NP);
 const set=(t,id,v)=>P()[t*S.NT+S.TP.findIndex(p=>p.id===id)]=v, g=(id,v)=>P()[S.TRACKS*S.NT+S.GP.findIndex(p=>p.id===id)]=v;
 const render=(n,stems=0)=>{const o=Array.from({length:stems?16:2},()=>new Float32Array(n));for(let i=0;i<n;i+=512){const k=Math.min(512,n-i);m.render(k,stems);o.forEach((c,j)=>c.set(new Float32Array(m.memory.buffer,m.output()+j*4096,k),i))}return o};
 const engine=(t,name)=>{set(t,'engine',Object.keys(S.ENGINES).indexOf(name));for(const[k,v]of Object.entries(S.engineParams(name)))set(t,k,v)};
 return{m,P,set,g,render,engine}};
export const spec=(x,N=16384)=>{const re=new Float64Array(N),im=new Float64Array(N);for(let i=0;i<Math.min(N,x.length);i++)re[i]=x[i]*(.5+.5*Math.cos(Math.PI*i/N));for(let i=1,j=0;i<N;i++){let b=N>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j){[re[i],re[j]]=[re[j],re[i]];[im[i],im[j]]=[im[j],im[i]]}}
 for(let l=2;l<=N;l<<=1)for(let i=0;i<N;i+=l)for(let k=0;k<l/2;k++){const a=-2*Math.PI*k/l,c=Math.cos(a),s=Math.sin(a),p=i+k,q=p+l/2,r=re[q]*c-im[q]*s,t=re[q]*s+im[q]*c;re[q]=re[p]-r;im[q]=im[p]-t;re[p]+=r;im[p]+=t}return re.slice(0,N/2).map((r,i)=>Math.hypot(r,im[i]))};
