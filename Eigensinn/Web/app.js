// EIGENSINN - Oberflaeche. Laeuft im Browser (AudioWorklet) und im Plugin (JUCE-WebView).
const $=q=>document.querySelector(q),mk=(t,c,p,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!=null)e.textContent=x;if(p)p.appendChild(e);return e},juce=window.__JUCE__&&window.__JUCE__.backend,clamp=(v,a,b)=>Math.min(b,Math.max(a,v));
const bytes=Uint8Array.from(atob(WASM),c=>c.charCodeAt(0)),probe=new Kern(new WebAssembly.Module(bytes),24000),TAB=probe.table(),G=maker(TAB,Math.random),{ix,M,N}=G;
const norm=(p,v)=>p.kind===2?Math.log(v/p.lo)/Math.log(p.hi/p.lo):(v-p.lo)/(p.hi-p.lo),real=(p,n)=>{n=clamp(n,0,1);const v=p.kind===2?p.lo*(p.hi/p.lo)**n:p.lo+(p.hi-p.lo)*n;return p.kind===1||p.kind===3?Math.round(v):v};
const unpack=s=>{const b=atob(s);return Float32Array.from({length:N},(_,i)=>{const x=b.charCodeAt(i)/200;return i<M?real(TAB[i],x):x*2-1})};
// Diese Werte gehoeren der Sitzung und aendern sich nicht mit dem Preset
probe.bpmAt=ix.bpm;const KEEP=['volume','follow','bend','bpm','tune'].map(k=>ix[k]);
let V=G.fresh(),cur=0,name='',cat='',user=[],hist=[],arm=-1,playing=false,oct=0,filter='All',dirty=false;
let sayC=0;const say=t=>{const s=$('#say');s.textContent=t;s.style.display='block';clearTimeout(sayC);sayC=setTimeout(()=>s.style.display='none',3500)};
const store={get:k=>{try{return JSON.parse(localStorage.getItem('eigensinn-'+k))}catch(_){return null}},set:(k,v)=>{try{localStorage.setItem('eigensinn-'+k,JSON.stringify(v));return true}catch(_){return false}}};

// ---------- Ton
const on=(k,m)=>{if(m.t==='all')k.load(m.v);else if(m.t==='set')k.x.set(m.i,m.v);else if(m.t==='run')k.x.play(m.v);else if(m.t==='host')k.x.host(m.q,m.b);else if(m.t==='note')k.x.note(m.n,m.v);else if(m.t==='press')k.x.press(m.v);else if(m.t==='bend')k.x.bendTo(m.v)};
const PROC="registerProcessor('eigensinn',class extends AudioWorkletProcessor{constructor(o){super();this.k=new Kern(new WebAssembly.Module(o.processorOptions.b),sampleRate);this.n=0;this.port.onmessage=e=>on(this.k,e.data)}process(i,o){const L=o[0][0],R=o[0][1]||L;this.k.run(L,R,L.length);if((this.n+=L.length)>1500){this.n=0;this.port.postMessage(this.k.meters())}return true}});";
let ctx=null,node=null,starting=null,alive=false,quiet=null,send=()=>{};
// iPhone/iPad: Ton ist erst nach dem Loslassen des Fingers erlaubt, und der Stummschalter gilt sonst auch fuer Web-Audio
function unlock(){if(juce||!ctx)return;try{if(navigator.audioSession)navigator.audioSession.type='playback'}catch(_){}
 if(!quiet){const n=4410,b=new DataView(new ArrayBuffer(44+n)),w=(o,t)=>[...t].forEach((c,i)=>b.setUint8(o+i,c.charCodeAt(0)));w(0,'RIFF');b.setUint32(4,36+n,true);w(8,'WAVEfmt ');b.setUint32(16,16,true);b.setUint16(20,1,true);b.setUint16(22,1,true);b.setUint32(24,44100,true);b.setUint32(28,44100,true);b.setUint16(32,1,true);b.setUint16(34,8,true);w(36,'data');b.setUint32(40,n,true);for(let i=0;i<n;i++)b.setUint8(44+i,128);let t='';for(let i=0;i<44+n;i++)t+=String.fromCharCode(b.getUint8(i));quiet=new Audio('data:audio/wav;base64,'+btoa(t));quiet.loop=true;quiet.setAttribute('playsinline','')}
 if(quiet.paused)quiet.play().catch(()=>{});if(ctx.state!=='running')ctx.resume().catch(()=>{})}
