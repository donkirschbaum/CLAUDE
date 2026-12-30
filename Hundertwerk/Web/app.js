// HUNDERTWERK - interface. Runs in the browser (AudioWorklet) and inside the plugin (JUCE WebView).
const $=q=>document.querySelector(q),juce=window.__JUCE__&&window.__JUCE__.backend,NS='http://www.w3.org/2000/svg',clamp=(v,a,b)=>Math.min(b,Math.max(a,v)),rnd=Math.random;
const el=(n,a,p)=>{const e=document.createElementNS(NS,n);for(const k in a)e.setAttribute(k,a[k]);if(p)p.appendChild(e);return e};
const COL={a:['#ff6b3d','#ff9160','#f2506a'],c:['#5bb0ff','#5fd6c4','#a99cff'],p:['#ffd23f','#f1ea6c','#ffab2e']},KIND={a:'Audio',c:'Control voltage',p:'Pulse'};
// panel colours by function
const PAN={time:'#8a3a28',src:'#1c5759',shape:'#34467a',ctl:'#775718',treat:'#5b3a66',mix:'#3c5038',out:'#2b2b30'},IV='#f4ead4',DK='#17130f';
let bars=8,P=null,style='house',name='',cur=0,hist=[],redo=[],user=[],run=false,host=false,zoom=1,node=null,ctx=null,send=()=>{},ui={},measureCore=null,wasmMod=null,auto=true;
const wasm=()=>{if(!wasmMod){const b=atob(WASM),u=new Uint8Array(b.length);for(let i=0;i<b.length;i++)u[i]=b.charCodeAt(i);wasmMod=u}return wasmMod};
const sayT=t=>{$('#say').textContent=t};let sayC=0;const say=t=>{sayT(t);clearTimeout(sayC);sayC=setTimeout(()=>sayT(''),6000)};
const mod=id=>P.mods.find(m=>m.id===id),def=m=>M.by[m.k];

// ---------- sound
const PROC="registerProcessor('hw',class extends AudioWorkletProcessor{constructor(o){super();this.k=new Kern(new WebAssembly.Module(o.processorOptions.b),sampleRate);this.n=0;this.port.onmessage=e=>on(this.k,e.data)}process(i,o){const L=o[0][0],R=o[0][1]||L;this.k.run(L,R,L.length);if((this.n+=L.length)>1500){this.n=0;this.port.postMessage(this.k.meters())}return true}});";
function on(k,m){if(m.t==='load')k.load(m.s,m.keep);else if(m.t==='set')k.x.set(m.m,m.p,m.v);else if(m.t==='run')k.x.transport(m.v?1:0);else if(m.t==='bpm')k.x.bpm(m.v);else if(m.t==='note')k.x.note(m.n,m.v);else if(m.t==='follow')k.x.follow(m.b,m.v)}
let starting=null,coreUp=false,quiet=null;
// iPhone/iPad: sound is only allowed after the finger lifts, and the mute switch would silence web audio too
function unlock(){if(juce||!ctx)return;try{if(navigator.audioSession)navigator.audioSession.type='playback'}catch(_){}
  if(!quiet){const n=4410,b=new DataView(new ArrayBuffer(44+n)),w=(o,t)=>[...t].forEach((c,i)=>b.setUint8(o+i,c.charCodeAt(0)));w(0,'RIFF');b.setUint32(4,36+n,true);w(8,'WAVEfmt ');b.setUint32(16,16,true);b.setUint16(20,1,true);b.setUint16(22,1,true);b.setUint32(24,44100,true);b.setUint32(28,44100,true);b.setUint16(32,1,true);b.setUint16(34,8,true);w(36,'data');b.setUint32(40,n,true);for(let i=0;i<n;i++)b.setUint8(44+i,128);let t='';for(let i=0;i<44+n;i++)t+=String.fromCharCode(b.getUint8(i));quiet=new Audio('data:audio/wav;base64,'+btoa(t));quiet.loop=true;quiet.setAttribute('playsinline','')}
  if(quiet.paused)quiet.play().catch(()=>{});if(ctx.state!=='running')ctx.resume().catch(()=>{})}
for(const t of['touchend','pointerup','click','keydown'])addEventListener(t,unlock,true);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)unlock()});
const feed=()=>{send({t:'load',s:toText(P),keep:0});if(run)send({t:'run',v:1})};
async function useScript(){if(node)try{node.disconnect()}catch(_){}const k=new Kern(await WebAssembly.compile(wasm()),ctx.sampleRate),n=node=ctx.createScriptProcessor(2048,0,2);n.onaudioprocess=e=>{k.run(e.outputBuffer.getChannelData(0),e.outputBuffer.getChannelData(1),2048);coreUp=true;meters(k.meters())};send=m=>on(k,m);n.connect(ctx.destination);feed()}
function start(){if(juce)return Promise.resolve();if(starting){unlock();return starting}return starting=(async()=>{
  try{ctx=ctx||new(window.AudioContext||window.webkitAudioContext)({latencyHint:'playback'});ctx.onstatechange=status;window.kbCtx=ctx;unlock();
  try{if(!ctx.audioWorklet)throw 0;const src='const Kern='+Kern.toString()+';'+on.toString()+';'+PROC,add=u=>Promise.race([ctx.audioWorklet.addModule(u),new Promise((_,n)=>setTimeout(()=>n(Error('timeout')),3000))]);try{await add(URL.createObjectURL(new Blob([src],{type:'text/javascript'})))}catch(_){await add('data:text/javascript;base64,'+btoa(src))}
   const nd=node=new AudioWorkletNode(ctx,'hw',{numberOfInputs:0,outputChannelCount:[2],processorOptions:{b:wasm()}});let swapped=false;const swap=()=>{if(swapped)return;swapped=true;coreUp=false;useScript().catch(fail)};nd.onprocessorerror=swap;nd.port.onmessage=e=>{if(!swapped){coreUp=true;meters(e.data)}};send=m=>nd.port.postMessage(m);nd.connect(ctx.destination);feed();
   let n=0;const watch=setInterval(()=>{if(coreUp||swapped)return clearInterval(watch);if(ctx.state==='running'&&++n>5){clearInterval(watch);swap()}},300)}
  catch(_){await useScript()}
  $('#start').style.display='none';midi();status()}catch(e){fail(e)}})()}
