// Misst jedes gespeicherte Preset mit seinem Pegel nach
const fs=require('fs'),path=require('path'),Gen=require('./gen.js'),Kern=new Function(fs.readFileSync(path.join(__dirname,'core.js'),'utf8')+';return Kern')();
const k=new Kern(new WebAssembly.Module(fs.readFileSync(process.argv[2])),48000),par=k.desc().par,ids=par.map(p=>p.id),B=require('./presets.json'),L=new Float32Array(512),R=new Float32Array(512);let n=0,bad=0,lo=9,hi=0,names=new Set();
for(const c in B)for(const[s,l,nm]of B[c]){const o=Gen.make(par,c,s);o.v.level=l/1000;names.add(nm);const m=Gen.measure2(k,ids,o),r=Math.max(m.key,m.play);n++;lo=Math.min(lo,r);hi=Math.max(hi,r);if(!(r>.02)||!(r<.4)||!(m.key>.004)||!(m.play>.004)){bad++;console.log('auffaellig',c,nm,m.key.toFixed(4),m.play.toFixed(4))}}
console.log(n,'Presets,',names.size,'Namen, RMS',lo.toFixed(3),'bis',hi.toFixed(3),bad,'auffaellig');process.exit(bad>0||names.size!==n?1:0);