for(const t of['touchend','pointerup','click','keydown'])addEventListener(t,unlock,true);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)unlock()});
const feed=()=>{send({t:'all',v:Array.from(V)});if(playing)send({t:'run',v:1});for(const n of held)send({t:'note',n,v:.8})};
async function useScript(){if(node)try{node.disconnect()}catch(_){}const k=new Kern(await WebAssembly.compile(bytes),ctx.sampleRate),n=node=ctx.createScriptProcessor(2048,0,2);let c=0;n.onaudioprocess=e=>{for(let i=0;i<2048;i+=512)k.run(e.outputBuffer.getChannelData(0).subarray(i,i+512),e.outputBuffer.getChannelData(1).subarray(i,i+512),512);alive=true;if(++c)meters(k.meters())};send=m=>on(k,m);n.connect(ctx.destination);feed()}
function start(){if(juce)return Promise.resolve();if(starting){unlock();return starting}return starting=(async()=>{try{
 ctx=new(window.AudioContext||window.webkitAudioContext)({latencyHint:'interactive'});window.esCtx=ctx;ctx.onstatechange=status;unlock();
 try{if(!ctx.audioWorklet)throw 0;const src='const Kern='+Kern.toString()+';const on='+on.toString()+';'+PROC,add=u=>Promise.race([ctx.audioWorklet.addModule(u),new Promise((_,n)=>setTimeout(()=>n(Error('timeout')),3000))]);try{await add(URL.createObjectURL(new Blob([src],{type:'text/javascript'})))}catch(_){await add('data:text/javascript;base64,'+btoa(src))}
  const nd=node=new AudioWorkletNode(ctx,'eigensinn',{numberOfInputs:0,outputChannelCount:[2],processorOptions:{b:bytes}});let swapped=false;const swap=()=>{if(swapped)return;swapped=true;alive=false;useScript().catch(fail)};nd.onprocessorerror=swap;nd.port.onmessage=e=>{if(!swapped){alive=true;meters(e.data)}};send=m=>nd.port.postMessage(m);nd.connect(ctx.destination);feed();
  let n=0;const watch=setInterval(()=>{if(alive||swapped)return clearInterval(watch);if(ctx.state==='running'&&++n>5){clearInterval(watch);swap()}},300)}
 catch(_){await useScript()}midi();status()}catch(e){fail(e)}})()}
function fail(e){starting=null;say('Sound could not start here: '+(e&&e.message||e))}
const status=()=>{$('#snd').textContent=juce?'':!ctx?'Sound starts with the first tap.':ctx.state==='running'?'':'Sound is paused. Tap anywhere to turn it on.'};
async function midi(){try{const a=await navigator.requestMIDIAccess(),h=()=>a.inputs.forEach(i=>i.onmidimessage=e=>{const[s,n,v]=e.data,c=s&240;if(s>=248){clock(s,e.timeStamp);return}if(c===144||c===128)send({t:'note',n,v:c===144?v/127:0});else if(c===208)send({t:'press',v:n/127});else if(c===176&&n===1)send({t:'press',v:v/127});else if(c===224)send({t:'bend',v:((v<<7|n)-8192)/8192})});h();a.onstatechange=h;midiOk=true}catch(_){}}

// MIDI-Clock im Browser: 24 Schlaege je Viertel, dazu Start, Weiter und Stopp
let midiOk=false,ck={n:-1,t:0,b:0};
function clock(s,t){if(!V[ix.follow])return;if(s===250||s===251){ck={n:0,t:0,b:0};send({t:'run',v:0});send({t:'host',q:0,b:0});play(true);return}if(s===252){send({t:'host',q:-1,b:0});ck.n=-1;play(false);return}
 if(s!==248)return;if(ck.n<0){ck.n=0;ck.free=true}if(ck.n%24===0){if(ck.t){const b=60000/(t-ck.t);if(b>20&&b<400){ck.b=ck.b&&Math.abs(b-ck.b)<4?ck.b*.7+b*.3:b;ext(ck.b);send({t:'host',q:ck.free?-1:ck.n/24,b:ck.b})}}ck.t=t}ck.n++}
let extT=0;const ext=b=>{extT=b;ui[ix.bpm].forEach(f=>f())};
async function host(){const on=!V[ix.follow];if(on&&!juce){await start();for(let i=0;i<20&&!midiOk;i++)await new Promise(r=>setTimeout(r,50));if(!midiOk){say('This browser gives no access to MIDI clock. In the plug-in, Host follows your DAW.');return}}set(ix.follow,on?1:0,true);remember();if(!on){ext(0);ck.n=-1;send({t:'host',q:-1,b:V[ix.bpm]})}say(!on?'Host sync is off. The BPM knob sets the tempo.':juce?'Host sync is on: tempo, start and stop follow your DAW.':'Host sync is on: waiting for MIDI clock from your DAW.')}
// Audio fuer die DAW
let bars=4,cache=null;const wavFile=({L,R,sr})=>{const n=L.length,d=new DataView(new ArrayBuffer(44+n*6)),s=(o,t)=>{for(let i=0;i<t.length;i++)d.setUint8(o+i,t.charCodeAt(i))};s(0,'RIFF');d.setUint32(4,36+n*6,true);s(8,'WAVEfmt ');d.setUint32(16,16,true);d.setUint16(20,1,true);d.setUint16(22,2,true);d.setUint32(24,sr,true);d.setUint32(28,sr*6,true);d.setUint16(32,6,true);d.setUint16(34,24,true);s(36,'data');d.setUint32(40,n*6,true);const p=(o,v)=>{v=Math.round(clamp(v||0,-1,1)*8388607);d.setUint16(o,v&65535,true);d.setInt8(o+2,v>>16)};for(let i=0;i<n;i++){p(44+i*6,L[i]);p(47+i*6,R[i])}return d.buffer};
let xk=null;function audio(){const v=Float32Array.from(V);if(extT)v[ix.bpm]=extT;const key=Array.from(v).join()+bars+name;if(cache&&cache.key===key)return cache;if(!xk){xk=new Kern(new WebAssembly.Module(bytes),44100);xk.bpmAt=ix.bpm}if(cache)URL.revokeObjectURL(cache.url);const blob=new Blob([wavFile(xk.loop(v,bars,44100))],{type:'audio/wav'});
 return cache={key,blob,url:URL.createObjectURL(blob),file:('EIGENSINN '+name+' '+Math.round(v[ix.bpm])+' BPM.wav').replace(/[^\w .-]/g,'')}}
