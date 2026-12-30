// Patch-Generator: baut aus Stil und Startzahl ein komplettes, verkabeltes Rack.
// Patch: {bpm, mods:[{id,k,x,y,p:[]}], cables:[[om,oj,im,ij]], slots:[[mid,pid]|null]}
if(typeof require!=='undefined'&&typeof M==='undefined')globalThis.M=require('./modules.js').M;
var STYLES={house:'House',dub:'Dub',techno:'Techno',techhouse:'Tech House',tribal:'Tribal',rominimal:'Rominimal'};
const SLOTS=['Kick level','Bass fold','Bass decay','Hats level','Chord filter','Echo feedback','Reverb return','Drive'];
const _='................';
// Weitere Genres: Grundstil plus Abweichungen. mul: Pegel je Kanal (Kick, Bass, Hats, Clap, Perc, Tom, Akkord, Extra)
const GENRES={
 deephouse:{name:'Deep House',base:'house',bpm:[118,123],swing:[.15,.35],chords:1,rhy:['..x..o....x.....','x.....x...o.....','...x......x..o..'],voic:[[0,3,7,14],[3,7,10,14],[0,7,10,15]],f0:[450,1100],hall:[.5,.7],mul:[.95,1.05,.9,.85,.9,.8,1.08,1]},
 proghouse:{name:'Progressive House',base:'house',bpm:[122,126],swing:[0,.08],chords:1,rhy:['x..x..x..x..x.x.','x.x.x.x.x.x.x.x.','..x..x..x..x..x.'],bass:['..o...o...o...o.','.oo..oo..oo..oo.','o..o..o..o..o.o.'],hall:[.55,.75],echo:[3,.5],mul:[1,1,1,.9,.8,.6,1.05,1]},
 afro:{name:'Afro House',base:'tribal',bpm:[119,123],chords:.6,rhy:['..x.......x.....','...x..x.........'],ch:['ooxoooxoooxoooxo','x.oxx.oxx.oxx.ox'],bass:['..o..o....o..o..','o.....o...o.....'],hall:[.45,.6],mul:[1,1.05,1,.8,1.05,1,1.1,1]},
 amapiano:{name:'Amapiano',base:'tribal',bpm:[110,114],swing:[.18,.35],chords:1,kick:['x...x...x...x...','x.......x.......'],ch:['x.xxx.xxx.xxx.xx','xoxxxoxxxoxxxoxx'],rhy:['x.........x.....','....x.....x.....'],bass:['...o..oo...o..o.','..o..o...oo..o.o','...oo..o..o...oo'],deg:[0,0,3,7,10,12],hub:1,d2:[.12,.3],mul:[.88,1.2,.95,.75,.95,.8,.95,1]},
 acid:{name:'Acid',base:'techhouse',bpm:[124,132],swing:[.05,.2],chords:0,acid:1,bass:['oooo.oooo.oo.ooo','o.oo.oo.ooo.oo.o','oo.ooo.ooo.oo.oo'],deg:[0,0,0,3,10,12,12,1],clap:['....x.......x...'],mul:[1,1.12,1,.9,.6,.6,.5,.6]},
 minimal:{name:'Minimal',base:'rominimal',bpm:[125,129],swing:[.08,.22],chords:.3,ch:['..x...x...x...x.','..o..o.o..o..o.o'],mul:[1,1,.95,.95,1,.8,.9,1]},
 trance:{name:'Trance',base:'house',bpm:[134,140],swing:[0,.02],chords:1,saw:1,rhy:['x.xx.xx.x.xx.xx.','xoxxoxxoxxoxxoxx','x..x..x.x..x..x.'],kick:['x...x...x...x...'],bass:['..oo..oo..oo..oo','.ooo.ooo.ooo.ooo','..o...o...o...o.'],deg:[0],prog:[0,0,-4,-2],ch:['ooxoooxoooxoooxo'],clap:['....x.......x...'],hall:[.6,.78],echo:[3,.5],d2:[.1,.16],mul:[1,1,1,.95,.45,.4,1.1,.7]},
 psytrance:{name:'Psytrance',base:'techno',bpm:[142,147],swing:[0,0],chords:0,kick:['x...x...x...x...'],bass:['.ooo.ooo.ooo.ooo'],deg:[0],d2:[.07,.1],kd:[.14,.2],kh:[.75,.9],ch:['..x...x...x...x.','ooxoooxoooxoooxo'],echo:[3,.45],mul:[1,1.2,.9,.75,1.05,.6,1.1,1.1]},
 hardtechno:{name:'Hard Techno',base:'techno',bpm:[146,156],swing:[0,0],chords:.2,kick:['x...x...x...x...','x...x...x...x.x.'],sat:[.6,.8],kd:[.24,.34],kh:[.8,1],duck:[.7,.9],ch:['xoxoxoxoxoxoxoxo','..x...x...x...x.'],mul:[1.02,.95,1.05,1.05,1.05,.7,1,1]},
 hardcore:{name:'Hardcore',base:'techno',bpm:[165,182],swing:[0,0],chords:.6,saw:1,kick:['x...x...x...x...','x...x...x...x.x.'],rhy:['x..x..x...x.....','x...x..x..x.....'],sat:[.75,.95],kd:[.2,.3],kh:[.85,1],duck:[.7,.9],bass:['..o...o...o...o.'],mul:[1.05,.85,.95,1,.8,.6,1.05,.8]},
 industrial:{name:'EBM / Industrial',base:'techno',bpm:[118,130],swing:[0,0],chords:0,bass:['oooooooooooooooo','o.ooo.ooo.ooo.oo','oo.ooo.ooo.ooo.o'],deg:[0,0,0,12,1,3],kick:['x...x...x...x...'],clap:['....x.......x...'],snare:1,sat:[.55,.75],d2:[.08,.15],mul:[1,1.12,.8,1,1.1,1,.7,1.1]},
 electro:{name:'Electro',base:'techhouse',bpm:[124,134],swing:[0,.05],chords:.4,kick:['x.....x...x.....','x..x......x..o..','x.....x..xx.....'],clap:['....x.......x...'],snare:1,ch:['x.xxx.xxx.xxx.xx','xoxoxoxoxoxoxoxo'],oh:['..............x.','......x.........'],bass:['o..o..o.o..o..oo','o.o..o.oo.o..o..'],deg:[0,0,12,10,3],mul:[1,1.05,.9,1.02,.95,.9,.9,.9]},
 breaks:{name:'Breakbeat',base:'techhouse',bpm:[126,136],swing:[.05,.2],chords:.4,kick:['x.....x...x.....','x..x......x.....','x.....o..xx...o.'],clap:['....x.......x...','....x..o....x..o'],snare:1,oh:['..........x.....','..............x.'],bass:['o..o......oo..o.','..oo..o...o..o..'],mul:[1,1.05,1,1.05,.9,.9,.9,.9]},
 garage:{name:'UK Garage',base:'techhouse',bpm:[130,135],swing:[.35,.55],chords:.8,kick:['x.........x.....','x......x..x.....','x..o......x.....'],clap:['....x.......x...'],ch:['..x.o.x..ox.o.x.','.ox..ox..ox..oxo'],oh:['..x.......x.....','......x.......x.'],rhy:['..x..x.......x..','...x..x...x.....'],bass:['o..o...o..o.....','..o..o....oo....','o.....oo...o..o.'],deg:[0,0,3,7,10,-2],mul:[1,1.12,1,1,.9,.75,1,.8]},
 dnb:{name:'Drum & Bass',base:'techhouse',bpm:[172,176],swing:[0,.06],chords:.5,snare:1,kick:['x.........x.....','x.....x...x.....','x..x......x.....'],clap:['....x.......x...'],ch:['x.x.x.x.x.x.x.x.','xoxoxoxoxoxoxoxo','x.xox.x.x.xox.xo'],oh:['..............x.',_],rhy:['x...............','......x.........'],bass:['o.....o...o.....','o..o......o..o..','o.........oo..o.'],d2:[.25,.6],reese:1,mul:[1,1.12,.9,1.08,.7,.9,.85,.9]},
 jungle:{name:'Jungle',base:'techhouse',bpm:[160,168],swing:[.04,.16],chords:.6,snare:1,kick:['x.x.......xx....','x.x...o...x..x..','x..x..x...x.....'],clap:['....x..o.o..x..o','....x..o.x..x...','....x..o.o....x.'],ch:['x.x.x.x.x.x.x.x.','xoxoxoxoxoxoxoxo'],oh:['..............x.','......x.........'],rhy:['x.......x.......','..x.............'],bass:['o.....o.........','o...o.....o.....'],d2:[.5,.9],fold:[0,.08],mul:[1,1.22,.95,1.05,.95,.9,.9,.9]},
 dubstep:{name:'Dubstep',base:'techhouse',bpm:[139,142],swing:[0,.15],chords:.4,snare:1,wob:1,kick:['x...............','x.....x.........','x..o......x.....'],clap:['........x.......'],ch:['x..x..x.x..x..x.','x.xxx.xxx.x.x.xx'],oh:['..............x.',_],rhy:['x...............','....x...........'],bass:['o.......o.......','o.....o...o.....'],deg:[0,0,0,1,3,-2],d2:[.7,1.2],hall:[.45,.65],mul:[1,1.18,.9,1.12,.8,.8,.8,1]},
 downtempo:{name:'Downtempo',base:'dub',bpm:[84,100],swing:[.2,.45],chords:1,snare:1,kick:['x.....x...x.....','x..x......x.....','x.......x.o.....'],clap:['....x.......x...'],ch:['x.o.x.o.x.o.x.oo','..x...x...x..ox.'],rhy:['x...............','..x.......x.....'],bass:['o..o......o.....','o.....o.....o...'],hall:[.45,.65],mul:[1,.98,1.1,1.05,1,.9,1,1]},
 ambient:{name:'Ambient',base:'dub',bpm:[66,88],swing:[0,.1],chords:1,amb:1,kick:[_],clap:[_],ch:[_],oh:[_],rhy:['x...............'],tom:[_],bass:['o...............'],deg:[0],hall:[.88,1],echo:[6,.65],mul:[0,.85,0,0,.75,0,1.1,1.7]},
 idm:{name:'IDM',base:'rominimal',bpm:[96,150],swing:[0,.35],chords:.6,snare:1,kick:['x..x...o..x..o..','x.....xx...o..x.','x...o..x.....xo.'],clap:['....x..o....x.o.','...x....x...o...','.....x....x..o.x'],ch:['xoxxo.xxoxx.xoxx','x.xoxx.xox.xxo.x'],bass:['o..o...o....o...','o.....o..o....o.'],odd:1,mul:[1,1,1,1,1.12,1,1,1.15]},
 synthwave:{name:'Synthwave',base:'house',bpm:[88,112],swing:[0,.02],chords:1,saw:1,snare:1,prog:[0,-4,3,-2],kick:['x.......x.......','x...x...x...x...','x.......x.x.....'],clap:['....x.......x...'],ch:['x.x.x.x.x.x.x.x.','xoxoxoxoxoxoxoxo'],oh:[_,'..............x.'],rhy:['x.......x.......','x...............'],bass:['oooooooooooooooo','o.o.o.o.o.o.o.o.'],deg:[0,0,0,0,12],hall:[.6,.8],cd:[.6,1.4],mul:[1,1.08,.8,1.12,.35,1,1,.7]}
};
for(const k in GENRES)STYLES[k]=GENRES[k].name;
const RackW=2050;
function layout(mods){ // drei Reihen: Steuerung, Quellen, Formen und Ausgang; danach auffuellen
  const order=['takt','stufen','ringe','weiche','tast','raster','zufall','komplex','doppel','kurven','spann','tor','reso','bank','schieber','zeit','feder','summe'];
  const l=mods.map((m,i)=>[order.indexOf(m.k),i,m]).sort((a,b)=>a[0]-b[0]||a[1]-b[1]).map(q=>q[2]),tot=l.reduce((a,m)=>a+M.by[m.k].w,0),rows=Math.max(1,Math.ceil(tot/RackW)),goal=tot/rows;let x=0,y=0;
  for(const m of l){const w=M.by[m.k].w;if(x>0&&y<rows-1&&x+w/2>goal){x=0;y++}m.x=x;m.y=y;x+=w}return mods}
