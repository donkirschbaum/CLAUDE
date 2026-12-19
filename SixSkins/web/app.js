{
// ============================================================ state
const $=i=>document.getElementById(i), el=(t,a={},...k)=>{const e=document.createElement(t);for(const[n,v]of Object.entries(a)){if(n==='class')e.className=v;else if(n.startsWith('on'))e.addEventListener(n.slice(2),v);else e.setAttribute(n,v)}e.append(...k);return e};
const TI=Object.fromEntries(TP.map((p,i)=>[p.id,i])), GI=Object.fromEntries(GP.map((p,i)=>[p.id,i])), TD=Object.fromEntries(TP.map(p=>[p.id,p])), GD=Object.fromEntries(GP.map(p=>[p.id,p]));
const EN=ENUM.engine, COL=['#ff7a59','#ffc53d','#6fd6ae','#69bdff','#ff97c4','#e9dcc3'], KEYS=ENUM.root;
const P=new Float32Array(NP), S=new Uint32Array(TRACKS*STEPS), smp=Array(TRACKS).fill(null);
const tp=(t,id)=>P[t*NT+TI[id]], gp=id=>P[TRACKS*NT+GI[id]];
let sel=1,tab='Engine',mode='Steps',page=0,playing=false,gcur=0,scur=0,curName='',seqName='',cur=Array(6).fill(-1);
TP.forEach((p,i)=>{for(let t=0;t<TRACKS;t++)P[t*NT+i]=p.def});GP.forEach((p,i)=>P[TRACKS*NT+i]=p.def);S.fill(pack(blank()));
const toast=m=>{$('toast').textContent=m;clearTimeout(toast.t);toast.t=setTimeout(()=>$('toast').textContent='',3200)};
const J=window.__JUCE__?.backend; // set inside the plug-in

// ============================================================ audio
// One engine wrapper, used by the audio worklet, by the fallback and for offline export
function wrapEngine(m,sr){
  m._initialize();m.init(sr);const ptr=Array(6).fill(0);
  return{m,load(p,s){new Float32Array(m.memory.buffer,m.params(),p.length).set(p);new Uint32Array(m.memory.buffer,m.steps(),s.length).set(s)},
    set(i,v){new Float32Array(m.memory.buffer,m.params(),i+1)[i]=v},step(i,v){new Uint32Array(m.memory.buffer,m.steps(),i+1)[i]=v},
    sample(t,s){const o=ptr[t];if(!s){m.sample(t,0,0,1,48000,0);ptr[t]=0}else{const q=ptr[t]=m.alloc(s.d.length*4);new Float32Array(m.memory.buffer,q,s.d.length).set(s.d);m.sample(t,q,s.d.length/s.ch,s.ch,s.sr,s.root||0)}if(o)m.release(o)},
    render(out,n,stems,at=0){m.render(n,stems?1:0);const b=m.memory.buffer,o=m.output();for(let c=0;c<out.length;c++)out[c].set(new Float32Array(b,o+c*4096,n),at)},
    tick(){return{s:[0,1,2,3,4,5].map(t=>m.step(t)),m:[0,1,2,3,4,5].map(t=>m.meter(t))}},
    on(d){if(d.k==='p')this.set(d.i,d.v);else if(d.k==='s')this.step(d.i,d.v);else if(d.k==='all')this.load(d.p,d.s);else if(d.k==='play')m.play(d.v?1:0,0);else if(d.k==='trig')m.trigger(d.t,d.v,d.n,d.s);else if(d.k==='smp')this.sample(d.t,d.d);}};
}
const wasm=Uint8Array.from(atob(WASM64),c=>c.charCodeAt(0));
const web={ctx:null,port:null,ready:null,
  async start(){ if(this.ready)return this.ready; return this.ready=(async()=>{
    try{if(navigator.audioSession)navigator.audioSession.type='playback'}catch(e){}
    const C=window.AudioContext||window.webkitAudioContext,ctx=this.ctx=new C({latencyHint:'interactive'});ctx.resume();
    const code=`${wrapEngine.toString()}
registerProcessor('skins',class extends AudioWorkletProcessor{constructor(o){super();const b=o.processorOptions.w;this.e=wrapEngine(new WebAssembly.Instance(new WebAssembly.Module(b)).exports,sampleRate);this.n=0;this.port.onmessage=m=>this.e.on(m.data)}
process(i,o){const c=o[0];if(c.length<2)return true;this.e.render(c,c[0].length,0);if(++this.n%8===0)this.port.postMessage(this.e.tick());return true}})`;
    let node=null;
    if(ctx.audioWorklet) for(const u of[()=>URL.createObjectURL(new Blob([code],{type:'text/javascript'})),()=>'data:text/javascript;charset=utf-8,'+encodeURIComponent(code)]){
      try{await ctx.audioWorklet.addModule(u());node=new AudioWorkletNode(ctx,'skins',{numberOfInputs:0,outputChannelCount:[2],processorOptions:{w:wasm}});break}catch(e){node=null}}
    if(node){this.port=node.port;node.port.onmessage=m=>onTick(m.data);this.kind='worklet'}
    else{ // no worklet allowed here: render on the page thread
      const e=wrapEngine((await WebAssembly.instantiate(wasm)).instance.exports,ctx.sampleRate);node=ctx.createScriptProcessor(1024,0,2);node.onaudioprocess=a=>{const b=a.outputBuffer;e.render([b.getChannelData(0),b.getChannelData(1)],1024,0);onTick(e.tick())};this.port={postMessage:d=>e.on(d)};this.kind='script'}
    node.connect(ctx.destination);this.node=node;this.port.postMessage({k:'all',p:P.slice(),s:S.slice()});smp.forEach((s,t)=>s&&this.port.postMessage({k:'smp',t,d:{d:s.d,ch:s.ch,sr:s.sr,root:s.root}}));
  })()},
  send(d){this.port?.postMessage(d)}};
const b64=u8=>{let s='';for(let i=0;i<u8.length;i+=32768)s+=String.fromCharCode(...u8.subarray(i,i+32768));return btoa(s)};
const i16=d=>{const o=new Int16Array(d.length);for(let i=0;i<d.length;i++)o[i]=Math.max(-1,Math.min(1,d[i]))*32767;return o};
const send=d=>{ if(!J)return web.send(d);
  if(d.k==='smp')J.emitEvent('msg',d.d?{k:'smp',t:d.t,name:smp[d.t].name,id:smp[d.t].id,ch:d.d.ch,sr:d.d.sr,root:d.d.root||0,b:b64(new Uint8Array(i16(d.d.d).buffer))}:{k:'smp',t:d.t});
  else if(d.k==='all')J.emitEvent('msg',{k:'all',p:Array.from(d.p),s:Array.from(d.s)}); else J.emitEvent('msg',d)};
const sendAll=()=>send({k:'all',p:P.slice(),s:S.slice()});
const setT=(t,id,v)=>{const i=t*NT+TI[id];P[i]=v;send({k:'p',i,v})}, setG=(id,v)=>{const i=TRACKS*NT+GI[id];P[i]=v;send({k:'p',i,v})};
const setS=(t,i,s)=>{const k=t*STEPS+i;S[k]=pack(s);send({k:'s',i:k,v:S[k]})}, getS=(t,i)=>unpack(S[t*STEPS+i]);
function setSmp(t,s){smp[t]=s;send({k:'smp',t,d:s&&{d:s.d,ch:s.ch,sr:s.sr,root:s.root}})}
async function play(on=!playing){ if(!J){await web.start();await web.ctx.resume()} playing=on;send({k:'play',v:on});$('play').textContent=on?'Stop':'Play';$('play').setAttribute('aria-pressed',on);if(!on)onTick({s:Array(6).fill(-1),m:Array(6).fill(0)}); }
async function hit(t,vel,stroke,n=0){ if(!J){await web.start();web.ctx.resume()} send({k:'trig',t,v:vel,n,s:stroke}); }
function onTick(d){ for(let t=0;t<6;t++){ rowEls[t]?.name.style.setProperty('--m',Math.min(1,d.m[t]*2).toFixed(2)); if(d.s[t]!==cur[t]){ cells[t]?.[cur[t]-page*16]?.classList.remove('cur'); cur[t]=d.s[t]; if(cur[t]>=0)cells[t]?.[cur[t]-page*16]?.classList.add('cur'); } } }

// ============================================================ undo
const hist=[];let hi=-1;
const snap=()=>({p:P.slice(),s:S.slice(),sm:smp.slice(),g:curName,q:seqName});
function commit(){ hist.length=hi+1;hist.push(snap());if(hist.length>120)hist.shift();hi=hist.length-1;buttons();saveLast();if(J)J.emitEvent('msg',{k:'name',v:curName}); }
function goto(i){ if(i<0||i>=hist.length)return;hi=i;const h=hist[i];P.set(h.p);S.set(h.s);h.sm.forEach((s,t)=>{if(smp[t]!==s)setSmp(t,s)});curName=h.g;seqName=h.q;sendAll();draw(); }
const buttons=()=>{$('undo').disabled=hi<=0;$('redo').disabled=hi>=hist.length-1};
const saveLast=()=>{clearTimeout(saveLast.t);saveLast.t=setTimeout(()=>{if(!J)try{localStorage.setItem('sixskins.last',JSON.stringify(capture()))}catch(e){}},400)};

// ============================================================ storage: plug-in folder, browser database, and the viewer's private artifact data when offered
const store=(()=>{ const COLL=['global','seq','samples'];let db=null,cloud=null,uid=null;const waits={};let rq=0;
  if(J)J.addEventListener('store',m=>{waits[m.r]?.(m.d);delete waits[m.r]});
  const nat=(op,c,id,d)=>new Promise(r=>{const k=++rq;waits[k]=r;J.emitEvent('store',{op,c,id:id??'',d:d?JSON.stringify(d):'',r:k})});
  const open=()=>db??=new Promise((res,rej)=>{const q=indexedDB.open('sixskins',1);q.onupgradeneeded=()=>COLL.forEach(c=>q.result.createObjectStore(c,{keyPath:'id'}));q.onsuccess=()=>res(q.result);q.onerror=()=>rej(q.error)});
  const tx=async(c,m,f)=>{const d=await open();return new Promise((res,rej)=>{const t=d.transaction(c,m),q=f(t.objectStore(c));t.oncomplete=()=>res(q.result);t.onerror=()=>rej(t.error)})};
  const mem={global:new Map,seq:new Map,samples:new Map};
  const api={mem,
    async init(){ for(const c of COLL)try{ const l=J?(await nat('list',c)).map(x=>JSON.parse(x)):await tx(c,'readonly',s=>s.getAll());l.forEach(x=>mem[c].set(x.id,x)) }catch(e){} 
      if(!J&&window.claude?.use)try{const u=await claude.use('user'),d=await claude.use('db');if(u&&d){uid=await u.id();cloud=d;for(const c of['global','seq']){const q=await d.collection(`data/users/${uid}/lists/${c}`).get();q.docs.forEach(s=>{const x=s.data();if(x?.json){const o=JSON.parse(x.json);mem[c].set(o.id,o)}});for(const o of mem[c].values())if(!q.docs.some(s=>s.id===o.id))this.up(c,o)}}}catch(e){cloud=null} },
    up(c,o){return cloud.doc(`data/users/${uid}/lists/${c}/${o.id}`).set({json:JSON.stringify(o)})},
    async put(c,o){ mem[c].set(o.id,o);let ok=false;try{J?await nat('put',c,o.id,o):await tx(c,'readwrite',s=>s.put(o));ok=true}catch(e){} if(cloud&&c!=='samples')try{await this.up(c,o);ok=true}catch(e){} return ok },
    async del(c,id){ mem[c].delete(id);try{J?await nat('del',c,id):await tx(c,'readwrite',s=>s.delete(id))}catch(e){} if(cloud&&c!=='samples')try{await cloud.doc(`data/users/${uid}/lists/${c}/${id}`).delete()}catch(e){} }};
  return api})();
const uid=()=>'u'+Date.now().toString(36)+Math.random().toString(36).slice(2,7);
async function saveFile(name,data){
  if(J){const b=new Uint8Array(await new Blob([data]).arrayBuffer());J.emitEvent('msg',{k:'save',name,b:b64(b)});return true}
  if(window.claude?.use){const d=await claude.use('downloads');if(d){try{await d.save({filename:name,data});toast('Saved '+name);return true}catch(e){toast(e.code==='declined'?'Export cancelled':'Saving is not available here: open the page in a browser');return false}}}
  const a=el('a',{download:name,href:URL.createObjectURL(new Blob([data]))});document.body.append(a);a.click();a.remove();return true }

// ============================================================ presets
function capture(){ const g={};GP.forEach(p=>g[p.id]=+gp(p.id).toFixed(5));return{name:curName,seqName,g,tr:Array.from({length:6},(_,t)=>{const p={};TP.forEach(d=>{const v=tp(t,d.id);if(Math.abs(v-d.def)>1e-6&&!SEQ_IDS.includes(d.id))p[d.id]=+v.toFixed(5)});const n=tp(t,'len');return{engine:EN[tp(t,'engine')],p,len:n,rate:tp(t,'rate'),dir:tp(t,'dir'),groove:tp(t,'groove'),steps:Array.from(S.subarray(t*STEPS,t*STEPS+STEPS)),smp:smp[t]?.id}})} }
function applySeq(q){ q.tr.forEach((r,t)=>{for(const k of SEQ_IDS)P[t*NT+TI[k]]=r[k];for(let i=0;i<STEPS;i++)S[t*STEPS+i]=r.steps[i]??r.steps[i%r.len]??pack(blank())});for(const k of['bpm','swing','gtype','gamt'])if(q.g?.[k]!==undefined&&!(k==='bpm'&&gp('host')))P[TRACKS*NT+GI[k]]=q.g[k]; }
function applyGlobal(q){ const keep={master:gp('master'),host:gp('host'),bpm:gp('bpm')};
  q.tr.forEach((r,t)=>{TP.forEach((d,i)=>P[t*NT+i]=r.p[d.id]??d.def);P[t*NT+TI.engine]=Math.max(0,EN.indexOf(r.engine));const s=r.smp?fromLib(r.smp):null;if(smp[t]!==s)setSmp(t,s)});
  GP.forEach((d,i)=>P[TRACKS*NT+i]=q.g[d.id]??d.def);P[TRACKS*NT+GI.host]=keep.host;if(keep.host)P[TRACKS*NT+GI.bpm]=keep.bpm;applySeq(q); }
const glist=()=>[...GLOBAL_PRESETS.map((x,n)=>({...x,get:()=>globalPreset(x.i,x.k),key:'f'+n})),...[...store.mem.global.values()].map(x=>({name:x.name,cat:'User',sub:'',get:()=>x,id:x.id,key:x.id}))];
const slist=()=>[...SEQ_PRESETS.map((x,n)=>({...x,sub:Math.round(seqPreset(x.i,x.k).g.bpm)+' bpm',get:()=>seqPreset(x.i,x.k),key:'f'+n})),...[...store.mem.seq.values()].map(x=>({name:x.name,cat:'User',sub:'',get:()=>x,id:x.id,key:x.id}))];
const loadG=x=>{applyGlobal(x.get());curName=x.name;seqName=x.i!==undefined?SEQ_PRESETS[x.i*4+x.k].name:x.get().seqName||x.name;sendAll();commit();draw()}, loadS=x=>{applySeq(x.get());seqName=x.name;sendAll();commit();draw()};
const walk=(L,name,d,f)=>{const i=L.findIndex(x=>x.name===name);f(L[(i+d+L.length)%L.length])};

// ============================================================ samples
const fromLib=id=>{const x=store.mem.samples.get(id);if(!x)return null;if(!x._){const b=typeof x.pcm==='string'?new Int16Array(Uint8Array.from(atob(x.pcm),c=>c.charCodeAt(0)).buffer):x.pcm;const d=new Float32Array(b.length);for(let i=0;i<b.length;i++)d[i]=b[i]/32767;Object.defineProperty(x,'_',{value:{id:x.id,name:x.name,sr:x.sr,ch:x.ch,root:x.root,key:x.key,d},enumerable:false,writable:true})}x._.root=x.root;x._.key=x.key;return x._};
const noteName=n=>KEYS[((Math.round(n)%12)+12)%12]+(Math.floor(Math.round(n)/12)-1);
function fft(re,im){const N=re.length;for(let i=1,j=0;i<N;i++){let b=N>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j){[re[i],re[j]]=[re[j],re[i]];[im[i],im[j]]=[im[j],im[i]]}}for(let l=2;l<=N;l<<=1){const w=-2*Math.PI/l;for(let k=0;k<l/2;k++){const c=Math.cos(w*k),s=Math.sin(w*k);for(let p=k;p<N;p+=l){const q=p+l/2,r=re[q]*c-im[q]*s,t=re[q]*s+im[q]*c;re[q]=re[p]-r;im[q]=im[p]-t;re[p]+=r;im[p]+=t}}}}
// Pitch (YIN over several windows). If the windows disagree, the sample is treated as a phrase and its key is estimated from a chroma profile.
function analyse(x,sr){
  const dec=Math.max(1,Math.round(sr/24000)),n=Math.floor(x.length/dec),y=new Float32Array(n);for(let i=0;i<n;i++){let a=0;for(let j=0;j<dec;j++)a+=x[i*dec+j];y[i]=a/dec}const fs=sr/dec;
  const W=1024,T=800,hop=Math.max(512,Math.floor((n-W-T)/24)),c=[];let mx=0;const rms=[];for(let s=0;s+W+T<n;s+=hop){let e=0;for(let i=0;i<W;i++)e+=y[s+i]**2;e=Math.sqrt(e/W);rms.push([s,e]);mx=Math.max(mx,e)}
  for(const[s,e]of rms){if(e<mx*.06||e<1e-4)continue;const d=new Float32Array(T);let run=0,f=0,q=1;for(let tau=1;tau<T;tau++){let a=0;for(let i=0;i<W;i++){const z=y[s+i]-y[s+i+tau];a+=z*z}run+=a;d[tau]=a*tau/(run||1)}
    let k=Math.ceil(fs/1800);for(;k<T-1;k++)if(d[k]<.18){while(k+1<T&&d[k+1]<d[k])k++;break}if(k<T-1){const a=d[k-1],b=d[k],g=d[k+1],o=(a-g)/(2*(a-2*b+g)||1);f=fs/(k+o);q=b}if(f)c.push({m:69+12*Math.log2(f/440),w:e*(1-q)})}
  // a chord fools the pitch detector into a root that is not sounding, so check that the found note is really there
  const present=m=>{const N=8192,re=new Float64Array(N),im=new Float64Array(N);for(let i=0;i<N;i++)re[i]=(y[i]||0)*(.5-.5*Math.cos(2*Math.PI*i/N));fft(re,im);const mag=i=>Math.hypot(re[i],im[i]);let top=0,at=0;for(let i=4;i<N/2;i++)top=Math.max(top,mag(i));const b=440*2**((m-69)/12)*N/fs;for(let i=Math.floor(b*.97-1);i<=b*1.03+1;i++)at=Math.max(at,mag(i));return at>top*.06};
  if(c.length){c.sort((a,b)=>a.m-b.m);const tot=c.reduce((a,b)=>a+b.w,0);let a=0,med=c[0].m;for(const z of c){a+=z.w;if(a>=tot/2){med=z.m;break}}const near=c.filter(z=>Math.abs(z.m-med)<.6),conf=near.reduce((a,b)=>a+b.w,0)/tot*Math.min(1,c.length/Math.max(1,rms.filter(r=>r[1]>mx*.06).length)*1.4);
    if(conf>.55&&present(med)){const m=near.reduce((a,b)=>a+b.m*b.w,0)/near.reduce((a,b)=>a+b.w,0);return{root:+m.toFixed(2),key:KEYS[((Math.round(m)%12)+12)%12],kind:'note',conf}}}
  const N=8192,ch=new Float64Array(12);for(let s=0,u=0;s+N<=Math.max(n,N)&&u<40;s+=Math.max(N/2,Math.floor((n-N)/40)||N),u++){const re=new Float64Array(N),im=new Float64Array(N);for(let i=0;i<N;i++)re[i]=(y[s+i]||0)*(.5-.5*Math.cos(2*Math.PI*i/N));fft(re,im);const g=i=>Math.hypot(re[i],im[i]);for(let i=Math.ceil(70*N/fs);i<1800*N/fs;i++){const v=g(i);if(v>g(i-1)&&v>g(i+1)){const m=69+12*Math.log2(i*fs/N/440);ch[((Math.round(m)%12)+12)%12]+=v}}}
  const M=[6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88],mi=[6.33,2.68,3.52,5.38,2.6,3.53,2.54,4.75,3.98,2.69,3.34,3.17],cor=(p,r)=>{const a=[...ch].map((_,i)=>ch[(i+r)%12]),ma=a.reduce((x,y)=>x+y)/12,mp=p.reduce((x,y)=>x+y)/12;let n=0,da=0,db=0;a.forEach((v,i)=>{n+=(v-ma)*(p[i]-mp);da+=(v-ma)**2;db+=(p[i]-mp)**2});return n/Math.sqrt(da*db||1)};
  let best={c:-1};for(let r=0;r<12;r++)for(const[p,s]of[[M,''],[mi,' min']]){const v=cor(p,r);if(v>best.c)best={c:v,r,s}}
  const tot=ch.reduce((a,b)=>a+b,0);if(best.c>.6&&tot>0&&Math.max(...ch)/tot>.16)return{root:60+best.r,key:KEYS[best.r]+best.s,kind:'key',conf:best.c};return{root:0,key:'',kind:'unpitched',conf:0} }