const dl=window.claude&&window.claude.use?window.claude.use('downloads').catch(()=>null):null;
async function saveAudio(){say('Rendering '+bars+(bars>1?' bars':' bar')+' \u2026');await new Promise(r=>setTimeout(r,40));try{const a=audio(),d=dl&&await Promise.race([dl,new Promise(r=>setTimeout(()=>r(null),4000))]);if(d)await d.save({filename:a.file,data:a.blob});else{const l=mk('a');l.href=a.url;l.download=a.file;l.click()}say(a.file+' is ready. Drag it from your downloads onto a DAW track.')}catch(_){say('The file was not saved.')}}

// ---------- Zustand
const info=()=>JSON.stringify({name,cat,cur,dirty});let saveT=0;
const remember=()=>{if(juce)send({t:'info',s:info()});else{clearTimeout(saveT);saveT=setTimeout(()=>store.set('state',{v:Array.from(V),i:info()}),400)}};
const snap=()=>{hist.push([Float32Array.from(V),info()]);if(hist.length>60)hist.shift();$('#undo').disabled=false};
const set=(i,v,by)=>{if(V[i]===v)return;V[i]=v;if(!dirty){dirty=true;title()}send({t:'set',i,v});paint(i);if(!by)remember()};
const apply=(v,n,c,k,dr,full)=>{const w=Float32Array.from(v);if(full)w[ix.follow]=V[ix.follow];else for(const i of KEEP)w[i]=V[i];V=w;name=n;cat=c;if(k!=null)cur=k;dirty=!!dr;send({t:'all',v:Array.from(V)});remember();paintAll()};
const title=()=>{$('#pn b').textContent=name+(dirty?' *':'');$('#pn span').textContent=cat+(cat==='Random'?'':'  '+(cur+1)+' / '+all().length)};
const FAC=BANK.flatMap(([c,l])=>l.map(([n,b])=>({n,c,b}))),all=()=>FAC.concat(user.map(u=>({n:u.n,c:'User',v:u.v})));
const val=p=>p.v?Float32Array.from({length:N},(_,i)=>{const x=+p.v[i];return isFinite(x)?x:G.fresh()[i]}):unpack(p.b);
const go=k=>{const A=all();k=(k+A.length)%A.length;const p=A[k];snap();apply(val(p),p.n,p.c,k)};
// Vor und Zurueck bleiben im gewaehlten Filter der Preset-Liste
const step=d=>{const A=all();let k=cur;do k=(k+d+A.length)%A.length;while(filter!=='All'&&A[k].c!==filter&&k!==cur);go(k)};
const WA='Crooked,Lucky,Sudden,Odd,Stray,Fresh,Unplanned,Reckless,Curious,Bright,Dark,Tangled,Bold,Loose,Hidden'.split(','),WB='Dice,Turn,Find,Detour,Accident,Guess,Spark,Leap,Shuffle,Chance,Wink,Roll'.split(','),pick=a=>a[Math.random()*a.length|0];
function master(){let best=null,m;for(let i=0;i<8;i++){const c=filter!=='All'&&CATS.includes(filter)?filter:pick(CATS),v=G.make(c);v[ix.bpm]=V[ix.bpm];m=measure(probe,v,ix,2);if(!best||m.loud>best.m.loud)best={v,m,c};if(m.loud>.02&&m.pk>.06)break}
 trim(best.v,ix,best.m);snap();apply(best.v,pick(WA)+' '+pick(WB)+' '+(100+Math.random()*900|0),'Random');play(true)}
function part(sec){let v,m;for(let i=0;i<8;i++){v=G.part(V,sec);v[ix.bpm]=V[ix.bpm];m=measure(probe,v,ix,2);if(m.loud>.015)break}snap();if(sec==='seq')for(const k of['level'])v[ix[k]]=V[ix[k]];else trim(v,ix,m);apply(v,name,cat,null,true)}
function play(on){playing=on;start();send({t:'run',v:on?1:0});$('#play').textContent=on?'Stop':'Play';$('#play').classList.toggle('on',on)}

// ---------- Bedienelemente
const SC=['--s0','--s1','--s2','--s3','--s4','--s5'],CSS=SC.map(c=>getComputedStyle(document.documentElement).getPropertyValue(c).trim()),NS='http://www.w3.org/2000/svg',ui={};
const arc=(a,b,r)=>{if(b<a)[a,b]=[b,a];const P=t=>{const w=(-225+270*t)*Math.PI/180;return(32+r*Math.cos(w)).toFixed(2)+' '+(32+r*Math.sin(w)).toFixed(2)};return'M'+P(a)+'A'+r+' '+r+' 0 '+(b-a>.667?1:0)+' 1 '+P(b)};
const BEATS=['1/32','1/16','1/8T','1/8','1/8D','1/4','1/4D','1/2','1/2D'],ENV=['Ping','Pluck','Hold','Arch','Swell','Stutter'],CYC=['Fall','Triangle','Rise','Pulse','Steps','Drift'],NOTE=TAB[ix.sRoot].opt;
const blendT=(L,v)=>{const m=v*5,i=Math.min(4,m|0),q=m-i;return q<.15?L[i]:q>.85?L[i+1]:L[i]+' / '+L[i+1]};
const text=(p,v)=>{if(p.id==='bpm'&&V[ix.follow]&&extT)return extT.toFixed(1);if(p.opt)return p.opt[v];if(p.id==='fxASize'||p.id==='fxBSize'){const t=V[ix[p.id.slice(0,3)]];if(t===2)return BEATS[Math.round(v*8)];if(t===5){const s=Math.round(v*36-12);return(s>0?'+':'')+s+' st'}}
 if((p.id==='cRate'&&V[ix.cSync])||(p.id==='xRate'&&V[ix.xSync]))return'Synced';
 if(p.id==='mPitch'&&V[ix.mRange]<.5){const f=.05*2**((v+36)/72*9.6);return f.toFixed(f<1?2:1)+' Hz'}
 switch(p.unit){case'%':return Math.round(v*100)+' %';case'st':return(v>0?'+':'')+v+' st';case'ct':return(v>0?'+':'')+Math.round(v)+' ct';case's':return v<1?Math.round(v*1000)+' ms':v.toFixed(1)+' s';case'Hz':return v.toFixed(v<1?2:1)+' Hz';case'env':return blendT(ENV,v);case'cyc':return blendT(CYC,v);case'BPM':return v+' BPM'}return''+v};
