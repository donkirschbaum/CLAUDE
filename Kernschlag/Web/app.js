'use strict';
const NTRK=8,NPAT=8,NSTEP=64,NSF=9,NG=GLOBAL.length,NT=TRACK.length,NP=NG+NTRK*NT,NS=NPAT*NTRK*NSTEP*NSF;
const gi=k=>GLOBAL.findIndex(p=>p[0]===k), ti=k=>TRACK.findIndex(p=>p[0]===k);
const F={on:0,vel:1,prob:2,micro:3,ratch:4,cond:5,lpit:6,ldec:7,ltone:8};
const stepDef=f=>f===1?.8:(f===2||f===4)?1:f>=6?-1:0;
const PLUGIN=!!(window.__JUCE__&&window.__JUCE__.backend);
const EMBED=window.self!==window.top; // eingebettete Vorschau: Downloads sind dort gesperrt
const P=new Float32Array(NP),B=new Float32Array(NTRK*NT),S=new Float32Array(NS);
for(let i=0;i<NG;i++)P[i]=GLOBAL[i][4];
for(let t=0;t<NTRK;t++)for(let i=0;i<NT;i++)P[NG+t*NT+i]=B[t*NT+i]=TRACK[i][4];
for(let i=0;i<NS;i++)S[i]=stepDef(i%NSF);
const sent={P:P.slice(),B:B.slice(),S:S.slice()};
const samples=Array(8).fill(null);
let sel=0,page=0,lane='vel',playing=false,now={step:Array(8).fill(-1),meter:Array(8).fill(0),pat:0},undo=[],clip=null;

const G=k=>P[gi(k)], setG=(k,v)=>{P[gi(k)]=v};
const T=(t,k)=>P[NG+t*NT+ti(k)], setT=(t,k,v)=>{P[NG+t*NT+ti(k)]=v};
const sidx=(p,t,s,f)=>((p*NTRK+t)*NSTEP+s)*NSF+f;
const pat=()=>G('pattern')|0;
const st=(t,s,f)=>S[sidx(pat(),t,s,f)], setSt=(t,s,f,v)=>{S[sidx(pat(),t,s,f)]=v};

