// KABELBAUM - Oberflaeche. Laeuft im Browser (AudioWorklet) und im Plugin (JUCE-WebView).
const $=q=>document.querySelector(q),juce=window.__JUCE__&&window.__JUCE__.backend,NS='http://www.w3.org/2000/svg',clamp=(v,a,b)=>Math.min(b,Math.max(a,v)),rnd=Math.random;
const el=(n,a,p)=>{const e=document.createElementNS(NS,n);for(const k in a)e.setAttribute(k,a[k]);if(p)p.appendChild(e);return e};
const COL={a:['#e8502e','#d13a5c','#f07a2a'],c:['#2c6fd6','#1b98a8','#6a5fd0'],p:['#f0b81c','#d9cf3a','#e69a12']},KIND={a:'Audio',c:'Voltage',p:'Pulse'};
// Aderfarben: Grundfarbe und Kennstreifen je Modul, wie bei Steuerleitungen
const W1={ws:'#f7f7f2',br:'#7a4a2b',gn:'#2f8a4c',ge:'#f0b81c',gr:'#7e8a8d',rs:'#e79ab0',bl:'#2c6fd6',rt:'#cf3326',sw:'#20282b',vi:'#7a53a8'},WIRE=['ge ge','ge br','ge sw','rt rt','rt bl','bl bl','bl ws','rt ws','bl gr','bl rs','bl ge','vi vi','vi ws','gn gn','gn ws','ge gn','gn br','sw sw'];
let P=null,style='house',name='',cur=0,hist=[],redo=[],user=[],run=false,host=false,zoom=1,node=null,ctx=null,send=()=>{},ui={},measureCore=null,wasmMod=null,auto=true;
const wasm=()=>{if(!wasmMod){const b=atob(WASM),u=new Uint8Array(b.length);for(let i=0;i<b.length;i++)u[i]=b.charCodeAt(i);wasmMod=u}return wasmMod};
const sayT=t=>{$('#say').textContent=t};let sayC=0;const say=t=>{sayT(t);clearTimeout(sayC);sayC=setTimeout(()=>sayT(''),6000)};
const mod=id=>P.mods.find(m=>m.id===id),def=m=>M.by[m.k];

// ---------- Ton
const PROC="registerProcessor('kb',class extends AudioWorkletProcessor{constructor(o){super();this.k=new Kern(new WebAssembly.Module(o.processorOptions.b),sampleRate);this.n=0;this.port.onmessage=e=>on(this.k,e.data)}process(i,o){const L=o[0][0],R=o[0][1]||L;this.k.run(L,R,L.length);if((this.n+=L.length)>1500){this.n=0;this.port.postMessage(this.k.meters())}return true}});";
function on(k,m){if(m.t==='load')k.load(m.s,m.keep);else if(m.t==='set')k.x.set(m.m,m.p,m.v);else if(m.t==='run')k.x.transport(m.v?1:0);else if(m.t==='bpm')k.x.bpm(m.v);else if(m.t==='note')k.x.note(m.n,m.v)}
let starting=null,coreUp=false,quiet=null;
// iPhone/iPad: Ton ist erst nach dem Loslassen des Fingers erlaubt, und der Stummschalter gilt sonst auch fuer Web-Audio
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
   const nd=node=new AudioWorkletNode(ctx,'kb',{numberOfInputs:0,outputChannelCount:[2],processorOptions:{b:wasm()}});let swapped=false;const swap=()=>{if(swapped)return;swapped=true;coreUp=false;useScript().catch(fail)};nd.onprocessorerror=swap;nd.port.onmessage=e=>{if(!swapped){coreUp=true;meters(e.data)}};send=m=>nd.port.postMessage(m);nd.connect(ctx.destination);feed();
   let n=0;const watch=setInterval(()=>{if(coreUp||swapped)return clearInterval(watch);if(ctx.state==='running'&&++n>5){clearInterval(watch);swap()}},300)}
  catch(_){await useScript()}
  $('#start').style.display='none';midi();status()}catch(e){fail(e)}})()}