const FXN={fxASize:['Size','Length','Time','Depth','Rate','Interval','Drive'],fxATone:['Color','Brightness','Feedback','Rate','Feedback','Feedback','Tone']};
function drag(e,el,get,put,rel){el.setPointerCapture(e.pointerId);e.preventDefault();let y=e.clientY,x=e.clientX,n=get();const mv=q=>{if(q.pointerId!==e.pointerId)return;n=clamp(n+((y-q.clientY)+(q.clientX-x)*.5)/(q.shiftKey?900:170),0,1);y=q.clientY;x=q.clientX;put(n)},up=()=>{el.removeEventListener('pointermove',mv);el.removeEventListener('pointerup',up);el.removeEventListener('pointercancel',up);if(rel)rel()};el.addEventListener('pointermove',mv);el.addEventListener('pointerup',up);el.addEventListener('pointercancel',up)}
function knob(id,par,label,top){const p=TAB[ix[id]],d=DST.indexOf(id),e=mk('div',top?'k h':'k',par);e.dataset.id=id;e.tabIndex=0;e.setAttribute('role','slider');e.setAttribute('aria-label',(label||p.name));e.innerHTML='<svg viewBox="0 0 64 64"><path d="'+arc(0,1,27)+'" fill="none" stroke="#93beb2" stroke-width="6"/><path class="a" fill="none" stroke="#0f2a2b" stroke-width="6"/><g class="m"></g><circle class="f" cx="32" cy="32" r="18" fill="#eef7f3" stroke="#0f2a2b" stroke-width="2"/><path class="n" stroke="#0f2a2b" stroke-width="4" stroke-linecap="round"/></svg><b></b><span></span>';
 const[a,m,n]=['.a','.m','.n'].map(q=>e.querySelector(q)),b=e.querySelector('b'),s=e.querySelector('span');b.textContent=label||p.name;
 const draw=()=>{const v=norm(p,V[p.i]),bi=p.lo<0;a.setAttribute('d',Math.abs(v-(bi?.5:0))<.004?'':arc(bi?.5:0,v,27));const w=(-225+270*v)*Math.PI/180;n.setAttribute('d','M'+(32+6*Math.cos(w))+' '+(32+6*Math.sin(w))+'L'+(32+15*Math.cos(w))+' '+(32+15*Math.sin(w)));
  if(d>=0){let h='';let r=20.5;for(let j=0;j<6;j++){const x=V[M+j*10+d];if(Math.abs(x)>.004&&(arm<0||arm===j)){h+='<path d="'+arc(v,clamp(v+x,0,1)===v?clamp(v-x*.3,0,1):clamp(v+x,0,1),r)+'" fill="none" stroke="'+CSS[j]+'" stroke-width="3.4"/>';r=Math.max(18,r-2)}}m.innerHTML=h}
  if(arm>=0&&d>=0){const x=V[M+arm*10+d];s.textContent=(x>0?'+':'')+Math.round(x*100)}else s.textContent=text(p,V[p.i]);const f=FXN[id.replace('fxB','fxA')];if(f)b.textContent=f[V[ix[id.slice(0,3)]]];e.classList.toggle('tgt',arm>=0&&d>=0);e.classList.toggle('no',arm>=0&&d<0&&!top);if(id==='bpm')e.classList.toggle('ext',!!(V[ix.follow]&&extT));if(arm>=0)e.style.setProperty('--arm',CSS[arm]);e.setAttribute('aria-valuetext',s.textContent);e.setAttribute('aria-valuenow',Math.round(v*100))};
 const slot=()=>arm>=0&&!top?(d>=0?M+arm*10+d:-1):p.i,get=()=>{const i=slot();return i>=M?(V[i]+1)/2:norm(p,V[i])},put=q=>{const i=slot();if(i<0)return;if(i>=M){let x=q*2-1;if(Math.abs(x)<.02)x=0;set(i,x)}else set(i,real(p,q))};
 e.onpointerdown=q=>{if(slot()<0||e.classList.contains('ext'))return;snap();if(juce&&slot()<M)send({t:'grab',i:slot(),v:1});const i=slot();drag(q,e,get,put,()=>{if(juce&&i<M)send({t:'grab',i,v:0})})};
 const reset=()=>{const i=slot();if(i>=0)set(i,i>=M?0:p.def)};e.ondblclick=reset;let tap=0;e.addEventListener('touchend',()=>{const t=Date.now();if(t-tap<280)reset();tap=t});
 e.onwheel=q=>{if(document.activeElement!==e)return;q.preventDefault();put(clamp(get()-Math.sign(q.deltaY)*.02,0,1))};
 e.onkeydown=q=>{const s=q.key==='ArrowUp'||q.key==='ArrowRight'?1:q.key==='ArrowDown'||q.key==='ArrowLeft'?-1:0;if(!s)return;q.preventDefault();q.stopPropagation();const w=arm<0&&p.kind===1?1/(p.hi-p.lo):.02;put(clamp(get()+s*w,0,1))};
 (ui[p.i]=ui[p.i]||[]).push(draw);if(d>=0)for(let j=0;j<6;j++)(ui[M+j*10+d]=ui[M+j*10+d]||[]).push(draw);return e}