/* ---------- Audio / Brücke ---------- */
let ctx=null,node=null,audioBusy=null,hostBpm=0;
const wasmBytes=()=>Uint8Array.from(atob(WASM),c=>c.charCodeAt(0)).buffer;
// Klangkern-Anbindung; läuft im AudioWorklet oder (Ersatzweg) direkt auf der Seite
function makeCore(bytes,rate){
  const m=new WebAssembly.Module(bytes),imp={};
  for(const d of WebAssembly.Module.imports(m))(imp[d.module]=imp[d.module]||{})[d.name]=()=>0;
  const x=new WebAssembly.Instance(m,imp).exports;if(x._initialize)x._initialize();x.init(rate);
  const f=(p,n)=>new Float32Array(x.memory.buffer,p,n);
  return{
    msg(m){if(m.t==='d'){const a=f(x[m.a](),m.len);for(let i=0;i<m.d.length;i+=2)a[m.d[i]]=m.d[i+1]}
      else if(m.t==='smp'){f(x.smp(m.tr),m.pcm.length).set(m.pcm);x.smpset(m.tr,m.pcm.length,m.rate)}
      else if(m.t==='trig')x.trig(m.tr,m.v)
      else if(m.t==='play'){m.on?x.start():x.stop()}},
    block(){x.run();return[f(x.bl(),128),f(x.br(),128)]},
    info(){const i=f(x.inf(),18);return{step:Array.from(i.slice(0,8)),meter:Array.from(i.slice(8,16)),pat:i[16]}}
  };
}
const WORKLET=`${makeCore.toString()}
class KS extends AudioWorkletProcessor{
 constructor(o){super();this.n=0;this.c=makeCore(o.processorOptions.wasm,sampleRate);this.port.onmessage=e=>this.c.msg(e.data)}
 process(_,out){const[l,r]=this.c.block();out[0][0].set(l);(out[0][1]||out[0][0]).set(r);if(++this.n%12===0)this.port.postMessage(this.c.info());return true}}
registerProcessor('ks',KS);`;
async function viaWorklet(){
  if(!ctx.audioWorklet)throw Error('kein AudioWorklet');
  try{await ctx.audioWorklet.addModule(URL.createObjectURL(new Blob([WORKLET],{type:'text/javascript'})))}
  catch(e){await ctx.audioWorklet.addModule('data:text/javascript;charset=utf-8,'+encodeURIComponent(WORKLET))}
  const n=new AudioWorkletNode(ctx,'ks',{outputChannelCount:[2],processorOptions:{wasm:wasmBytes()}});
  await new Promise((ok,no)=>{const t=setTimeout(()=>{n.disconnect();no(Error('Worklet antwortet nicht'))},900);
    n.port.onmessage=e=>{clearTimeout(t);now=e.data;n.port.onmessage=e=>{now=e.data};ok()};n.connect(ctx.destination)});
  return n;
}
function viaScript(){
  const core=makeCore(wasmBytes(),ctx.sampleRate),n=ctx.createScriptProcessor(1024,1,2);
  n.onaudioprocess=e=>{const L=e.outputBuffer.getChannelData(0),R=e.outputBuffer.getChannelData(1);
    for(let i=0;i<L.length;i+=128){const[l,r]=core.block();L.set(l,i);R.set(r,i)}now=core.info()};
  n.connect(ctx.destination);n.port={postMessage:m=>core.msg(m)};return n;
}
function audio(){
  if(PLUGIN)return Promise.resolve();
  if(!ctx){const AC=window.AudioContext||window.webkitAudioContext;if(!AC)return Promise.reject(Error('Dieser Browser kann kein Web Audio'));
    ctx=new AC({latencyHint:'interactive'});
    try{if(navigator.audioSession)navigator.audioSession.type='playback'}catch(e){} // iPhone: auch bei Stummschalter
    const s=ctx.createBufferSource();s.buffer=ctx.createBuffer(1,1,22050);s.connect(ctx.destination);s.start(0)}
  if(ctx.state!=='running')ctx.resume();
  if(!audioBusy)audioBusy=(async()=>{
    try{node=await viaWorklet()}catch(e){console.warn('Ersatzweg:',e.message);node=viaScript()}
    sent.P.fill(NaN);sent.B.fill(NaN);sent.S.fill(NaN);flush();samples.forEach((s,t)=>s&&sendSample(t));
  })().catch(e=>{audioBusy=null;throw e});
  return audioBusy;
}
function toEngine(m){ if(PLUGIN)window.__JUCE__.backend.emitEvent('ui',m); else if(node)node.port.postMessage(m); }
function flush(){ // schickt nur geänderte Werte
  for(const[a,len,cur_,old]of[['par',NP,P,sent.P],['bsc',NTRK*NT,B,sent.B],['stp',NS,S,sent.S]]){
    if(!PLUGIN&&!node)break;const d=[];
    for(let i=0;i<len;i++)if(cur_[i]!==old[i]){d.push(i,cur_[i]);old[i]=cur_[i]}
    if(d.length)toEngine({t:'d',a,len,d});
  }
}
function b64(pcm){const u=new Uint8Array(Int16Array.from(pcm,v=>Math.max(-1,Math.min(1,v))*32767).buffer);let s='';for(let i=0;i<u.length;i+=8192)s+=String.fromCharCode.apply(null,u.subarray(i,i+8192));return btoa(s)}
function unb64(s){const b=atob(s),u=new Uint8Array(b.length);for(let i=0;i<b.length;i++)u[i]=b.charCodeAt(i);return Float32Array.from(new Int16Array(u.buffer),v=>v/32767)}
function sendSample(t){const s=samples[t];if(!s)return;toEngine(PLUGIN?{t:'smp',tr:t,rate:s.rate,name:s.name,b64:b64(s.pcm)}:{t:'smp',tr:t,rate:s.rate,pcm:s.pcm})}
async function loadSample(t,file){
  const c=new OfflineAudioContext(1,1,48000),buf=await c.decodeAudioData(await file.arrayBuffer());
  const n=Math.min(buf.length,48000*4),pcm=new Float32Array(n);
  for(let ch=0;ch<buf.numberOfChannels;ch++){const d=buf.getChannelData(ch);for(let i=0;i<n;i++)pcm[i]+=d[i]/buf.numberOfChannels}
  samples[t]={pcm,rate:buf.sampleRate,name:file.name};push();setT(t,'type',15);await audio();sendSample(t);changed();say('Sample geladen');
}
async function hit(t){try{await audio();flush();toEngine({t:'trig',tr:t,v:.9})}catch(e){say('Kein Ton: '+e.message)}}
async function togglePlay(){
  playing=!playing;render();
  try{await audio();flush();toEngine({t:'play',on:playing});if(ctx&&ctx.state!=='running')say('Audio blockiert – bitte nochmal auf Start tippen')}
  catch(e){playing=false;render();say('Kein Ton: '+e.message)}
}

/* ---------- Undo, Speichern ---------- */
function push(){undo.push([P.slice(),B.slice(),S.slice()]);if(undo.length>60)undo.shift()}
function doUndo(){const u=undo.pop();if(!u)return say('Nichts zurückzunehmen');P.set(u[0]);B.set(u[1]);S.set(u[2]);changed()}
let saveT=0;
function changed(){flush();render();clearTimeout(saveT);saveT=setTimeout(autosave,400)}
function project(withSamples){const sp=[];for(let i=0;i<NS;i++)if(S[i]!==Math.fround(stepDef(i%NSF)))sp.push(i,+S[i].toFixed(4));
  const o={app:'kernschlag',v:1,p:Array.from(P),b:Array.from(B),s:sp};
  if(withSamples)o.samples=samples.map(s=>s&&{name:s.name,rate:s.rate,b64:b64(s.pcm)});return o}
