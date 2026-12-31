// Prueft alle Presets mit dem aktuellen Kern: Anzahl, Namen, Pegel. Und die Random-Knoepfe auf stumme Ergebnisse.
const G=require('./gen.js'),{open,codec}=require('./node.js'),k=open(process.argv[2]),tab=k.table(),C=codec(tab),B=require('./presets.json'),g=G.maker(tab,Math.random);let n=0,bad=0,lo=9,hi=0;const names=new Set(),snd=new Set();
const at=(v)=>{const m=G.measure(k,v,g.ix,4),f=v[g.ix.level]/.3;return{l:m.loud*f,p:m.pk*f}};
for(const[c,P]of B)for(const[t,b]of P){const v=C.dec(Buffer.from(b,'base64'));if(v.length!==g.N)throw Error(t);n++;names.add(t);snd.add(b);const{l,p}=at(v);lo=Math.min(lo,l);hi=Math.max(hi,l);if(l<.02||p>1.1){bad++;console.log('Pegel',c,t,l.toFixed(3),p.toFixed(2))}}
console.log(n,'Presets,',names.size,'Namen,',snd.size,'verschieden, Lautheit',lo.toFixed(3),'bis',hi.toFixed(3));
let q=0;const T=300;for(let i=0;i<T;i++){const c=G.CATS[i%16];if(G.measure(k,g.make(c),g.ix,3).loud<.008)q++}console.log('Master Random leise vor Kontrolle:',q,'von',T);
const all=B.flatMap(c=>c[1]);let z={};for(const s of['mod','osc','gate','env','cyc','xlfo','seq','route','fxA','fxB'])for(let i=0;i<40;i++){const v=g.part(C.dec(Buffer.from(all[Math.random()*n|0][1],'base64')),s);if(at(v).l<.008)z[s]=(z[s]||0)+1}console.log('Sektions-Random leise (von je 40):',JSON.stringify(z));
if(names.size!==n||snd.size!==n||bad>n*.01)process.exit(1);
