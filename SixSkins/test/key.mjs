// Root following: an A sample with Key on and root D must play at D; global tune moves it on top
import {boot,spec} from './host.mjs';
const f0=x=>{const s=spec(x,32768);let m=0;s.forEach((v,i)=>{if(v>s[m])m=i});return m*48000/32768};
for(const[key,root,gt]of[[0,2,0],[1,2,0],[1,0,0],[1,7,-12],[1,9,12]]){const h=boot();h.engine(0,'Sampler');h.set(0,'a_human',0);const N=96000,p=h.m.alloc(N*4);new Float32Array(h.m.memory.buffer,p,N).forEach((_,i,a)=>a[i]=Math.sin(2*Math.PI*220*i/48000)*.5);h.m.sample(0,p,N,1,48000,57);h.g('keyon',key);h.g('root',root);h.g('gtune',gt);h.m.trigger(0,.9,0,0);const f=f0(h.render(32768,1)[2]);console.log({key,root,gt},f.toFixed(1)+' Hz','note',(69+12*Math.log2(f/440)).toFixed(2))}
const h=boot();h.engine(0,'Conga');h.set(0,'a_human',0);h.set(0,'m_bend',0);for(const g of[-24,0,24]){h.g('gtune',g);h.m.reset();h.m.trigger(0,.9,0,0);console.log('conga tune',g,f0(h.render(32768,1)[2]).toFixed(1))}