function applyProject(o){
  if(o.app!=='kernschlag'||o.p.length!==NP)throw Error('Kein KERNSCHLAG-Projekt');
  P.set(o.p);B.set(o.b);for(let i=0;i<NS;i++)S[i]=stepDef(i%NSF);for(let i=0;i<o.s.length;i+=2)S[o.s[i]]=o.s[i+1];
  if(o.samples)o.samples.forEach((s,t)=>{samples[t]=s?{name:s.name,rate:s.rate,pcm:unb64(s.b64)}:null;sendSample(t)});
}
function autosave(){if(!PLUGIN)try{localStorage.setItem('kernschlag',JSON.stringify(project(false)))}catch(e){}}
function download(name,data,type){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([data],{type}));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),5000)}
function say(m){say.text=m;const e=document.getElementById('msg');if(e)e.textContent=m;clearTimeout(say.t);say.t=setTimeout(()=>{say.text='';const e=document.getElementById('msg');if(e)e.textContent=''},5000)}

/* ---------- WAV- und MIDI-Export (Browser) ---------- */
async function exportWav(){
  say('Rechne …');const {instance,module}=await WebAssembly.instantiate(wasmBytes(),new Proxy({},{get:()=>new Proxy({},{get:()=>()=>0})}));
  const x=instance.exports;if(x._initialize)x._initialize();const rate=48000;x.init(rate);
  const f=(p,n)=>new Float32Array(x.memory.buffer,p,n);
  f(x.par(),NP).set(P);f(x.bsc(),NTRK*NT).set(B);f(x.stp(),NS).set(S);
  samples.forEach((s,t)=>{if(s){f(x.smp(t),s.pcm.length).set(s.pcm);x.smpset(t,s.pcm.length,s.rate)}});
  const bars=barsTotal(),frames=Math.round(bars*16*(60/G('bpm')/4)*rate),out=new Int16Array(frames*2);x.start();
  for(let i=0;i<frames;i+=128){x.run();const l=f(x.bl(),128),r=f(x.br(),128);for(let j=0;j<128&&i+j<frames;j++){out[2*(i+j)]=l[j]*32767;out[2*(i+j)+1]=r[j]*32767}}
  const h=new DataView(new ArrayBuffer(44)),w=(o,s)=>[...s].forEach((c,i)=>h.setUint8(o+i,c.charCodeAt(0)));
  w(0,'RIFF');h.setUint32(4,36+out.byteLength,true);w(8,'WAVEfmt ');h.setUint32(16,16,true);h.setUint16(20,1,true);h.setUint16(22,2,true);h.setUint32(24,rate,true);h.setUint32(28,rate*4,true);h.setUint16(32,4,true);h.setUint16(34,16,true);w(36,'data');h.setUint32(40,out.byteLength,true);
  download('kernschlag.wav',new Blob([h.buffer,out.buffer]),'audio/wav');say('WAV gespeichert');
}
const chainList=()=>{const c=G('chain')|0;const l=[...Array(8).keys()].filter(i=>c>>i&1);return l.length?l:[pat()]};
const barsTotal=()=>Math.max(chainList().length,Math.ceil(Math.max(...[...Array(8).keys()].map(t=>T(t,'len')))/16),1)*(chainList().length>1?1:2);
function exportMidi(){
  const ev=[],tick=120,list=chainList();
  for(let k=0;k<barsTotal()*16;k++)for(let t=0;t<8;t++){const p=list[(k/16|0)%list.length],s=k%T(t,'len'),o=sidx(p,t,s,0);
    if(S[o]>.5){const r=S[o+4]|0||1;for(let i=0;i<r;i++){const at=Math.max(0,Math.round((k+S[o+3]*.49+(k&1?G('swing')*.45:0)+i/r)*tick));ev.push([at,0x99,36+t,Math.max(1,S[o+1]*127|0)],[at+tick/r/2|0,0x89,36+t,0])}}}
  ev.sort((a,b)=>a[0]-b[0]);const v=n=>{const b=[n&127];while(n>>=7)b.unshift(n&127|128);return b};
  const us=Math.round(6e7/G('bpm'));let d=[0,255,81,3,us>>16&255,us>>8&255,us&255],last=0;
  for(const e of ev){d.push(...v(e[0]-last),e[1],e[2],e[3]);last=e[0]}d.push(0,255,47,0);
  const n=d.length;download('kernschlag.mid',new Uint8Array([77,84,104,100,0,0,0,6,0,0,0,1,1,224,77,84,114,107,n>>>24,n>>16&255,n>>8&255,n&255,...d]),'audio/midi');
}