async function addSample(name,d,ch,sr){const len=d.length/ch,mono=ch>1?Float32Array.from({length:len},(_,i)=>(d[i]+d[len+i])/2):d,a=analyse(mono,sr),o={id:uid(),name,sr,ch,root:a.root,key:a.key,kind:a.kind,dur:+(len/sr).toFixed(2),pcm:J?b64(new Uint8Array(i16(d).buffer)):i16(d)};const ok=await store.put('samples',o);toast(`${name}: ${a.key?'key '+a.key+(a.kind==='note'?' ('+noteName(a.root)+')':''):'no clear pitch'}${ok?', added to library':', this browser could not store it'}`);return fromLib(o.id)}
async function importFile(f,t){ try{ const C=window.OfflineAudioContext||window.webkitOfflineAudioContext,b=await new Promise((r,j)=>f.arrayBuffer().then(a=>new C(2,1,48000).decodeAudioData(a,r,j)).catch(j)),ch=Math.min(2,b.numberOfChannels),len=Math.min(b.length,b.sampleRate*30),d=new Float32Array(len*ch);for(let c=0;c<ch;c++)d.set(b.getChannelData(c).subarray(0,len),c*len);
    assign(t,await addSample(f.name.replace(/\.\w+$/,''),d,ch,b.sampleRate)) }catch(e){toast('This file could not be read as audio')} }