function generate(style,seed,wild){
  let S=(seed^0x9E3779B9)>>>0;const rnd=()=>{S=(S+0x6D2B79F5)>>>0;let t=S;t=Math.imul(t^t>>>15,t|1);t^=t+Math.imul(t^t>>>7,t|61);return((t^t>>>14)>>>0)/4294967296};for(let i=0;i<4;i++)rnd();
  const R=(a,b)=>a+(b-a)*rnd(),I=(a,b)=>Math.floor(R(a,b+1)),pick=a=>a[Math.floor(rnd()*a.length)],ch=p=>rnd()<p;wild=wild==null?.35:wild;
  const mods=[],cables=[];let id=1;
  const add=(k,o)=>{const d=M.by[k],m={id:id++,k,x:0,y:0,p:d.p.map(q=>q[4])};mods.push(m);if(o)set(m,o);return m};
  const set=(m,o)=>{const d=M.by[m.k];for(const k in o){if(!(k in d.pi))throw Error(m.k+'.'+k);const q=d.p[d.pi[k]];let v=Math.min(q[3],Math.max(q[2],o[k]));m.p[d.pi[k]]=q[5]==='i'?Math.round(v):+v.toFixed(4)}};
  const c=(a,o,b,i)=>{const x=M.by[a.k].oi[o],y=M.by[b.k].ii[i];if(x==null||y==null)throw Error(a.k+'.'+o+' > '+b.k+'.'+i);cables.push([a.id,x,b.id,y])};
  const ring=(m,r,s,len)=>{const o={};for(let i=0;i<16;i++)o['s'+r+'_'+i]=s[i]==='x'?2:s[i]==='o'?1:0;o['l'+r]=len||16;set(m,o)};
  const Z=GENRES[style]||null,st=Z?Z.base:style,is=(...a)=>a.includes(st);
  let bpm=Math.round({house:R(120,125),dub:R(116,122),techno:R(131,138),techhouse:R(125,129),tribal:R(122,127),rominimal:R(124,128)}[st]);if(Z)bpm=I(Z.bpm[0],Z.bpm[1]);
  const root=pick([-5,-4,-3,-2,0,1,2,3]);          // Grundton relativ zu A
  const scale=pick({house:[1,2,2,3],dub:[1,2,7],techno:[6,1,8],techhouse:[3,2,8],tribal:[3,6,1],rominimal:[2,3,8,1]}[st]);

  // ---- Zeit
  const takt=add('takt',{swing:{house:R(.12,.3),dub:R(0,.14),techno:R(0,.08),techhouse:R(.14,.3),tribal:R(.1,.26),rominimal:R(.2,.4)}[st]});
  const r1=add('ringe',{acc:R(.45,.75)}),r2=add('ringe',{acc:R(.5,.85)});c(takt,'s16',r1,'clk');c(takt,'s16',r2,'clk');
  const kickP=pick({house:['x...x...x...x...','x...x...x...x...','x...x...x...x..o'],dub:['x...x...x...x...'],techno:['x...x...x...x...','x...x...x...x...','x...x...x...x.o.'],techhouse:['x...x...x...x...','x...x...x...x...','x...x...x.o.x...'],tribal:['x...x...x...x...','x...x...x...x...','x...x..ox...x...','x...x...x..ox...'],rominimal:['x...x...x...x...','x...x...x...x...','x...x...x...x..o']}[st]);
  ring(r1,0,kickP);
  ring(r1,1,pick({house:['o.o.o.o.o.o.o.o.','ooxoooxoooxoooxo','o..oo..oo..oo.oo','.oxo.oxo.oxo.oxo'],dub:['..o...o...o...o.','..o..oo...o..o..','.o..o..o.o..o...'],techno:['ooxoooxoooxoooxo','..x...x...x...x.','xoxoxoxoxoxoxoxo','.oxo.oxo.oxo.oxo'],techhouse:['ooxoooxoooxoooxo','.oxo.oxo.oxooox.','o.xoo.xoo.xoo.xo'],tribal:['xooxooxoxooxooxo','ooxoooxoooxoooxo','xoooxoooxooxoooo'],rominimal:['..o..o....o..o.o','.oo..o.o.oo..o..','o..o..o..o..o...','..oo..o...oo.o..']}[st]),is('rominimal')&&ch(.5)?pick([12,14,15]):16);
  ring(r1,2,pick({house:['..x...x...x...x.'],dub:['..x.......x.....','..........x.....','..x...x...x...x.'],techno:['..x...x...x...x.','..x...x...x...xo'],techhouse:['..x...x...x...x.','..x...x...x..ox.'],tribal:['..x...x...x...x.','......x.......x.','..x.......x...x.'],rominimal:['..x...x...x...x.','......x.......x.','..x.......x.....']}[st]));
  ring(r1,3,pick({house:['....x.......x...','....x.......x..o','....x..o....x...'],dub:['....x.......x...','............x...','....x...........'],techno:['....x.......x...','............x...','....x.......x.o.'],techhouse:['....x.......x...','....x.......x..o','....x..o....x...'],tribal:['....x.......x...','............x...'],rominimal:['....x.......x...','....x.......x...','............x...']}[st]));
  const dice=(d,acc)=>{let s='';for(let i=0;i<16;i++)s+=rnd()<d*(i%4===0?.45:i%2?1.15:1)?(rnd()<acc?'x':'o'):'.';return /[xo]/.test(s)?s:'...x..o...x...o.'};
  const odd=()=>is('rominimal')?pick([11,13,14,7,15]):is('tribal','techno')&&ch(.4)?pick([12,14]):16;
  ring(r2,0,is('tribal')?pick(['x..xo.x...x.x.o.','..x.x..x..x.xo..','x.oxo.x.oxo.x.ox']):is('techno')?pick(['x..x..x...x..x..','..x..x....x..x.x','x.x..x.xx.x..x..']):dice(is('rominimal')?.34:is('dub')?.16:.26,.35),odd());
  ring(r2,1,is('tribal')?pick(['..o...xo..o..xx.','x..o..x..o..x.xo','....o.x.....x.xx']):is('techhouse','house')?pick(['......x......x..','...x......x.....','..o....x..o...x.','.......x......xo']):dice(.14,.5),is('rominimal')?pick([16,12,14]):16);
  const wd=add('weiche',{c0:1,w0:is('dub','rominimal')?pick([1,2]):pick([2,3,3]),z0:R(9,15),t0:1,c1:is('rominimal')?R(.5,.8):is('dub')?R(.55,.85):R(.75,1),w1:is('rominimal')&&ch(.5)?2:1,z1:15000/bpm*pick([.5,.5,1]),t1:1});
  c(r1,'k4',wd,'i0');c(r2,'k1',wd,'i1');
  const zf=add('zufall',{rate:R(.15,2.5),n:I(3,9),str:R(.2,.9),ch:R(.3,.6)});c(wd,'j1',zf,'q');c(takt,'s8',zf,'s');
  const tast=add('tast');

  // ---- Toene
  const s1=add('stufen',{oct:2,rb:1,gl:is('techno','techhouse')&&ch(.3)?R(.02,.1):0,len:is('rominimal')&&ch(.35)?pick([12,14]):16});c(takt,'s16',s1,'clk');
  const bassR=pick({house:['o..o..o...o..o..','..o..o.o..o.o...','o.....oo..o..o..','..oo..o...oo..o.'],dub:['o.....o.........','..o.......o..o..','o..o......o.....','......o...o.....'],techno:['.ooo.ooo.ooo.ooo','..o...o...o...o.','..oo..oo..oo..oo','.o.o.o.o.o.o.o.o'],techhouse:['..o..oo...o.o...','..oo..o..oo...o.','...o..o..oo..o.o','..o.o..o..o..oo.'],tribal:['..o...o..o....o.','...o..o....o..o.','..oo......oo....'],rominimal:['..o..o....o....o','...o......o..o..','......o..o....o.','..o....o..o.....']}[st]);
  const deg=pick({house:[[0,0,3,7,10,12],[0,0,0,10,12,15]],dub:[[0,0,0,7,12],[0,0,-0,3,10]],techno:[[0,0,0,0,1,12],[0,0,0,0,10,3]],techhouse:[[0,0,12,10,7],[0,0,3,12,15]],tribal:[[0,0,0,7,5],[0,0,3,10]],rominimal:[[0,0,12,7,3],[0,0,0,10,14]]}[st]);
  const line=(bassR,deg)=>{const o={};let first=true;for(let i=0;i<16;i++){const on=bassR[i]!=='.';let d=first||ch(is('techno')?.72:.5)?0:pick(deg);if(on)first=false;o['a'+i]=d/24;o['b'+i]=on&&ch(.4)?R(.6,1):R(0,.45);o['g'+i]=(on?1:0)|(ch(is('dub')?.1:.18)?2:0)}set(s1,o)};line(bassR,deg);
  const q1=add('raster',{sk:scale});c(s1,'A',q1,'in');c(tast,'ton',q1,'tr');
  const chords=Z?ch(Z.chords):is('house','dub')||(is('rominimal')&&ch(.45))||(is('techhouse')&&ch(.45))||(is('techno')&&ch(.35));
  const s2=add('stufen',{oct:2,rb:1}),q2=add('raster',{sk:scale,ok:0});c(s2,'A',q2,'in');c(tast,'ton',q2,'tr');
  {const o={};if(chords){const pr=pick(is('dub','techno')?[[0,0,0,0],[0,0,3,0],[0,0,0,-2+12]]:[[0,0,3,5],[0,5,3,10],[0,0,10,7],[0,3,0,5]]);for(let i=0;i<16;i++){o['a'+i]=pr[i%4]/24;o['b'+i]=rnd();o['g'+i]=i%4===0?1:0}o.len=pick([2,4,4])}
   else{const sc=pick([[0,3,7,10,12],[0,5,7,12],[0,0,7,12,15]]);for(let i=0;i<16;i++){o['a'+i]=pick(sc)/24;o['b'+i]=rnd();o['g'+i]=ch(.35)?1:0}o.len=pick([5,7,9,11,16]);if(ch(.25))o.dir=I(1,3)}set(s2,o)}
  c(takt,chords?'s1':'s16',s2,'clk');

  // ---- Quellen und Formen
  const kv=add('kurven',{kurve:R(.55,.85)}),kv2=add('kurven',{kurve:.35}),t1=add('tor'),t2=add('tor');
  const mix=add('summe',{duck:{house:R(.3,.55),dub:R(.35,.6),techno:R(.45,.75),techhouse:R(.35,.6),tribal:R(.25,.45),rominimal:R(.25,.5)}[st],sat:{house:.25,dub:.2,techno:R(.35,.5),techhouse:.32,tribal:.3,rominimal:.18}[st],comp:is('techno','techhouse')?.45:.3,vol:.7,r1:is('dub')?.95:.8,r2:is('dub','techno')?.8:.65});
  const dw=add('doppel',{n0:R(28.5,33.5),sh0:is('techno')?R(0,.1):R(0,.04),h0:{house:R(.5,.65),dub:R(.35,.5),techno:R(.6,.8),techhouse:R(.55,.7),tribal:R(.5,.65),rominimal:R(.5,.7)}[st],v0:1,n1:R(43,55),sh1:R(0,.12),h1:R(.08,.22),v1:.9});
  c(r1,'k1',kv,'t0');c(r1,'k1',kv,'t1');c(r1,'k1',dw,'y0');c(kv,'o0',dw,'m0');set(kv,{a0:.0005,d0:is('dub')?R(.05,.09):R(.045,.12),a1:.0005,d1:{house:R(.3,.42),dub:R(.35,.55),techno:R(.28,.42),techhouse:R(.24,.36),tribal:R(.26,.38),rominimal:R(.18,.3)}[st]});
  c(dw,'A',t1,'i0');c(kv,'o1',t1,'v0');set(t1,{o0:0,c0:1,d0:.02,m0:2});c(t1,'o0',mix,'i0');c(kv,'o1',mix,'duck');
  // Bass
  const bs=add('komplex',{note:33+root+(root<-2?12:0),rat:pick([.5,1,1,2,2,3]),fm:is('techno')?R(.1,.4):R(0,.22),fmcv:R(0,.35),fold:{house:R(.1,.35),dub:R(0,.14),techno:R(.2,.5),techhouse:R(.2,.45),tribal:R(.08,.3),rominimal:R(.08,.28)}[st],foldcv:R(.1,.45),sym:R(0,.5),mform:ch(.3)?R(.2,.8):0});
  c(q1,'out',bs,'ton');c(s1,'p1',kv,'t2');set(kv,{a2:is('dub')?R(.004,.02):R(.001,.005),d2:{house:R(.18,.35),dub:R(.4,.8),techno:R(.1,.22),techhouse:R(.12,.26),tribal:R(.15,.3),rominimal:R(.12,.3)}[st]});
  c(bs,'out',t1,'i1');c(kv,'o2',t1,'v1');set(t1,{o1:0,c1:is('dub')?R(.6,.75):R(.7,.95),d1:is('dub')?R(.45,.6):R(.2,.42),m1:1});c(s1,'B',bs,'fi');c(kv,'o2',bs,'fmi');c(t1,'o1',mix,'i1');
  // Hats und Clap: Rauschen, Filter, angestossene Tore
  const rs=add('reso',{f0:is('dub')?R(5000,8000):R(6500,10500),r0:R(.1,.45),m0:is('rominimal','dub')&&ch(.5)?1:2,f1:is('dub','rominimal')&&ch(.6)?R(1700,2600):R(1000,1700),r1:R(.35,.6),m1:1,dr1:.3,c0:0});
  c(zf,'weiss',rs,'i0');c(zf,is('tribal')?'rosa':'weiss',rs,'i1');c(rs,'A',t2,'i0');c(rs,'A',t2,'i1');c(rs,'B',t2,'i2');
  c(r1,'k2',t2,'v0');c(r1,'k3',t2,'v1');c(wd,'j0',t2,'v2');
  set(t2,{o0:0,c0:R(.75,1),d0:is('tribal')?R(.25,.38):R(.14,.3),m0:2,o1:0,c1:R(.7,.9),d1:R(.45,.62),m1:2,o2:0,c2:1,d2:is('rominimal')?R(.2,.32):R(.32,.5),m2:2});
  c(t2,'o0',mix,'i2');c(t2,'o1',mix,'i2');c(t2,'o2',mix,'i3');
  // Perkussion: Komplexwelle, Zufallston
  const pc=add('komplex',{note:is('tribal')?R(50,62):is('techno')?57+root+pick([0,12]):is('rominimal')?R(62,82):R(56,72),rat:pick([1.41,1.5,2.76,3.5,.7,5.4,2]),fm:R(.05,.35),fmcv:R(.2,.7),fold:R(0,.35),foldcv:R(0,.4),sym:R(0,.4)});
  c(wd,'j1',kv2,'t0');set(kv2,{a0:.0005,d0:R(.03,.12)});c(kv2,'o0',pc,'fmi');if(!chords)c(q2,'out',pc,'ton');else if(is('rominimal','techhouse')){const sp=add('spann',{k0:R(.05,.16),v0:0,k1:R(.2,.8),v1:0,k2:.02,v2:0});c(zf,'qu',sp,'i0');c(sp,'o0',pc,'ton');c(zf,'fl',sp,'i1');c(sp,'o1',pc,'fi')}
  c(pc,'out',t2,'i3');c(wd,'j1',t2,'v3');set(t2,{o3:0,c3:R(.65,.95),d3:is('rominimal')?R(.12,.32):is('dub')?R(.35,.5):R(.25,.45),m3:ch(.6)?1:0});
  let pout=[t2,'o3'];if(ch(is('rominimal','techno')?.4:.15)){const sh=add('schieber',{hz:R(-400,400),cv:R(0,.3),mix:R(.4,1)});c(t2,'o3',sh,'in');c(zf,'fl',sh,'cvi');pout=[sh,pick(['auf','ab','ring'])]}c(pout[0],pout[1],mix,'i4');
  // Tom
  c(r2,'k2',kv2,'t1');set(kv2,{a1:.0005,d1:R(.05,.14)});c(kv2,'o1',dw,'m1');c(dw,'B',t1,'i3');c(r2,'k2',t1,'v3');c(r2,'k2',dw,'y1');set(t1,{o3:0,c3:R(.7,.95),d3:is('tribal')?R(.42,.58):R(.25,.45),m3:1});c(t1,'o3',mix,'i5');if(is('tribal')){const sp=add('spann',{k0:R(.06,.14),v0:0,k1:R(.2,.6),v1:0});c(zf,'sp',sp,'i0');c(sp,'o0',dw,'t1')}
  // Langsame Bewegung
  set(kv2,{a2:R(4,14),d2:R(4,14),m2:2,a3:R(9,20),d3:R(9,28),m3:2});
  // Akkord: vier Wellen durch ein Filter
  const rf=add('reso',{f0:is('dub')?R(350,900):R(600,1800),r0:is('dub')?R(.35,.65):R(.15,.5),m0:is('dub')&&ch(.3)?1:0,c0:R(.2,.45),dr0:R(.1,.35),f1:is('dub')?R(500,1500):R(700,3200),r1:R(.93,.975),m1:1,c1:R(.1,.35)});let d3=null;
  if(chords){
    const v=pick(Z&&Z.voic||{tribal:[[0,3,7,10],[0,7,10,14],[3,7,10,14]],house:[[0,3,7,10],[3,7,10,14],[0,7,10,15],[0,3,10,17]],dub:[[0,3,7,10],[0,7,12,15],[0,3,7,14]],techno:[[0,3,7,12],[0,7,12,19]],techhouse:[[0,3,7,10],[0,7,10,12]],rominimal:[[0,7,10,14],[0,3,10,14],[0,7,14,17]]}[st]),b=57+root+(root>1?-12:0),sh=is('dub')?R(.4,.7):pick([R(.3,.5),R(.5,1)]);
    const d2=add('doppel',{n0:b+v[0],n1:b+v[1],sh0:sh,sh1:sh,f0:R(-.08,0),f1:R(0,.08),v0:.7,v1:.7});d3=add('doppel',{n0:b+v[2],n1:b+v[3],sh0:sh,sh1:sh,f0:R(-.08,0),f1:R(0,.08),v0:.65,v1:.6});
    for(const d of[d2,d3]){c(q2,'out',d,'t0');c(q2,'out',d,'t1');c(d,'mix',rf,'i0')}
    c(rf,'A',t1,'i2');ring(r2,2,pick({tribal:['..x.......x.....'],house:['x..o..x...x..o..','..x..x....x..x..','x.....x..x......','..x...x...x...x.'],dub:['..x.............','..x..o..........','...x......x.....','..x.......o.....'],techno:['..x.............','...x..x..x......'],techhouse:['...x......x.....','......x...x.....'],rominimal:['...x............','......x....o....']}[st]));
    c(r2,'k3',kv,'t3');set(kv,{a3:is('dub')?R(.001,.01):.001,d3:is('dub')?R(.15,.4):R(.15,.5)});c(kv,'o3',rf,'c0');c(kv,'o3',t1,'v2');set(t1,{o2:0,c2:R(.7,.95),d2:is('dub')?R(.3,.5):R(.25,.5),m2:1});c(t1,'o2',mix,'i6');
  }else{ // Blip aus der Komplexwelle durch das bewegte Filter
    const bl=add('doppel',{n0:57+root,n1:57+root+pick([7,12,.12,3]),sh0:R(.4,1),sh1:R(.4,1),f1:.05,v0:.8,v1:.6});c(q2,'out',bl,'t0');c(q2,'out',bl,'t1');c(bl,'mix',rf,'i0');set(rf,{f0:R(700,2200),r0:R(.35,.75),m0:ch(.4)?1:0});ring(r2,2,dice(is('techno')?.3:.16,.4),odd());c(r2,'k3',kv,'t3');set(kv,{a3:.001,d3:R(.05,.2)});c(zf,'sp',rf,'c0');c(rf,'A',t1,'i2');c(r2,'k3',t1,'v2');set(t1,{o2:0,c2:R(.6,.9),d2:R(.15,.38),m2:1});c(t1,'o2',mix,'i6')}
  // Extra: angestossenes Filter oder Klangflaeche
  ring(r2,3,dice(is('rominimal')?.26:.13,.4),odd());const pad=is('dub')?ch(.75):ch(is('tribal','rominimal','techno')?.45:.2);
  if(pad){const bk=add('bank',{kipp:R(-.6,.6)});for(let i=0;i<10;i++)set(bk,{['b'+i]:i<2?.1:R(.05,.85)*(is('dub')?1-i*.03:1-i*.06)});
    if(is('dub')||ch(.4))c(zf,'rosa',bk,'in');else{const dr=add('doppel',{n0:45+root,n1:52+root,sh0:R(.3,.8),sh1:R(.3,.8),f0:-.06,f1:.07,v0:.5,v1:.45});c(q2,'out',dr,'t0');c(dr,'mix',bk,'in')}
    c(kv2,'o2',bk,'cv');c(bk,'g',mix,'i7')}
  else{c(r2,'k4',rf,'i1');c(zf,'qu',rf,'c1');c(rf,'B',mix,'i7')}

  // ---- Raum
  const ec=add('zeit',{t:pick({house:[3,3,4,6],dub:[3,3,6,5],techno:[3,3,2,6],techhouse:[3,2,3,6],tribal:[3,6,5],rominimal:[3,5,7,6]}[st]),fb:is('dub')?R(.6,.8):R(.25,.55),ton:is('dub')?R(.25,.5):R(.35,.7),wob:R(.05,.35),off:pick([.67,.67,.5,1])}),hl=add('feder',{len:{house:R(.3,.5),dub:R(.55,.8),techno:R(.45,.7),techhouse:R(.2,.4),tribal:R(.25,.45),rominimal:R(.35,.65)}[st],far:R(.3,.7),pre:R(0,40),fed:R(0,.6)});
  c(mix,'s1',ec,'in');c(mix,'s2',hl,'in');c(ec,'A',mix,'r1l');c(ec,'B',mix,'r1r');c(hl,'A',mix,'r2l');c(hl,'B',mix,'r2r');if(is('dub')||ch(.4))c(ec,'A',hl,'in');
  const lv={house:[.92,.64,.58,.84,.5,.48,.74,.62],dub:[.92,.72,.54,.72,.52,.44,.8,.6],techno:[.95,.64,.52,.74,.5,.46,.56,.6],techhouse:[.93,.68,.54,.84,.54,.52,.58,.62],tribal:[.9,.6,.52,.74,.56,.7,.5,.58],rominimal:[.88,.68,.58,.74,.54,.5,.56,.6]}[st].map(v=>v*R(.93,1.07));if(pad)lv[7]=is('dub')?R(.26,.38):R(.36,.5);
  const pan=[0,0,R(-.15,.15),R(-.1,.1),R(-.5,.5),R(-.4,.4),R(-.15,.15),R(-.5,.5)],E={house:[0,0,.1,.15,.35,.2,.45,.4],dub:[0,0,.25,.5,.55,.4,.85,.3],techno:[0,0,.1,.2,.45,.3,.5,.4],techhouse:[0,0,.1,.2,.35,.25,.45,.4],tribal:[0,0,.1,.2,.35,.25,.4,.4],rominimal:[0,0,.2,.25,.5,.4,.55,.5]}[st],Hh={house:[0,0,.2,.45,.35,.3,.45,.4],dub:[.08,0,.3,.6,.5,.45,.6,.5],techno:[is('techno')&&ch(.5)?R(.25,.42):0,0,.2,.45,.4,.4,.5,.5],techhouse:[0,0,.15,.35,.3,.3,.35,.4],tribal:[0,0,.2,.45,.35,.4,.4,.5],rominimal:[0,0,.2,.4,.45,.35,.5,.6]}[st];
  for(let i=0;i<8;i++)set(mix,{['l'+i]:lv[i],['p'+i]:pan[i],['e'+i]:E[i]*R(.7,1.2),['h'+i]:Hh[i]*R(.7,1.2)});
  // ---- Abweichungen der weiteren Genres
  let acidF=null;
  if(Z){const cut=(a,o,b,i)=>{const k=[a.id,M.by[a.k].oi[o],b.id,M.by[b.k].ii[i]].join(),n=cables.findIndex(x=>x.join()===k);if(n<0)throw Error('Kabel fehlt '+k);cables.splice(n,1)},rr=a=>R(a[0],a[1]);
    if(Z.swing)set(takt,{swing:rr(Z.swing)});if(Z.kick)ring(r1,0,pick(Z.kick));if(Z.ch)ring(r1,1,pick(Z.ch));if(Z.oh)ring(r1,2,pick(Z.oh));const cp=Z.clap?pick(Z.clap):null;if(cp)ring(r1,3,cp);if(Z.tom)ring(r2,1,pick(Z.tom));if(chords&&Z.rhy)ring(r2,2,pick(Z.rhy));
    if(Z.bass)line(pick(Z.bass),Z.deg||deg);if(Z.odd)set(r2,{l0:pick([7,11,13]),l1:pick([9,14,15]),l3:pick([5,11])});
    if(Z.prog&&chords){const o={len:4};Z.prog.forEach((d,i)=>o['a'+i]=((d+12)%12)/24);set(s2,o)}
    if(Z.snare){set(wd,{w0:1});set(rs,{f1:R(1500,2300),r1:R(.05,.25),dr1:.45});set(t2,{d2:R(.33,.45)});if(cp)ring(r2,1,cp);set(dw,{n1:R(53,57),h1:R(.12,.2),sh1:R(0,.1)});set(kv2,{d1:R(.03,.06)});set(t1,{d3:R(.22,.34)})}
    if(Z.kd)set(kv,{d1:rr(Z.kd)});if(Z.kh)set(dw,{h0:rr(Z.kh)});if(Z.d2)set(kv,{d2:rr(Z.d2)});if(Z.fold)set(bs,{fold:rr(Z.fold)});if(Z.hub)set(bs,{fmcv:R(.35,.6),rat:1});
    if(Z.acid||Z.wob||Z.reese){const fl=add('reso',{f0:Z.acid?R(180,420):Z.wob?R(90,200):R(500,1100),r0:Z.acid?R(.72,.9):R(.2,.5),m0:0,dr0:R(.3,.6)});let o=[bs,'out'];cut(bs,'out',t1,'i1');
      if(Z.acid||Z.reese){const sw=add('doppel',{n0:33+root+(root<-2?12:0),n1:33+root+(root<-2?12:0),sh0:Z.acid?pick([.5,.5,1]):.5,sh1:.5,f0:0,f1:Z.reese?R(.15,.35):0,v0:.9,v1:Z.reese?.9:0});c(q1,'out',sw,'t0');c(q1,'out',sw,'t1');o=[sw,'mix'];if(Z.reese)c(bs,'sin',fl,'i0')}
      c(o[0],o[1],fl,'i0');c(fl,'A',t1,'i1');if(Z.acid){c(kv,'o2',fl,'c0');c(s1,'B',fl,'c0');set(fl,{c0:R(.4,.65)});set(s1,{gl:R(.08,.25)});set(kv,{d2:R(.14,.3)})}
      else{c(kv2,'o2',fl,'c0');set(fl,{c0:Z.wob?R(.7,.95):R(.15,.35)});if(Z.wob){const h=60/bpm*pick([.25,.5,1/3,1/6]);c(takt,'s4',kv2,'t2');set(kv2,{a2:h,d2:h});set(bs,{fold:R(.3,.5),fm:R(.15,.4)})}}acidF=fl}
    if(Z.saw&&chords)for(const d of[...mods.filter(m=>m.k==='doppel'&&cables.some(x=>x[0]===m.id&&x[2]===rf.id))])set(d,{sh0:.5,sh1:.5,f0:R(-.14,-.06),f1:R(.06,.14)});
    if(Z.f0&&chords)set(rf,{f0:rr(Z.f0)});if(Z.cd)set(kv,{d3:rr(Z.cd)});if(Z.sat)set(mix,{sat:rr(Z.sat)});if(Z.duck)set(mix,{duck:rr(Z.duck)});if(Z.hall)set(hl,{len:rr(Z.hall)});if(Z.echo)set(ec,{t:Z.echo[0],fb:Z.echo[1]*R(.85,1.15)});
    if(Z.amb){set(kv,{a2:R(.8,2),d2:R(5,9),a3:R(1.2,3),d3:R(5,9)});set(t1,{d1:.85,d2:.9,c2:.8});set(t2,{d3:R(.55,.8),c3:R(.4,.6)});set(mix,{duck:0,r2:.9});set(rf,{f0:R(400,900),r0:R(.1,.35),c0:R(.15,.3)});ring(r2,0,dice(.12,.2),pick([13,15,11]))}
    for(let i=0;i<8;i++)set(mix,{['l'+i]:mix.p[i*4]*Z.mul[i]})}
  // ---- Freie Kabel: je nach Eigensinn
  const src=[[zf,'fl'],[zf,'sp'],[kv2,'o2'],[kv2,'o3'],[s2,'B'],[kv2,'o2']],dst=[[bs,'fi',()=>{}],[bs,'fmi',()=>{}],[pc,'fi',()=>set(pc,{foldcv:R(.2,.6)})],[pc,'fmi',()=>{}],[rs,'c0',()=>set(rs,{c0:R(-.16,.16)})],[rs,'c1',()=>set(rs,{c1:R(-.15,.15)})],[rf,'c0',()=>{}],[rf,'c1',()=>{}],[pc,'ton',null]];
  const n=Math.round(wild*8);for(let i=0;i<n&&dst.length;i++){const s=pick(src),d=dst.splice(Math.floor(rnd()*dst.length),1)[0];if(d[2]){d[2]();c(s[0],s[1],d[0],d[1])}else{const sp=mods.find(m=>m.k==='spann')||add('spann',{k0:0,k1:0,k2:0,k3:0});set(sp,{k3:R(.02,.2)});c(s[0],s[1],sp,'i3');c(sp,'o3',pc,'ton')}}
  const P=(m,k)=>[m.id,M.by[m.k].pi[k]];
  const slots=[P(mix,'l0'),acidF?P(acidF,'f0'):P(bs,'fold'),P(t1,'d1'),P(mix,'l2'),P(rf,'f0'),P(ec,'fb'),P(mix,'r2'),P(mix,'sat')];
  layout(mods);return{bpm,mods,cables,slots,soft:!!(Z&&Z.amb)}
}
const num=v=>{const s=(+v).toFixed(5);return s.includes('.')?s.replace(/\.?0+$/,''):s};
function toText(P){const o=['KB1 '+num(P.bpm)];for(const m of P.mods)o.push('m '+m.id+' '+M.by[m.k].t+' '+num(m.x)+' '+num(m.y)+' '+m.p.map(num).join(' '));for(const c of P.cables)o.push('c '+c.join(' '));P.slots.forEach((s,i)=>{if(!s)return;const m=P.mods.find(m=>m.id===s[0]);if(!m)return;const q=M.by[m.k].p[s[1]];o.push('a '+i+' '+s[0]+' '+s[1]+' '+num(q[2])+' '+num(q[3])+' '+(q[5]==='l'?1:0))});return o.join('\n')}
function fromText(t){const L=String(t).split('\n'),h=L[0].split(' ');if(h[0]!=='KB1'||!(+h[1]>=40&&+h[1]<=220))return null;const P={bpm:+h[1],mods:[],cables:[],slots:[]};for(const l of L.slice(1)){const a=l.trim().split(/\s+/),v=a.slice(1).map(Number);if(v.some(x=>!isFinite(x)))return null;if(a[0]==='m'){const d=M[v[1]];if(!d||P.mods.length>=64||P.mods.some(m=>m.id===v[0]))return null;P.mods.push({id:v[0],k:d.k,x:v[2],y:v[3],p:d.p.map((q,i)=>v[4+i]==null?q[4]:Math.min(q[3],Math.max(q[2],v[4+i])))})}else if(a[0]==='c')P.cables.push(v.slice(0,4));else if(a[0]==='a'&&v[0]>=0&&v[0]<32)P.slots[v[0]]=[v[1],v[2]]}
  const by={};P.mods.forEach(m=>by[m.id]=M.by[m.k]);P.cables=P.cables.filter(c=>by[c[0]]&&by[c[2]]&&by[c[0]].o[c[1]]&&by[c[2]].i[c[3]]);for(let i=0;i<32;i++){const s=P.slots[i];P.slots[i]=s&&by[s[0]]&&by[s[0]].p[s[1]]?s:null}return P}
if(typeof module!=='undefined')module.exports={GENRES,generate,toText,fromText,layout,STYLES,SLOTS};