/* ---------- Zufall ---------- */
const R=Math.random, ri=(a,b)=>a+Math.floor(R()*(b-a+1)), ru=(a,b)=>a+R()*(b-a), pick=a=>a[ri(0,a.length-1)], maybe=(p,a,b,d=0)=>R()<p?ru(a,b):d;
const RT={type:()=>ri(0,14),mode:()=>ri(0,3),pitch:()=>ru(.1,.85),decay:()=>ru(.1,.7),tone:()=>ru(.1,.9),shape:()=>R(),fm:()=>maybe(.4,.05,.8),noise:()=>maybe(.6,0,.6),
 sweep:()=>ru(0,.8),swt:()=>ru(.05,.7),atk:()=>maybe(.1,0,.4),cut:()=>maybe(.35,.45,.95,1),res:()=>ru(0,.6),ftype:()=>R()<.75?0:ri(1,2),drive:()=>maybe(.35,0,.6),crush:()=>maybe(.15,.1,.7),
 level:()=>ru(.6,.9),pan:()=>ru(.3,.7),sdly:()=>maybe(.25,.1,.6),srev:()=>maybe(.35,.1,.6),lrate:()=>R(),ldep:()=>maybe(.3,.05,.6),ldest:()=>ri(0,4),len:()=>pick([16,16,16,16,12,8,24,32,15,7]),pmode:()=>R()<.8?0:ri(1,3),
 bpm:()=>ri(80,165),swing:()=>maybe(.5,.05,.5),master:()=>ru(.7,.85),mdrive:()=>ru(0,.5),comp:()=>ru(0,.7),djf:()=>maybe(.3,.25,.75,.5),dtime:()=>pick([1,2,3,3,4,6,8]),dfb:()=>ru(.1,.7),dtone:()=>R(),dlvl:()=>ru(.3,.9),rsize:()=>R(),rdamp:()=>R(),rlvl:()=>ru(.3,.8),morph:()=>R(),pdec:()=>ru(.3,.7)};
const rndT=(t,keys)=>keys.forEach(k=>setT(t,k,RT[k]()));
const SOUND=['mode','pitch','decay','tone','shape','fm','noise','sweep','swt','atk','cut','res','ftype','drive','crush','lrate','ldep','ldest'], FXT=['drive','crush','sdly','srev'];
const DENS={0:[.55,4],1:[.5,8],2:[.18,0],3:[.7,2],4:[.08,0],5:[.35,8],6:[.2,0],7:[.15,0],8:[.1,0],9:[.25,0],10:[.2,0],11:[.4,0],12:[.3,0],13:[.12,0],14:[.2,0],15:[.25,0]};
function rndPattern(t){const type=T(t,'type')|0,[d,acc]=DENS[type];
  for(let s=0;s<NSTEP;s++){let on=R()<d*.6;
    if(type===0)on=(s%4===0&&R()<.85)||R()<.1; else if(type===1||type===5)on=(s%8===4&&R()<.9)||R()<.06; else if(type===3)on=R()<d; 
    setSt(t,s,F.on,on?1:0);setSt(t,s,F.vel,acc&&s%acc===0?ru(.8,1):ru(.45,.85));setSt(t,s,F.prob,1);setSt(t,s,F.micro,0);setSt(t,s,F.ratch,1);setSt(t,s,F.cond,0);[6,7,8].forEach(f=>setSt(t,s,f,-1));}}
const RL={vel:()=>ru(.3,1),prob:()=>R()<.65?1:ru(.25,.9),micro:()=>R()<.6?0:ru(-.35,.35),ratch:()=>R()<.82?1:ri(2,4),cond:()=>R()<.75?0:ri(1,6),lpit:()=>R()<.65?-1:R(),ldec:()=>R()<.7?-1:ru(0,.8),ltone:()=>R()<.7?-1:R()};
const rndLane=(t,f)=>{for(let s=0;s<NSTEP;s++)setSt(t,s,F[f],RL[f]())};
function euclid(t,k){const n=T(t,'len')|0;k=k??ri(1,Math.max(1,n*.6|0));const rot=ri(0,n-1);for(let s=0;s<n;s++)setSt(t,(s+rot)%n,F.on,(s*k)%n<k?1:0)}
const KIT=[[0],[1,5],[3],[3,4],[2,8,9],[6,7,9],[11,12,13],[10,14,9]];
const rndKit=()=>{for(let t=0;t<8;t++){setT(t,'type',pick(KIT[t]));rndT(t,SOUND.filter(k=>!['atk','ftype','crush','drive','cut','ldep'].includes(k)));
  setT(t,'atk',0);setT(t,'ftype',0);setT(t,'cut',1);setT(t,'crush',0);setT(t,'ldep',maybe(.15,.05,.3));setT(t,'drive',maybe(.3,0,.35));rndT(t,['sdly','srev','pan']);
  if(t===0){setT(t,'pitch',ru(.15,.6));setT(t,'decay',ru(.3,.6));setT(t,'pan',.5);setT(t,'noise',0);setT(t,'fm',maybe(.2,0,.3));setT(t,'sdly',0);setT(t,'srev',0);setT(t,'ldep',0)}
  if(t===2)setT(t,'decay',ru(.05,.3))}};