function notice(t){const n=$('#notice');n.textContent=t;n.style.display=t?'block':'none'}
function fail(e){starting=null;$('#start').style.display='';notice('Sound cannot start here ('+(e&&e.message||e)+'). Open HUNDERTWERK-Web.html directly in Safari or Chrome.')}
let asleep=0;function status(){clearTimeout(asleep);asleep=setTimeout(()=>{if(ctx)notice(ctx.state==='running'?'':'Sound is paused. Tap anywhere to turn it on.')},500)}
// Notes play the touch keyboard. With HOST on, MIDI clock from a DAW sets tempo, position and start/stop
let mac=null,ck={n:0,t:[],run:false,seen:0};
function clock(e){const s=e.data[0],now=e.timeStamp||performance.now();if(s===248){ck.seen=now;ck.t.push(now);if(ck.t.length>49)ck.t.shift();if(ck.t.length>1&&now-ck.t[ck.t.length-2]>300)ck.t=[now];const k=ck.t.length-1;if(k>=6)ck.bpm=clamp(k/24*60000/(now-ck.t[0]),40,220);if(!host)return;
   if(ck.run){send({t:'follow',b:ck.n/24,v:ck.bpm||P.bpm});ck.n++}if(ck.bpm&&Math.abs(ck.bpm-P.bpm)>.15){P.bpm=+ck.bpm.toFixed(1);if(!ck.run)send({t:'bpm',v:P.bpm});bpmUi()}hostUi()}
  else if(s===250||s===251){if(s===250)ck.n=0;ck.run=true;if(host){run=true;playUi()}}else if(s===252){ck.run=false;if(host&&run){run=false;playUi();send({t:'run',v:0})}}else if(s===242)ck.n=(e.data[1]+e.data[2]*128)*6}
async function midi(){if(mac)return mac;try{mac=await navigator.requestMIDIAccess();const h=()=>mac.inputs.forEach(i=>i.onmidimessage=e=>{if(e.data[0]>=240)return clock(e);const[s,n,v]=e.data,c=s&240;if(c===144||c===128)send({t:'note',n,v:c===144?v/127:0})});h();mac.onstatechange=h}catch(_){}return mac}
async function setHost(v){host=v;hostUi();save();if(juce){send({t:'host',v:v?1:0});say(v?'Tempo, position and start/stop come from your DAW.':'Own tempo and own start button.');return}
  if(!v){say('Own tempo and own start button.');return}start();const a=await midi();if(!a)notice2('This browser has no MIDI access. Use Chrome or Edge to follow a DAW.');else if(!a.inputs.size)notice2('No MIDI input found. On a Mac, switch on the IAC Driver in Audio MIDI Setup, then send MIDI clock (Sync) to it from your DAW.');else say('Waiting for MIDI clock from your DAW.')}
function notice2(t){notice(t);setTimeout(()=>notice(''),9000)}
const hostUi=()=>{const b=$('#host');b.classList.toggle('on',host);b.setAttribute('aria-pressed',host);$('#bpm').readOnly=host&&(juce?inDaw:performance.now()-ck.seen<1000)};let inDaw=false;
const push=(keep)=>{send({t:'load',s:toText(P),keep:keep?1:0,i:info()});save()};
const info=()=>JSON.stringify({style,name,cur,bars});
let saveT=0;const save=()=>{if(juce)return;clearTimeout(saveT);saveT=setTimeout(()=>{try{localStorage.setItem('hundertwerk',JSON.stringify({s:toText(P),i:info()}))}catch(_){}},500)};
const saveUser=()=>{const s=JSON.stringify(user);if(juce)send({t:'user',s:encodeURIComponent(s)});else try{localStorage.setItem('hundertwerk-own',s)}catch(_){say('This browser does not allow saving here. Use File, Save to disk.')}};
if(juce){$('#start').remove();send=m=>juce.emitEvent('ui',m);juce.addEventListener('nat',got)}
function got(m){if(m.say)say(m.say);if(m.user){try{const u=JSON.parse(decodeURIComponent(m.user));if(Array.isArray(u))user=u.filter(x=>x&&x.n&&x.s)}catch(_){}}
 if(m.all){const Q=m.s&&fromText(m.s);let i={};try{i=JSON.parse(m.i||'{}')}catch(_){}if(Q&&Q.mods.length){P=Q;style=STYLES[i.style]?i.style:'house';name=i.name||'';cur=i.cur|0;setBars(i.bars||8);hist=[];redo=[];draw(true)}else first();if(!m.run)say('Press play, or start your DAW.')}
 if(m.host!=null&&(!!m.host!==host||!!m.daw!==inDaw)){host=!!m.host;inDaw=!!m.daw;hostUi()}
 if(m.m){meters(m.m);if(m.run!=null&&!!m.run!==run){run=!!m.run;playUi()}if(m.bpm&&Math.abs(m.bpm-P.bpm)>.005){P.bpm=m.bpm;bpmUi()}}
 if(m.p)for(const[a,b,v]of m.p){const x=mod(a);if(x&&!(grab&&grab.m===x&&grab.i===b)){x.p[b]=v;paint(x,b)}}}

// ---------- history
const snap=()=>{hist.push({s:toText(P),i:info()});if(hist.length>80)hist.shift();redo=[];hb()};
const hb=()=>{$('#undo').disabled=!hist.length;$('#redo').disabled=!redo.length};
function travel(a,b){if(!a.length)return;b.push({s:toText(P),i:info()});const h=a.pop(),i=JSON.parse(h.i),keep=h.i===info();P=fromText(h.s);style=i.style;name=i.name;cur=i.cur;draw();push(keep);hb()}

// ---------- drawing
const rack=$('#rack');let cab=null;const PX=m=>({x:m.x,y:m.y*(H+14)});
function extent(){let w=600,r=0;for(const m of P.mods){w=Math.max(w,m.x+def(m).w);r=Math.max(r,m.y)}return[w,(r+1)*(H+14)-14]}
function draw(fit){
  rack.textContent='';ui={};const[w,h]=extent();for(let y=0;y*(H+14)<h;y++){const r=document.createElement('div');r.className='rail';r.style.cssText='left:0;top:'+y*(H+14)+'px;width:'+w+'px';rack.appendChild(r)}
  for(const m of P.mods)build(m);cab=el('svg',{id:'cab',width:w,height:h+60});rack.appendChild(cab);cables();if(fit)fitZoom();size();head();macros()}