// Zweiter Ausgabeweg: der Ton laeuft als Medienstrom durch ein normales Audio-Element
let alt=null,out2=false;function route(on){out2=on;if(!ctx||!node)return;try{node.disconnect()}catch(_){}if(on){const d=ctx.createMediaStreamDestination();node.connect(d);alt=alt||new Audio();alt.setAttribute('playsinline','');alt.srcObject=d.stream;alt.play().catch(e=>say('Output B was blocked: '+(e&&e.message||e)))}else{if(alt)alt.pause();node.connect(ctx.destination)}}
function beep(){const sr=22050,n=sr*1.2|0,b=new DataView(new ArrayBuffer(44+n*2)),w=(o,t)=>[...t].forEach((c,i)=>b.setUint8(o+i,c.charCodeAt(0)));w(0,'RIFF');b.setUint32(4,36+n*2,true);w(8,'WAVEfmt ');b.setUint32(16,16,true);b.setUint16(20,1,true);b.setUint16(22,1,true);b.setUint32(24,sr,true);b.setUint32(28,sr*2,true);b.setUint16(32,2,true);b.setUint16(34,16,true);w(36,'data');b.setUint32(40,n*2,true);for(let i=0;i<n;i++){const t=i/sr,k=t%.4;b.setInt16(44+i*2,Math.sin(6.2832*[440,554,659][Math.min(2,t/.4|0)]*t)*Math.exp(-k*6)*22000,true)}const a=new Audio(URL.createObjectURL(new Blob([b.buffer],{type:'audio/wav'})));a.play().then(()=>say('Test tone is playing.')).catch(e=>say('Test tone was blocked: '+(e&&e.message||e)))}
function soundMenu(e){const r=e.currentTarget.getBoundingClientRect(),st=juce?'Sound comes from the DAW track or the app\u2019s audio settings':ctx?'Engine '+(coreUp?'running':'not answering')+', output '+ctx.state+', '+ctx.sampleRate+' Hz, level '+Math.round((window.kbPeak||0)*100)+' %':'Sound is not switched on yet';menu(r.left,r.bottom+4,juce?[st]:[st,['1. Play test tone',beep,'Three plain notes. Silent? Then the device or browser tab is muted.'],['2. Switch to output '+(out2?'A':'B'),async()=>{if(!run)toggle(true);await start();route(!out2);say('Output '+(out2?'B':'A')+' is active.')},'Test tone works but the rack is silent? Try this.'],['3. Restart sound engine',async()=>{try{if(ctx)await ctx.close()}catch(_){}ctx=null;node=null;starting=null;coreUp=false;out2=false;if(alt)alt.pause();run=true;playUi();await start()},'Starts everything again from zero.']])}
function notice(t){const n=$('#notice');n.textContent=t;n.style.display=t?'block':'none'}
function fail(e){starting=null;$('#start').style.display='';notice('Sound could not start here ('+(e&&e.message||e)+'). Open KABELBAUM-Web.html directly in Safari or Chrome.')}
let asleep=0;function status(){clearTimeout(asleep);asleep=setTimeout(()=>{if(ctx)notice(ctx.state==='running'?'':'Sound is paused. Tap anywhere to turn it on.')},500)}
async function midi(){try{const a=await navigator.requestMIDIAccess(),h=()=>a.inputs.forEach(i=>i.onmidimessage=e=>{const[s,n,v]=e.data,c=s&240;if(c===144||c===128)send({t:'note',n,v:c===144?v/127:0})});h();a.onstatechange=h}catch(_){}}
const push=(keep)=>{send({t:'load',s:toText(P),keep:keep?1:0,i:info()});save()};
const info=()=>JSON.stringify({style,name,cur});
let saveT=0;const save=()=>{if(juce)return;clearTimeout(saveT);saveT=setTimeout(()=>{try{localStorage.setItem('kabelbaum',JSON.stringify({s:toText(P),i:info()}))}catch(_){}},500)};
const saveUser=()=>{const s=JSON.stringify(user);if(juce)send({t:'user',s:encodeURIComponent(s)});else try{localStorage.setItem('kabelbaum-eigene',s)}catch(_){say('This browser does not allow saving here. Use File, Save to file.')}};
if(juce){$('#start').remove();send=m=>juce.emitEvent('ui',m);juce.addEventListener('nat',got)}
function got(m){if(m.say)say(m.say);if(m.user){try{const u=JSON.parse(decodeURIComponent(m.user));if(Array.isArray(u))user=u.filter(x=>x&&x.n&&x.s)}catch(_){}}
 if(m.all){const Q=m.s&&fromText(m.s);let i={};try{i=JSON.parse(m.i||'{}')}catch(_){}if(Q&&Q.mods.length){P=Q;style=STYLES[i.style]?i.style:'house';name=i.name||'';cur=i.cur|0;hist=[];redo=[];draw(true)}else first();if(!m.run)say('Press Start to play, or start the DAW.')}
 if(m.m){meters(m.m);if(m.run!=null&&!!m.run!==run){run=!!m.run;playUi()}if(m.bpm&&Math.abs(m.bpm-P.bpm)>.005){P.bpm=m.bpm;bpmUi()}}
 if(m.p)for(const[a,b,v]of m.p){const x=mod(a);if(x&&!(grab&&grab.m===x&&grab.i===b)){x.p[b]=v;paint(x,b)}}}

// ---------- Verlauf
const snap=()=>{hist.push({s:toText(P),i:info()});if(hist.length>80)hist.shift();redo=[];hb()};
const hb=()=>{$('#undo').disabled=!hist.length;$('#redo').disabled=!redo.length};
function travel(a,b){if(!a.length)return;b.push({s:toText(P),i:info()});const h=a.pop(),i=JSON.parse(h.i),keep=h.i===info();P=fromText(h.s);style=i.style;name=i.name;cur=i.cur;draw();push(keep);hb()}

// ---------- Zeichnen
const rack=$('#rack');let cab=null;const PX=m=>({x:m.x,y:m.y*(H+14)});
function extent(){let w=600,r=0;for(const m of P.mods){w=Math.max(w,m.x+def(m).w);r=Math.max(r,m.y)}return[w,(r+1)*(H+14)-14]}
function draw(fit){
  rack.textContent='';ui={};const[w,h]=extent();for(let y=0;y*(H+14)<h;y++){const r=document.createElement('div');r.className='rail';r.style.cssText='left:0;top:'+y*(H+14)+'px;width:'+w+'px';rack.appendChild(r)}
  for(const m of P.mods)build(m);cab=el('svg',{id:'cab',width:w,height:h+60});rack.appendChild(cab);cables();if(fit)fitZoom();size();head();macros()}
