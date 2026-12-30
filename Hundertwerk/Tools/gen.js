// Patch generator: builds a complete, cabled rack from a style and a seed.
// Patch: {bpm, mods:[{id,k,x,y,p:[]}], cables:[[om,oj,im,ij]], slots:[[mid,pid]|null]}
if(typeof require!=='undefined'&&typeof M==='undefined')globalThis.M=require('./modules.js').M;
const STYLES={house:'House',dub:'Dub',techno:'Techno',techhouse:'Tech House',tribal:'Tribal',rominimal:'Rominimal'};
const SLOTS=['Bass level','Bass filter','Bass decay','Chord filter','Chord decay','Tape repeats','Reverb length','Warmth'];
const RackW=2800;
function layout(mods){ // rows: timing and control, sources and envelopes, filters and mixing
  const order=['timing','seq16','seq8','touch','randomv','integr','cvproc','distrib','detect','noise','sinesaw','square','harmon','wavesyn','attack','lowpass','sharpf','bandpass','formant','ring','phaser','shifter','gate','equal','locator','mixer','vcmix','reverb','console'];
  const l=mods.map((m,i)=>[order.indexOf(m.k),i,m]).sort((a,b)=>a[0]-b[0]||a[1]-b[1]).map(q=>q[2]),tot=l.reduce((a,m)=>a+M.by[m.k].w,0),rows=Math.max(1,Math.ceil(tot/RackW)),goal=tot/rows;let x=0,y=0;
  for(const m of l){const w=M.by[m.k].w;if(x>0&&y<rows-1&&x+w/2>goal){x=0;y++}m.x=x;m.y=y;x+=w}return mods}