function size(){const[w,h]=extent();rack.style.transform='scale('+zoom+')';$('#size').style.width=w*zoom+'px';$('#size').style.height=(h+30)*zoom+'px'}
function fitZoom(){const[w,h]=extent(),v=$('#view');auto=true;zoom=Math.max(.3,Math.min(1.2,(v.clientWidth-2)/w,(v.clientHeight-2)/(h+4)));if(v.clientWidth<760)zoom=Math.max(.62,zoom);size()}
function build(m){
  const d=def(m),q=PX(m),b=document.createElement('div'),bg=PAN[d.g];b.className='mod';b.style.cssText='left:'+q.x+'px;top:'+q.y+'px;width:'+d.w+'px;background:'+bg;const u=ui[m.id]={b,k:[],led:[],d};
  const s=el('svg',{width:d.w,height:H});b.appendChild(s);u.s=s;
  const T=(x,y,t,z,a,c)=>{const e=el('text',{x,y,'font-size':z||11,'text-anchor':a||'middle'},s);e.textContent=t;if(c)e.setAttribute('class',c);return e};
  el('rect',{x:0,y:0,width:d.w,height:42,fill:'#000','fill-opacity':.2},s);T(8,20,d.n,Math.min(17,(d.w-16)/(d.n.length*.43)).toFixed(1),'start','t');if(d.no)T(8,35,d.no,13,'start','t no');if(d.w>=200)T(d.no?34:8,35,d.sub,11.5,'start','sb');
  const led=(x,y,c)=>{const e=el('circle',{cx:x,cy:y,r:4,fill:c||'#ffd23f','fill-opacity':0,stroke:IV,'stroke-opacity':.55},s);u.led.push(e);return e};
  if(m.k==='seq8'||m.k==='seq16'){const n=m.k==='seq8'?8:16,dx=n===8?38:36.6;for(let i=0;i<n;i++){T(74+i*dx,113,i+1,11);led(74+i*dx,122)}for(let r=0;r<3;r++)T(16,151+r*50,'ABC'[r],17,'middle','t');T(74-36,320,'Pulses',11,'middle');el('path',{d:'M'+(74-14)+' 290H'+(d.w-20),stroke:IV,'stroke-opacity':.25},s)}
  if(m.k==='distrib')for(let o=0;o<5;o++)T(72+o*34,60,o+1,13,'middle','t');
  if(m.k==='vcmix'){for(let i=0;i<6;i++)T(34+i*46.4,80,i+1,14,'middle','t')}
  if(m.k==='wavesyn')el('path',{d:'M20 210H312',stroke:IV,'stroke-opacity':.35},s);
  if(m.k==='console'){el('path',{d:'M126 54V292',stroke:IV,'stroke-opacity':.25},s);T(222,62,'TAPE',14,'middle','t');u.vu=[0,1].map(i=>{el('rect',{x:20,y:244+i*14,width:92,height:8,rx:2,fill:'#000','fill-opacity':.45},s);return el('rect',{x:20,y:244+i*14,width:0,height:8,rx:2,fill:'#ffd23f'},s)});
    for(let i=0;i<2;i++){const r=el('g',{transform:'translate('+(184+i*76)+',262)'},s);el('circle',{r:23,fill:'#000','fill-opacity':.4,stroke:IV,'stroke-opacity':.5},r);const w=el('g',{},r);for(let k=0;k<3;k++)el('path',{d:'M0 -6V-18',stroke:IV,'stroke-width':5,transform:'rotate('+k*120+')'},w);el('circle',{r:5,fill:IV},w);(u.reel=u.reel||[]).push(w)}}
  const LP={gate:[[40,58],[110,58]],attack:[[50,58],[140,58]],integr:[[16,58],[16,150]],randomv:[[40,64],[100,64]],detect:[[40,58],[100,58]],cvproc:[[186,64],[186,140]],timing:[[60,300],[60,350]],touch:[[168,350]]}[m.k];if(LP)LP.forEach(([x,y])=>led(x,y,{gate:'#ff6b3d',attack:'#5bb0ff',integr:'#5fd6c4'}[m.k]));
  if(m.k==='touch'){u.keys=[];for(let i=0;i<13;i++){const bl=[1,3,6,8,10].includes(i),w=[0,0,1,1,2,3,3,4,4,5,5,6,7][i],x=16+w*27.4+(bl?18:0);u.keys.push([i,bl,x])}
    u.keys.sort((a,b)=>a[1]-b[1]).forEach(([i,bl,x])=>{const co=bl?DK:'#d9a441',r=el('rect',{x,y:122,width:bl?18:26,height:bl?108:196,rx:bl?3:4,fill:co,stroke:'#000','stroke-opacity':.4,'class':'key'},s);const off=()=>{if(r._on){r._on=false;r.setAttribute('fill',co);send({t:'note',n:60+i,v:0})}};r.onpointerdown=e=>{e.preventDefault();start();r._on=true;r.setAttribute('fill','#ff6b3d');send({t:'note',n:60+i,v:.85})};r.onpointerup=r.onpointerleave=r.onpointercancel=off})}
  d.p.forEach((p,i)=>knob(m,u,s,p,i,T));
  if(d.o.length)for(const y of new Set(d.o.map(o=>o[4]))){const r=d.o.filter(o=>o[4]===y).map(o=>o[3]);el('rect',{x:Math.min(...r)-18,y:y-14,width:Math.max(...r)-Math.min(...r)+36,height:39,rx:6,fill:'#000','fill-opacity':.28},s)}
  [['i',d.i],['o',d.o]].forEach(([w,l])=>l.forEach((j,i)=>{const g=el('g',{'class':'j',transform:'translate('+j[3]+','+j[4]+')'},s);g._j={m:m.id,w,i,k:j[2]};el('rect',{x:-18,y:-15,width:36,height:39,fill:'transparent'},g);el('circle',{r:9.5,fill:COL[j[2]][0]},g);el('circle',{r:5.2,fill:DK},g);const t=el('text',{y:21,'font-size':10.5,'text-anchor':'middle'},g);t.textContent=j[1];g.onpointerdown=jackDown;g.onpointerenter=e=>{if(!drag)tip(e,(w==='i'?'Input ':'Output ')+j[1]+' \u00b7 '+KIND[j[2]])};g.onpointerleave=untip}));
  const hd=document.createElement('div');hd.className='hd';hd.onpointerdown=e=>moveMod(e,m);hd.title=d.sub;b.appendChild(hd);const x=document.createElement('div');x.className='x';
  const zb=(t,l,f)=>{const q=document.createElement('button');q.textContent=t;q.title=l;q.setAttribute('aria-label',l+': '+d.n);q.onpointerdown=e=>e.stopPropagation();q.onclick=f;x.appendChild(q)};zb('Roll','Randomize this module',()=>{snap();mutate([m],.5,true);push(true)});zb('\u00d7','Remove module',()=>{snap();P.mods=P.mods.filter(o=>o!==m);P.cables=P.cables.filter(c=>c[0]!==m.id&&c[2]!==m.id);P.slots=P.slots.map(s=>s&&s[0]===m.id?null:s);draw();push(true)});b.appendChild(x);rack.appendChild(b);
  d.p.forEach((_,i)=>paint(m,i))}