function size(){const[w,h]=extent();rack.style.transform='scale('+zoom+')';$('#size').style.width=w*zoom+'px';$('#size').style.height=(h+30)*zoom+'px'}
function fitZoom(){const[w,h]=extent(),v=$('#view');auto=true;zoom=Math.max(.3,Math.min(1.2,(v.clientWidth-2)/w,(v.clientHeight-2)/(h+4)));if(v.clientWidth<760)zoom=Math.max(.62,zoom);size()}
function build(m){
  const d=def(m),q=PX(m),b=document.createElement('div');b.className='mod';b.style.cssText='left:'+q.x+'px;top:'+q.y+'px;width:'+d.w+'px';const u=ui[m.id]={b,k:[],led:[]};
  const s=el('svg',{width:d.w,height:H});b.appendChild(s);const[wa,wb]=WIRE[d.t].split(' ').map(x=>W1[x]);
  el('rect',{x:0,y:0,width:d.w,height:7,fill:wa},s);if(wa!==wb)for(let x=8;x<d.w-4;x+=22)el('path',{d:'M'+x+' 7l6 -7h7l-6 7z',fill:wb},s);
  const T=(x,y,t,z,a,c)=>{const e=el('text',{x,y,'font-size':z||11,'text-anchor':a||'middle'},s);e.textContent=t;if(c)e.setAttribute('class',c);return e};
  T(8,27,d.n,17,'start','t');if(d.w>=230)T(8,40,d.sub,11.5,'start');
  for(const[x,y]of[[5,393],[d.w-5,393]])el('circle',{cx:x,cy:y,r:2.6,fill:'#8f9d99'},s);
  // Rueckwaende fuer Gruppen
  if(m.k==='stufen'){for(const[y,t]of[[166,'A'],[250,'B'],[310,'']])if(t)T(15,y+4,t,15,'middle','t');for(let i=0;i<16;i++)T(34+i*28.8,122,i+1,11)}
  if(m.k==='ringe')for(let r=0;r<4;r++){el('circle',{cx:84+(r&1)*142,cy:102+(r>>1)*132,r:49,fill:'none',stroke:'#93a29e','stroke-width':1.5},s);T(84+(r&1)*142-62,54+(r>>1)*132+8,r+1,16,'middle','t')}
  if(m.k==='tor'||m.k==='kurven'||m.k==='spann')for(let i=0;i<4;i++)T({tor:38+i*52,kurven:34+i*46,spann:30+i*40}[m.k],m.k==='spann'?62:58,i+1,14,'middle','t');
  if(m.k==='summe')for(let i=0;i<8;i++)T(32+i*42,284,i+1,14,'middle','t');
  for(const[k,l,x,a]of[['tor',[['Open',86],['CV',132],['Decay',186],['Type',230]],220,'start'],['kurven',[['Attack',86],['Decay',146],['Mode',200]],194,'start'],['summe',[['Pan',68],['Echo',104],['Rev',140]],344,'start'],['spann',[['Scale',118],['Offset',182]],90,'middle']])if(m.k===k)for(const[t,y]of l)T(x,y+4,t,11,a);
  if(m.k==='tast'){for(let i=0;i<13;i++){const bl=[1,3,6,8,10].includes(i),w=[0,0,1,1,2,3,3,4,4,5,5,6,7][i],x=bl?16+w*27.4+(i===1||i===3||i===6||i===8||i===10?18:0):16+w*27.4;u.keys=u.keys||[];u.keys.push([i,bl,x])}
    u.keys.sort((a,b)=>a[1]-b[1]).forEach(([i,bl,x])=>{const r=el('rect',{x,y:128,width:bl?18:26,height:bl?104:184,rx:2,fill:bl?'#20282b':'#edf2ef',stroke:'#5b6a69','class':'key'},s);const off=e=>{if(r._on){r._on=false;r.setAttribute('fill',bl?'#20282b':'#edf2ef');send({t:'note',n:60+i,v:0})}};r.onpointerdown=e=>{e.preventDefault();start();r._on=true;r.setAttribute('fill','#f0b81c');send({t:'note',n:60+i,v:.85})};r.onpointerup=r.onpointerleave=r.onpointercancel=off})}
  d.p.forEach((p,i)=>knob(m,u,s,p,i,T));
  const box=el('g',{},s);if(d.o.length){const xs=d.o.map(o=>o[3]),ys=d.o.map(o=>o[4]),g=[...new Set(ys)];for(const y of g){const r=d.o.filter(o=>o[4]===y).map(o=>o[3]);el('rect',{x:Math.min(...r)-19,y:y-14,width:Math.max(...r)-Math.min(...r)+38,height:39,rx:5,fill:'#a9b8b3'},box)}}
  [['i',d.i],['o',d.o]].forEach(([w,l])=>l.forEach((j,i)=>{const g=el('g',{'class':'j',transform:'translate('+j[3]+','+j[4]+')'},s);g._j={m:m.id,w,i,k:j[2]};el('rect',{x:-19,y:-15,width:38,height:39,fill:'transparent'},g);el('circle',{r:10,fill:COL[j[2]][0],stroke:'#182124','stroke-width':1.2},g);el('circle',{r:5.2,fill:'#12181a'},g);const t=el('text',{y:21,'font-size':10.5,'text-anchor':'middle'},g);t.textContent=j[1];g.onpointerdown=jackDown;g.onpointerenter=e=>{if(!drag)tip(e,(w==='i'?'Input ':'Output ')+j[1]+' \u00b7 '+KIND[j[2]])};g.onpointerleave=untip}));
  const hd=document.createElement('div');hd.className='hd';hd.onpointerdown=e=>moveMod(e,m);hd.title=d.sub;b.appendChild(hd);const x=document.createElement('div');x.className='x';
  const zb=(t,l,f)=>{const q=document.createElement('button');q.textContent=t;q.title=l;q.setAttribute('aria-label',l+': '+d.n);q.onpointerdown=e=>e.stopPropagation();q.onclick=f;x.appendChild(q)};zb('Dice','Randomize this module',()=>{snap();mutate([m],.5,true);push(true)});zb('\u00d7','Remove module',()=>{snap();P.mods=P.mods.filter(o=>o!==m);P.cables=P.cables.filter(c=>c[0]!==m.id&&c[2]!==m.id);P.slots=P.slots.map(s=>s&&s[0]===m.id?null:s);draw();push(true)});b.appendChild(x);rack.appendChild(b);
  d.p.forEach((_,i)=>paint(m,i))}
const norm=(p,v)=>p[5]==='l'?Math.log(v/p[2])/Math.log(p[3]/p[2]):(v-p[2])/(p[3]-p[2]),denorm=(p,n)=>{n=clamp(n,0,1);const v=p[5]==='l'?p[2]*Math.pow(p[3]/p[2],n):p[2]+n*(p[3]-p[2]);return p[5]==='i'?Math.round(v):v};
const short=l=>l.replace(/ \d+$/,'');
function knob(m,u,s,p,i,T){const[key,lab,,,,,,x,y,z]=p,g=el('g',{transform:'translate('+x+','+y+')'},s);u.k[i]={g,p};const K=u.k[i];
  if(z==='v'||z==='V'||z==='V2'){const h=z==='v'?68:z==='V'?190:88,w=z==='v'?18:z==='V'?17:20;K.h=h;g.setAttribute('class','vs');el('rect',{x:-w/2-3,y:-h/2-4,width:w+6,height:h+8,fill:'transparent'},g);el('rect',{x:-3,y:-h/2,width:6,height:h,rx:3,fill:'#6d7d7a'},g);K.f=el('rect',{x:-3,width:6,rx:3,fill:z==='V2'?'#e8502e':z==='V'?'#2c6fd6':key[0]==='a'?'#2c6fd6':'#1b98a8'},g);K.c=el('rect',{x:-w/2,width:w,height:10,rx:2,fill:'#20282b'},g);K.l=el('rect',{x:-w/2+2,width:w-4,height:2,fill:'#edf2ef'},g);if(z==='V')T(x,264,lab.replace(' Hz',''),11)}
  else if(z==='g'){g.setAttribute('class','gt');el('rect',{x:-13,y:-15,width:26,height:30,fill:'transparent'},g);K.a=el('rect',{x:-11,y:-13,width:22,height:12,rx:2,stroke:'#5b6a69'},g);K.b=el('rect',{x:-11,y:2,width:22,height:12,rx:2,stroke:'#5b6a69'},g)}
  else if(z==='d'){g.setAttribute('class','dt');el('circle',{r:9.6,fill:'transparent'},g);K.a=el('circle',{r:7,stroke:'#3f4d4c','stroke-width':1.2},g)}
  else if(z==='t'){g.setAttribute('class','tg');const n=p[3]-p[2]+1;K.n=n;el('rect',{x:-13,y:-17,width:26,height:34,fill:'transparent'},g);el('rect',{x:-7,y:-13,width:14,height:26,rx:7,fill:'#6d7d7a'},g);K.c=el('circle',{r:6,fill:'#20282b',stroke:'#edf2ef','stroke-width':1.5},g);K.t=el('text',{y:25,'font-size':10.5,'text-anchor':'middle'},g)}
  else{const r=z/2;g.setAttribute('class','k');el('circle',{r:r+4,fill:'transparent'},g);const a=(n,R)=>{const t=(-225+270*n)*Math.PI/180;return(Math.cos(t)*R).toFixed(1)+' '+(Math.sin(t)*R).toFixed(1)};K.a=a;K.r=r+3;el('path',{d:'M'+a(0,r+3)+'A'+(r+3)+' '+(r+3)+' 0 1 1 '+a(1,r+3),fill:'none',stroke:'#94a39f','stroke-width':2.6},g);K.arc=el('path',{fill:'none',stroke:'#e8502e','stroke-width':2.6},g);el('circle',{r,fill:'#20282b'},g);el('circle',{r:r*.72,fill:'#354146'},g);K.pt=el('line',{y1:-r*.3,y2:-r+1.5,stroke:'#f7f7f2','stroke-width':Math.max(2,r*.13),'stroke-linecap':'round'},g);
    const tab=['tor','kurven','spann','summe'].includes(m.k)&&/\d$/.test(lab);if(m.k==='ringe'&&key[0]==='l'){K.v=el('text',{y:4,'font-size':13,'text-anchor':'middle',style:'fill:#f7f7f2;pointer-events:none'},g);K.pt.remove();K.pt=null}else if(!tab)T(x,y+r+15,short(lab),z<30?10.5:11.5)}
  g._k={m,i};g.onpointerdown=e=>paramDown(e,m,i);g.ondblclick=e=>{if(z==='g'||z==='d'||z==='t')return;snap();setP(m,i,p[4])};g.oncontextmenu=e=>{e.preventDefault();assignMenu(e,m,i)};g.onpointerenter=e=>{if(!grab&&!drag)tip(e,lab+': '+p[6](m.p[i]))};g.onpointerleave=()=>{if(!grab)untip()}}
