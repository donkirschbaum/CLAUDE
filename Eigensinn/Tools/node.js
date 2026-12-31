// Klangkern in Node laden
const fs=require('fs'),path=require('path');const Kern=new Function(fs.readFileSync(path.join(__dirname,'core.js'),'utf8')+';return Kern')();
const codec=(tab)=>{const n=(p,v)=>p?(p.kind===2?Math.log(v/p.lo)/Math.log(p.hi/p.lo):(v-p.lo)/(p.hi-p.lo)):(v+1)/2,d=(p,x)=>p?(p.kind===2?p.lo*(p.hi/p.lo)**x:p.lo+(p.hi-p.lo)*x):x*2-1;const N=tab.length+60;
 return{enc:v=>Buffer.from(Array.from({length:N},(_,i)=>Math.round(Math.max(0,Math.min(1,n(tab[i],v[i])))*200))),dec:b=>Float32Array.from({length:N},(_,i)=>{const x=d(tab[i],b[i]/200);return tab[i]&&(tab[i].kind===1||tab[i].kind===3)?Math.round(x):x})}};
module.exports={open:f=>new Kern(new WebAssembly.Module(fs.readFileSync(f)),24000),codec};