const norm=(p,v)=>p[5]==='l'?Math.log(v/p[2])/Math.log(p[3]/p[2]):(v-p[2])/(p[3]-p[2]),denorm=(p,n)=>{n=clamp(n,0,1);const v=p[5]==='l'?p[2]*Math.pow(p[3]/p[2],n):p[2]+n*(p[3]-p[2]);return p[5]==='i'?Math.round(v):v};
const short=l=>l.replace(/ (\d+|[AB])$/,'');
function knob(m,u,s,p,i,T){const[key,lab,,,,,,x,y,z]=p,g=el('g',{transform:'translate('+x+','+y+')'},s);u.k[i]={g,p};const K=u.k[i];
  if(z==='V'||z==='V2'||z==='W'){const h=z==='V2'?88:z==='V'?200:176,w=z==='W'?15:20;K.h=h;g.setAttribute('class','vs');el('rect',{x:-w/2-1,y:-h/2-6,width:w+2,height:h+12,fill:'transparent'},g);el('rect',{x:-2.5,y:-h/2,width:5,height:h,rx:2.5,fill:'#000','fill-opacity':.4},g);K.f=el('rect',{x:z==='W'?-w/2+1:-2.5,width:z==='W'?w-2:5,rx:2,fill:z==='W'?'#5fd6c4':'#ff6b3d'},g);K.c=el('rect',{x:-w/2,width:w,height:z==='W'?5:10,rx:2,fill:IV},g);if(z!=='W')K.l=el('rect',{x:-w/2+2,width:w-4,height:2,fill:DK},g);if(z==='V')T(x,y+h/2+22,lab.replace(' Hz',''),11)}
  else if(z==='t'||z==='t2'){g.setAttribute('class','tg');K.n=p[3]-p[2]+1;el('rect',{x:-13,y:-18,width:26,height:40,fill:'transparent'},g);el('rect',{x:-6.5,y:-12,width:13,height:24,rx:6.5,fill:'#000','fill-opacity':.45},g);K.c=el('circle',{r:5.6,fill:IV},g);K.t=el('text',{y:24,'font-size':10,'text-anchor':'middle'},g)}
  else if(z==='s'){g.setAttribute('class','tg');el('rect',{x:-38,y:-10,width:76,height:20,rx:4,fill:'#000','fill-opacity':.4},g);K.sv=el('text',{y:4,'font-size':11.5,'text-anchor':'middle'},g)}
  else{const r=z/2;g.setAttribute('class','k');el('circle',{r:r+4,fill:'transparent'},g);const a=(n,R)=>{const t=(-225+270*n)*Math.PI/180;return(Math.cos(t)*R).toFixed(1)+' '+(Math.sin(t)*R).toFixed(1)};K.a=a;K.r=r+2.6;el('path',{d:'M'+a(0,K.r)+'A'+K.r+' '+K.r+' 0 1 1 '+a(1,K.r),fill:'none',stroke:'#000','stroke-opacity':.38,'stroke-width':2.8},g);K.arc=el('path',{fill:'none',stroke:'#ffb03b','stroke-width':2.8},g);el('circle',{r,fill:IV},g);el('circle',{r:r*.66,fill:'#ded1b4'},g);K.pt=el('line',{y1:-r*.2,y2:-r+1.5,stroke:DK,'stroke-width':Math.max(2.2,r*.15),'stroke-linecap':'round'},g);
    const quietLab=(m.k==='seq8'||m.k==='seq16')&&key!=='len'||m.k==='distrib';if(!quietLab)T(x,y+r+15,short(lab),z<30?10.5:11.5);if(m.k==='timing'&&key[0]==='r'||m.k==='seq8'&&key==='len'||m.k==='seq16'&&key==='len')K.v=T(x,m.k==='timing'?y+r+29:y+5,'',m.k==='timing'?14:13,'middle','t'),m.k!=='timing'&&(K.v.setAttribute('class','t dk'),K.pt.remove(),K.pt=null)}
  g._k={m,i};g.onpointerdown=e=>paramDown(e,m,i);g.ondblclick=()=>{if(z==='s'||z==='t'||z==='t2')return;snap();setP(m,i,p[4])};g.oncontextmenu=e=>{e.preventDefault();assignMenu(e,m,i)};g.onpointerenter=e=>{if(!grab&&!drag)tip(e,lab+': '+showP(m,i))};g.onpointerleave=()=>{if(!grab)untip()}}
// sequencer rows in semitone mode read as notes
const showP=(m,i)=>{const p=def(m).p[i],r='abc'.indexOf(p[0][0]);if((m.k==='seq8'||m.k==='seq16')&&i>3&&m.p[1+r]>.5)return'+'+Math.round(m.p[i]*24)+' semitones';return p[6](m.p[i])};
function paint(m,i){const K=ui[m.id]&&ui[m.id].k[i];if(!K)return;const p=K.p,v=m.p[i],n=clamp(norm(p,v),0,1);
  if(K.h){const y=K.h/2-n*K.h,z=p[2]<0?0:K.h/2;K.c.setAttribute('y',y-(K.l?5:2.5));if(K.l)K.l.setAttribute('y',y-1);K.f.setAttribute('y',Math.min(y,z));K.f.setAttribute('height',Math.abs(z-y))}
  else if(K.n){K.c.setAttribute('cy',5.5-n*11);K.t.textContent={Volts:'Volt',Semitones:'Semi'}[p[6](v)]||p[6](v)}
  else if(K.sv)K.sv.textContent=v?'MIDI '+p[6](v):'MIDI off';
  else if(K.arc){const c=p[2]<0?clamp(norm(p,0),0,1):0,a=Math.min(c,n),b=Math.max(c,n);K.arc.setAttribute('d','M'+K.a(a,K.r)+'A'+K.r+' '+K.r+' 0 '+((b-a)*270>180?1:0)+' 1 '+K.a(b,K.r));if(K.pt)K.pt.setAttribute('transform','rotate('+(-135+270*n)+')');if(K.v){K.v.textContent=p[6](v);if(p[0]==='len'){const N=m.k==='seq8'?8:16;for(let q=0;q<N;q++)for(let r=0;r<3;r++)ui[m.id].k[4+r*N+q]&&ui[m.id].k[4+r*N+q].g.setAttribute('opacity',q<v?1:.3)}}}
  P.slots.forEach((s,k)=>{if(k<8&&s&&s[0]===m.id&&s[1]===i)macPaint(k)})}
const tip=(e,t)=>{const q=$('#tip');q.textContent=t;q.style.display='block';q.style.left=Math.min(innerWidth-q.offsetWidth-6,e.clientX+16)+'px';q.style.top=Math.max(4,e.clientY-36)+'px'},untip=()=>{$('#tip').style.display='none'};

// ---------- controls
let grab=null;
function setP(m,i,v){const p=def(m).p[i];v=clamp(v,p[2],p[3]);if(p[5]==='i')v=Math.round(v);m.p[i]=+v.toFixed(5);paint(m,i);send({t:'set',m:m.id,p:i,v:m.p[i]});save()}
function paramDown(e,m,i){if(e.button)return;e.preventDefault();const p=def(m).p[i],z=p[9];
  if(z==='s'){menu(e.clientX,e.clientY,['MIDI part of envelope '+'AB'[p[0][1]],...Array.from({length:p[3]+1},(_,k)=>[p[6](k),()=>{snap();setP(m,i,k)}])]);e.stopPropagation();return}
  snap();if(z==='t'||z==='t2'){setP(m,i,m.p[i]>=p[3]?p[2]:m.p[i]+1);return}
  dragParam(e,m,i,typeof z==='string'?ui[m.id].k[i].h*zoom:190)}