const rndGlobals=keys=>keys.forEach(k=>setG(k,RT[k]()));
const rndB=()=>{B.set(P.subarray(NG));for(let t=0;t<8;t++)for(const k of ['pitch','decay','tone','shape','fm','noise','sweep','cut','res','drive','sdly','srev'])if(R()<.6)B[t*NT+ti(k)]=RT[k]()};
const act=fn=>{push();fn();changed()};
function rndAll(){rndKit();for(let t=0;t<8;t++)rndPattern(t);rndGlobals(['swing','mdrive','comp','dtime','dfb','dtone','dlvl','rsize','rdamp','rlvl']);if(!(PLUGIN&&G('host')))rndGlobals(['bpm']);setG('djf',.5);setG('pdec',.5);setG('morph',0);rndB()}

/* ---------- Werks-Grooves ---------- */
// x = Schlag, o = leise; Spuren: Kick, Snare/Clap, HH zu, HH offen, Perc1, Perc2, Ton, FX
const GROOVES={
 'Techno':[132,0,[0,5,3,3,9,6,11,10],['x...x...x...x...','....x.......x...','x.x.x.x.x.x.x.xo','..x...x...x...x.','.......o..o.....','...x.......x..o.','..xx..x...xx..x.','...............x']],
 'House':[122,.25,[0,5,3,3,2,7,11,12],['x...x...x...x...','....x.......x...','x.ox..ox.xox..ox','..x...x...x...x.','.........o....o.','...o..o.........','..x....x..x.....','............o...']],
 'Electro':[126,0,[0,1,3,3,8,7,11,14],['x......x.x....x.','....x.......x...','xxoxxxoxxxoxxxox','..........x.....','.......x.......x','x.....x.....x...','x..x..x...x..x..','..............x.']],
 'Breaks':[138,.1,[0,1,3,3,2,6,11,13],['x.x.......xx....','....x..o.o..x..o','x.x.x.x.x.x.x.x.','.......x........','.............ooo','..o.....o.......','x.........x.....','x...............']],
 'Trap':[140,0,[0,5,3,3,6,9,11,13],['x......x..x.....','........x.......','x.x.x.x.x.x.xxxx','..............x.','....o.......o...','...........o....','x......x..x.....','x...............']],
 'Dub':[90,.3,[0,6,3,3,2,9,11,13],['x.......x.......','....x.......x...','..o...o...o...o.','..........x.....','.......o......o.','...x............','x..x....x.x.....','........o.......']],
 'Industrial':[118,0,[0,1,3,4,14,9,11,10],['x..x..x.x..x..x.','....x.......x...','xxxxxxxxxxxxxxxx','x...............','..x.....x.x.....','.....x.......x..','x.......x..x....','............xxxx']],
 'Halbzeit':[84,.15,[0,1,3,3,7,12,11,13],['x.........x..x..','........x.......','x.x.x.x.x.x.x.x.','......x.........','...x.......x....','x..x..x.........','x.........x.....','....o...........']]};
function groove(name){const[g,sw,types,rows]=GROOVES[name];setG('chain',0);setG('fill',0);setG('morph',0);setG('bpm',g);setG('swing',sw);
  for(let t=0;t<8;t++){for(const k of TRACK)if(!['mute','solo'].includes(k[0]))setT(t,k[0],k[4]);setT(t,'type',types[t]);
    for(let s=0;s<NSTEP;s++){for(let f=0;f<NSF;f++)setSt(t,s,f,stepDef(f));const c=rows[t][s%16];if(c!=='.'){setSt(t,s,0,1);setSt(t,s,1,c==='x'?.85:.45)}}}
  const set=(t,o)=>Object.entries(o).forEach(([k,v])=>setT(t,k,v));
  set(0,{pitch:.42,decay:.45,tone:.25,sweep:.45,swt:.3,level:.9,noise:0});set(1,{pitch:.45,decay:.35,noise:.6,srev:.2});set(2,{decay:.14,tone:.65,level:.6,pan:.6});
  set(3,{decay:.38,tone:.55,level:.55,pan:.4});set(4,{pitch:.55,decay:.3,srev:.25,level:.65,pan:.3});set(5,{pitch:.6,decay:.2,sdly:.35,level:.6,pan:.7});
  set(6,{pitch:.35,decay:.35,tone:.35,level:.7});set(7,{pitch:.5,decay:.4,level:.45,srev:.45,sdly:.2});B.set(P.subarray(NG));}