function generate(style,seed,wild){
  let S=(seed^0x9E3779B9)>>>0;const rnd=()=>{S=(S+0x6D2B79F5)>>>0;let t=S;t=Math.imul(t^t>>>15,t|1);t^=t+Math.imul(t^t>>>7,t|61);return((t^t>>>14)>>>0)/4294967296};for(let i=0;i<4;i++)rnd();
  const R=(a,b)=>a+(b-a)*rnd(),I=(a,b)=>Math.floor(R(a,b+1)),pick=a=>a[Math.floor(rnd()*a.length)],ch=p=>rnd()<p;wild=wild==null?.35:wild;
  const st=style,is=(...a)=>a.includes(st),by=o=>o[st];
  const mods=[],cables=[],pool={};let id=1;
  const set=(m,o)=>{const d=M.by[m.k];for(const k in o){if(!(k in d.pi))throw Error(m.k+'.'+k);const q=d.p[d.pi[k]],v=Math.min(q[3],Math.max(q[2],o[k]));m.p[d.pi[k]]=q[5]==='i'?Math.round(v):+v.toFixed(4)}return m};
  const add=(k,o)=>{const m={id:id++,k,x:0,y:0,p:M.by[k].p.map(q=>q[4])};mods.push(m);return o?set(m,o):m};
  const c=(a,o,b,i)=>{const x=M.by[a.k].oi[o],y=M.by[b.k].ii[i];if(x==null||y==null)throw Error(a.k+'.'+o+' > '+b.k+'.'+i);if(!cables.some(q=>q[0]===a.id&&q[1]===x&&q[2]===b.id&&q[3]===y))cables.push([a.id,x,b.id,y])};
  const half=(k,o)=>{let q=pool[k];if(!q||q.n>1)q=pool[k]={m:add(k),n:0};const n=q.n++;if(o){const z={};for(const x in o)z[x+n]=o[x];set(q.m,z)}return{m:q.m,n}}; // dual modules are filled half by half
  const at=(h,o,b,i)=>c(h.m,o+h.n,b,i),to=(a,o,h,i)=>c(a,o,h.m,i+h.n);

  const bpm=Math.round(by({house:R(120,125),dub:R(116,122),techno:R(130,137),techhouse:R(125,129),tribal:R(121,126),rominimal:R(124,128)})),beat=60/bpm;
  const root=pick([-5,-4,-3,-2,0,1,2,3]); // key, relative to A

  // ---- timing: rhythm is made by running cables from the sequencer stages to the envelopes
  const clk=add('timing',{r1:2,r2:6,swing:by({house:R(.12,.3),dub:R(0,.14),techno:R(0,.08),techhouse:R(.14,.3),tribal:R(.1,.26),rominimal:R(.2,.4)})});
  const slow=add('timing',{r1:is('dub','techno')?pick([8,9]):8,r2:pick([4,5,6])});
  const s1=add('seq16'),odd=is('rominimal')?pick([11,13,14,15,12]):is('tribal','techno')&&ch(.45)?pick([12,14]):16,s2=add('seq16',{len:odd}),s3=add('seq8');
  c(clk,'p1',s1,'clk');c(clk,'p1',s2,'clk');
  const steps=(sq,pat,h,n)=>{let k=0;for(let i=0;i<n;i++)if(pat[i]&&pat[i]!=='.'){c(sq,'s'+i,h.m,'p'+h.n);k++}return k};
  const dice=(d,n,mn)=>{let s='';do{s='';for(let i=0;i<n;i++)s+=rnd()<d*(i%4===0?.4:i%2?1.15:1)?'x':'.'}while((s.match(/x/g)||[]).length<mn);return s};
  const kv=add('touch'),rv=half('randomv'),rs=half('randomv');
  // ---- buses
  const con=add('console',{sat:by({house:.24,dub:.2,techno:R(.32,.46),techhouse:.3,tribal:.28,rominimal:.18}),comp:is('techno','techhouse')?.45:.32,time:by({house:pick([3,3,4,6]),dub:pick([3,3,6,5]),techno:pick([3,3,2,6]),techhouse:pick([3,2,3,6]),tribal:pick([3,6,5]),rominimal:pick([3,5,7,6])}),fb:is('dub')?R(.6,.78):R(.25,.52),tone:is('dub')?R(.25,.5):R(.35,.7),wow:R(.05,.4),ret:is('dub')?R(.75,.9):R(.55,.75)});
  const bus=add('vcmix'),snd=add('mixer'),rvb=add('reverb');let bn=0,sn=[0,3];
  const LR=(m,o)=>{c(m,o,con,'L');c(m,o,con,'R')};
  LR(bus,'mix');c(snd,'a',con,'tape');c(snd,'b',rvb,'i0');c(snd,'b',rvb,'i1');c(rvb,'o0',con,'L');c(rvb,'o1',con,'R');if(is('dub')||ch(.35))c(con,'tape',rvb,'i'+I(0,1));
  {const l=by({house:R(.3,.5),dub:R(.55,.8),techno:R(.4,.65),techhouse:R(.2,.4),tribal:R(.25,.45),rominimal:R(.35,.6)});set(rvb,{l0:l,l1:l*R(.9,1.1),c0:R(.3,.65),c1:R(.3,.65)})}
  const send=(m,o,t,r)=>{if(t>.02&&sn[0]<3){c(m,o,snd,'i'+sn[0]);set(snd,{['l'+sn[0]++]:t})}if(r>.02&&sn[1]<6){c(m,o,snd,'i'+sn[1]);set(snd,{['l'+sn[1]++]:r})}};
  const duck=by({house:R(.25,.42),dub:R(.25,.45),techno:R(.35,.55),techhouse:R(.3,.5),tribal:R(.18,.35),rominimal:R(.15,.35)});let kEnv=null;
  const onBus=(m,o,l,d)=>{const n=bn++;c(m,o,bus,'i'+n);set(bus,{['l'+n]:l,['d'+n]:-l*duck*(d==null?1:d)});c(kEnv.m,'o'+kEnv.n,bus,'c'+n);return n};
  // voice: pulses > envelope > gate. Returns the gate half
  const env=(o,role)=>half('attack',{a:o.a||.0008,h:o.h||0,d:o.d,r:role||0});
  const gate=(m,o,e,dep,acc)=>{const g=half('gate',{o:0,d:dep});c(m,o,g.m,'i'+g.n);c(e.m,'o'+e.n,g.m,'c'+g.n);if(acc)c(acc[0],acc[1],g.m,'a'+g.n);return g};

  // ---- kick
  const kp=half('attack',{a:.0004,h:0,d:is('techno')?R(.05,.09):R(.045,.08)}),ka=half('attack',{a:.0006,h:R(.02,.06),d:by({house:R(.26,.36),dub:R(.32,.48),techno:R(.26,.38),techhouse:R(.22,.32),tribal:R(.24,.34),rominimal:R(.18,.28)}),r:1});kEnv=ka;
  const ko=half('sinesaw',{n:R(29,33.5),w:is('techno')?R(0,.12):R(0,.05),m:by({house:R(.68,.8),dub:R(.58,.7),techno:R(.74,.88),techhouse:R(.7,.84),tribal:R(.66,.8),rominimal:R(.66,.82)})});
  for(const e of[kp,ka])c(clk,'p2',e.m,'p'+e.n);c(clk,'p2',ko.m,'s'+ko.n);c(kp.m,'o'+kp.n,ko.m,'f'+ko.n);
  const xk=by({house:[null,null,15],dub:[null],techno:[null,null,14],techhouse:[null,10,14],tribal:[null,7,11],rominimal:[null,null,15]}),ex=pick(xk);if(ex!=null)for(const[t,i]of[[kp.m,'p'+kp.n],[ka.m,'p'+ka.n],[ko.m,'s'+ko.n]])c(s1,'s'+ex,t,i);
  const kg=gate(ko.m,'o'+ko.n,ka,1),ke=half('equal',{l:R(.05,.35),h:R(0,.4),d:is('techno')?R(.3,.55):R(.1,.35)});c(kg.m,'o'+kg.n,ke.m,'i'+ke.n);
  const km=add('mixer');c(ke.m,'o'+ke.n,km,'i0');set(km,{l0:by({house:.8,dub:.8,techno:.83,techhouse:.81,tribal:.77,rominimal:.76})});LR(km,'mix');if(is('techno')&&ch(.5))send(ke.m,'o'+ke.n,0,R(.2,.34));

  // ---- noise drums: noise > fixed bands > gates
  const nz=add('noise'),bp=add('bandpass');c(nz,'white',bp,'in');
  const loc=add('locator');
  const he=env({d:by({house:R(.04,.09),dub:R(.03,.07),techno:R(.03,.08),techhouse:R(.03,.07),tribal:R(.04,.09),rominimal:R(.02,.06)})},4);
  const hm=pick(by({house:['all','pat','all'],dub:['pat','pat'],techno:['all','odd','even'],techhouse:['all','all','pat'],tribal:['all','pat','all'],rominimal:['pat','pat','pat']}));
  if(hm==='all')c(clk,'p1',he.m,'p'+he.n);else if(hm==='pat')steps(s2,dice(is('rominimal')?.42:is('dub')?.26:.5,odd,4),he,odd);else c(clk,hm,he.m,'p'+he.n);
  const hg=gate(bp,'b3',he,R(.7,1),[s1,'C']);{const ac=pick(['x.o.','o.x.','..x.','xoxo','.ox.']),o={};for(let i=0;i<16;i++)o['c'+i]={x:R(.8,1),o:R(.35,.6),'.':R(.03,.25)}[ac[i%4]];set(s1,o)}
  const oe=env({a:.001,h:R(.01,.04),d:by({house:R(.16,.3),dub:R(.12,.24),techno:R(.14,.26),techhouse:R(.12,.22),tribal:R(.12,.22),rominimal:R(.08,.18)})},5);
  steps(s1,pick(by({house:['..x...x...x...x.'],dub:['..x.......x.....','..........x.....','..x...x...x...x.'],techno:['..x...x...x...x.'],techhouse:['..x...x...x...x.','..x...x...x..xx.'],tribal:['..x...x...x...x.','......x.......x.'],rominimal:['..x...x...x...x.','......x.......x.','..x.......x.....']})),oe,16);
  const og=gate(bp,'b3',oe,R(.55,.8));const hmx=add('mixer',{l0:.85,l1:.8});c(hg.m,'o'+hg.n,hmx,'i0');c(og.m,'o'+og.n,hmx,'i1');c(hmx,'a',loc,'i0');set(loc,{p0:R(-.3,.3),l0:by({house:.84,dub:.74,techno:.8,techhouse:.84,tribal:.76,rominimal:.78}),c0:R(0,.25)});if(ch(.5))c(rs.m,'x'+rs.n,loc,'c0');
  const role=is('techno','dub')&&ch(.5)?2:3,ce=env({a:.0008,h:R(.005,.03),d:by({house:R(.12,.24),dub:R(.14,.3),techno:R(.1,.2),techhouse:R(.1,.2),tribal:R(.08,.18),rominimal:R(.06,.14)})},role);
  steps(s1,pick(by({house:['....x.......x...','....x.......x..x','....x..x....x...'],dub:['....x.......x...','............x...','....x...........'],techno:['....x.......x...','............x...'],techhouse:['....x.......x...','....x.......x..x','....x..x....x...'],tribal:['....x.......x...','............x...'],rominimal:['....x.......x...','............x...']})),ce,16);
  let csrc=[bp,'b2'];if(ch(.3)){const rg=half('ring',{m:R(.4,.8)}),so=half('square',{n:R(62,78),l:.9});c(bp,'b2',rg.m,'a'+rg.n);c(so.m,'AB'[so.n],rg.m,'b'+rg.n);csrc=[rg.m,'o'+rg.n]}
  const cg=gate(csrc[0],csrc[1],ce,1);const cb=onBus(cg.m,'o'+cg.n,by({house:.86,dub:.78,techno:.76,techhouse:.84,tribal:.78,rominimal:.76}),0);send(cg.m,'o'+cg.n,is('dub')?R(.45,.65):0,by({house:R(.35,.5),dub:R(.45,.65),techno:R(.35,.5),techhouse:R(.25,.4),tribal:R(.3,.45),rominimal:R(.3,.5)}));

  // ---- bass: row A of the first sequencer holds the tune, row B opens the filter
  const bassR=pick(by({house:['x..x..x...x..x..','..x..x.x..x.x...','x.....xx..x..x..','..xx..x...xx..x.'],dub:['x.....x.........','..x.......x..x..','x..x......x.....','......x...x.....'],techno:['.xxx.xxx.xxx.xxx','..x...x...x...x.','..xx..xx..xx..xx','.x.x.x.x.x.x.x.x'],techhouse:['..x..xx...x.x...','..xx..x..xx...x.','...x..x..xx..x.x','..x.x..x..x..xx.'],tribal:['..x...x..x....x.','...x..x....x..x.','..xx......xx....'],rominimal:['..x..x....x....x','...x......x..x..','......x..x....x.','..x....x..x.....']}));
  const deg=pick(by({house:[[0,0,3,7,10,12],[0,0,0,10,12,15]],dub:[[0,0,0,7,12],[0,0,3,10]],techno:[[0,0,0,0,1,12],[0,0,0,0,10,3]],techhouse:[[0,0,12,10,7],[0,0,3,12,15]],tribal:[[0,0,0,7,5],[0,0,3,10]],rominimal:[[0,0,12,7,3],[0,0,0,10,14]]}));
  {const o={};let first=true,last=0;for(let i=0;i<16;i++){const on=bassR[i]==='x';if(on){last=first||ch(is('techno')?.7:.5)?0:pick(deg);first=false}o['a'+i]=last/24;o['b'+i]=on&&ch(.4)?R(.55,1):R(0,.4)}set(s1,o)}
  const bNote=33+root+(root<-2?12:0),be=env({a:is('dub')?R(.004,.015):R(.001,.004),h:R(.02,is('techno')?.05:.1),d:by({house:R(.2,.4),dub:R(.4,.8),techno:R(.12,.24),techhouse:R(.14,.3),tribal:R(.18,.35),rominimal:R(.14,.32)})},8);steps(s1,bassR,be,16);
  const bk=pick(by({house:['square','saw','harm','fm'],dub:['saw','sub','harm'],techno:['fm','saw','square'],techhouse:['square','fm','saw'],tribal:['sub','fm','harm'],rominimal:['fm','harm','sub','square']}));let bsrc,bOsc,bi;
  if(bk==='square'){const o=half('square',{n:bNote,l:.85});bOsc=o.m;bi='p'+o.n;bsrc=[o.m,'AB'[o.n]]}
  else if(bk==='harm'){const o=add('harmon',{note:bNote}),x=add('mixer',{l0:1,l1:R(.4,.75),l2:R(.2,.6)});bOsc=o;bi='pitch';c(o,'h1',x,'i0');c(o,'h2',x,'i1');c(o,'h'+pick([3,4,5]),x,'i2');bsrc=[x,'a']}
  else{const o=half('sinesaw',{n:bNote,w:bk==='saw'?R(.5,1):bk==='sub'?R(.05,.25):R(0,.2)});bOsc=o.m;bi='p'+o.n;bsrc=[o.m,'o'+o.n];if(bk==='fm'){const q=half('sinesaw',{n:bNote+pick([0,12,12,19,24]),f:R(-.03,.03)});for(const[s,j]of[[s1,'A'],[kv,'pitch']])c(s,j,q.m,'p'+q.n);const fg=half('gate',{o:R(0,.12),d:R(.4,.9)});c(q.m,'o'+q.n,fg.m,'i'+fg.n);c(be.m,'o'+be.n,fg.m,'c'+fg.n);c(fg.m,'o'+fg.n,o.m,'f'+o.n);set(o.m,{['m'+o.n]:R(.25,.5)})}}
  c(s1,'A',bOsc,bi);c(kv,'pitch',bOsc,bi);
  const bcv=half('cvproc',{x:R(.25,.6),y:R(.15,.5),v:0});c(be.m,'o'+be.n,bcv.m,'x'+bcv.n);c(s1,'B',bcv.m,'y'+bcv.n);let bf,bfi;
  if(is('techno','techhouse')&&ch(.6)||ch(.25)){bf=add('sharpf',{lo:22,hi:by({house:R(200,420),dub:R(140,260),techno:R(200,480),techhouse:R(220,480),tribal:R(180,340),rominimal:R(180,380)}),hic:R(.5,.8),edge:is('techno','techhouse')?R(.4,.78):R(.2,.6)});c(bsrc[0],bsrc[1],bf,'in');c(bcv.m,'o'+bcv.n,bf,'ch');bfi='hi';bsrc=[bf,'out']}
  else{const f=half('lowpass',{f:by({house:R(200,420),dub:R(150,300),techno:R(220,480),techhouse:R(240,500),tribal:R(180,360),rominimal:R(200,420)}),c:R(.45,.75)});bf=f.m;c(bsrc[0],bsrc[1],f.m,'i'+f.n);c(bcv.m,'o'+bcv.n,f.m,'c'+f.n);bfi='f'+f.n;bsrc=[f.m,'o'+f.n]}
  const bg=gate(bsrc[0],bsrc[1],be,1);let bo=[bg.m,'o'+bg.n];if(is('techno','techhouse')||ch(.4)){const q=half('equal',{l:R(0,.25),h:R(-.2,.2),d:R(.15,.45)});c(bo[0],bo[1],q.m,'i'+q.n);bo=[q.m,'o'+q.n]}
  const bb=onBus(bo[0],bo[1],by({house:.8,dub:.86,techno:.76,techhouse:.8,tribal:.78,rominimal:.8}),1.1);

  // ---- second sequencer: percussion tune, filter movement
  {const sc=pick([[0,3,7,10,12],[0,5,7,12],[0,0,7,12,15],[0,2,7,9,14]]),o={};for(let i=0;i<16;i++){o['a'+i]=pick(sc)/24;o['b'+i]=rnd();o['c'+i]=ch(.5)?R(.7,1):R(.2,.5)}set(s2,o)}
  const pe=env({a:.0006,h:R(0,.012),d:by({house:R(.06,.18),dub:R(.1,.25),techno:R(.05,.16),techhouse:R(.05,.14),tribal:R(.12,.28),rominimal:R(.03,.12)})},7);
  steps(s2,is('tribal')?pick(['x..xx.x...x.x.x.','..x.x..x..x.xx..','x.xxx.x.xxx.x.xx']):is('techno')?pick(['x..x..x...x..x..','..x..x....x..x.x','x.x..x.xx.x..x..']):dice(is('rominimal')?.34:is('dub')?.18:.27,16,2),pe,odd);
  const pn=is('tribal')?R(50,60):is('techno')?57+root+pick([0,12]):is('rominimal')?R(62,80):R(56,72),pk=pick(by({house:['fm','harm','ring'],dub:['ring','fm','shift'],techno:['fm','ring','shift'],techhouse:['fm','ring','harm'],tribal:['fm','drum','fm'],rominimal:['fm','ring','shift','harm']}));let ps;
  const tune=(h,i)=>c(s2,'A',h,i);
  if(pk==='fm'||pk==='drum'){const a=half('sinesaw',{n:pn,w:0,m:pk==='drum'?R(.25,.4):R(.2,.5)});tune(a.m,'p'+a.n);if(pk==='fm'){const b=half('sinesaw',{n:pn+pick([7,14,19.3,5.98,26.2])});tune(b.m,'p'+b.n);c(b.m,'o'+b.n,a.m,'f'+a.n)}else c(pe.m,'o'+pe.n,a.m,'f'+a.n);ps=[a.m,'o'+a.n]}
  else if(pk==='ring'){const q=add('square',{n0:pn,n1:pn+pick([6.1,10.7,13.4,17.2])}),g=half('ring',{m:R(.7,1)});tune(q,'p0');c(q,'A',g.m,'a'+g.n);c(q,'B',g.m,'b'+g.n);ps=[g.m,'o'+g.n]}
  else if(pk==='harm'){const h=add('harmon',{note:pn-12}),x=add('mixer',{l3:R(.5,.9),l4:R(.4,.8),l5:R(.3,.7)});tune(h,'pitch');[pick([2,3]),pick([4,5,6]),pick([7,8,9])].forEach((k,i)=>c(h,'h'+k,x,'i'+(3+i)));ps=[x,'b']}
  else{const sh=add('shifter',{hz:R(-500,500),cv:R(.1,.6)});const q=half('square',{n:pn});tune(q.m,'p'+q.n);c(q.m,'AB'[q.n],sh,'in');c(rs.m,'y'+rs.n,sh,'cvi');ps=[sh,pick(['up','down'])]}
  const pg=gate(ps[0],ps[1],pe,R(.7,1),[s2,'C']);c(pg.m,'o'+pg.n,loc,'i1');set(loc,{p1:R(-.5,.5),c1:R(.1,.6),l1:by({house:.74,dub:.68,techno:.72,techhouse:.76,tribal:.76,rominimal:.76})});c(rs.m,'y'+rs.n,loc,'c1');c(loc,'l0',con,'L');c(loc,'l1',con,'L');c(loc,'r0',con,'R');c(loc,'r1',con,'R');
  c(pe.m,'e'+pe.n,rs.m,'p'+rs.n);send(pg.m,'o'+pg.n,by({house:R(.3,.5),dub:R(.55,.75),techno:R(.35,.55),techhouse:R(.25,.45),tribal:R(.25,.4),rominimal:R(.4,.65)}),0);
  // tom, always in Tribal
  if(is('tribal')||ch(.4)){const te=env({a:.0006,h:.01,d:is('tribal')?R(.16,.32):R(.1,.22)},6),t=half('sinesaw',{n:R(40,50),m:R(.25,.42)});steps(s2,is('tribal')?pick(['..x...xx..x..xx.','x..x..x..x..x.xx','....x.x.....x.xx']):dice(.13,16,1),te,odd);c(te.m,'o'+te.n,t.m,'f'+t.n);const tv=half('cvproc',{x:R(.05,.13)});c(s2,'B',tv.m,'x'+tv.n);c(tv.m,'o'+tv.n,t.m,'p'+t.n);const g=gate(t.m,'o'+t.n,te,1,[s2,'C']);onBus(g.m,'o'+g.n,is('tribal')?.8:.68,.4);send(g.m,'o'+g.n,0,R(.2,.4))}

  // ---- chords or a lead line: the eight stage sequencer changes the harmony
  const lfo=half('integr',{u:R(4,14),d:R(4,14),m:1}),lfo2=half('integr',{u:R(7,22),d:R(7,22),m:1});
  const chords=is('house','dub')||ch(by({rominimal:.5,techhouse:.45,techno:.4,tribal:.25}));let ff,ffi,ed;
  if(chords){
    c(slow,'p1',s3,'clk');const pr=pick(is('dub','techno')?[[0,0,0,0],[0,0,3,0],[0,0,0,-2+12],[0,3,0,0]]:[[0,0,3,5],[0,5,3,10],[0,0,10,7],[0,3,0,5]]),o={len:pick([4,4,8])};for(let i=0;i<8;i++){o['a'+i]=pr[i%4]/24;o['b'+i]=rnd();o['c'+i]=rnd()}set(s3,o);
    const v=pick(by({house:[[0,3,7,10],[3,7,10,14],[0,7,10,15],[0,3,10,17]],dub:[[0,3,7,10],[0,7,12,15],[0,3,7,14]],techno:[[0,3,7,12],[0,7,12,19]],techhouse:[[0,3,7,10],[0,7,10,12]],tribal:[[0,7,12],[0,3,10]],rominimal:[[0,7,10,14],[0,3,10,14],[0,7,14,17]]})),b=57+root+(root>1?-12:0),x=add('mixer');
    const sqr=ch(.4),w=is('dub')?R(.4,.8):R(.35,1);v.forEach((n,i)=>{const h=sqr?half('square',{n:b+n,f:(i%2?1:-1)*R(.02,.08),l:.75}):half('sinesaw',{n:b+n,f:(i%2?1:-1)*R(.02,.08),w});c(s3,'A',h.m,'p'+h.n);c(kv,'pitch',h.m,'p'+h.n);c(h.m,sqr?'AB'[h.n]:'o'+h.n,x,'i'+i);set(x,{['l'+i]:.72})});
    ed=env({a:is('dub')?R(.001,.01):.0015,h:R(.01,.06),d:is('dub')?R(.16,.45):R(.16,.5)},9);
    steps(s1,pick(by({house:['x..x..x...x..x..','..x..x....x..x..','x.....x..x......','..x...x...x...x.'],dub:['..x.............','..x..x..........','...x......x.....','..x.......x.....'],techno:['..x.............','...x..x..x......'],techhouse:['...x......x.....','......x...x.....'],tribal:['......x.........','...x......x.....'],rominimal:['...x............','......x....x....']})),ed,16);
    ff=add('sharpf',{lo:is('dub')?R(160,320):R(120,260),hi:is('dub')?R(380,900):R(600,1700),hic:R(.35,.6),edge:is('dub')?R(.45,.8):R(.25,.6)});ffi='hi';c(x,'mix',ff,'in');const cv=half('cvproc',{x:R(.35,.7),y:R(.15,.45),v:0});c(ed.m,'o'+ed.n,cv.m,'x'+cv.n);c(lfo.m,'o'+lfo.n,cv.m,'y'+cv.n);c(cv.m,'o'+cv.n,ff,'ch');
    const g=gate(ff,'out',ed,1);let q=[g.m,'o'+g.n];if(ch(is('dub','rominimal')?.5:.35)){const p=add('phaser',{sh:R(.2,.5),cv:R(.3,.6),mix:R(.6,1),fb:R(.1,.6)});c(q[0],q[1],p,'in');c(lfo2.m,'o'+lfo2.n,p,'cvi');q=[p,'out']}
    onBus(q[0],q[1],by({house:.74,dub:.72,techno:.7,techhouse:.7,tribal:.68,rominimal:.7}));send(q[0],q[1],is('dub')?R(.7,.9):R(.35,.55),is('dub')?R(.4,.6):R(.35,.55));
  }else{
    c(clk,'p1',s3,'clk');const sc=pick([[0,3,7,10,12],[0,7,12,15],[0,0,12,19]]),o={len:pick([5,7,8,6,3])};for(let i=0;i<8;i++){o['a'+i]=pick(sc)/24;o['b'+i]=rnd();o['c'+i]=R(.3,1)}set(s3,o);
    const wv={note:57+root,smooth:R(.3,1)};const h1=R(.3,1),h2=R(-.7,.7),h3=R(-.5,.5);for(let i=0;i<16;i++){const a=(i+.5)/16*2*Math.PI;wv['w'+i]=Math.max(-1,Math.min(1,(Math.sin(a)*h1+Math.sin(a*2)*h2+Math.sin(a*3)*h3)/1.1))}
    const wo=add('wavesyn',wv);c(s3,'A',wo,'pitch');c(kv,'pitch',wo,'pitch');ed=env({a:.001,h:.005,d:R(.06,.22)},10);{const n=o.len;let k=0;for(let i=0;i<n;i++)if(i===0||ch(.3)){c(s3,'s'+i,ed.m,'p'+ed.n);k++}}
    ff=add('sharpf',{lo:R(120,300),hi:R(500,1600),hic:R(.4,.7),edge:R(.4,.8)});ffi='hi';c(wo,'out',ff,'in');const cv=half('cvproc',{x:R(.2,.5),y:R(.2,.5)});c(s3,'B',cv.m,'x'+cv.n);c(lfo.m,'o'+lfo.n,cv.m,'y'+cv.n);c(cv.m,'o'+cv.n,ff,'ch');
    const g=gate(ff,'out',ed,1,[s3,'C']);onBus(g.m,'o'+g.n,by({house:.72,dub:.7,techno:.76,techhouse:.74,tribal:.7,rominimal:.72}));send(g.m,'o'+g.n,R(.45,.65),R(.3,.5))}

  // ---- texture: noise or overtones through the octave filter, opened by a slow integrator
  if(ch(by({dub:.8,house:.3,techno:.6,techhouse:.3,tribal:.5,rominimal:.65}))){const fm=add('formant'),o={};for(let i=0;i<8;i++)o['b'+i]=i<1?.05:R(.1,.95)*(i>5?.6:1);set(fm,o);
    if(is('dub')||ch(.45))c(nz,'pink',fm,'in');else{const h=add('harmon',{note:45+root}),x=add('mixer');seq6().forEach((k,i)=>{c(h,'h'+k,x,'i'+i);set(x,{['l'+i]:R(.3,.7)})});if(chords)c(s3,'A',h,'pitch');c(x,'mix',fm,'in')}
    const g=half('gate',{o:R(.08,.2),d:R(.3,.7)});c(fm,'all',g.m,'i'+g.n);c(lfo2.m,'o'+lfo2.n,g.m,'c'+g.n);if(bn<6){onBus(g.m,'o'+g.n,is('dub')?R(.42,.55):R(.4,.52));send(g.m,'o'+g.n,0,R(.3,.5))}}
  function seq6(){const a=[1,2,3,4,5,6,7,8,9,10],r=[];while(r.length<4)r.push(a.splice(Math.floor(rnd()*a.length),1)[0]);return r}

  // ---- free cables: how many depends on Wildness
  c(slow,'p2',rv.m,'p'+rv.n);
  const free=[];const F=(k,j,fn)=>mods.filter(m=>m.k===k).forEach(m=>{if(!cables.some(q=>q[2]===m.id&&q[3]===M.by[k].ii[j]))free.push([m,j,()=>set(m,fn())])});
  F('sinesaw','f0',()=>({m0:R(.05,.14)}));F('sinesaw','f1',()=>({m1:R(.05,.14)}));F('square','f1',()=>({m1:R(.05,.14)}));F('wavesyn','fmi',()=>({fm:R(.05,.16)}));F('sharpf','cl',()=>({loc:R(.1,.4)}));F('phaser','cvi',()=>({cv:R(.2,.7)}));F('harmon','fmi',()=>({fm:R(.04,.12)}));F('shifter','cvi',()=>({cv:R(.1,.6)}));
  const src=[[rv.m,'x'+rv.n],[rv.m,'y'+rv.n],[lfo.m,'o'+lfo.n],[lfo2.m,'o'+lfo2.n],[s2,'B'],[s3,'C'],[pe.m,'o'+pe.n]];
  for(let i=Math.round(wild*8);i>0&&free.length;i--){const s=pick(src),d=free.splice(Math.floor(rnd()*free.length),1)[0];if(d[0]===ko.m&&d[1]==='f'+ko.n)continue;d[2]();c(s[0],s[1],d[0],d[1])}
  if(!cables.some(q=>q[0]===rv.m.id)){const x=half('cvproc',{x:R(.05,.2)});c(rv.m,'x'+rv.n,x.m,'x'+x.n);c(x.m,'o'+x.n,loc,'c0')}
  const P=(m,k)=>[m.id,M.by[m.k].pi[k]],slots=[P(bus,'l'+bb),P(bf,bfi),P(be.m,'d'+be.n),P(ff,ffi),P(ed.m,'d'+ed.n),P(con,'fb'),P(rvb,'l0'),P(con,'sat')];
  layout(mods);return{bpm,mods,cables,slots}
}
const num=v=>{const s=(+v).toFixed(5);return s.includes('.')?s.replace(/\.?0+$/,''):s};
function toText(P){const o=['HW1 '+num(P.bpm)];for(const m of P.mods)o.push('m '+m.id+' '+M.by[m.k].t+' '+num(m.x)+' '+num(m.y)+' '+m.p.map(num).join(' '));for(const c of P.cables)o.push('c '+c.join(' '));P.slots.forEach((s,i)=>{if(!s)return;const m=P.mods.find(m=>m.id===s[0]);if(!m)return;const q=M.by[m.k].p[s[1]];o.push('a '+i+' '+s[0]+' '+s[1]+' '+num(q[2])+' '+num(q[3])+' '+(q[5]==='l'?1:0))});return o.join('\n')}
function fromText(t){const L=String(t).split('\n'),h=L[0].split(' ');if(h[0]!=='HW1'||!(+h[1]>=40&&+h[1]<=220))return null;const P={bpm:+h[1],mods:[],cables:[],slots:[]};for(const l of L.slice(1)){const a=l.trim().split(/\s+/),v=a.slice(1).map(Number);if(v.some(x=>!isFinite(x)))return null;if(a[0]==='m'){const d=M[v[1]];if(!d||P.mods.length>=64||P.mods.some(m=>m.id===v[0]))return null;P.mods.push({id:v[0],k:d.k,x:v[2],y:v[3],p:d.p.map((q,i)=>v[4+i]==null?q[4]:Math.min(q[3],Math.max(q[2],v[4+i])))})}else if(a[0]==='c')P.cables.push(v.slice(0,4));else if(a[0]==='a'&&v[0]>=0&&v[0]<32)P.slots[v[0]]=[v[1],v[2]]}
  const by={};P.mods.forEach(m=>by[m.id]=M.by[m.k]);P.cables=P.cables.filter(c=>by[c[0]]&&by[c[2]]&&by[c[0]].o[c[1]]&&by[c[2]].i[c[3]]);for(let i=0;i<32;i++){const s=P.slots[i];P.slots[i]=s&&by[s[0]]&&by[s[0]].p[s[1]]?s:null}return P}
if(typeof module!=='undefined')module.exports={generate,toText,fromText,layout,STYLES,SLOTS};