function dragParam(e,m,i,len){const p=def(m).p[i];let n=norm(p,m.p[i]),y=e.clientY;grab={m,i};send({t:'grab',m:m.id,p:i,v:1});tip(e,p[1]+': '+showP(m,i));
  const mv=q=>{n=clamp(n+(y-q.clientY)/len*(q.shiftKey?.15:1),0,1);y=q.clientY;setP(m,i,denorm(p,n));tip(q,p[1]+': '+showP(m,i))},up=()=>{removeEventListener('pointermove',mv);removeEventListener('pointerup',up);removeEventListener('pointercancel',up);send({t:'grab',m:m.id,p:i,v:0});grab=null;untip()};addEventListener('pointermove',mv);addEventListener('pointerup',up);addEventListener('pointercancel',up)}
$('#view').addEventListener('wheel',e=>{if(e.ctrlKey||e.metaKey){e.preventDefault();zoomTo(zoom*Math.exp(-e.deltaY*.004),e.clientX,e.clientY)}},{passive:false});
function zoomTo(z,cx,cy){const v=$('#view'),r=v.getBoundingClientRect();cx=cx==null?r.left+r.width/2:cx;cy=cy==null?r.top+r.height/2:cy;z=clamp(z,.3,2);const f=z/zoom,x=v.scrollLeft+cx-r.left,y=v.scrollTop+cy-r.top;zoom=z;auto=false;size();v.scrollLeft=x*f-(cx-r.left);v.scrollTop=y*f-(cy-r.top)}

// ---------- moving modules
function moveMod(e,m){if(e.button)return;e.preventDefault();const b=ui[m.id].b,sx=e.clientX,sy=e.clientY,q=PX(m);let nx=m.x,ny=m.y,mvd=false;
  const mv=k=>{const dx=(k.clientX-sx)/zoom,dy=(k.clientY-sy)/zoom;if(!mvd&&Math.hypot(dx,dy)<5)return;mvd=true;b.classList.add('drag');b.style.left=q.x+dx+'px';b.style.top=q.y+dy+'px';nx=Math.max(0,q.x+dx);ny=clamp(Math.round((q.y+dy)/(H+14)),0,7)},
  up=()=>{removeEventListener('pointermove',mv);removeEventListener('pointerup',up);removeEventListener('pointercancel',up);if(!mvd)return;snap();m.x=Math.round(nx/10)*10;m.y=ny;settle(m);draw();push(true)};addEventListener('pointermove',mv);addEventListener('pointerup',up);addEventListener('pointercancel',up)}
function settle(m){const row=P.mods.filter(o=>o.y===m.y&&o!==m).sort((a,b)=>a.x-b.x),c=m.x+def(m).w/2,i=row.findIndex(o=>o.x+def(o).w/2>c);row.splice(i<0?row.length:i,0,m);let x=0;for(const o of row){if(o.x<x)o.x=x;x=o.x+def(o).w}}

// ---------- cables
let drag=null;const jp=(m,w,i)=>{const d=def(m)[w][i],q=PX(m);return[q.x+d[3],q.y+d[4]]};
const path=(a,b)=>{const d=Math.hypot(b[0]-a[0],b[1]-a[1]),s=Math.min(150,24+d*.2);return'M'+a[0]+' '+a[1]+'C'+(a[0]+(b[0]-a[0])*.18)+' '+(a[1]+s)+' '+(b[0]-(b[0]-a[0])*.18)+' '+(b[1]+s)+' '+b[0]+' '+b[1]};
function wire(a,b,c){const g=el('g',{},cab),d=path(a,b);el('path',{d,fill:'none',stroke:'#0b0f11','stroke-width':6.5,'stroke-linecap':'round',opacity:.5},g);el('path',{d,fill:'none',stroke:c,'stroke-width':3.8,'stroke-linecap':'round'},g);for(const p of[a,b]){el('circle',{cx:p[0],cy:p[1],r:7.5,fill:c,stroke:'#0b0f11','stroke-width':1.2},g);el('circle',{cx:p[0],cy:p[1],r:2.6,fill:'#0b0f11'},g)}return g}
function cables(){if(!cab)return;cab.textContent='';cab.setAttribute('opacity',Math.max(.12,+$('#op').value));P.cables.forEach(c=>{const a=mod(c[0]),b=mod(c[2]);if(!a||!b)return;const k=def(a).o[c[1]][2];wire(jp(a,'o',c[1]),jp(b,'i',c[3]),COL[k][(c[0]*3+c[1]+c[2])%3])})}
function jackDown(e){if(e.button)return;e.preventDefault();untip();let{m,w,i,k}=e.currentTarget._j,taken=null;
  if(w==='i'){const l=P.cables.filter(c=>c[2]===m&&c[3]===i);if(l.length){taken=l[l.length-1];snap();P.cables=P.cables.filter(c=>c!==taken);m=taken[0];w='o';i=taken[1];k=def(mod(m)).o[i][2]}}
  const from=jp(mod(m),w,i);drag={m,w,i,k};cables();const r=()=>rack.getBoundingClientRect();let g=null,hot=null,tgt=null;
  const mv=q=>{const b=r(),p=[(q.clientX-b.left)/zoom,(q.clientY-b.top)/zoom];if(g)g.remove();g=wire(from,p,COL[k][0]);tgt=null;let bd=20;for(const o of P.mods)def(o)[w==='o'?'i':'o'].forEach((j,x)=>{const t=jp(o,w==='o'?'i':'o',x),d=Math.hypot(t[0]-p[0],t[1]-p[1]);if(d<bd){bd=d;tgt=[o,x,j]}});if(hot){hot.remove();hot=null}if(tgt){const t=jp(tgt[0],w==='o'?'i':'o',tgt[1]);hot=el('circle',{cx:t[0],cy:t[1],r:13,fill:'none',stroke:'#fff','stroke-width':3},cab);tip(q,def(tgt[0]).n+' \u00b7 '+tgt[2][1])}else untip()};mv(e);
  const up=q=>{removeEventListener('pointermove',mv);removeEventListener('pointerup',up);removeEventListener('pointercancel',up);drag=null;untip();let ch=!!taken;if(tgt&&q.type==='pointerup'){const c=w==='o'?[m,i,tgt[0].id,tgt[1]]:[tgt[0].id,tgt[1],m,i];if(!P.cables.some(x=>x.join()===c.join())){if(!taken)snap();P.cables.push(c);ch=true}}cables();if(ch)push(true)};addEventListener('pointermove',mv);addEventListener('pointerup',up);addEventListener('pointercancel',up)}