/* ---------- Oberfläche ---------- */
const app=document.getElementById('app');
function el(tag,a={},...kids){const e=document.createElement(tag);for(const[k,v]of Object.entries(a))k.startsWith('on')?e[k]=v:e.setAttribute(k,v);e.append(...kids.filter(x=>x!==null));return e}
const btn=(txt,fn,cls='',title='')=>el('button',{class:cls,title,onclick:ev=>{ev.stopPropagation();fn(ev)}},txt);
const die=(fn,title,label='⚄ Random',cls='die')=>btn(label,()=>act(fn),cls,title);
let dragging=false;
function drag(e,onstart,onmove){e.onpointerdown=ev=>{ev.preventDefault();e.setPointerCapture(ev.pointerId);dragging=true;onstart(ev);
  e.onpointermove=m=>onmove(m,ev);e.onpointerup=e.onpointercancel=()=>{e.onpointermove=null;dragging=false;changed()}}}
const fmt={len:v=>v,dtime:v=>v+'/16'};
function knob(info,get,set){
  const[key,name,lo,hi,def,int]=info,d=el('div',{class:'d',title:name+' – ziehen, Doppelklick = Standard'},el('i')),n=el('div',{class:'n'}),k=el('div',{class:'knob'},d,el('div',{class:'l'},name),n);
  const show=()=>{const v=get();d.style.setProperty('--v',(v-lo)/(hi-lo));n.textContent=fmt[key]?fmt[key](Math.round(v)):Math.round(v*100)};
  let v0;drag(d,()=>{push();v0=get()},(m,s)=>{let v=v0+(s.clientY-m.clientY)/(m.shiftKey?800:160)*(hi-lo);v=Math.min(hi,Math.max(lo,v));set(int?Math.round(v):v);show();flush()});
  d.ondblclick=()=>act(()=>set(def));show();return k}
const gk=k=>knob(GLOBAL[gi(k)],()=>G(k),v=>setG(k,v));
const tk=k=>knob(TRACK[ti(k)],()=>T(sel,k),v=>setT(sel,k,v));
function select(label,opts,val,fn){const s=el('select',{onchange:e=>fn(+e.target.value)},...opts.map((o,i)=>el('option',{value:i},o)));s.value=val;return el('label',{},el('span',{},label),s)}
const tsel=(label,key,opts)=>select(label,opts,T(sel,key),v=>act(()=>setT(sel,key,v)));
const group=(name,...kids)=>el('div',{class:'group'},el('h3',{},name),el('div',{class:'knobs'},...kids));

let tab='klang',chainMode=false,stepEls=[],meterEls=[],bpmEl=null;
const hostOn=()=>PLUGIN&&G('host')>.5&&hostBpm>0;
const bpmText=()=>String(Math.round(hostOn()?hostBpm:G('bpm')));
function setBpm(v){setG('bpm',Math.min(220,Math.max(40,Math.round(v))));if(PLUGIN&&G('host'))setG('host',0)}
function tempo(){
  bpmEl=el('div',{class:'bpm',title:'Ziehen zum Ändern, Doppelklick zum Eintippen'},bpmText());
  let v0;drag(bpmEl,()=>{push();v0=+bpmText()},(m,s)=>{const d=Math.round((s.clientY-m.clientY)/4);if(d){setBpm(v0+d);bpmEl.textContent=bpmText();flush()}});
  bpmEl.ondblclick=()=>{const v=parseFloat(prompt('Tempo (BPM)',bpmText()));if(v)act(()=>setBpm(v))};
  return el('div',{class:'tempo'},el('span',{class:'cap'},'BPM'),btn('−',()=>act(()=>setBpm(+bpmText()-1))),bpmEl,btn('+',()=>act(()=>setBpm(+bpmText()+1))),
    btn('HOST',()=>{if(!PLUGIN)return say('HOST wirkt nur im Plugin in der DAW');act(()=>setG('host',G('host')?0:1))},PLUGIN&&G('host')?'on':PLUGIN?'':'off','Tempo und Position von der DAW übernehmen'));
}

