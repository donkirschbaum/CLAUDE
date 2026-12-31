// Gleicht die Pegel der vorhandenen Auswahl neu an und ersetzt Klaenge, die in einer Spielart fast stumm sind
const fs=require('fs'),path=require('path'),Gen=require('./gen.js'),Kern=new Function(fs.readFileSync(path.join(__dirname,'core.js'),'utf8')+';return Kern')();
const k=new Kern(new WebAssembly.Module(fs.readFileSync(process.argv[2])),48000),par=k.desc().par,ids=par.map(p=>p.id),B=require('./presets.json');let ch=0,re=0,extra=5000;
for(const c in B)for(const e of B[c])for(let z=0,l=e[1]/1000;z<12;z++){const o=Gen.make(par,c,e[0]);o.v.level=l;const m=Gen.measure2(k,ids,o),r=Math.max(m.key,m.play);if(m.key<.008||m.play<.008){if(z<3&&r<.05){l=Math.min(1,l*2);continue}e[0]=extra++;l=.4;re++;z=0;continue}if((r>.11&&r<.23)||z>5){if(Math.round(l*1000)!==e[1])ch++;e[1]=Math.round(l*1000);break}l=Math.max(.03,Math.min(1,l*Math.sqrt(Math.max(.2,Math.min(4,.165/r)))))}
fs.writeFileSync(path.join(__dirname,'presets.json'),JSON.stringify(B));console.log(ch,'Pegel angepasst,',re,'ersetzt');