// ---------- random
function kern(){return measureCore||(measureCore=new Kern(new WebAssembly.Module(wasm()),24000))}
// Tries until a patch measurably sounds right and matches its level
function fresh(st,wild){for(let i=0;i<6;i++){const Q=generate(st,Math.floor(rnd()*4294967295),wild),bar=240/Q.bpm,[L,R]=kern().render(toText(Q),bar*3,24000),n=Math.floor(bar*24000),m=measure(L.subarray(n),R.subarray(n),24000);if(m.bad||m.rms<.004||m.dc>.02||m.flux<.08||m.lo<.25||m.lo>.975)continue;const mx=Q.mods.find(o=>o.k==='console');mx.p[0]=+clamp(mx.p[0]*Math.sqrt(TARGET/m.rms),.1,1).toFixed(4);return Q}return generate(st,Math.floor(rnd()*4294967295),0)}
function takeOver(Q,n){snap();const hs=host;if(hs)Q.bpm=P.bpm;P=Q;name=n;hs?0:bpmUi();draw(auto);push(false);if(!run)toggle(true);start()}
function random(){const b=$('#rand');takeOver(fresh(style,+$('#wild').value),'Random');say(P.mods.length+' modules and '+P.cables.length+' cables, ready to play.');b.blur()}
const SKIP={timing:1,seq8:1,seq16:1,console:1,vcmix:1,mixer:1,touch:1,locator:1,distrib:1,cvproc:1};
function mutate(l,amt,all){for(const m of l){const d=def(m);if(!all&&SKIP[m.k])continue;d.p.forEach((p,i)=>{if(m.k==='console'&&i===0||p[9]==='s'||p[9]==='t')return;if(!all&&(/^(note|n\d|fine|f[01])$/.test(p[0])&&['sinesaw','square','harmon','wavesyn'].includes(m.k)||m.k==='gate'))return;
   if(p[5]==='i'){if(all&&p[0]!=='len'&&p[9]!=='t2'&&rnd()<.4)setQ(m,i,denorm(p,rnd()));return}
   if(rnd()<.6)setQ(m,i,denorm(p,clamp(norm(p,m.p[i])+(rnd()+rnd()-1)*amt,0,1)))})}}
const setQ=(m,i,v)=>{m.p[i]=+v.toFixed(5);paint(m,i)};
// New rhythm: every pulse cable from a sequencer stage moves to a new stage, voltages are drawn again
function newRhythm(){snap();const Q=generate(style,Math.floor(rnd()*4294967295),0);for(const k of['seq16','seq8']){const a=P.mods.filter(m=>m.k===k),b=Q.mods.filter(m=>m.k===k);a.forEach((m,i)=>{if(!b[i])return;const N=k==='seq8'?8:16,row=k==='seq8'&&P.cables.some(c=>c[0]===m.id&&c[1]>3)?b[i].p:null;m.p=(k==='seq16'?b[i].p:row||m.p).slice();
    const by={};P.cables.forEach(c=>{if(c[0]===m.id&&c[1]>3)(by[c[2]+'.'+c[3]]=by[c[2]+'.'+c[3]]||[]).push(c)});const len=m.p[0],grp=Object.entries(by).filter(([q])=>{const e=mod(+q.split('.')[0]);return e.k==='attack'&&![1,2,3,5].includes(e.p[+q.split('.')[1]*4+3])});
    for(const[,cs]of grp){const h=mod(cs[0][2]);if(h.p[cs[0][3]*4+3]===0)continue;const n=clamp(cs.length+Math.floor(rnd()*3)-1,1,9),st=[];while(st.length<Math.min(n,len)){const x=Math.floor(rnd()*len);if(!st.includes(x)&&(x%4||rnd()<.4))st.push(x)}P.cables=P.cables.filter(c=>!cs.includes(c));for(const x of st)P.cables.push([m.id,4+x,cs[0][2],cs[0][3]])}})}
  draw();push(true);say('New rhythm. Sound and the other cables stay.')}
function newSound(){snap();mutate(P.mods,.2);push(true);say('New sound. Rhythm and cables stay.')}
function newCables(){const src=[],dst=[],DEP={sinesaw:{f0:'m0',f1:'m1'},square:{f0:'m0',f1:'m1'},harmon:{fmi:'fm'},wavesyn:{fmi:'fm'},sharpf:{cl:'loc',ch:'hic'},lowpass:{c0:'c0',c1:'c1'},phaser:{cvi:'cv'},shifter:{cvi:'cv'},locator:{c0:'c0',c1:'c1'}};
  for(const m of P.mods){if(['randomv','integr','seq8','seq16','attack'].includes(m.k))def(m).o.forEach((o,i)=>{if(o[2]==='c')src.push([m,i])});const D=DEP[m.k];if(D)def(m).i.forEach((j,i)=>{if(D[j[0]]&&!P.cables.some(c=>c[2]===m.id&&c[3]===i))dst.push([m,i,D[j[0]]])})}
  if(!src.length||!dst.length){say('No free control input left. Pull a cable or add a module.');return}snap();const n=1+Math.round(+$('#wild').value*4);let c=0;for(let i=0;i<n&&dst.length;i++){const s=src[Math.floor(rnd()*src.length)],d=dst.splice(Math.floor(rnd()*dst.length),1)[0];P.cables.push([s[0].id,s[1],d[0].id,d[1]]);const x=def(d[0]).pi[d[2]],fm=['sinesaw','square','harmon','wavesyn'].includes(d[0].k);setQ(d[0],x,(rnd()<.3&&def(d[0]).p[x][2]<0?-1:1)*(fm?.05+rnd()*.14:.15+rnd()*.4));c++}cables();push(true);say(c===1?'1 cable added.':c+' cables added.')}