function assign(t,s){ if(!s)return; if(!tp(t,'s_on')){const e=engineParams('Sampler');for(const[k,v]of Object.entries(e))P[t*NT+TI[k]]=v;P[t*NT+TI.engine]=EN.indexOf('Sampler')} P[t*NT+TI.s_start]=0;P[t*NT+TI.s_end]=1;setSmp(t,s);sel=t;tab='Engine';sendAll();commit();draw();hit(t,.9,0); }

// ============================================================ export
async function offline({bars,sr,loop,only}){ const e=wrapEngine((await WebAssembly.instantiate(wasm)).instance.exports,sr);e.load(P,S);smp.forEach((s,t)=>s&&e.sample(t,s));
  const len=Math.round(bars*4*60/gp('bpm')*sr),pre=loop?len:0,tail=loop?0:Math.round(sr*2.5),tot=len+tail,out=Array.from({length:16},()=>new Float32Array(tot)),tmp=Array.from({length:16},()=>new Float32Array(1024)),ev=[];
  e.m.play(1,0);let pos=-pre,y=performance.now();while(pos<tot){let n=Math.min(512,pos<0?-pos:tot-pos);if(pos<len&&pos+n>len)n=len-pos;if(pos===len)e.m.play(0,0);
    e.render(tmp,n,1);const c=e.m.event_count(),I=new Int32Array(e.m.memory.buffer,e.m.events(),c*6),F=new Float32Array(e.m.memory.buffer,e.m.events(),c*6);if(pos>=0)for(let i=0;i<c;i++)ev.push({t:I[i*6],at:pos+I[i*6+1],v:F[i*6+4],n:F[i*6+5]});
    if(pos>=0)out.forEach((o,j)=>o.set(tmp[j].subarray(0,n),pos));pos+=n;if(performance.now()-y>40){await new Promise(r=>setTimeout(r));y=performance.now()}}
  // stems keep their balance: if any of them exceeds full scale, all are lowered by the same amount
  let pk=0;for(let j=2;j<16;j++)for(const v of out[j])pk=Math.max(pk,Math.abs(v));if(pk>.98)for(let j=2;j<16;j++)for(let i=0;i<tot;i++)out[j][i]*=.98/pk;
  return{out,ev,len} }