function paint(m,i){const K=ui[m.id]&&ui[m.id].k[i];if(!K)return;const p=K.p,v=m.p[i],n=clamp(norm(p,v),0,1);
  if(K.h){const y=K.h/2-n*K.h,z=p[2]<0?0:K.h/2;K.c.setAttribute('y',y-5);K.l.setAttribute('y',y-1);K.f.setAttribute('y',y);K.f.setAttribute('height',Math.max(0,K.h/2-y))}
  else if(K.b){K.a.setAttribute('fill',v&1?'#f0b81c':'#dbe4e0');K.b.setAttribute('fill',v&2?'#e8502e':'#dbe4e0')}
  else if(p[9]==='d'){const r=+p[0][1],st=+p[0].split('_')[1],len=m.p[64+r];K.a.setAttribute('fill',v>1?'#e8502e':v?'#f0b81c':'#dbe4e0');K.g.setAttribute('opacity',st<len?1:.25)}
  else if(K.n){K.c.setAttribute('cy',7-n*14);K.t.textContent={Filter:'Filt.',Both:'Both',Level:'Level',once:'1\u00d7',hold:'Hold',cycle:'Cycle','Low pass':'LP','Band pass':'BP','High pass':'HP'}[p[6](v)]||p[6](v)}
  else if(K.arc){const c=p[2]<0?clamp(norm(p,0),0,1):0,a=Math.min(c,n),b=Math.max(c,n);K.arc.setAttribute('d','M'+K.a(a,K.r)+'A'+K.r+' '+K.r+' 0 '+((b-a)*270>180?1:0)+' 1 '+K.a(b,K.r));if(K.pt)K.pt.setAttribute('transform','rotate('+(-135+270*n)+')');if(K.v){K.v.textContent=Math.round(v);if(m.k==='ringe'){const r=+p[0][1];for(let q=0;q<16;q++)if(ui[m.id].k[r*16+q])paint(m,r*16+q)}}}
  P.slots.forEach((s,k)=>{if(k<8&&s&&s[0]===m.id&&s[1]===i)macPaint(k)})}
const tip=(e,t)=>{const q=$('#tip');q.textContent=t;q.style.display='block';q.style.left=Math.min(innerWidth-q.offsetWidth-6,e.clientX+16)+'px';q.style.top=Math.max(4,e.clientY-36)+'px'},untip=()=>{$('#tip').style.display='none'};

// ---------- Regler
let grab=null;
function setP(m,i,v){const p=def(m).p[i];v=clamp(v,p[2],p[3]);if(p[5]==='i')v=Math.round(v);m.p[i]=+v.toFixed(5);paint(m,i);send({t:'set',m:m.id,p:i,v:m.p[i]});save()}
function paramDown(e,m,i){if(e.button)return;e.preventDefault();const p=def(m).p[i],z=p[9];snap();
  if(z==='g'){const r=e.currentTarget.getBoundingClientRect(),bit=e.clientY<r.top+r.height/2?1:2;setP(m,i,m.p[i]^bit);return}
  if(z==='t'){setP(m,i,m.p[i]>=p[3]?p[2]:m.p[i]+1);return}
  if(z==='d'){const v=(m.p[i]+1)%3;setP(m,i,v);tip(e,p[1]+': '+p[6](v));return}
  dragParam(e,m,i,typeof z==='string'?ui[m.id].k[i].h*zoom:190)}
function dragParam(e,m,i,len){const p=def(m).p[i];let n=norm(p,m.p[i]),y=e.clientY;grab={m,i};send({t:'grab',m:m.id,p:i,v:1});tip(e,p[1]+': '+p[6](m.p[i]));
  const mv=q=>{n=clamp(n+(y-q.clientY)/len*(q.shiftKey?.15:1),0,1);y=q.clientY;setP(m,i,denorm(p,n));tip(q,p[1]+': '+p[6](m.p[i]))},up=()=>{removeEventListener('pointermove',mv);removeEventListener('pointerup',up);removeEventListener('pointercancel',up);send({t:'grab',m:m.id,p:i,v:0});grab=null;untip()};addEventListener('pointermove',mv);addEventListener('pointerup',up);addEventListener('pointercancel',up)}