// ---------- presets
function preset(st,i,quiet){const b=BANK[st];i=(i+b.length)%b.length;const[n,s,w,v]=b[i],Q=generate(st,s,w);Q.mods.find(m=>m.k==='console').p[0]=v;if(P&&!quiet)snap();const hb=host&&P?P.bpm:0;P=Q;if(hb)P.bpm=hb;style=st;cur=i;name=n;draw(auto);push(false)}
function first(){preset('house',0,true)}
function head(){document.querySelectorAll('#styles button').forEach(b=>{b.classList.toggle('on',b.dataset.s===style);b.setAttribute('aria-pressed',b.dataset.s===style)});const s=$('#preset');s.textContent='';const opt=(v,t,p)=>{const o=document.createElement('option');o.value=v;o.textContent=t;p.appendChild(o)};const own=BANK[style][cur]&&BANK[style][cur][0]===name;if(!own)opt('x',name||'My rack',s);BANK[style].forEach((b,i)=>opt('b'+i,b[0],s));if(user.length){const g=document.createElement('optgroup');g.label='My racks';s.appendChild(g);user.forEach((u,i)=>opt('u'+i,u.n,g))}s.value=own?'b'+cur:'x';bpmUi();playUi();hb()}
const bpmUi=()=>{if(document.activeElement!==$('#bpm'))$('#bpm').value=+P.bpm.toFixed(1)};
const playUi=()=>{const b=$('#play');b.classList.toggle('on',run);b.setAttribute('aria-pressed',run);b.innerHTML=run?'<svg width="14" height="14"><path d="M0 0h14v14H0z"/></svg>':'<svg width="15" height="16"><path d="M1 0l14 8-14 8z"/></svg>'};
function toggle(v){run=v==null?!run:v;playUi();const go=()=>send({t:'run',v:run?1:0});if(!juce&&!node)start();else{start();go()}}
Object.keys(STYLES).forEach(k=>{const b=document.createElement('button');b.textContent=STYLES[k];b.dataset.s=k;b.onclick=()=>{preset(k,k===style?cur:0);if(!run)toggle(true)};$('#styles').appendChild(b)});
$('#preset').onchange=e=>{const v=e.target.value,i=+v.slice(1);if(v[0]==='b')preset(style,i);else if(v[0]==='u'){const Q=fromText(user[i].s);if(Q){snap();P=Q;name=user[i].n;draw(auto);push(false)}}e.target.blur()};
$('#prev').onclick=()=>preset(style,cur-1);$('#next').onclick=()=>preset(style,cur+1);$('#play').onclick=()=>toggle();$('#rand').onclick=random;$('#rR').onclick=newRhythm;$('#rK').onclick=newSound;$('#rC').onclick=newCables;$('#undo').onclick=()=>travel(hist,redo);$('#redo').onclick=()=>travel(redo,hist);
$('#op').oninput=cables;$('#fit').onclick=fitZoom;$('#zi').onclick=()=>zoomTo(zoom*1.25);$('#zo').onclick=()=>zoomTo(zoom/1.25);
$('#host').onclick=()=>setHost(!host);const setBars=n=>{bars=[4,8,16,32].includes(+n)?+n:8;$('#bars').value=bars;if(juce)send({t:'bars',v:bars});save()};$('#bars').onchange=e=>{setBars(e.target.value);e.target.blur()};
$('#bpm').onchange=e=>{const v=parseFloat(e.target.value.replace(',','.'));if(!e.target.readOnly&&v>=40&&v<=220){snap();P.bpm=v;send({t:'bpm',v});save()}e.target.blur();bpmUi()};
if($('#start'))$('#start').onclick=()=>{run=true;playUi();start()};
addEventListener('resize',()=>{if(auto)fitZoom()});
addEventListener('keydown',e=>{if(/INPUT|SELECT/.test(e.target.tagName)&&e.target.type!=='range')return;const k=e.key.toLowerCase();if(k===' '){e.preventDefault();toggle()}else if((e.metaKey||e.ctrlKey)&&k==='z'){e.preventDefault();e.shiftKey?travel(redo,hist):travel(hist,redo)}else if(k==='r'&&!e.metaKey&&!e.ctrlKey)random();else if(k==='escape')menu()});

// ---------- the first eight DAW controls at the bottom
function macros(){const h=$('#macs');h.textContent='';for(let k=0;k<8;k++){const s=P.slots[k];if(!s||!mod(s[0]))continue;const m=mod(s[0]),p=def(m).p[s[1]],d=document.createElement('div');d.className='mac';d.dataset.k=k;d.innerHTML='<svg width="34" height="34" viewBox="-17 -17 34 34"><circle r="13" fill="#1d1813"/><path fill="none" stroke="#ffb03b" stroke-width="3"/><line y1="-3" y2="-11" stroke="#f4ead4" stroke-width="2.6" stroke-linecap="round"/></svg><div><b></b><span></span></div>';d.querySelector('b').textContent=macName(k);d.onpointerdown=e=>{e.preventDefault();snap();dragParam(e,m,s[1],190)};d.oncontextmenu=e=>{e.preventDefault();assignMenu(e,m,s[1])};h.appendChild(d);macPaint(k)}}
const macName=k=>{const s=P.slots[k],d=def(mod(s[0])),q=d.p[s[1]],L={'Bass level':/^Level/,'Bass filter':/^(Cutoff|High cut)/,'Bass decay':/^Decay/,'Chord filter':/^High cut/,'Chord decay':/^Decay/,'Tape repeats':/^Repeats/,'Reverb length':/^Length/,Warmth:/^Warmth/};return s[2]!==1&&L[SLOTS[k]].test(q[1])?SLOTS[k]:q[1]};
function macPaint(k){const d=document.querySelector('.mac[data-k="'+k+'"]'),s=P.slots[k];if(!d||!s)return;const m=mod(s[0]);if(!m)return;const p=def(m).p[s[1]],n=clamp(norm(p,m.p[s[1]]),0,1),a=x=>{const t=(-225+270*x)*Math.PI/180;return(Math.cos(t)*15).toFixed(1)+' '+(Math.sin(t)*15).toFixed(1)};d.querySelector('path').setAttribute('d','M'+a(0)+'A15 15 0 '+(n*270>180?1:0)+' 1 '+a(n));d.querySelector('line').setAttribute('transform','rotate('+(-135+270*n)+')');d.querySelector('span').textContent=p[6](m.p[s[1]])}