function wav(chs,sr,bits){ const n=chs[0].length,B=bits/8,u=new DataView(new ArrayBuffer(44+n*2*B)),w=(o,s)=>[...s].forEach((c,i)=>u.setUint8(o+i,c.charCodeAt(0)));w(0,'RIFF');u.setUint32(4,36+n*2*B,true);w(8,'WAVEfmt ');u.setUint32(16,16,true);u.setUint16(20,bits===32?3:1,true);u.setUint16(22,2,true);u.setUint32(24,sr,true);u.setUint32(28,sr*2*B,true);u.setUint16(32,2*B,true);u.setUint16(34,bits,true);w(36,'data');u.setUint32(40,n*2*B,true);
  let o=44;for(let i=0;i<n;i++)for(const c of chs){const x=c[i];if(bits===32)u.setFloat32(o,x,true);else{const v=Math.max(-1,Math.min(1,x));if(bits===16)u.setInt16(o,v*32767,true);else{const z=Math.round(v*8388607);u.setUint8(o,z&255);u.setUint8(o+1,z>>8&255);u.setUint8(o+2,z>>16&255)}}o+=B}return new Uint8Array(u.buffer)}
function midi(ev,sr){ const Q=480,bpm=gp('bpm'),vl=n=>{const b=[n&127];while(n>>=7)b.unshift(n&127|128);return b},chunk=(id,d)=>[...id].map(c=>c.charCodeAt(0)).concat([d.length>>>24,d.length>>>16&255,d.length>>>8&255,d.length&255],d),us=Math.round(6e7/bpm),trk=[chunk('MTrk',[0,255,81,3,us>>16,us>>8&255,us&255,0,255,47,0])];
  for(let t=0;t<6;t++){const nm=EN[tp(t,'engine')],l=[];ev.filter(e=>e.t===t).forEach(e=>{const a=Math.round(e.at/sr*bpm/60*Q);l.push([a,0x99,36+t,Math.max(1,Math.round(e.v*127))],[a+30,0x89,36+t,0])});l.sort((a,b)=>a[0]-b[0]||a[1]-b[1]);let p=0;const d=[0,255,3,nm.length,...[...nm].map(c=>c.charCodeAt(0))];for(const[a,...m]of l){d.push(...vl(a-p),...m);p=a}d.push(0,255,47,0);trk.push(chunk('MTrk',d))}
  return new Uint8Array([...chunk('MThd',[0,1,0,7,Q>>8,Q&255]),...trk.flat()])}
const crcT=Uint32Array.from({length:256},(_,n)=>{for(let k=0;k<8;k++)n=n&1?0xEDB88320^n>>>1:n>>>1;return n>>>0});
function zip(files){ const parts=[],dir=[];let off=0;for(const[name,d]of files){let c=~0;for(let i=0;i<d.length;i++)c=crcT[(c^d[i])&255]^c>>>8;c=~c>>>0;const nb=new TextEncoder().encode(name),h=new DataView(new ArrayBuffer(30)),e=new DataView(new ArrayBuffer(46));h.setUint32(0,0x04034b50,true);e.setUint32(0,0x02014b50,true);e.setUint16(4,20,true);for(const[v,o]of[[h,4],[e,6]]){v.setUint16(o,20,true);v.setUint16(o+8,33,true);v.setUint32(o+10,c,true);v.setUint32(o+14,d.length,true);v.setUint32(o+18,d.length,true);v.setUint16(o+22,nb.length,true)}e.setUint32(42,off,true);parts.push(h.buffer,nb,d);dir.push(e.buffer,nb);off+=30+nb.length+d.length}
  const ds=dir.reduce((a,x)=>a+x.byteLength,0),z=new DataView(new ArrayBuffer(22));z.setUint32(0,0x06054b50,true);z.setUint16(8,files.length,true);z.setUint16(10,files.length,true);z.setUint32(12,ds,true);z.setUint32(16,off,true);return new Blob([...parts,...dir,z.buffer],{type:'application/zip'})}

// ============================================================ controls
const toN=(d,v)=>d.curve==='exp'?Math.log(v/d.min)/Math.log(d.max/d.min):(v-d.min)/(d.max-d.min), toV=(d,n)=>{n=Math.max(0,Math.min(1,n));const v=d.curve==='exp'?d.min*Math.pow(d.max/d.min,n):d.min+n*(d.max-d.min);return d.curve==='int'?Math.round(v):v};
const fmt=(d,v)=>{switch(d.unit){case'%':return Math.round(v*100)+'%';case'note':return noteName(v)+(Math.abs(v-Math.round(v))>.04?'~':'');case'Hz':return v>=1000?(v/1000).toFixed(1)+'k':v<10?v.toFixed(1):Math.round(v)+'';case's':return v<1?Math.round(v*1000)+'ms':v.toFixed(2)+'s';case'ms':return(v<10?v.toFixed(1):Math.round(v))+'ms';case'st':return(v>0?'+':'')+(d.curve==='int'?v:v.toFixed(1))+' st';case'dB':return v.toFixed(1)+'dB';case'ct':return Math.round(v)+'ct';case'x':return v.toFixed(2);case'bpm':return v.toFixed(v%1?1:0)}return d.curve==='int'?v+'':v.toFixed(2)};
const live=new Map; // knob refreshers by parameter index, for host automation
function knob(d,get,set,label=d.label,def=d.def){ const v=el('b'),k=el('div',{class:'knob',role:'slider',tabindex:0,'aria-label':label,'aria-valuemin':d.min,'aria-valuemax':d.max},el('i'),v,el('span',{},label));
  const show=()=>{const x=get();k.style.setProperty('--v',toN(d,x).toFixed(4));v.textContent=fmt(d,x);k.setAttribute('aria-valuenow',+x.toFixed(3));k.setAttribute('aria-valuetext',fmt(d,x))},put=x=>{set(x);show()};let y0,n0,moved,last=0,wt;
  k.addEventListener('pointerdown',e=>{k.setPointerCapture(e.pointerId);y0=e.clientY;n0=toN(d,get());moved=false});
  k.addEventListener('pointermove',e=>{if(y0===undefined)return;const dy=y0-e.clientY+0;if(Math.abs(dy)>2)moved=true;if(moved)put(toV(d,n0+dy/(e.shiftKey?900:170)))});
  const up=()=>{if(y0===undefined)return;y0=undefined;if(moved)commit();else{const n=Date.now();if(n-last<350){put(def);commit()}last=n}};k.addEventListener('pointerup',up);k.addEventListener('pointercancel',up);
  k.addEventListener('wheel',e=>{e.preventDefault();put(d.curve==='int'?Math.max(d.min,Math.min(d.max,get()-Math.sign(e.deltaY))):toV(d,toN(d,get())-Math.sign(e.deltaY)*.02));clearTimeout(wt);wt=setTimeout(commit,400)},{passive:false});
  k.addEventListener('keydown',e=>{const s={ArrowUp:1,ArrowRight:1,ArrowDown:-1,ArrowLeft:-1,PageUp:5,PageDown:-5}[e.key];if(s){e.preventDefault();put(d.curve==='int'?Math.max(d.min,Math.min(d.max,get()+s)):toV(d,toN(d,get())+s*.02));commit()}});
  show();k.show=show;return k }