$('#view').addEventListener('wheel',e=>{if(e.ctrlKey||e.metaKey){e.preventDefault();zoomTo(zoom*Math.exp(-e.deltaY*.004),e.clientX,e.clientY)}},{passive:false});
function zoomTo(z,cx,cy){const v=$('#view'),r=v.getBoundingClientRect();cx=cx==null?r.left+r.width/2:cx;cy=cy==null?r.top+r.height/2:cy;z=clamp(z,.3,2);const f=z/zoom,x=v.scrollLeft+cx-r.left,y=v.scrollTop+cy-r.top;zoom=z;auto=false;size();v.scrollLeft=x*f-(cx-r.left);v.scrollTop=y*f-(cy-r.top)}

// ---------- Module verschieben
function moveMod(e,m){if(e.button)return;e.preventDefault();const b=ui[m.id].b,sx=e.clientX,sy=e.clientY,q=PX(m);let nx=m.x,ny=m.y,mvd=false;
  const mv=k=>{const dx=(k.clientX-sx)/zoom,dy=(k.clientY-sy)/zoom;if(!mvd&&Math.hypot(dx,dy)<5)return;mvd=true;b.classList.add('drag');b.style.left=q.x+dx+'px';b.style.top=q.y+dy+'px';nx=Math.max(0,q.x+dx);ny=clamp(Math.round((q.y+dy)/(H+14)),0,7)},
  up=()=>{removeEventListener('pointermove',mv);removeEventListener('pointerup',up);removeEventListener('pointercancel',up);if(!mvd)return;snap();m.x=Math.round(nx/10)*10;m.y=ny;settle(m);draw();push(true)};addEventListener('pointermove',mv);addEventListener('pointerup',up);addEventListener('pointercancel',up)}
function settle(m){const row=P.mods.filter(o=>o.y===m.y&&o!==m).sort((a,b)=>a.x-b.x),c=m.x+def(m).w/2,i=row.findIndex(o=>o.x+def(o).w/2>c);row.splice(i<0?row.length:i,0,m);let x=0;for(const o of row){if(o.x<x)o.x=x;x=o.x+def(o).w}}

// ---------- Kabel
let drag=null;const jp=(m,w,i)=>{const d=def(m)[w][i],q=PX(m);return[q.x+d[3],q.y+d[4]]};
const path=(a,b)=>{const d=Math.hypot(b[0]-a[0],b[1]-a[1]),s=Math.min(150,24+d*.2);return'M'+a[0]+' '+a[1]+'C'+(a[0]+(b[0]-a[0])*.18)+' '+(a[1]+s)+' '+(b[0]-(b[0]-a[0])*.18)+' '+(b[1]+s)+' '+b[0]+' '+b[1]};
function wire(a,b,c){const g=el('g',{},cab),d=path(a,b);el('path',{d,fill:'none',stroke:'#0b0f11','stroke-width':6.5,'stroke-linecap':'round',opacity:.55},g);el('path',{d,fill:'none',stroke:c,'stroke-width':4.2,'stroke-linecap':'round'},g);for(const p of[a,b]){el('circle',{cx:p[0],cy:p[1],r:7.5,fill:c,stroke:'#0b0f11','stroke-width':1.2},g);el('circle',{cx:p[0],cy:p[1],r:2.6,fill:'#0b0f11'},g)}return g}
function cables(){if(!cab)return;cab.textContent='';cab.setAttribute('opacity',Math.max(.12,+$('#op').value));P.cables.forEach(c=>{const a=mod(c[0]),b=mod(c[2]);if(!a||!b)return;const k=def(a).o[c[1]][2];wire(jp(a,'o',c[1]),jp(b,'i',c[3]),COL[k][(c[0]*3+c[1]+c[2])%3])})}
function jackDown(e){if(e.button)return;e.preventDefault();untip();let{m,w,i,k}=e.currentTarget._j,taken=null;
  if(w==='i'){const l=P.cables.filter(c=>c[2]===m&&c[3]===i);if(l.length){taken=l[l.length-1];snap();P.cables=P.cables.filter(c=>c!==taken);m=taken[0];w='o';i=taken[1];k=def(mod(m)).o[i][2]}}
  const from=jp(mod(m),w,i);drag={m,w,i,k};cables();const r=()=>rack.getBoundingClientRect();let g=null,hot=null,tgt=null;
  const mv=q=>{const b=r(),p=[(q.clientX-b.left)/zoom,(q.clientY-b.top)/zoom];if(g)g.remove();g=wire(from,p,COL[k][0]);tgt=null;let bd=20;for(const o of P.mods)def(o)[w==='o'?'i':'o'].forEach((j,x)=>{const t=jp(o,w==='o'?'i':'o',x),d=Math.hypot(t[0]-p[0],t[1]-p[1]);if(d<bd){bd=d;tgt=[o,x,j]}});if(hot){hot.remove();hot=null}if(tgt){const t=jp(tgt[0],w==='o'?'i':'o',tgt[1]);hot=el('circle',{cx:t[0],cy:t[1],r:13,fill:'none',stroke:'#fff','stroke-width':3},cab);tip(q,def(tgt[0]).n+' \u00b7 '+tgt[2][1])}else untip()};mv(e);
  const up=q=>{removeEventListener('pointermove',mv);removeEventListener('pointerup',up);removeEventListener('pointercancel',up);drag=null;untip();let ch=!!taken;if(tgt&&q.type==='pointerup'){const c=w==='o'?[m,i,tgt[0].id,tgt[1]]:[tgt[0].id,tgt[1],m,i];if(!P.cables.some(x=>x.join()===c.join())){if(!taken)snap();P.cables.push(c);ch=true}}cables();if(ch)push(true)};addEventListener('pointermove',mv);addEventListener('pointerup',up);addEventListener('pointercancel',up)}