function sequencer(){
  const P_=pat(),chain=G('chain')|0;
  const head=el('div',{class:'bar1'},el('h2',{},'Sequencer'),
    el('div',{class:'seg'},...[...Array(8).keys()].map(i=>btn(String(i+1),()=>{if(chainMode)act(()=>setG('chain',chain^(1<<i)));else{setG('pattern',i);changed()}},
      (chainMode?(chain>>i&1):i===P_)?'on':''))),
    btn('Kette',()=>{chainMode=!chainMode;render()},chainMode?'on':chain?'mark':'','Ein: die Nummern legen die Pattern-Kette fest'),
    el('div',{class:'seg'},...[0,1,2,3].map(i=>btn(`${i*16+1}–${i*16+16}`,()=>{page=i;render()},i===page?'on':''))),
    btn('Fill',()=>{setG('fill',G('fill')?0:1);changed()},G('fill')?'on':''),
    btn('Kopieren',()=>{clip=S.slice(sidx(P_,0,0,0),sidx(P_+1,0,0,0));say('Pattern kopiert')}),btn('Einfügen',()=>clip&&act(()=>S.set(clip,sidx(pat(),0,0,0)))),
    btn('Leeren',()=>act(()=>{for(let t=0;t<8;t++)for(let s=0;s<64;s++)for(let f=0;f<9;f++)setSt(t,s,f,stepDef(f))})),
    el('span',{class:'sp'}),die(()=>{for(let t=0;t<8;t++)rndPattern(t)},'Neuer Beat auf allen Spuren'));
  const rows=[...Array(8).keys()].map(t=>{const m=el('i');meterEls.push(m);const row=[];
    const cells=[...Array(16).keys()].map(i=>{const s=page*16+i,on=st(t,s,0)>.5,
      b=el('button',{class:'st'+(i%4?'':' q')+(on?' on':'')+(st(t,s,6)>=0||st(t,s,7)>=0||st(t,s,8)>=0?' lk':'')+(s>=T(t,'len')?' out':'')});
      if(on)b.style.opacity=(.4+.6*st(t,s,1))*(s>=T(t,'len')?.25:1);
      b.onclick=()=>{sel=t;act(()=>setSt(t,s,0,on?0:1))};row[s]=b;return b});
    stepEls.push(row);
    return el('div',{class:'gr'+(t===sel?' sel':'')},
      el('button',{class:'name',title:'Spur wählen und anspielen',onclick:()=>{sel=t;hit(t);render()}},el('span',{},`${t+1} ${TYPES[T(t,'type')]}`),el('span',{class:'meter'},m)),
      btn('M',()=>act(()=>setT(t,'mute',T(t,'mute')?0:1)),'ms'+(T(t,'mute')?' on':''),'Mute'),btn('S',()=>act(()=>setT(t,'solo',T(t,'solo')?0:1)),'ms'+(T(t,'solo')?' on':''),'Solo'),
      el('div',{class:'cells'},...cells))});
  return el('section',{class:'pa'},head,...rows);
}

const LN={vel:['Anschlag',0,1],prob:['Chance',0,1],micro:['Timing',-1,1],ratch:['Ratchet',1,4],cond:['Bedingung',0,6],lpit:['Tonhöhe',-1,1],ldec:['Länge',-1,1],ltone:['Farbe',-1,1]};
const COND=['immer','Fill','¬Fill','1:2','2:2','1:4','4:4'];
function stepLane(){
  const[,lo,hi]=LN[lane];
  return el('div',{},el('div',{class:'bar1'},el('div',{class:'seg'},...Object.entries(LN).map(([k,v])=>btn(v[0],()=>{lane=k;render()},lane===k?'on':''))),
      btn('Zurücksetzen',()=>act(()=>{for(let s=0;s<64;s++)setSt(sel,s,F[lane],stepDef(F[lane]))}))),
    el('div',{class:'lane'},...[...Array(16).keys()].map(i=>{const s=page*16+i,fill=el('i'),txt=el('span'),b=el('div',{class:'vbar'},fill,txt);
      const show=()=>{const v=st(sel,s,F[lane]);fill.style.height=((v-lo)/(hi-lo)*100)+'%';
        txt.textContent=lane==='cond'?COND[v|0]:lane==='ratch'?'×'+v:lane==='micro'?Math.round(v*49):v<0?'–':Math.round(v*100)};
      const set=ev=>{const r=b.getBoundingClientRect();let v=lo+Math.min(1,Math.max(0,(r.bottom-ev.clientY)/r.height))*(hi-lo);
        if(lane==='ratch'||lane==='cond')v=Math.round(v);if(lo===-1&&lane!=='micro'&&v<-.05)v=-1;else if(lane[0]==='l')v=Math.max(0,v);if(lane==='micro'&&Math.abs(v)<.06)v=0;setSt(sel,s,F[lane],v);show();flush()};
      drag(b,ev=>{push();set(ev)},set);show();return b})));
}
function soundTab(){
  const file=el('input',{type:'file',accept:'audio/*',style:'display:none',onchange:e=>e.target.files[0]&&loadSample(sel,e.target.files[0]).catch(()=>say('Datei nicht lesbar'))});
  return el('div',{},el('div',{class:'bar1'},
      tsel('Instrument','type',TYPES),tsel('Variante','mode',['A','B','C','D']),tsel('Filter','ftype',['Tiefpass','Bandpass','Hochpass']),
      tsel('LFO-Ziel','ldest',['Tonhöhe','Farbe','FM','Cutoff','Pegel']),tsel('Laufrichtung','pmode',['Vorwärts','Rückwärts','Pendel','Zufall']),
      btn(samples[sel]?'Sample: '+samples[sel].name:'Sample laden …',()=>file.click(),'wide'),file),
    el('div',{class:'groups'},
      group('Klang',...['pitch','tone','shape','fm','noise'].map(tk)),group('Hüllkurve',...['atk','decay','sweep','swt'].map(tk)),
      group('Filter',...['cut','res','drive','crush'].map(tk)),group('LFO + Länge',...['lrate','ldep','len'].map(tk)),
      group('Mix',...['level','pan','sdly','srev'].map(tk))));
}
function fxTab(){
  return el('div',{class:'groups'},group('Delay',...['dtime','dfb','dtone','dlvl'].map(gk)),group('Hall',...['rsize','rdamp','rlvl'].map(gk)),group('Summe',...['mdrive','comp','djf','pdec'].map(gk)));
}
function masterTab(){
  return el('div',{class:'groups'},group('Master',...['master','swing'].map(gk)),
    group('Morph A → B',gk('morph'),el('div',{class:'stack'},btn('Klang als B merken',()=>act(()=>B.set(P.subarray(NG)))),btn('B nach A übernehmen',()=>act(()=>{P.set(B,NG);setG('morph',0)})))),
    PLUGIN||EMBED?null:group('Datei',el('div',{class:'stack two'},btn('Speichern',()=>download('kernschlag-projekt.json',JSON.stringify(project(true)),'application/json')),
      btn('Laden',()=>{const i=el('input',{type:'file',accept:'.json'});i.onchange=async()=>{try{push();applyProject(JSON.parse(await i.files[0].text()));changed()}catch(e){say(e.message)}};i.click()}),
      btn('WAV',()=>exportWav().catch(e=>say(e.message))),btn('MIDI',exportMidi))));
}
const TABS={
  klang:['Klang',soundTab,()=>{setT(sel,'type',T(sel,'type')===15?15:RT.type());rndT(sel,SOUND);setT(sel,'atk',0);setT(sel,'cut',1);setT(sel,'ftype',0);rndT(sel,['sdly','srev'])}],
  step:['Step-Werte',stepLane,()=>rndLane(sel,lane)],
  fx:['Effekte',fxTab,()=>rndGlobals(['dtime','dfb','dtone','dlvl','rsize','rdamp','rlvl','mdrive','comp'])],
  master:['Master + Morph',masterTab,()=>{rndB();setG('morph',ru(.3,1))}]};