const pick=(d,get,set,label=d.label,after)=>{const s=el('select',{'aria-label':label,onchange:()=>{set(+s.value);commit();after?.()}},...d.opts.map((o,i)=>el('option',{value:i},o)));s.value=get();s.show=()=>s.value=get();return s};
const tog=(text,get,set,cls='b',after)=>{const b=el('button',{class:cls,'aria-pressed':!!get(),onclick:()=>{set(get()?0:1);b.show();commit();after?.()}},text);b.show=()=>b.setAttribute('aria-pressed',!!get());return b};
const reg=(i,e)=>{live.set(i,e);return e};
const tk=(t,id,label)=>{const d=TD[id],get=()=>tp(t,id),set=v=>setT(t,id,v),i=t*NT+TI[id];if(d.curve==='enum')return el('label',{class:'fld w'},label??d.label,reg(i,pick(d,get,set,d.label)));if(d.curve==='bool')return reg(i,tog(label??d.label,get,set));const def=/^e\d/.test(id)||MIXI.includes(id)?d.def:engineParams(EN[tp(t,'engine')])[id]??d.def;return reg(i,knob(d,get,set,label,def))};
const MIXI=['level','pan','srev','sdly'];
const gk=(id,label)=>{const d=GD[id],get=()=>gp(id),set=v=>setG(id,v),i=TRACKS*NT+GI[id];return d.curve==='enum'?el('label',{class:'fld'},label??d.label,reg(i,pick(d,get,set,d.label))):reg(i,d.curve==='bool'?tog(label??d.label,get,set):knob(d,get,set,label))};

// ============================================================ sequencer view
const rowEls=[],cells=[];
const MODES={Steps:'Tap to switch a step, slide sideways to paint. Choose another lane to edit its values.',Velocity:'Drag a step up or down to set its velocity.',Pitch:'Drag a step to shift its pitch, up to 24 semitones. With Key on, notes snap to the scale.',Stroke:'Tap a step to change the stroke: Open, Slap, Mute, Bass.',Chance:'Drag to set how often the step plays.',Ratchet:'Tap to repeat the step up to four times.',Timing:'Drag to push the step early or late.'};
const cellVal=(s,m)=>m==='Pitch'?(s.pitch+24)/48:m==='Chance'?s.chance:m==='Timing'?s.micro+.5:m==='Ratchet'?s.ratchet/4:s.vel;
const cellTxt=(s,m)=>!s.on?'':m==='Pitch'?(s.pitch>0?'+':'')+s.pitch:m==='Chance'?Math.round(s.chance*100):m==='Timing'?Math.round(s.micro*100):m==='Ratchet'?'x'+s.ratchet:m==='Velocity'?Math.round(s.vel*127):m==='Stroke'?ENUM.stroke[s.stroke]:(['','S','M','B'][s.stroke]+(s.ratchet>1?'x'+s.ratchet:''));
function cell(t,n){ const c=cells[t][n],i=page*16+n,s=getS(t,i),ok=i<tp(t,'len');c.className='st'+(s.on?'':' off')+(ok?'':' no')+(cur[t]===i?' cur':'');c.style.setProperty('--h',s.on?Math.max(.08,cellVal(s,mode)).toFixed(3):0);c.style.setProperty('--o',mode==='Steps'?(.45+.55*s.vel).toFixed(2):1);c.firstChild.textContent=cellTxt(s,mode);c.setAttribute('aria-label',`Track ${t+1} step ${i+1} ${s.on?'on':'off'}`);c.setAttribute('aria-pressed',s.on) }
const row=t=>{for(let n=0;n<16;n++)cell(t,n);const r=rowEls[t];r.name.textContent=EN[tp(t,'engine')];r.name.setAttribute('aria-pressed',sel===t);r.mu.show();r.so.show();r.len.value=tp(t,'len');r.rate.value=tp(t,'rate');r.dir.value=tp(t,'dir')};
function buildRows(){ $('rows').append(...Array.from({length:6},(_,t)=>{
  const g=id=>()=>tp(t,id),s=id=>v=>setT(t,id,v),r=rowEls[t]={name:el('button',{class:'tn',onclick:()=>{sel=t;draw()}}),mu:reg(t*NT+TI.mute,tog('M',g('mute'),s('mute'),'mu')),so:reg(t*NT+TI.solo,tog('S',g('solo'),s('solo'),'so')),
    rnd:el('button',{'aria-label':`Randomize track ${t+1} sequence`,title:'Random sequence for this track',onclick:()=>{rndSeq(t);sendAll();commit();draw()}},'Rnd'),
    len:el('select',{'aria-label':'Length',title:'Steps',onchange:e=>{setT(t,'len',+e.target.value);commit();draw()}},...Array.from({length:64},(_,i)=>el('option',{value:i+1},i+1))),rate:pick(TD.rate,g('rate'),s('rate'),'Rate'),dir:el('select',{'aria-label':'Direction',title:'Direction',onchange:e=>{setT(t,'dir',+e.target.value);commit()}},...['\u2192','\u2190','\u2194','?'].map((x,i)=>el('option',{value:i},x)))};
  r.mu.title='Mute';r.so.title='Solo';cells[t]=Array.from({length:16},(_,n)=>el('div',{class:'st',role:'button','data-t':t,'data-n':n},el('u')));
  const w=el('div',{class:'row',style:`--tc:${COL[t]}`},el('div',{class:'hd'},r.name,r.mu,r.so,r.rnd,r.len,r.rate,r.dir),el('div',{class:'steps'},...cells[t]));
  w.addEventListener('dragover',e=>e.preventDefault());w.addEventListener('drop',e=>{e.preventDefault();e.stopPropagation();const f=e.dataTransfer.files[0];if(f)importFile(f,t)});return w}));
  let a=null;const R=$('rows'),at=e=>document.elementFromPoint(e.clientX,e.clientY)?.closest?.('.st'),key=c=>[+c.dataset.t,page*16+ +c.dataset.n];
  const upd=(c,f)=>{const[t,i]=key(c),s=getS(t,i);f(s);setS(t,i,s);cell(t,i-page*16)};
  R.addEventListener('pointerdown',e=>{const c=e.target.closest('.st');if(!c)return;const[t,i]=key(c),s=getS(t,i);a={c,y:e.clientY,v:cellVal(s,mode),paint:!s.on,seen:new Set([c]),id:e.pointerId};
    if(mode==='Steps')a.pend=true; else{if(!s.on)upd(c,s=>{s.on=true;if(mode==='Velocity')s.vel=.8});else if(mode==='Stroke')upd(c,s=>s.stroke=(s.stroke+1)%4);else if(mode==='Ratchet')upd(c,s=>s.ratchet=s.ratchet%4+1);c.setPointerCapture?.(e.pointerId)}});
  R.addEventListener('pointermove',e=>{if(!a||e.pointerId!==a.id)return;if(mode==='Steps'){const c=at(e);if(c&&!a.seen.has(c)&&c.dataset.t===a.c.dataset.t){if(a.pend){a.pend=false;upd(a.c,s=>s.on=a.paint)}a.seen.add(c);upd(c,s=>s.on=a.paint)}return}
    if(mode==='Stroke'||mode==='Ratchet')return;const v=Math.max(0,Math.min(1,a.v+(a.y-e.clientY)/110));upd(a.c,s=>{if(mode==='Velocity')s.vel=Math.max(.05,v);if(mode==='Pitch')s.pitch=Math.round(v*48-24);if(mode==='Chance')s.chance=Math.max(.05,v);if(mode==='Timing')s.micro=Math.max(-.48,Math.min(.48,v-.5))})});
  const end=e=>{if(!a||e.pointerId!==a.id)return;if(a.pend&&e.type==='pointerup')upd(a.c,s=>s.on=a.paint);const ch=!(a.pend&&e.type==='pointercancel');a=null;if(ch)commit()};addEventListener('pointerup',end);addEventListener('pointercancel',end);
}
function drawModes(){ $('modes').replaceChildren(...Object.keys(MODES).map(m=>el('button',{'aria-pressed':mode===m,onclick:()=>{mode=m;drawModes();for(let t=0;t<6;t++)row(t)}},m)),...[0,1,2,3].map(p=>el('button',{'aria-pressed':page===p,'aria-label':`Steps ${p*16+1} to ${p*16+16}`,onclick:()=>{page=p;drawModes();for(let t=0;t<6;t++)row(t)}},`${p*16+1}-${p*16+16}`)),
    el('button',{title:'Shift selected track one step left',onclick:()=>shift(1)},'Shift \u2190'),el('button',{title:'Shift selected track one step right',onclick:()=>shift(-1)},'Shift \u2192'),el('button',{onclick:()=>{S.fill(pack(blank()),sel*STEPS,sel*STEPS+STEPS);sendAll();commit();draw()}},'Clear Track'));
  $('rows').className=mode==='Steps'?'':'vals';$('hint').textContent=MODES[mode] }