// ---------- Zufall
function kern(){return measureCore||(measureCore=new Kern(new WebAssembly.Module(wasm()),24000))}
// Erzeugt so lange, bis ein Patch messbar klingt; der Pegel wird dabei angeglichen
function fresh(st,wild){for(let i=0;i<6;i++){const Q=generate(st,Math.floor(rnd()*4294967295),wild),bar=240/Q.bpm,[L,R]=kern().render(toText(Q),bar*3,24000),n=Math.floor(bar*24000),m=measure(L.subarray(n),R.subarray(n),24000);if(!usable(m,Q.soft))continue;const mx=Q.mods.find(o=>o.k==='summe');mx.p[36]=+clamp(mx.p[36]*Math.sqrt(TARGET/m.rms),.1,1).toFixed(4);return Q}return generate(st,Math.floor(rnd()*4294967295),0)}
function takeOver(Q,n){snap();const hs=host&&juce;if(hs)Q.bpm=P.bpm;P=Q;name=n;hs?0:bpmUi();draw(auto);push(false);if(!run)toggle(true);start()}
function random(){const b=$('#rand');takeOver(fresh(style,+$('#wild').value),'Random');b.blur()}
const SKIP={takt:1,summe:1,raster:1,tast:1,ringe:1,stufen:1,weiche:1};
function mutate(l,amt,all){for(const m of l){const d=def(m);if(!all&&SKIP[m.k])continue;d.p.forEach((p,i)=>{if(m.k==='summe'&&i>=32)return;if(/^(note|n\d|fein|f\d)$/.test(p[0])&&['komplex','doppel'].includes(m.k)||p[9]==='t'&&!all)return;
   if(p[5]==='i'){if(!all)return;if(p[9]==='d'){setQ(m,i,rnd()<.22?(rnd()<.4?2:1):0)}else if(p[9]==='g')setQ(m,i,rnd()<.4?1:0);else if(p[9]!=='t'&&rnd()<.4)setQ(m,i,denorm(p,rnd()));return}
   if(rnd()<.6)setQ(m,i,denorm(p,clamp(norm(p,m.p[i])+(rnd()+rnd()-1)*amt,0,1)))})}}
const setQ=(m,i,v)=>{m.p[i]=+v.toFixed(5);paint(m,i)};
function newRhythm(){snap();const Q=generate(style,Math.floor(rnd()*4294967295),0);for(const k of['ringe','stufen','weiche']){const a=P.mods.filter(m=>m.k===k),b=Q.mods.filter(m=>m.k===k);a.forEach((m,i)=>{if(!b.length)return;const s=b[i%b.length];m.p=s.p.slice()})}draw();push(true);say('New rhythm. Sound and cables stay.')}
function newSound(){snap();mutate(P.mods.filter(m=>['komplex','doppel','kurven','tor','reso','bank','schieber','zeit','feder','zufall'].includes(m.k)),.22);const q=P.mods.filter(m=>m.k==='kurven')[0];push(true);say('Sound changed. Rhythm and cables stay.')}
function newCables(){const src=[],dst=[];for(const m of P.mods){def(m).o.forEach((o,i)=>{if(o[2]==='c'&&['zufall','kurven','stufen','spann'].includes(m.k))src.push([m,i])});def(m).i.forEach((j,i)=>{if(j[2]==='c'&&['komplex','reso','bank','schieber','zeit'].includes(m.k)&&j[0]!=='ton'&&!P.cables.some(c=>c[2]===m.id&&c[3]===i))dst.push([m,i,j[0]])})}
  if(!src.length||!dst.length){say('No free voltage input left. Unplug a cable or add a module.');return}snap();const n=1+Math.round(+$('#wild').value*3);let c=0;for(let i=0;i<n&&dst.length;i++){const s=src[Math.floor(rnd()*src.length)],d=dst.splice(Math.floor(rnd()*dst.length),1)[0];if(s[0]===d[0])continue;P.cables.push([s[0].id,s[1],d[0].id,d[1]]);const a={fmi:'fmcv',fi:'foldcv',c0:'c0',c1:'c1',cvi:'cv',cv:'kipp'}[d[2]],x=def(d[0]).pi[a];if(x!=null)setQ(d[0],x,(rnd()<.3&&def(d[0]).p[x][2]<0?-1:1)*(.15+rnd()*.35));c++}cables();push(true);say(c===1?'1 cable patched.':c+' cables patched.')}

// ---------- Presets
function preset(st,i,quiet){const b=BANK[st];i=(i+b.length)%b.length;const[n,s,w,v]=b[i],Q=generate(st,s,w);Q.mods.find(m=>m.k==='summe').p[36]=v;if(P&&!quiet)snap();const hb=host&&juce&&P?P.bpm:0;P=Q;if(hb)P.bpm=hb;style=st;cur=i;name=n;draw(auto);push(false)}
function first(){preset('house',0,true)}
function head(){$('#genre').value=style;const s=$('#preset');s.textContent='';const opt=(v,t,p)=>{const o=document.createElement('option');o.value=v;o.textContent=t;p.appendChild(o)};const own=BANK[style][cur]&&BANK[style][cur][0]===name;if(!own)opt('x',name||'Custom rack',s);BANK[style].forEach((b,i)=>opt('b'+i,b[0],s));if(user.length){const g=document.createElement('optgroup');g.label='My racks';s.appendChild(g);user.forEach((u,i)=>opt('u'+i,u.n,g))}s.value=own?'b'+cur:'x';bpmUi();playUi();hb()}
const bpmUi=()=>{if(document.activeElement!==$('#bpm'))$('#bpm').value=+P.bpm.toFixed(1)};
const playUi=()=>{const b=$('#play');b.classList.toggle('on',run);b.setAttribute('aria-pressed',run);b.innerHTML=run?'<svg width="14" height="14"><path d="M0 0h14v14H0z"/></svg>':'<svg width="15" height="16"><path d="M1 0l14 8-14 8z"/></svg>'};
function toggle(v){run=v==null?!run:v;playUi();const go=()=>send({t:'run',v:run?1:0});if(!juce&&!node)start();else{start();go()}}
for(const[l,f]of[['Classics',k=>!GENRES[k]],['House',k=>/^(deephouse|proghouse|afro|amapiano|acid|garage)$/.test(k)],['Techno and trance',k=>/^(minimal|trance|psytrance|hardtechno|hardcore|industrial)$/.test(k)],['Breaks and bass',k=>/^(electro|breaks|dnb|jungle|dubstep)$/.test(k)],['Slow and odd',k=>/^(downtempo|ambient|idm|synthwave)$/.test(k)]]){const g=document.createElement('optgroup');g.label=l;for(const k of Object.keys(STYLES).filter(f)){const o=document.createElement('option');o.value=k;o.textContent=STYLES[k];g.appendChild(o)}$('#genre').appendChild(g)}
$('#genre').onchange=e=>{preset(e.target.value,0);if(!run)toggle(true);e.target.blur()};
$('#preset').onchange=e=>{const v=e.target.value,i=+v.slice(1);if(v[0]==='b')preset(style,i);else if(v[0]==='u'){const Q=fromText(user[i].s);if(Q){snap();P=Q;name=user[i].n;draw(auto);push(false)}}e.target.blur()};
$('#prev').onclick=()=>preset(style,cur-1);$('#next').onclick=()=>preset(style,cur+1);$('#play').onclick=()=>toggle();$('#rand').onclick=random;$('#rR').onclick=newRhythm;$('#rK').onclick=newSound;$('#rC').onclick=newCables;$('#undo').onclick=()=>travel(hist,redo);$('#redo').onclick=()=>travel(redo,hist);
$('#snd').onclick=soundMenu;$('#op').oninput=cables;$('#fit').onclick=fitZoom;$('#zi').onclick=()=>zoomTo(zoom*1.25);$('#zo').onclick=()=>zoomTo(zoom/1.25);
$('#bpm').onchange=e=>{const v=parseFloat(e.target.value.replace(',','.'));if(v>=40&&v<=220){snap();P.bpm=v;send({t:'bpm',v});save()}e.target.blur();bpmUi()};
if($('#start'))$('#start').onclick=()=>{run=true;playUi();start()};
addEventListener('resize',()=>{if(auto)fitZoom()});
addEventListener('keydown',e=>{if(/INPUT|SELECT/.test(e.target.tagName)&&e.target.type!=='range')return;const k=e.key.toLowerCase();if(k===' '){e.preventDefault();toggle()}else if((e.metaKey||e.ctrlKey)&&k==='z'){e.preventDefault();e.shiftKey?travel(redo,hist):travel(hist,redo)}else if(k==='r'&&!e.metaKey&&!e.ctrlKey)random();else if(k==='escape')menu()});