function render(){
  stepEls=[];meterEls=[];
  const top=el('header',{class:'pa'},el('h1',{},'KERN',el('b',{},'SCHLAG')),
    btn(playing?'■ Stopp':'▶ Start',togglePlay,'play'+(playing?' on':'')),tempo(),
    select('Groove',['wählen …',...Object.keys(GROOVES)],0,i=>i&&act(()=>groove(Object.keys(GROOVES)[i-1]))),
    el('span',{class:'sp'}),el('span',{id:'msg'},say.text||''),btn('↶ Undo',doUndo),die(rndAll,'Alles neu: Klänge, Beat und Effekte','⚄ MASTER RANDOM','die master'));
  const[,body,rnd]=TABS[tab];
  const editor=el('section',{class:'pa editor'},el('div',{class:'bar1'},el('div',{class:'seg tabs'},...Object.entries(TABS).map(([k,v])=>btn(v[0],()=>{tab=k;render()},tab===k?'on':''))),
      tab==='klang'||tab==='step'?el('b',{class:'who'},`Spur ${sel+1} · ${TYPES[T(sel,'type')]}`):null,el('span',{class:'sp'}),die(rnd,TABS[tab][0]+' würfeln')),body());
  const y=window.scrollY;app.replaceChildren(top,sequencer(),editor);window.scrollTo(0,y);
}
function tick(){for(let t=0;t<stepEls.length;t++){stepEls[t].forEach((b,s)=>b&&b.classList.toggle('now',s===now.step[t]));meterEls[t].style.width=Math.min(100,now.meter[t]*220)+'%'}requestAnimationFrame(tick)}
window.onkeydown=e=>{if(e.target.tagName==='SELECT')return;if(e.code==='Space'){e.preventDefault();togglePlay()}
  else if(/^Digit[1-8]$/.test(e.code))hit(+e.code.slice(5)-1);else if((e.metaKey||e.ctrlKey)&&e.key==='z'){e.preventDefault();doUndo()}};

/* ---------- Start ---------- */
groove('Techno');
if(PLUGIN){
  window.__JUCE__.backend.addEventListener('native',m=>{
    if(m.t==='state'){P.set(m.p);B.set(m.b);S.set(m.s);sent.P.set(P);sent.B.set(B);sent.S.set(S);m.names.forEach((n,t)=>{samples[t]=n?{name:n}:null});render()}
    else if(m.t==='p'){for(let i=0;i<m.d.length;i+=2){P[m.d[i]]=sent.P[m.d[i]]=m.d[i+1]}if(!dragging)render()}
    else if(m.t==='inf'){now=m;hostBpm=m.hostBpm||0;if(bpmEl&&!dragging)bpmEl.textContent=bpmText();if(playing!==!!m.play){playing=!!m.play;if(!dragging)render()}}});
  sent.P.set(P);sent.B.set(B);sent.S.set(S);
  window.__JUCE__.backend.emitEvent('ui',{t:'ready',p:Array.from(P),b:Array.from(B),s:Array.from(S)});
}else{
  try{const s=localStorage.getItem('kernschlag');if(s)applyProject(JSON.parse(s))}catch(e){}
}
render();requestAnimationFrame(tick);