function shift(d){const n=tp(sel,'len'),o=sel*STEPS,a=S.slice(o,o+n);for(let i=0;i<n;i++)S[o+i]=a[(i+d+n)%n];sendAll();commit();draw()}

// ============================================================ random
function rndSeq(t){const role=ENGINES[EN[tp(t,'engine')]].role,q=randomSeq(t===0?0:role===0?1:role,Math.random,.3);for(const k of SEQ_IDS)P[t*NT+TI[k]]=q[k];S.set(q.steps,t*STEPS)}
function rndEngine(t,name=EN[tp(t,'engine')]){const p=name==='Sampler'&&smp[t]?{...engineParams(name),s_start:Math.random()*.4,s_tune:Math.round(Math.random()*14-7),s_rev:Math.random()<.2?1:0,s_dec:.05+Math.random()*.6,s_sus:Math.random()<.5?0:1,f_on:1,f_cut:800+Math.random()*9000,f_env:Math.random()*.6}:randomSound(name);for(const[k,v]of Object.entries(p))P[t*NT+TI[k]]=v;P[t*NT+TI.engine]=EN.indexOf(name)}
function rndSounds(){const used=new Set;for(let t=0;t<6;t++){if(tp(t,'s_on')&&smp[t]){rndEngine(t);continue}const L=Object.entries(ENGINES).filter(([n,e])=>n!=='Sampler'&&!used.has(n)&&(e.role===t||Math.random()<.04)).map(x=>x[0]);const n=L[Math.floor(Math.random()*L.length)]??'Conga';used.add(n);rndEngine(t,n)}}
function rndGlobal(){rndSounds();for(let t=0;t<6;t++)rndSeq(t);const g=(k,v)=>P[TRACKS*NT+GI[k]]=v,r=Math.random;g('swing',r()<.5?0:r()*.35);g('gtype',Math.floor(r()*12));g('gamt',.4+r()*.6);g('root',Math.floor(r()*12));g('scale',Math.floor(r()*19));g('rsize',.2+r()*.6);g('dtime',Math.floor(2+r()*8));curName='Random';seqName='Random'}

// ============================================================ track editor
const CARDS=[['Voice',null,['tune','fine','key','a_gain','a_att','a_dec','a_drive','a_vel','a_human','a_width','a_choke']],['Exciter','x_on',['x_type','x_level','x_hard','x_noise','x_ndec','x_ncol']],['Resonator','m_on',['m_model','m_level','m_decay','m_damp','m_stretch','m_pos','m_bright','m_spread','m_bend','m_btime','m_modes']],['Body','b_on',['b_type','b_freq','b_res','b_mix']],['Oscillator','o_on',['o_wave','o_level','o_tune','o_fm','o_ratio','o_penv','o_ptime','o_decay']],['Noise','n_on',['n_type','n_level','n_dens','n_tone','n_res','n_att','n_dec']],['Sampler','s_on',['s_start','s_end','s_gain','s_tune','s_att','s_dec','s_sus','s_gate','s_rel','s_key','s_rev','s_loop']],['Filter','f_on',['f_type','f_cut','f_res','f_env','f_dec']]];
const card=(h,k,sw)=>el('section',{class:'card'},el('h2',{},h,...(sw?[sw]:[])),...(k?[el('div',{class:'ks'},...k)]:[]));
function drawMods(){ live.forEach((e,i)=>{if(!e.isConnected)live.delete(i)});const M=$('mods'),t=sel;let c=[];M.style.setProperty('--tc',COL[t]);
  if(tab==='Engine')c=CARDS.map(([h,on,ids])=>{const open=!on||tp(t,on),sw=on&&reg(t*NT+TI[on],tog(open?'On':'Off',()=>tp(t,on),v=>setT(t,on,v),'',drawMods)),k=card(h,open&&ids.map(i=>tk(t,i)),sw);if(h==='Sampler'&&open)k.querySelector('h2').after(sampler(t));return k});
  if(tab==='Modulation')c=[card('Sources',[tk(t,'lfo'),tk(t,'menv')]),...[1,2,3].map(n=>card('Route '+n,[tk(t,`q${n}s`),tk(t,`q${n}d`),tk(t,`q${n}a`)]))];
  if(tab==='Effects')c=[1,2,3].map(n=>{const ty=tp(t,`e${n}t`),s=pick(TD[`e${n}t`],()=>tp(t,`e${n}t`),v=>setT(t,`e${n}t`,v),'Effect '+n,drawMods);reg(t*NT+TI[`e${n}t`],s);return card('Effect '+n,ty?[...'abc'].map((x,i)=>tk(t,`e${n}${x}`,FXLABELS[ty][i])).concat(tk(t,`e${n}m`,'Mix')):null,s)});
  if(tab==='Mixer')c=[0,1,2,3,4,5].map(n=>card(`${n+1}  ${EN[tp(n,'engine')]}`,[...MIXI,'groove'].map(i=>tk(n,i))));
  if(tab==='Master')c=[card('Reverb',['rsize','rdamp','rpre','rlev'].map(i=>gk(i))),card('Delay',['dtime','dfb','dtone','dlev'].map(i=>gk(i))),card('Master',['master','glue','sat'].map(i=>gk(i)))];
  M.replaceChildren(...c);if(tab==='Engine'&&tp(t,'s_on'))wave(t) }