function seg(id,par,label){const p=TAB[ix[id]],f=label?mk('div','fld',par,label):par,e=mk('div','seg',f);e.setAttribute('role','group');e.setAttribute('aria-label',p.name);const B=p.opt.map((o,i)=>{const b=mk('button','',e,o);b.onclick=()=>{snap();set(p.i,i);start()};return b});ui[p.i]=[()=>B.forEach((b,i)=>{b.classList.toggle('on',V[p.i]===i);b.setAttribute('aria-pressed',V[p.i]===i)})]}
function sel(id,par,label){const p=TAB[ix[id]],l=mk('label','sel',par,label||p.name),s=mk('select','',l);p.opt.forEach((o,i)=>{const q=mk('option','',s,o);q.value=i});s.onchange=()=>{snap();set(p.i,+s.value)};ui[p.i]=[()=>s.value=V[p.i]]}
const DICE='<svg viewBox="0 0 20 20" aria-hidden="true"><rect x="2" y="2" width="16" height="16" rx="4" fill="none" stroke="currentColor" stroke-width="2"/><g fill="currentColor"><circle cx="6.5" cy="6.5" r="1.6"/><circle cx="13.5" cy="13.5" r="1.6"/><circle cx="10" cy="10" r="1.6"/></g></svg>';
function dice(par,sec,t){const b=mk('button','dice',par);b.innerHTML=DICE;b.title=b.ariaLabel='Random '+t;b.dataset.sec=sec;b.onclick=()=>{b.classList.add('hit');setTimeout(()=>b.classList.remove('hit'),160);start();part(sec)}}
function box(row,cl,sec,t,col){const s=mk('section',cl,$(row)),h=mk('header','',s);if(col!=null)mk('i','',h).style.setProperty('--c',CSS[col]);mk('h2','',h,t);dice(h,sec,t);return s}
const row=(s)=>mk('div','ps',s),ks=s=>mk('div','ks',s);
let s,q;
s=box('#r1','c3','mod','Modulation Oscillator');q=row(s);seg('mWave',q,'Wave');seg('mRange',q,'Range');seg('mTrack',q,'Pitch follows');q=ks(s);for(const k of['mPitch','mFine','fm','am','mMix'])knob(k,q);
s=box('#r1','c4','osc','Complex Oscillator');const wave=mk('canvas','',s);wave.id='wave';q=row(s);seg('form',q,'Shape blends to');q=ks(s);for(const k of['oPitch','oFine','shape','timbre','sym','noise','glide'])knob(k,q);
s=box('#r1','c3','gate','Low Pass Gate');q=row(s);seg('gMode',q,'Gate works as');q=ks(s);for(const k of['gLevel','gAmt','gRes','gDamp','gKey'])knob(k,q);
s=box('#r1','c2','env','Envelope',3);const cvE=mk('canvas','cv',s);q=row(s);seg('eTrig',q,'Trigger');seg('eLoop',q,'Loop');q=ks(s);for(const k of['eShape','eTime','eVel'])knob(k,q);
s=box('#r2','c5','cyc','Cycler',0);const cvC=mk('canvas','cv',s);q=ks(s);for(const k of['cShape','cRate','cSkew','cDens','unc'])knob(k,q);q=row(s);q.style.margin='10px 0 0';sel('cSync',q,'Cycler sync');
s=box('#r2','c3','xlfo','XLFO',1);const cvX=mk('canvas','cv',s);q=ks(s);knob('xRate',q);knob('xFade',q);q=row(s);q.style.margin='10px 0 0';sel('xSync',q,'XLFO sync');
for(const f of['fxA','fxB']){s=box('#r2','c2',f,'Effect '+f[2]);q=row(s);sel(f,q,'Type');q=ks(s);knob(f+'Size',q,'Size');knob(f+'Tone',q,'Color');knob(f+'Mix',q,'Mix')}
s=box('#r3','c8','seq','Sequence');q=row(s);seg('sOn',q,'Steps');sel('sDir',q);sel('sScale',q);sel('sRoot',q);sel('tuning',q);const steps=mk('div','',s);steps.id='steps';
const SCL=[[0,1,2,3,4,5,6,7,8,9,10,11],[0,2,4,5,7,9,11],[0,2,3,5,7,8,10],[0,2,3,5,7,9,10],[0,1,3,5,7,8,10],[0,2,4,6,7,9,11],[0,2,4,5,7,9,10],[0,2,3,5,7,8,11],[0,2,4,7,9],[0,3,5,7,10],[0,2,4,6,8,10],[0,2,3,7,8],[0,3,5,6,7,10],[0]],noteName=d=>{const S=SCL[V[ix.sScale]],n=60+V[ix.sRoot]+12*V[ix.sOct]+12*Math.floor(d/S.length)+S[((d%S.length)+S.length)%S.length];return NOTE[((n%12)+12)%12]+(Math.floor(n/12)-1)};
const ST=[];for(let i=0;i<8;i++){const e=mk('div','st',steps),b=mk('div','bar',e),f=mk('i','',b);mk('u','',b);const t=mk('span','',e),a=mk('button','',e),si=ix.s1+i,ai=ix.a1+i,p=TAB[si];b.tabIndex=0;b.setAttribute('role','slider');b.setAttribute('aria-label',p.name);
 const at=y=>{const r=b.getBoundingClientRect();set(si,Math.round(-7+21*clamp(1-(y-r.top)/r.height,0,1)))};b.onpointerdown=q=>{snap();b.setPointerCapture(q.pointerId);q.preventDefault();at(q.clientY);b.onpointermove=z=>at(z.clientY);b.onpointerup=b.onpointercancel=()=>b.onpointermove=null};b.onkeydown=q=>{const s=q.key==='ArrowUp'?1:q.key==='ArrowDown'?-1:0;if(s){q.preventDefault();q.stopPropagation();set(si,clamp(V[si]+s,-7,14))}};
 a.onclick=()=>{snap();set(ai,(V[ai]+1)%3)};ST.push(e);const draw=()=>{const v=V[si],z=100/3,h=(v+7)/21*100;f.style.bottom=Math.min(z,h)+'%';f.style.height=Math.max(3,Math.abs(h-z))+'%';t.textContent=noteName(v);b.setAttribute('aria-valuetext',t.textContent);a.textContent=TAB[ai].opt[V[ai]];a.dataset.v=V[ai];e.classList.toggle('off',i>=V[ix.sLen]||!V[ix.sOn])};for(const k of[si,ai,ix.sLen,ix.sOn,ix.sScale,ix.sRoot,ix.sOct])(ui[k]=ui[k]||[]).push(draw)}