// ---------- menus
function menu(x,y,items){const m=$('#menu');m.style.display='none';if(!items)return;m.textContent='';for(const it of items){if(typeof it==='string'){const i=document.createElement('i');i.textContent=it;m.appendChild(i);continue}const b=document.createElement('button');b.textContent=it[0];if(it[2]){const s=document.createElement('small');s.textContent=it[2];b.appendChild(s)}b.onclick=()=>{menu();it[1]()};m.appendChild(b)}m.style.display='block';m.style.left=clamp(x,4,innerWidth-m.offsetWidth-4)+'px';m.style.top=clamp(y,4,Math.max(4,innerHeight-m.offsetHeight-4))+'px'}
addEventListener('pointerdown',e=>{if(!e.target.closest('#menu')&&!e.target.closest('#file')&&!e.target.closest('#addm'))menu()});
function assignMenu(e,m,i){const p=def(m).p[i],at=P.slots.findIndex(s=>s&&s[0]===m.id&&s[1]===i),L=[p[1]+(at>=0?' is on control '+(at+1):''),['Reset to default',()=>{snap();setP(m,i,p[4])}]];if(at>=0)L.push(['Remove assignment',()=>{snap();P.slots[at]=null;macros();push(true)}]);L.push('Assign to DAW control (1 to 8 show below)');for(let k=0;k<32;k++){const s=P.slots[k],n=s&&mod(s[0])?def(mod(s[0])).p[s[1]][1]:'free';L.push(['Control '+(k+1)+' \u00b7 '+n,()=>{snap();if(at>=0)P.slots[at]=null;P.slots[k]=[m.id,i];macros();push(true)}])}menu(e.clientX,e.clientY,L)}
$('#addm').onclick=e=>{const r=e.target.getBoundingClientRect();if(P.mods.length>=64){say('The rack holds 64 modules at most.');return}menu(r.left,r.bottom+4,[...M].sort((a,b)=>a.no-b.no).map(d=>[(d.no?d.no+'  ':'')+d.n,()=>{snap();const m={id:Math.max(0,...P.mods.map(o=>o.id))+1,k:d.k,x:0,y:0,p:d.p.map(p=>p[4])};let best=null;const rows=Math.max(...P.mods.map(o=>o.y),0);for(let y=0;y<=rows;y++){const x=Math.max(0,...P.mods.filter(o=>o.y===y).map(o=>o.x+def(o).w));if(!best||x<best[0])best=[x,y]}if(best[0]+d.w>RackW+60)best=[0,rows+1];m.x=best[0];m.y=best[1];P.mods.push(m);draw(auto);push(true);say(d.n+' is in the rack. Drag from jack to jack to patch it.')},d.sub]))};
$('#file').onclick=e=>{const r=e.target.getBoundingClientRect(),L=[['Save rack',()=>ask(),'Appears in the preset list under My racks'],['Empty rack',()=>{snap();P={bpm:P.bpm,mods:[],cables:[],slots:[]};['timing','seq16','sinesaw','attack','gate','console'].forEach((k,i)=>P.mods.push({id:i+1,k,x:0,y:0,p:M.by[k].p.map(p=>p[4])}));layout(P.mods);name='Empty rack';draw(auto);push(false)},'Six modules, no cables']];if(!juce)L.push(['Save to disk',()=>down(new Blob([toText(P)],{type:'text/plain'}),(name||'Rack')+'.hundertwerk')],['Open file',open]);if(user.length){L.push('Delete my racks');user.forEach((u,i)=>L.push([u.n,()=>{user.splice(i,1);saveUser();head()}]))}menu(r.left,r.bottom+4,L)};
function ask(){const m=$('#menu');m.textContent='';const i=document.createElement('i');i.textContent='Name';const f=document.createElement('input');f.value=name;f.maxLength=40;f.style.cssText='width:190px;height:32px;margin:4px 8px;padding:0 6px;background:#17130f;border:1px solid var(--line);border-radius:3px';const b=document.createElement('button');b.textContent='Save rack';const ok=()=>{const n=f.value.trim();if(!n)return;user=user.filter(u=>u.n!==n);user.push({n,s:toText(P)});name=n;menu();saveUser();head();push(true);say(n+' is now under My racks.')};b.onclick=ok;f.onkeydown=e=>{e.stopPropagation();if(e.key==='Enter')ok()};m.append(i,f,b);m.style.display='block';f.focus();f.select()}
const down=(b,n)=>{const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=n.replace(/[^\w\u00c0-\u017f .-]/g,'');a.click();setTimeout(()=>URL.revokeObjectURL(a.href),4000)};
function open(){const f=document.createElement('input');f.type='file';f.onchange=async()=>{const Q=fromText((await f.files[0].text()).trim());if(!Q||!Q.mods.length){say('This is not a HUNDERTWERK file.');return}snap();P=Q;name=f.files[0].name.replace(/\.\w+$/,'');draw(auto);push(false)};f.click()}
// Export: the rack plays the loop twice, the second pass is recorded, so tails wrap around cleanly. Audio and MIDI come from the same take
let take=null;async function record(){const key=toText(P)+'|'+bars;if(take&&take.key===key)return take;const sr=48000,k=new Kern(new WebAssembly.Module(wasm()),sr),bar=240/P.bpm,a=Math.round(bar*bars*sr),n=a,L=new Float32Array(2*n+1024),R=new Float32Array(2*n+1024);k.load(toText(P),0);k.x.transport(0);k.x.transport(1);k.x.record(1);
  for(let i=0,t=performance.now();i<2*n;i+=1024){k.run(L.subarray(i,i+1024),R.subarray(i,i+1024),1024);if(performance.now()-t>60){say('Rendering '+Math.round(i/n*50)+' %');await new Promise(r=>setTimeout(r));t=performance.now()}}
  const p=k.x.midi(bars*4,bars*8),mid=new Uint8Array(k.x.memory.buffer,p,k.x.midilen()).slice();return take={key,L:L.subarray(a,a+n),R:R.subarray(a,a+n),mid,sr}}
const fname=x=>(name||'Rack')+' '+Math.round(P.bpm)+' BPM '+bars+' bars.'+x;let busy=false;
async function exportAs(w){if(busy)return;busy=true;const n=fname(w?'wav':'mid');say('Rendering \u2026');try{const t=await record();if(w)down(new Blob([wavFile(t)],{type:'audio/wav'}),n);else down(new Blob([t.mid],{type:'audio/midi'}),n);say(n+' is in your downloads. Drag it into your DAW.')}catch(_){say('The export did not work.')}busy=false}
function wavFile({L,R,sr}){const n=L.length,d=new DataView(new ArrayBuffer(44+n*6)),s=(o,t)=>{for(let i=0;i<t.length;i++)d.setUint8(o+i,t.charCodeAt(i))};s(0,'RIFF');d.setUint32(4,36+n*6,true);s(8,'WAVEfmt ');d.setUint32(16,16,true);d.setUint16(20,1,true);d.setUint16(22,2,true);d.setUint32(24,sr,true);d.setUint32(28,sr*6,true);d.setUint16(32,6,true);d.setUint16(34,24,true);s(36,'data');d.setUint32(40,n*6,true);const p=(o,v)=>{v=Math.round(clamp(v||0,-1,1)*8388607);d.setUint16(o,v&65535,true);d.setInt8(o+2,v>>16)};for(let i=0;i<n;i++){p(44+i*6,L[i]);p(47+i*6,R[i])}return d.buffer}
if(juce)document.querySelectorAll('.web').forEach(e=>e.remove());else{$('#xm').onclick=()=>exportAs(false);$('#xw').onclick=()=>exportAs(true)}

// ---------- meters
let reel=0;
function meters(a){window.hwPeak=a[1];for(let i=2;i+4<a.length;i+=5){const u=ui[a[i]];if(!u)continue;const k=u.d.k,v=a.slice(i+1,i+5);
  if(k==='seq8'||k==='seq16'){const c=run?v[0]|0:-1;if(u.pos!==c){if(u.led[u.pos])u.led[u.pos].setAttribute('fill-opacity',0);if(u.led[c])u.led[c].setAttribute('fill-opacity',1);u.pos=c}}
  else if(u.vu){u.vu.forEach((e,q)=>{e.setAttribute('width',(92*clamp(v[q],0,1)).toFixed(0));e.setAttribute('fill',v[q]>.95?'#ff4b3a':'#ffd23f')});if(run){reel=(reel+4)%360;u.reel.forEach(e=>e.setAttribute('transform','rotate('+reel+')'))}}
  else u.led.forEach((e,q)=>{const o=clamp(v[q],0,1).toFixed(2);if(e._o!==o){e._o=o;e.setAttribute('fill-opacity',o)}})}}

// ---------- start
const refit=()=>{if(auto&&P)fitZoom()};if(document.fonts)document.fonts.ready.then(refit);requestAnimationFrame(refit);setTimeout(refit,400);
if(juce){first0();send({t:'ready'})}else{try{user=JSON.parse(localStorage.getItem('hundertwerk-own')||'[]').filter(x=>x&&x.n&&x.s)}catch(_){user=[]}let ok=false;try{const j=JSON.parse(localStorage.getItem('hundertwerk')||'null');if(j){const Q=fromText(j.s),i=JSON.parse(j.i);if(Q&&Q.mods.length){P=Q;style=STYLES[i.style]?i.style:'house';name=i.name||'';cur=i.cur|0;setBars(i.bars||8);ok=true;draw(true)}}}catch(_){}if(!ok){auto=true;first()}}
function first0(){const s=send;send=()=>{};first();send=s}