function sampler(t){ const s=smp[t],cv=el('canvas',{id:'wave','aria-label':'Waveform with start and end points'}),lib=s&&store.mem.samples.get(s.id);
  const d=el('div',{class:'drop'},cv,el('div',{class:'sb'},el('p',{},s?`${s.name}${s.key?' \u00b7 key '+s.key:' \u00b7 no pitch found'}`:'Drop an audio file here, or load one'),el('button',{class:'b',onclick:()=>{$('file').onchange=e=>{if(e.target.files[0])importFile(e.target.files[0],t);e.target.value=''};$('file').click()}},'Load File'),el('button',{class:'b',onclick:()=>library(t)},'Library'),...(s?[(()=>{const q=el('select',{'aria-label':'Sample root note',onchange:()=>{const r=+q.value;s.root=r;s.key=r?KEYS[r%12]:'';if(lib){lib.root=r;lib.key=s.key;store.put('samples',lib)}setSmp(t,s);commit();drawMods()}},el('option',{value:0},'No root'),...Array.from({length:73},(_,i)=>el('option',{value:i+24},'Root '+noteName(i+24))));q.value=Math.round(s.root||0);return q})()]:[])));
  d.addEventListener('dragover',e=>{e.preventDefault();d.classList.add('on')});d.addEventListener('dragleave',()=>d.classList.remove('on'));d.addEventListener('drop',e=>{e.preventDefault();e.stopPropagation();d.classList.remove('on');const f=e.dataTransfer.files[0];if(f)importFile(f,t)});
  let which=null;const mv=e=>{if(!which)return;const r=cv.getBoundingClientRect(),x=Math.max(0,Math.min(1,(e.clientX-r.left)/r.width));setT(t,which,which==='s_start'?Math.min(x,tp(t,'s_end')-.005):Math.max(x,tp(t,'s_start')+.005));live.get(t*NT+TI[which])?.show();wave(t)};
  cv.addEventListener('pointerdown',e=>{if(!smp[t])return;const r=cv.getBoundingClientRect(),x=(e.clientX-r.left)/r.width;which=Math.abs(x-tp(t,'s_start'))<=Math.abs(x-tp(t,'s_end'))?'s_start':'s_end';cv.setPointerCapture(e.pointerId);mv(e)});cv.addEventListener('pointermove',mv);cv.addEventListener('pointerup',()=>{which=null;commit()});return d }
function wave(t){ const c=$('wave');if(!c)return;const w=c.width=c.clientWidth*2,h=c.height=192,g=c.getContext('2d'),s=smp[t];if(!s)return;const n=s.d.length/s.ch,a=tp(t,'s_start'),b=tp(t,'s_end');for(let x=0;x<w;x+=3){let m=0;const i0=Math.floor(x/w*n),i1=Math.floor((x+3)/w*n),st=Math.max(1,Math.floor((i1-i0)/60));for(let i=i0;i<i1;i+=st)m=Math.max(m,Math.abs(s.d[i]));g.fillStyle=x/w>=a&&x/w<=b?COL[t]:'#6b5249';g.fillRect(x,h/2-m*h*.46-1,2,m*h*.92+2)}g.fillStyle='#fff';g.fillRect(a*w,0,4,h);g.fillRect(b*w-4,0,4,h) }
function drawTabs(){ const e=pick(TD.engine,()=>tp(sel,'engine'),v=>{chEngine(v)},'Engine');const st=d=>chEngine((tp(sel,'engine')+d+30)%30);
  $('tabs').replaceChildren(el('button',{'aria-label':'Previous engine',onclick:()=>{st(-1);commit()}},'\u25c0'),e,el('button',{'aria-label':'Next engine',onclick:()=>{st(1);commit()}},'\u25b6'),el('button',{onclick:()=>{rndEngine(sel);sendAll();commit();draw();hit(sel,.9,0)}},'Random Engine'),el('button',{onclick:()=>{chEngine(tp(sel,'engine'));commit()}},'Reset'),...['Engine','Modulation','Effects','Mixer','Master'].map(n=>el('button',{'aria-pressed':tab===n,onclick:()=>{tab=n;drawTabs();drawMods()}},n)));
  $('pads').style.setProperty('--tc',COL[sel]);$('pads').replaceChildren(...ENUM.stroke.map((n,i)=>el('button',{onpointerdown:e=>{const r=e.currentTarget.getBoundingClientRect();hit(sel,Math.max(.35,Math.min(1,1.15-(e.clientY-r.top)/r.height*.7)),i)},onkeydown:e=>{if(e.key==='Enter'){hit(sel,.85,i)}}},n))) }
function chEngine(v){const p=engineParams(EN[v]);for(const[k,x]of Object.entries(p))P[sel*NT+TI[k]]=x;P[sel*NT+TI.engine]=v;sendAll();draw();hit(sel,.9,0)}
function draw(){ for(let t=0;t<6;t++)row(t);$('gname').textContent=curName||'Init';$('sname').textContent=seqName||'Init';$('host').setAttribute('aria-pressed',!!gp('host'));live.forEach(e=>e.isConnected&&e.show());drawTabs();drawMods();buttons() }

// ============================================================ dialogs
const dlg=$('dlg');dlg.addEventListener('click',e=>{if(e.target===dlg)dlg.close()});
const openDlg=(h,...k)=>{dlg.replaceChildren(el('h2',{},h),...k);if(!dlg.open)dlg.showModal()}, closer=()=>el('button',{onclick:()=>dlg.close()},'Close');
function browse(title,get,load,coll){ let cat='All',q='';const list=el('div',{class:'list'}),chips=el('div',{class:'chips'}),inp=el('input',{type:'search',id:'find',placeholder:'Search name or rhythm','aria-label':'Search',oninput:()=>{q=inp.value.toLowerCase();fill()}});const now=()=>coll==='global'?curName:seqName;
  const fill=()=>{const L=get();chips.replaceChildren(...['All','User',...new Set(L.map(x=>x.cat).filter(c=>c!=='User'))].map(c=>el('button',{'aria-pressed':cat===c,onclick:()=>{cat=c;fill()}},c)));const F=L.filter(x=>(cat==='All'||x.cat===cat)&&(x.name+' '+(x.sub??'')+' '+x.cat).toLowerCase().includes(q));
    list.replaceChildren(...(F.length?F.map(x=>el('div',{class:'it'},el('button',{'aria-pressed':x.name===now(),onclick:()=>{load(x);list.querySelectorAll('[aria-pressed=true]').forEach(b=>b.setAttribute('aria-pressed',false));list.children[F.indexOf(x)].firstChild.setAttribute('aria-pressed',true)}},x.name,el('small',{},x.sub||x.cat)),...(x.id?[el('button',{'aria-label':'Delete '+x.name,onclick:async()=>{await store.del(coll,x.id);fill()}},'Delete')]:[]))):[el('p',{},cat==='User'?'Nothing saved yet. Use Save next to the preset name.':'No match.')]))};
  fill();openDlg(title,inp,chips,list,el('div',{class:'dl'},closer(),el('button',{onclick:()=>saveFile('SixSkins-user-bank.json',JSON.stringify({global:[...store.mem.global.values()],seq:[...store.mem.seq.values()]}))},'Export User Bank'),el('button',{onclick:()=>{$('bank').onchange=async e=>{try{const b=JSON.parse(await e.target.files[0].text());for(const c of['global','seq'])for(const x of b[c]??[])if(x.tr?.length===6){x.id=uid();await store.put(c,x)}fill();toast('Bank imported')}catch(_){toast('Not a Six Skins bank')}e.target.value=''};$('bank').click()}},'Import Bank'))) }
function saveDlg(coll){ const inp=el('input',{id:'pname',maxlength:40,'aria-label':'Name',placeholder:'Name',value:coll==='global'?curName:seqName}),go=async()=>{const name=inp.value.trim()||'Untitled',c=capture(),old=[...store.mem[coll].values()].find(x=>x.name===name),o=coll==='global'?c:{g:c.g,tr:c.tr.map(({len,rate,dir,groove,steps})=>({len,rate,dir,groove,steps}))};o.name=name;o.id=old?.id??uid();if(coll==='global')curName=name;else seqName=name;const ok=await store.put(coll,o);dlg.close();draw();toast(ok?`Saved "${name}"`:'Kept for this session only: this browser blocks storage')};
  inp.addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();go()}});openDlg(coll==='global'?'Save preset':'Save sequence',inp,el('div',{class:'dl'},el('button',{class:'go',onclick:go},'Save'),closer()));inp.select() }