s=mk('section','c4',$('#r3'));{const h=mk('header','',s);mk('h2','',h,'Main')}q=row(s);seg('voices',q,'Voices');q=ks(s);for(const k of['sLen','sOct','level','volume','bend'])knob(k,q);knob('bpm',$('#kBpm'),'BPM',true);knob('tune',$('#kTune'),'Tune',true);(ui[ix.follow]=ui[ix.follow]||[]).push(()=>{const b=$('#host'),o=V[ix.follow]===1;b.classList.toggle('on',o);b.setAttribute('aria-pressed',o);b.title=o?'Host sync is on':'Sync to the DAW';ui[ix.bpm].forEach(f=>f())});
if(!juce){q=row(s);q.style.margin='10px 0 0';const l=mk('label','sel',q,'Audio to DAW length'),o=mk('select','',l);for(const n of[1,2,4,8,16]){const x=mk('option','',o,n+(n>1?' bars':' bar'));x.value=n}bars=store.get('bars')||4;o.value=bars;o.onchange=()=>{bars=+o.value;store.set('bars',bars)}}
const hint=$('#src');SRC.forEach((n,j)=>{const b=mk('button','',hint);const i=mk('i','',b);i.style.setProperty('--c',CSS[j]);mk('span','',b,n);b.onclick=()=>{arm=arm===j?-1:j;[...hint.querySelectorAll('button:not(.dice)')].forEach((x,k)=>x.classList.toggle('on',k===arm));paintAll();$('#hint').textContent=HINT()};b.dataset.src=j});
dice(hint,'route','modulation');const HINT=()=>arm<0?'Pick a source, then turn the knobs it should move.':'Highlighted knobs now set how much '+SRC[arm]+' moves them. Tap '+SRC[arm]+' again to finish.';mk('span','',hint,HINT()).id='hint';const lamps=[...hint.querySelectorAll('button i')];
const paint=i=>{(ui[i]||[]).forEach(f=>f());if(i===ix.fxA||i===ix.fxB)for(const k of['Size','Tone','Mix'])ui[i+1+['Size','Tone','Mix'].indexOf(k)].forEach(f=>f());if(i===ix.mRange)ui[ix.mPitch].forEach(f=>f());if(i===ix.cSync||i===ix.xSync)ui[i===ix.cSync?ix.cRate:ix.xRate].forEach(f=>f());look=true},paintAll=()=>{for(const i in ui)ui[i].forEach(f=>f());title();look=true};let look=true;