// ---------- Makros unten: die ersten acht DAW-Regler
function macros(){const h=$('#macs');h.textContent='';for(let k=0;k<8;k++){const s=P.slots[k];if(!s||!mod(s[0]))continue;const m=mod(s[0]),p=def(m).p[s[1]],d=document.createElement('div');d.className='mac';d.dataset.k=k;d.innerHTML='<svg width="34" height="34" viewBox="-17 -17 34 34"><circle r="13" fill="#0e1315"/><path fill="none" stroke="#e8502e" stroke-width="3"/><line y1="-3" y2="-11" stroke="#fff" stroke-width="2.4" stroke-linecap="round"/></svg><div><b></b><span></span></div>';d.querySelector('b').textContent=macName(k);d.onpointerdown=e=>{e.preventDefault();snap();dragParam(e,m,s[1],190)};d.oncontextmenu=e=>{e.preventDefault();assignMenu(e,m,s[1])};h.appendChild(d);macPaint(k)}}
const DEF=[['summe','l0'],['komplex','fold'],['tor','d1'],['summe','l2'],['reso','f0'],['zeit','fb'],['summe','r2'],['summe','sat']],macName=k=>{const s=P.slots[k],d=def(mod(s[0])),q=d.p[s[1]];return d.k===DEF[k][0]&&q[0]===DEF[k][1]?SLOTS[k]:q[1]};
function macPaint(k){const d=document.querySelector('.mac[data-k="'+k+'"]'),s=P.slots[k];if(!d||!s)return;const m=mod(s[0]);if(!m)return;const p=def(m).p[s[1]],n=clamp(norm(p,m.p[s[1]]),0,1),a=x=>{const t=(-225+270*x)*Math.PI/180;return(Math.cos(t)*15).toFixed(1)+' '+(Math.sin(t)*15).toFixed(1)};d.querySelector('path').setAttribute('d','M'+a(0)+'A15 15 0 '+(n*270>180?1:0)+' 1 '+a(n));d.querySelector('line').setAttribute('transform','rotate('+(-135+270*n)+')');d.querySelector('span').textContent=p[6](m.p[s[1]])}