function library(t){ const list=el('div',{class:'list'}),fill=()=>{const L=[...store.mem.samples.values()];list.replaceChildren(...(L.length?L.map(x=>el('div',{class:'it'},el('button',{onclick:()=>assign(t,fromLib(x.id))},x.name,el('small',{},`${x.key||'no key'} \u00b7 ${x.dur}s`)),el('button',{'aria-label':'Delete '+x.name,onclick:async()=>{await store.del('samples',x.id);fill()}},'Delete'))):[el('p',{},'The library is empty. Load audio files, or capture one of the engines below.')]))};fill();
  openDlg(`Sample library for track ${t+1}`,list,el('p',{},'Capture an engine as a sample:'),el('div',{class:'chips'},...[0,1,2,3,4,5].filter(n=>!tp(n,'s_on')).map(n=>el('button',{onclick:async()=>{const e=wrapEngine((await WebAssembly.instantiate(wasm)).instance.exports,48000);e.load(P,S);[['srev',0],['mute',0],['solo',0]].forEach(([k,v])=>{for(let q=0;q<6;q++)e.set(q*NT+TI[k],v)});e.m.trigger(n,.9,0,0);const N=96000,o=Array.from({length:16},()=>new Float32Array(N));const tmp=Array.from({length:16},()=>new Float32Array(1024));for(let i=0;i<N;i+=512){const k=Math.min(512,N-i);e.render(tmp,k,1);o.forEach((c,j)=>c.set(tmp[j].subarray(0,k),i))}let end=N;while(end>2000&&Math.abs(o[2+n*2][end-1])<3e-4)end--;const d=new Float32Array(end*2);d.set(o[2+n*2].subarray(0,end));d.set(o[3+n*2].subarray(0,end),end);let pk=0;d.forEach(v=>pk=Math.max(pk,Math.abs(v)));d.forEach((v,i)=>d[i]=v/(pk||1)*.9);await addSample(EN[tp(n,'engine')]+' capture',d,2,48000);fill()}},`${n+1} ${EN[tp(n,'engine')]}`))),el('div',{class:'dl'},closer())) }
function exportDlg(){ const sel_=(l,o,v)=>{const s=el('select',{'aria-label':l},...o.map(([a,b])=>el('option',{value:a},b)));s.value=v;return[s,el('label',{class:'fld'},l,s)]},[b,bl]=sel_('Length',[1,2,4,8,16,32].map(x=>[x,x+(x>1?' bars':' bar')]),4),[r,rl]=sel_('Sample rate',[[44100,'44.1 kHz'],[48000,'48 kHz'],[96000,'96 kHz']],48000),[d,dl]=sel_('Bit depth',[[16,'16 bit'],[24,'24 bit'],[32,'32 float']],24),[m,ml]=sel_('Ending',[['loop','Seamless loop'],['tail','Let it ring out']],'loop');const nm=()=>'SixSkins '+(curName||'Groove').replace(/[^\w -]/g,'')+' '+Math.round(gp('bpm'))+'bpm',inClaude=!J&&!!window.claude?.use;let files=null;
  const st=el('p',{},inClaude?'Files are packed as a ZIP here.':''),out=el('div',{class:'dl'}),run=async kind=>{st.textContent='Rendering\u2026';out.replaceChildren();const sr=+r.value,bits=+d.value,x=await offline({bars:+b.value,sr,loop:m.value==='loop'}),n=nm(),W=c=>wav(c,sr,bits);
    const f=kind==='mix'?[[n+'.wav',W([x.out[0],x.out[1]])]]:kind==='midi'?[[n+'.mid',midi(x.ev,sr)]]:[...[0,1,2,3,4,5].map(t=>[`${n} ${t+1} ${EN[tp(t,'engine')]}.wav`,W([x.out[2+t*2],x.out[3+t*2]])]),[n+' 7 FX Return.wav',W([x.out[14],x.out[15]])]];
    const z=f.length>1||inClaude,data=z?zip(f):f[0][1],name=z?`${n} ${kind}.zip`:f[0][0];st.textContent=`${name} is ready.`;out.replaceChildren(el('button',{class:'go',onclick:()=>saveFile(name,data)},'Save File'))};
  openDlg('Export to DAW',el('div',{class:'dl'},bl,rl,dl,ml),el('div',{class:'dl'},el('button',{class:'go',onclick:()=>run('mix')},'Mix WAV'),el('button',{class:'go',onclick:()=>run('stems')},'6 Stems + FX'),el('button',{class:'go',onclick:()=>run('midi')},'MIDI'),closer()),st,out) }

// ============================================================ wiring
buildRows();drawModes();
$('glob').append(...['bpm','swing'].map(i=>gk(i)),gk('gtype'),gk('gamt','Depth'),gk('keyon'),gk('root'),gk('scale'),gk('gtune'),gk('master'));
$('play').onclick=()=>play();$('undo').onclick=()=>goto(hi-1);$('redo').onclick=()=>goto(hi+1);
$('gprev').onclick=()=>walk(glist(),curName,-1,loadG);$('gnext').onclick=()=>walk(glist(),curName,1,loadG);$('gname').onclick=()=>browse('Presets',glist,loadG,'global');$('gsave').onclick=()=>saveDlg('global');
$('sprev').onclick=()=>walk(slist(),seqName,-1,loadS);$('snext').onclick=()=>walk(slist(),seqName,1,loadS);$('sname').onclick=()=>browse('Sequencer presets',slist,loadS,'seq');$('ssave').onclick=()=>saveDlg('seq');
$('rseq').onclick=()=>{for(let t=0;t<6;t++)rndSeq(t);seqName='Random';sendAll();commit();draw()};$('rsnd').onclick=()=>{rndSounds();sendAll();commit();draw()};$('rall').onclick=()=>{rndGlobal();sendAll();commit();draw()};$('export').onclick=exportDlg;
if(J)$('host').onclick=()=>{setG('host',gp('host')?0:1);commit();draw()};else $('host').onclick=()=>toast('Host sync works in the VST3/AU plug-in. The browser has no DAW to follow.');
addEventListener('keydown',e=>{if(/INPUT|SELECT|TEXTAREA/.test(e.target.tagName)||dlg.open)return;if(e.code==='Space'){e.preventDefault();if(e.target.blur)e.target.blur();play()}if((e.metaKey||e.ctrlKey)&&e.key==='z'){e.preventDefault();goto(hi+(e.shiftKey?1:-1))}},true);
addEventListener('dragover',e=>e.preventDefault());addEventListener('drop',e=>e.preventDefault());addEventListener('resize',()=>{if(tab==='Engine')wave(sel)});

async function boot(h){ const ds=store.init();
  if(J){ await ds;J.addEventListener('init',d=>{P.set(d.p);S.set(d.s);d.smp.forEach((s,t)=>smp[t]=s?fromLib(s):null);curName=d.name||curName||GLOBAL_PRESETS[0].name;seqName=seqName||SEQ_PRESETS[0].name;playing=d.play;hist.length=0;hi=-1;commit();draw()});J.addEventListener('tick',d=>{onTick(d);if(d.play!==playing){playing=d.play;$('play').textContent=playing?'Stop':'Play';$('play').setAttribute('aria-pressed',playing)}});J.addEventListener('p',l=>{for(let k=0;k<l.length;k+=2){P[l[k]]=l[k+1];live.get(l[k])?.show?.()}});J.emitEvent('msg',{k:'ready'});return }
  applyGlobal(globalPreset(0,0));curName=GLOBAL_PRESETS[0].name;seqName=SEQ_PRESETS[0].name;let last=h?.st;if(!last)try{last=JSON.parse(localStorage.getItem('sixskins.last'))}catch(e){}
  const back=()=>{if(last?.tr?.length===6)try{applyGlobal(last);curName=last.name;seqName=last.seqName}catch(e){}};back();commit();draw();
  if(last?.tr?.some(t=>t.smp))ds.then(()=>{if(hi===0){hist.length=0;hi=-1;back();commit();draw();sendAll()}}) }
const H=window.claude?.hot;H?.snapshot?.(()=>({st:capture()}));H?.ready?H.ready(boot):boot(H?.data??{});
window.SixSkins={P,S,smp,web,analyse,offline,capture,play,wav,midi,zip};
}