// ---------- Anzeigen
let MT=null,shown=-2;const meters=m=>{MT=m};
const cv=(c,f)=>{const d=Math.min(2,devicePixelRatio||1),w=c.clientWidth,h=c.clientHeight;if(!w)return;if(c.width!==Math.round(w*d)||c.height!==Math.round(h*d)){c.width=Math.round(w*d);c.height=Math.round(h*d)}const g=c.getContext('2d');g.setTransform(d,0,0,d,0,0);g.clearRect(0,0,w,h);g.lineWidth=2;g.lineJoin='round';f(g,w,h)};
const line=(g,w,n,f)=>{g.beginPath();for(let i=0;i<=n;i++)g.lineTo(i/n*w,f(i/n));g.stroke()};
const eS=(k,p)=>k===0?Math.exp(-9*p)*(1-p):k===1?Math.exp(-3.5*p)*(1-p):k===2?(p<.06?p/.06:p<.4?1:(1-(p-.4)/.6)**2):k===3?Math.sin(Math.PI*p):k===4?(p<.9?(p/.9)**2:(1-p)*10):Math.exp(-5*(p*4%1))*(1-.22*Math.min(3,p*4|0));
const H=[.3,.8,.15,.6,.95,.4,.7,.2,.5],cS=(k,p,c)=>k===0?(1-p)**2:k===1?(p<.5?p*2:2-p*2):k===2?p:k===3?(p<.5?1:0):k===4?H[c+1]:H[c]+(H[c+1]-H[c])*p*p*(3-2*p);
const mixS=(f,m,...a)=>{m*=5;const i=Math.min(4,m|0);return f(i,...a)*(1-m+i)+f(i+1,...a)*(m-i)};
function frame(){const m=MT;if(m){cv(wave,(g,w,h)=>{g.strokeStyle='#24504d';line(g,w,1,()=>h/2);g.strokeStyle='#c9f2df';const o=m.slice(8);let t=0;for(let i=1;i<60;i++)if(o[i-1]<=0&&o[i]>0){t=i;break}const pk=Math.max(.12,...o.map(Math.abs));line(g,w,67,x=>h/2-o[t+Math.round(x*67)]/pk*h*.42)});
  const lit=[m[2],(m[3]+1)/2,(m[4]+1)/2,m[5]];lit.forEach((v,i)=>lamps[i].style.setProperty('--o',(.15+.85*clamp(v,0,1)).toFixed(2)));const st=playing||m[7]?m[6]:-1;if(st!==shown){shown=st;ST.forEach((e,i)=>e.classList.toggle('now',i===st&&V[ix.sOn]===1))}}
 else if(look)cv(wave,(g,w,h)=>{g.strokeStyle='#24504d';line(g,w,1,()=>h/2)});
 if(look||m){cv(cvE,(g,w,h)=>{g.strokeStyle='#f2b705';line(g,w,90,x=>h-5-(h-10)*mixS(eS,V[ix.eShape],Math.min(x,.9999)))});
  cv(cvC,(g,w,h)=>{g.strokeStyle='#ff7a63';const k=clamp(V[ix.cSkew],.02,.98);line(g,w,200,x=>{const c=Math.min(3,x*4|0),p=Math.min(1,x*4-c),q=p<k?.5*p/k:.5+.5*(p-k)/(1-k);return h-6-(h-12)*mixS(cS,V[ix.cShape],q,c)});if(m){g.fillStyle='#fff';g.beginPath();g.arc(clamp(m[1],0,1)*w/4,h-6-(h-12)*clamp(m[2],0,1),4,0,7);g.fill()}});
  cv(cvX,(g,w,h)=>{g.strokeStyle='#8ea6ff';line(g,w,80,x=>h/2-(h/2-6)*(1-4*Math.abs((x*2)%1-.5)));if(m){g.fillStyle='#fff';g.beginPath();g.arc(w/2,h/2-(h/2-6)*clamp(m[3],-1,1),4,0,7);g.fill()}});look=false}
 requestAnimationFrame(frame)}

// ---------- Tasten
const held=new Set(),noteOn=n=>{if(n<0||n>127||held.has(n))return;held.add(n);start();send({t:'note',n,v:.85});lit()},noteOff=n=>{if(held.delete(n)){send({t:'note',n,v:0});lit()}};let KD=[];
const lit=()=>KD.forEach(([n,e])=>e.classList.toggle('d',held.has(n)));
function keys(){const k=$('#keys');k.textContent='';KD=[];const W=k.clientWidth<520?10:k.clientWidth<900?15:22,wh=[0,2,4,5,7,9,11],b0=48+12*oct;for(let i=0;i<W;i++){const n=b0+12*(i/7|0)+wh[i%7],e=mk('div','w',k);e.style.cssText='left:'+i*100/W+'%;width:'+100/W+'%';KD.push([n,e]);if(i<W-1&&![2,6].includes(i%7)){const z=mk('div','z',k);z.style.cssText='left:'+(i+.68)*100/W+'%;width:'+64/W+'%';KD.push([n+1,z])}}lit()}
const hit=(x,y)=>{const e=document.elementFromPoint(x,y),f=KD.find(q=>q[1]===e);return f?f[0]:-1},fing={};
{const k=$('#keys');k.onpointerdown=e=>{e.preventDefault();const n=hit(e.clientX,e.clientY);if(n<0)return;k.setPointerCapture(e.pointerId);fing[e.pointerId]=n;noteOn(n)};k.onpointermove=e=>{if(!(e.pointerId in fing))return;const n=hit(e.clientX,e.clientY);if(n>=0&&n!==fing[e.pointerId]){noteOn(n);noteOff(fing[e.pointerId]);fing[e.pointerId]=n}};k.onpointerup=k.onpointercancel=e=>{if(e.pointerId in fing){noteOff(fing[e.pointerId]);delete fing[e.pointerId]}}}
const octave=d=>{for(const n of[...held])noteOff(n);oct=clamp(oct+d,-3,4);keys()};$('#ou').onclick=()=>octave(1);$('#od').onclick=()=>octave(-1);
const KM='awsedftgyhujk',down={},typing=e=>/INPUT|SELECT|TEXTAREA/.test(e.target.tagName);
addEventListener('keydown',e=>{if(e.key==='Escape')lib(false);if(typing(e))return;const c=e.key.toLowerCase();if((e.metaKey||e.ctrlKey)&&c==='z'){e.preventDefault();undo();return}if(e.metaKey||e.ctrlKey||e.altKey||e.repeat)return;const i=KM.indexOf(c);if(i>=0&&c.length===1){down[c]=48+12*oct+i+12;noteOn(down[c])}else if(c==='z')octave(-1);else if(c==='x')octave(1);else if(c==='r')master();else if(c===' '){e.preventDefault();if(document.activeElement)document.activeElement.blur();play(!playing)}else if(c==='arrowright')step(1);else if(c==='arrowleft')step(-1)});
addEventListener('keyup',e=>{const c=e.key.toLowerCase();if(c===' '&&!typing(e))e.preventDefault();if(c in down){noteOff(down[c]);delete down[c]}});addEventListener('blur',()=>{for(const n of[...held])noteOff(n)});