// ---------- Menues
function menu(x,y,items){const m=$('#menu');m.style.display='none';if(!items)return;m.textContent='';for(const it of items){if(typeof it==='string'){const i=document.createElement('i');i.textContent=it;m.appendChild(i);continue}const b=document.createElement('button');b.textContent=it[0];if(it[2]){const s=document.createElement('small');s.textContent=it[2];b.appendChild(s)}b.onclick=()=>{menu();it[1]()};m.appendChild(b)}m.style.display='block';m.style.left=clamp(x,4,innerWidth-m.offsetWidth-4)+'px';m.style.top=clamp(y,4,Math.max(4,innerHeight-m.offsetHeight-4))+'px'}
addEventListener('pointerdown',e=>{if(!e.target.closest('#menu')&&!e.target.closest('#file')&&!e.target.closest('#snd')&&!e.target.closest('#addm'))menu()});
function assignMenu(e,m,i){const p=def(m).p[i],at=P.slots.findIndex(s=>s&&s[0]===m.id&&s[1]===i),L=[p[1]+(at>=0?' is on macro '+(at+1):''),['Reset to default',()=>{snap();setP(m,i,p[4])}]];if(at>=0)L.push(['Remove from macro',()=>{snap();P.slots[at]=null;macros();push(true)}]);L.push('Assign to DAW macro (1 to 8 are shown below)');for(let k=0;k<32;k++){const s=P.slots[k],n=s&&mod(s[0])?def(mod(s[0])).p[s[1]][1]:'free';L.push(['Macro '+(k+1)+' \u00b7 '+n,()=>{snap();if(at>=0)P.slots[at]=null;P.slots[k]=[m.id,i];macros();push(true)}])}menu(e.clientX,e.clientY,L)}
$('#addm').onclick=e=>{const r=e.target.getBoundingClientRect();if(P.mods.length>=64){say('A rack holds up to 64 modules.');return}menu(r.left,r.bottom+4,M.map(d=>[d.n,()=>{snap();const m={id:Math.max(0,...P.mods.map(o=>o.id))+1,k:d.k,x:0,y:0,p:d.p.map(p=>p[4])};let best=null;const rows=Math.max(...P.mods.map(o=>o.y),0);for(let y=0;y<=rows;y++){const x=Math.max(0,...P.mods.filter(o=>o.y===y).map(o=>o.x+def(o).w));if(!best||x<best[0])best=[x,y]}if(best[0]+d.w>RackW+60)best=[0,rows+1];m.x=best[0];m.y=best[1];P.mods.push(m);draw(auto);push(true);say(d.n+' added. Drag from jack to jack to patch it.')},d.sub]))};
$('#file').onclick=e=>{const r=e.target.getBoundingClientRect(),L=[['Save rack',ask,'Appears in the preset list under My racks'],['Empty rack',()=>{snap();P={bpm:P.bpm,mods:[],cables:[],slots:[]};['takt','komplex','tor','summe'].forEach((k,i)=>P.mods.push({id:i+1,k,x:0,y:0,p:M.by[k].p.map(p=>p[4])}));layout(P.mods);name='Empty rack';draw(auto);push(false)},'Four modules, no cables'],['Export 8 bars as WAV',wav]];if(!juce)L.push(['Save to file',()=>down(new Blob([toText(P)],{type:'text/plain'}),(name||'Rack')+'.kabelbaum')],['Open file',open]);if(user.length){L.push('Delete from My racks');user.forEach((u,i)=>L.push([u.n,()=>{user.splice(i,1);saveUser();head()}]))}menu(r.left,r.bottom+4,L)};
function ask(){const m=$('#menu');m.textContent='';const i=document.createElement('i');i.textContent='Name';const f=document.createElement('input');f.value=name;f.maxLength=40;f.style.cssText='width:190px;height:32px;margin:4px 8px;padding:0 6px;background:#1b2226;border:1px solid var(--line);border-radius:3px';const b=document.createElement('button');b.textContent='Save rack';const ok=()=>{const n=f.value.trim();if(!n)return;user=user.filter(u=>u.n!==n);user.push({n,s:toText(P)});name=n;menu();saveUser();head();push(true);say(n+' is now under My racks.')};b.onclick=ok;f.onkeydown=e=>{e.stopPropagation();if(e.key==='Enter')ok()};m.append(i,f,b);m.style.display='block';f.focus();f.select()}
const down=(b,n)=>{const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=n.replace(/[^\w\u00c0-\u017f .-]/g,'');a.click();setTimeout(()=>URL.revokeObjectURL(a.href),4000)};
function open(){const f=document.createElement('input');f.type='file';f.onchange=async()=>{const Q=fromText((await f.files[0].text()).trim());if(!Q||!Q.mods.length){say('This is not a KABELBAUM file.');return}snap();P=Q;name=f.files[0].name.replace(/\.\w+$/,'');draw(auto);push(false)};f.click()}
function wav(){if(juce){send({t:'wav',s:toText(P),n:encodeURIComponent(name||'Rack')});say('Rendering WAV \u2026');return}say('Rendering WAV \u2026');setTimeout(()=>{const sr=44100,k=new Kern(new WebAssembly.Module(wasm()),sr),bar=240/P.bpm,[L,R]=k.render(toText(P),bar*16+.1,sr),a=Math.round(bar*8*sr),n=Math.round(bar*8*sr),d=new DataView(new ArrayBuffer(44+n*4)),s=(o,t)=>{for(let i=0;i<t.length;i++)d.setUint8(o+i,t.charCodeAt(i))};s(0,'RIFF');d.setUint32(4,36+n*4,true);s(8,'WAVEfmt ');d.setUint32(16,16,true);d.setUint16(20,1,true);d.setUint16(22,2,true);d.setUint32(24,sr,true);d.setUint32(28,sr*4,true);d.setUint16(32,4,true);d.setUint16(34,16,true);s(36,'data');d.setUint32(40,n*4,true);for(let i=0;i<n;i++){d.setInt16(44+i*4,clamp(L[a+i]||0,-1,1)*32767,true);d.setInt16(46+i*4,clamp(R[a+i]||0,-1,1)*32767,true)}down(new Blob([d.buffer],{type:'audio/wav'}),(name||'Rack')+' '+Math.round(P.bpm)+' BPM.wav');say('WAV is ready.')},30)}

// ---------- Anzeigen
let last={},lvl=0;
function meters(a){window.kbPeak=a[1];lvl=Math.max(a[1],lvl*.85);$('#lvl i').style.width=Math.min(100,lvl*100).toFixed(0)+'%';for(let i=2;i+4<a.length;i+=5){const id=a[i],u=ui[id];if(!u)continue;const m=mod(id);if(!m)continue;const v=a.slice(i+1,i+5);
  if(m.k==='ringe'){for(let r=0;r<4;r++){const c=r*16+(v[r]|0),o=last[id+'r'+r];if(o!==c){if(o!=null&&u.k[o])u.k[o].a.classList.remove('hot');if(run&&u.k[c])u.k[c].a.classList.add('hot');last[id+'r'+r]=c}}}
  else if(m.k==='stufen'){const c=37+(v[0]|0),o=last[id];if(o!==c){if(o!=null&&u.k[o])[u.k[o].a,u.k[o].b].forEach(x=>x.classList.remove('hot'));if(run&&u.k[c])[u.k[c].a,u.k[c].b].forEach(x=>x.classList.add('hot'));last[id]=c}}
  else{const pos={tor:[38,52],kurven:[34,46],spann:[30,40]}[m.k];const s=u.b.querySelector('svg');if(pos){if(!u.led.length)for(let q=0;q<4;q++)u.led.push(el('circle',{cx:pos[0]+q*pos[1]+12,cy:53+(m.k==='spann'?4:0),r:4,fill:'#e8502e',stroke:'#5b6a69'},s));for(let q=0;q<4;q++)u.led[q].setAttribute('fill-opacity',clamp(v[q],0,1).toFixed(2))}
   else if(m.k==='summe'){if(!u.led.length){el('rect',{x:400,y:282,width:80,height:8,rx:2,fill:'#20282b'},s);u.led.push(el('rect',{x:400,y:282,height:8,rx:2,width:0,fill:'#f0b81c'},s))}u.led[0].setAttribute('width',(80*clamp(v[0],0,1)).toFixed(0));u.led[0].setAttribute('fill',v[0]>.95?'#e8502e':'#f0b81c')}
   else if(['takt','zufall','weiche'].includes(m.k)){if(!u.led.length)u.led.push(el('circle',{cx:def(m).w-14,cy:def(m).w<230?48:48,r:4.5,fill:'#f0b81c',stroke:'#5b6a69'},s));u.led[0].setAttribute('fill-opacity',clamp(v[0],0,1).toFixed(2))}}}}

// ---------- Start
const refit=()=>{if(auto&&P)fitZoom()};if(document.fonts)document.fonts.ready.then(refit);requestAnimationFrame(refit);setTimeout(refit,400);
if(juce){first0();send({t:'ready'})}else{try{user=JSON.parse(localStorage.getItem('kabelbaum-eigene')||'[]').filter(x=>x&&x.n&&x.s)}catch(_){user=[]}let ok=false;try{const j=JSON.parse(localStorage.getItem('kabelbaum')||'null');if(j){const Q=fromText(j.s),i=JSON.parse(j.i);if(Q&&Q.mods.length){P=Q;style=STYLES[i.style]?i.style:'house';name=i.name||'';cur=i.cur|0;ok=true;draw(true)}}}catch(_){}if(!ok){auto=true;first()}}
function first0(){const s=send;send=()=>{};first();send=s}