// ---------- Kopfzeile und Preset-Liste
function undo(){const h=hist.pop();if(!h)return;const i=JSON.parse(h[1]);apply(h[0],i.name,i.cat,i.cur,i.dirty,true);$('#undo').disabled=!hist.length}
$('#undo').onclick=undo;$('#host').onclick=host;{const a=$('#audio');if(juce)a.remove();else{a.onclick=saveAudio;a.onpointerenter=e=>{if(e.pointerType==='mouse')setTimeout(audio,0)};a.ondragstart=e=>{const f=audio();e.dataTransfer.effectAllowed='copy';e.dataTransfer.setData('DownloadURL','audio/wav:'+f.file+':'+f.url);say('Drop it on a DAW track. If your DAW refuses it, click the button and use the saved file.')}}}$('#rand').onclick=()=>{start();master()};$('#play').onclick=()=>play(!playing);$('#prev').onclick=()=>{start();step(-1)};$('#next').onclick=()=>{start();step(1)};
const saveUser=()=>{if(juce){send({t:'user',s:encodeURIComponent(JSON.stringify(user))});return true}return store.set('user',user)};
$('#save').onclick=()=>{const b=name.replace(/ \d+$/,'')||'My Sound';let n=name||b,k=2;while(user.some(u=>u.n===n)||FAC.some(f=>f.n===n))n=b+' '+k++;user.push({n,v:Array.from(V,x=>+x.toFixed(5))});const okay=saveUser();name=n;cat='User';cur=FAC.length+user.length-1;dirty=false;title();remember();say(okay?'Saved as "'+n+'" in the User list.':'This browser does not allow saving here.')};
function lib(on){$('#lib').classList.toggle('on',on);if(on)list()}
function list(){const c=$('#cats'),l=$('#list'),t=$('#q').value.trim().toLowerCase(),A=all();c.textContent='';for(const n of['All',...CATS,'User']){const b=mk('button',n===filter?'on':'',c,n);b.onclick=()=>{filter=n;list()}}l.textContent='';const f=document.createDocumentFragment();let hitn=0;A.forEach((p,i)=>{if((filter!=='All'&&p.c!==filter)||(t&&!(p.n+' '+p.c).toLowerCase().includes(t)))return;hitn++;const b=mk('button',i===cur&&cat!=='Random'?'on':'',f,p.n);b.onclick=()=>{l.querySelectorAll('.on').forEach(x=>x.classList.remove('on'));b.classList.add('on');go(i);play(true)}});l.appendChild(f);if(!hitn)mk('p','',l,filter==='User'&&!t?'Nothing saved yet. Press Save to keep a sound here.':'No preset matches this search.');const o=l.querySelector('.on');if(o)o.scrollIntoView({block:'center'})}
$('#pn').onclick=()=>lib(true);$('#close').onclick=()=>lib(false);$('#q').oninput=list;

// ---------- Start
const old=v=>{if(Array.isArray(v)&&v.length===N-1)v.splice(M-1,0,0);return v},okV=v=>Array.isArray(v)&&v.length===N&&v.every(x=>typeof x==='number'&&isFinite(x));
if(juce){$('#kbd').textContent='';send=m=>juce.emitEvent('ui',m);juce.addEventListener('nat',m=>{if(m.user){try{const u=JSON.parse(decodeURIComponent(m.user));if(Array.isArray(u))user=u.filter(x=>x&&x.n&&okV(old(x.v)))}catch(_){}}if(m.say)say(m.say);
 if(m.all){V=Float32Array.from(m.all);let i={};try{i=JSON.parse(m.i||'{}')}catch(_){}if(i.name){name=i.name;cat=i.cat||'';cur=i.cur|0;dirty=!!i.dirty;paintAll()}else{const p=FAC[0];apply(val(p),p.n,p.c,0)}}
 if((m.bpm||0)!==extT&&m.m)ext(m.bpm||0);if(m.p)for(const[i,v]of m.p){V[i]=v;paint(i)}if(m.m){MT=m.m;const r=!!m.m[7];if(r!==playing){playing=r;$('#play').textContent=r?'Stop':'Play';$('#play').classList.toggle('on',r)}}});send({t:'ready'})}
else{user=(store.get('user')||[]).filter(x=>x&&x.n&&okV(old(x.v)));const z=store.get('state');if(z&&okV(old(z.v))){V=Float32Array.from(z.v);V[ix.follow]=0;let i={};try{i=JSON.parse(z.i)}catch(_){}name=i.name||'';cat=i.cat||'';cur=clamp(i.cur|0,0,all().length-1);dirty=!!i.dirty;paintAll()}else{const p=FAC[0];apply(val(p),p.n,p.c,0)}}
keys();status();let rz=0;addEventListener('resize',()=>{clearTimeout(rz);rz=setTimeout(()=>{keys();look=true},120)});requestAnimationFrame(frame);
window.esTest={get V(){return V},get name(){return name},get peak(){return MT?MT[0]:0},get playing(){return playing},audio,clock,get ext(){return extT},get alive(){return alive},ix,all};
