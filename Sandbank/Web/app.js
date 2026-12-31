// SANDBANK - Oberflaeche. Laeuft im Browser (AudioWorklet) und im Plugin (JUCE-WebView).
{
const $=q=>document.querySelector(q),$$=q=>[...document.querySelectorAll(q)],mk=(t,c,p,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!=null)e.textContent=x;if(p)p.appendChild(e);return e},clamp=(v,a,b)=>Math.min(b,Math.max(a,v));
const juce=window.__JUCE__&&window.__JUCE__.backend,emit=o=>juce.emitEvent('ui',o),{T,S,TL,NA,TA,PL}=Gen;
const bytes=Uint8Array.from(atob(WASM),c=>c.charCodeAt(0)),hex=a=>Array.from(a,x=>x.toString(16).padStart(2,'0')).join(''),unhex=s=>Uint8Array.from(s.match(/../g)||[],x=>parseInt(x,16));
const store={get(k,d){try{const v=JSON.parse(localStorage.getItem('sandbank-'+k));return v??d}catch(_){return d}},set(k,v){try{localStorage.setItem('sandbank-'+k,JSON.stringify(v));return true}catch(_){return false}}};
let sayT;const say=t=>{const e=$('#say');e.textContent=t;e.classList.add('on');clearTimeout(sayT);sayT=setTimeout(()=>e.classList.remove('on'),2800)};
const ink='#10222f',mag='#b3106c',deep='#12506f',land='#f3d583',paper='#fffdf5',shoal='#abd9e8',shoal2='#86c3d8';
const hz=['70','130','240','350','500','700','1k','1.4k','2k','2.8k','3.9k','5.6k+'],NN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'],nname=n=>NN[((n%12)+12)%12]+(Math.floor(n/12)-2),rates=['1/4','1/8','1/8 T','1/16','1/16 T','1/32','1/8 D'],shapes=['Fall','Triangle','Rise','Pulse','Steps','Smooth'];

async function boot(){
const mod=await WebAssembly.compile(bytes),K=new Kern(mod,48000),{par:P,waves,types}=K.desc(),N=P.length,ix={},ids=P.map((p,i)=>(ix[p.id]=i,p.id));
let V=P.map(p=>p.def),PT=Gen.blank(),cur={c:'Filter Grooves',k:0,name:''},playing=false,M=new Float32Array(172),undo=[],ext=0;
const keep=['bpm','tune','volume','follow'].map(k=>ix[k]);
let user=store.get('user',[]),favs=new Set(store.get('favs',[]));if(!Array.isArray(user))user=[];

// ---------- Klang im Browser
let ctx,node,send=()=>{},alive=false,src;
const on=(k,m)=>{if(m.set)k.set(m.set[0],m.set[1]);if(m.all)k.all(m.all);if(m.pat)k.pat(m.pat);if(m.put)k.x.put(m.put[0],m.put[1]);if(m.play!=null)k.x.play(m.play);if(m.note)k.x.note(m.note[0],m.note[1]);if(m.bend!=null)k.x.bendTo(m.bend);if(m.wheel!=null)k.x.wheelTo(m.wheel)};
const PROC="registerProcessor('sandbank',class extends AudioWorkletProcessor{constructor(o){super();this.k=new Kern(new WebAssembly.Module(o.processorOptions.b),sampleRate);this.n=0;this.port.onmessage=e=>on(this.k,e.data)}process(i,o){const L=o[0][0],R=o[0][1]||L,a=i[0]&&i[0][0];this.k.run(L,R,L.length,a,a&&i[0][1]);if((this.n+=L.length)>1400){this.n=0;this.port.postMessage(this.k.meters())}return true}});";
const fail=e=>{console.warn(e);say('Audio could not start in this browser.')},feed=()=>{send({all:V,pat:PT});if(playing)send({play:1})};
async function useScript(){if(node)try{node.disconnect()}catch(_){}const k=new Kern(mod,ctx.sampleRate),n=node=ctx.createScriptProcessor(1024,2,2);let c=0;n.onaudioprocess=e=>{const I=e.inputBuffer,O=e.outputBuffer;for(let i=0;i<1024;i+=512)k.run(O.getChannelData(0).subarray(i,i+512),O.getChannelData(1).subarray(i,i+512),512,src?I.getChannelData(0).subarray(i,i+512):null,src?I.getChannelData(1).subarray(i,i+512):null);alive=true;if(++c%2)M=k.meters()};send=m=>on(k,m);n.connect(ctx.destination);if(src)src.connect(n);feed()}
let starting;function audio(){if(juce)return Promise.resolve();if(ctx){if(ctx.state!=='running')ctx.resume();return starting}
 ctx=new(window.AudioContext||window.webkitAudioContext)({latencyHint:'interactive'});ctx.resume();try{if(navigator.audioSession)navigator.audioSession.type='playback'}catch(_){}
 return starting=(async()=>{try{if(!ctx.audioWorklet)throw 0;const code='const Kern='+Kern.toString()+';const on='+on.toString()+';'+PROC,add=u=>Promise.race([ctx.audioWorklet.addModule(u),new Promise((_,n)=>setTimeout(()=>n(Error('timeout')),3000))]);try{await add(URL.createObjectURL(new Blob([code],{type:'text/javascript'})))}catch(_){await add('data:text/javascript;base64,'+btoa(code))}
  const nd=node=new AudioWorkletNode(ctx,'sandbank',{numberOfInputs:1,outputChannelCount:[2],processorOptions:{b:bytes}});let sw=false;const swap=()=>{if(!sw){sw=true;useScript().catch(fail)}};nd.onprocessorerror=swap;nd.port.onmessage=e=>{if(!sw){alive=true;M=e.data}};send=m=>nd.port.postMessage(m);nd.connect(ctx.destination);if(src)src.connect(nd);feed();setTimeout(()=>{if(!alive&&ctx.state==='running')swap()},2500)
 }catch(e){await useScript().catch(fail)}})()}

// ---------- Zustand
const setV=(i,v,quiet)=>{const p=P[i];v=clamp(v,p.lo,p.hi);if(p.kind>1)v=Math.round(v);V[i]=v;if(juce)emit({t:'set',i,v});else send({set:[i,v]});if(!quiet)show(i)};
const putP=(i,v)=>{if(PT[i]===v)return;PT[i]=v;if(juce)emit({t:'put',i,v});else send({put:[i,v]})};
const push=()=>{undo.push({V:V.slice(),PT:PT.slice(),cur:{...cur}});if(undo.length>60)undo.shift();$('#undo').disabled=false};
function info(){if(juce)emit({t:'info',s:JSON.stringify({name:cur.name,c:cur.c,k:cur.k})});const n=cur.c==='User'?user.length:(BANK[cur.c]||[]).length;$('#pn b').textContent=cur.name;$('#pn span').textContent=cur.k<0?cur.c+' (random)':`${cur.c} ${cur.k+1} / ${n}`;const f=favs.has(cur.name);$('#fav').innerHTML=f?'&#9733;':'&#9734;';$('#fav').setAttribute('aria-pressed',f)}
function sendAll(){if(juce){emit({t:'all',v:V,p:hex(PT)})}else send({all:V,pat:PT});showAll();info()}
function loadObj(o,level){const nv=ids.map((id,i)=>keep.includes(i)?V[i]:id==='level'?level:o.v[id]??P[i].def);V=nv.map((x,i)=>clamp(x,P[i].lo,P[i].hi));PT=Uint8Array.from(o.pat);edit=-1;sendAll()}
function load(c,k,first){if(!first)push();if(c==='User'){const u=user[k];if(!u)return;cur={c,k,name:u.n};const v={};ids.forEach(id=>{if(u.v[id]!=null)v[id]=u.v[id]});loadObj({v,pat:unhex(u.p)},u.v.level??.5)}else{const b=BANK[c][k];cur={c,k,name:b[2]};loadObj(Gen.make(P,c,b[0]),b[1]/1000)}}
const flat=()=>Gen.cats.flatMap(c=>BANK[c].map((_,k)=>[c,k])).concat(user.map((_,k)=>['User',k]));
function hop(d){const f=flat();let i=f.findIndex(x=>x[0]===cur.c&&x[1]===cur.k);if(i<0)i=f.findIndex(x=>x[0]===cur.c)-(d>0?1:0);const x=f[(i+d+f.length)%f.length];load(...x)}
let rcat=null;function fresh(c){for(let t=0;t<6;t++){const s=1e5+Math.floor(Math.random()*1e8),o=Gen.make(P,c,s),m=Gen.measure(K,ids,o,1.2);if(m.key>.012&&m.play>.012||t===5)return[o,Gen.levelFor(m),Gen.name(c,Math.floor(Math.random()*196))]}}
function random(){push();const c=rcat||Gen.cats[Math.floor(Math.random()*Gen.cats.length)],[o,l,n]=fresh(c);cur={c,k:-1,name:n};loadObj(o,l)}
const secIds=s=>P.map((p,i)=>i).filter(i=>P[i].sec===s||(s==='osc'&&P[i].sec==='mix'&&P[i].id!=='input'));
function dice(s){push();const c=Gen.cats.includes(cur.c)?cur.c:Gen.cats[Math.floor(Math.random()*16)],o=Gen.make(P,s==='arp'?'Arps':Math.random()<.35?Gen.cats[Math.floor(Math.random()*16)]:c,1e5+Math.floor(Math.random()*1e8));for(const i of secIds(s))if(!(s==='seq'&&['keyrun','notes'].includes(ids[i]))&&ids[i]!=='mix')V[i]=clamp(o.v[ids[i]],P[i].lo,P[i].hi);if(s==='arp'&&V[ix.arp]<1)V[ix.arp]=1;if(s==='seq')PT=Uint8Array.from(o.pat);if(s==='bank'&&V[ix.mix]>.02)V[ix.mix]=Math.random();const ob={v:{},pat:PT};ids.forEach((id,i)=>ob.v[id]=V[i]);const m=Gen.measure(K,ids,ob,1.2);if(Math.max(m.key,m.play)>.004)V[ix.level]=Gen.levelFor(m);sendAll();say('New '+s.replace('osc','oscillator').replace('env','envelope').replace('bank','filter bank').replace('seq','steps').replace('fx','effects').replace('lfo','LFO ').replace('arp','arpeggio'))}

// ---------- Regler
const toN=(p,v)=>p.kind===1?Math.log(v/p.lo)/Math.log(p.hi/p.lo):(v-p.lo)/(p.hi-p.lo),toV=(p,n)=>{n=clamp(n,0,1);return p.kind===1?p.lo*Math.pow(p.hi/p.lo,n):p.lo+(p.hi-p.lo)*n};
function fmt(i,v=V[i]){const p=P[i];if(p.id==='wave')return waves[v];if(p.id==='type'){const a=Math.floor(v),f=v-a;return f<.12?types[a]:f>.88?types[a+1]:`${types[a].split(' ').pop()} / ${types[a+1].split(' ').pop()}`.toLowerCase().replace(/^./,x=>x.toUpperCase())}if(p.id==='mix')return v<.03?'Filter only':v>.97?'Steps only':Math.round(v*100)+' % steps';if(/^l\dshape$/.test(p.id)){const a=Math.floor(v),f=v-a;return f<.15?shapes[a]:f>.85?shapes[a+1]:shapes[a]+' +'}
 if(/^l\drate$/.test(p.id)&&V[ix[p.id.slice(0,2)+'sync']]>0)return'Synced';if(p.kind===3)return p.opt.split('|')[v];if(p.opt==='%')return Math.round(v*100)+' %';if(p.opt==='s')return v<1?(v<.01?(v*1000).toFixed(1):Math.round(v*1000))+' ms':v.toFixed(2)+' s';if(p.opt==='Hz')return v.toFixed(v<10?2:1)+' Hz';if(p.opt==='BPM')return(ext&&V[ix.follow]?ext:v).toFixed(0)+' BPM';return(p.lo<0&&v>0?'+':'')+Math.round(v)+(p.opt?' '+p.opt:'')}
const ui={},pol=(a,r)=>[32+r*Math.sin(a),32-r*Math.cos(a)],arc=(a,b,r)=>{if(b<a)[a,b]=[b,a];const[x,y]=pol(a,r),[u,w]=pol(b,r);return`M${x.toFixed(2)} ${y.toFixed(2)}A${r} ${r} 0 ${b-a>Math.PI?1:0} 1 ${u.toFixed(2)} ${w.toFixed(2)}`},A0=-2.35,A1=2.35;
function drag(e,i,o={}){let y=0,x=0,n=0;const p=P[i],step=d=>setV(i,toV(p,toN(p,V[i])+d));
 e.addEventListener('pointerdown',v=>{if(v.button)return;push();e.setPointerCapture(v.pointerId);y=v.clientY;x=v.clientX;n=toN(p,V[i]);if(juce)emit({t:'grab',i,v:1});e.focus({preventScroll:true})});
 e.addEventListener('pointermove',v=>{if(!e.hasPointerCapture(v.pointerId))return;const d=((y-v.clientY)+(v.clientX-x)*.6)/(v.shiftKey?900:p.kind===2&&p.hi-p.lo<9?110:190);y=v.clientY;x=v.clientX;n=clamp(n+d,0,1);const z=toV(p,n);if(z!==V[i])setV(i,z)});
 const end=()=>{if(juce)emit({t:'grab',i,v:0})};e.addEventListener('pointerup',end);e.addEventListener('pointercancel',end);e.addEventListener('dblclick',()=>setV(i,p.def));
 e.addEventListener('keydown',v=>{const u={ArrowUp:1,ArrowRight:1,ArrowDown:-1,ArrowLeft:-1}[v.key];if(u){v.preventDefault();v.stopPropagation();p.kind>1?setV(i,V[i]+u):step(u*(v.shiftKey?.002:.02))}});
 e.addEventListener('wheel',v=>{if(document.activeElement!==e)return;v.preventDefault();p.kind>1?setV(i,V[i]-Math.sign(v.deltaY)):step(-Math.sign(v.deltaY)*.015)},{passive:false})}
function knob(id,box,cls){const i=ix[id],p=P[i],e=mk('div','knob '+(cls||''),box);e.tabIndex=0;e.dataset.id=id;e.setAttribute('role','slider');e.setAttribute('aria-label',p.name);e.setAttribute('aria-valuemin',p.lo);e.setAttribute('aria-valuemax',p.hi);e.innerHTML=`<svg viewBox="0 0 64 64"><path d="${arc(A0,A1,27)}" fill="none" stroke="${shoal2}" stroke-width="6"/><path class="v" fill="none" stroke="${mag}" stroke-width="6"/><circle cx="32" cy="32" r="19" fill="${paper}" stroke="${ink}" stroke-width="2"/><path class="h" stroke="${ink}" stroke-width="4"/></svg><b></b><span></span>`;e.querySelector('b').textContent=p.name;const v=e.querySelector('.v'),h=e.querySelector('.h'),s=e.querySelector('span'),bi=p.lo<0;
 ui[i]=()=>{const a=A0+toN(p,V[i])*(A1-A0),[x,y]=pol(a,6),[u,w]=pol(a,17);v.setAttribute('d',arc(bi?0:A0,a+.001,27));h.setAttribute('d',`M${x} ${y}L${u} ${w}`);const f=fmt(i);if(s.textContent!==f){s.textContent=f;e.setAttribute('aria-valuetext',f);e.setAttribute('aria-valuenow',V[i])}};drag(e,i)}
function pick(id,box,opts){const i=ix[id],p=P[i],l=mk('label','pick',box,p.name),s=mk('select','',l);s.id='p-'+id;(opts||p.opt.split('|')).forEach((o,k)=>{const q=mk('option','',s,o);q.value=k});s.onchange=()=>{push();setV(i,+s.value);if(/sync$/.test(id))show(ix[id.slice(0,2)+'rate'])};ui[i]=()=>s.value=V[i]}
const show=i=>{if(ui[i])ui[i]();if(ids[i]==='bpm'||ids[i]==='follow')tempo()},showAll=()=>{for(const i in ui)ui[i]();tempo();track();pages();noteBar()};
const box=(s,k)=>$(`#${s} ${k}`);
knob('bpm',$('#master'));knob('tune',$('#master'));
{const b=mk('div','knobs',$('#bk'));for(const k of['cut','type'])knob(k,b,'big');for(const k of['mix','reso','spread','volume'])knob(k,b)}
pick('wave',box('osc','.picks'),waves);pick('voice',box('osc','.picks'));pick('scale',box('osc','.picks'));pick('root',box('osc','.picks'));
for(const k of['color','oct','fine','detune','glide'])knob(k,$('#osc>.knobs'));for(const k of['oscl','noise','noised','input'])knob(k,$('#mix .knobs'));
for(const k of['att','dec','sus','rel','velo','ecut','ecolor'])knob(k,box('env','.knobs'));
for(const n of['1','2']){const b='lfo'+n;for(const k of['sync','retrig','one'])pick('l'+n+k,box(b,'.picks'));for(const k of['shape','rate','pitch','color','cut','amp'])knob('l'+n+k,box(b,'.knobs'))}
for(const k of['notes','keyrun'])pick(k,$('#seq>.picks'));for(const k of['swing','gate','ta','tr','rnd','chance'])knob(k,$('#seq>.knobs'));
for(const k of['arp','arate','hold'])pick(k,box('arp','.picks'));for(const k of['aoct','agate'])knob(k,box('arp','.knobs'));
pick('dtime',box('fx','.picks'));for(const k of['drive','chorus','delay','dfb','verb','size','level'])knob(k,box('fx','.knobs'));
$$('.dice').forEach(b=>{b.innerHTML=`<svg viewBox="0 0 20 20" fill="none" stroke="${ink}" stroke-width="2"><rect x="2" y="2" width="16" height="16" rx="3"/><path d="M6.5 6.5h.1M10 10h.1M13.5 13.5h.1" stroke-width="3" stroke-linecap="round"/></svg>`;b.onclick=()=>dice(b.dataset.dice)});
function tempo(){$('#host').setAttribute('aria-pressed',V[ix.follow]>0)}

// ---------- Zeichnen
const cv=id=>{const c=$(id),g=c.getContext('2d');return()=>{const r=Math.min(3,devicePixelRatio||1),w=c.clientWidth,h=c.clientHeight;if(c.width!==Math.round(w*r)||c.height!==Math.round(h*r)){c.width=Math.round(w*r);c.height=Math.round(h*r)}g.setTransform(r,0,0,r,0,0);return[g,w,h]}};
const bC=cv('#bc'),wC=cv('#wc'),eC=cv('#ec'),lC=[cv('#l1c'),cv('#l2c')],gC=cv('#gc'),font=(g,s,b)=>g.font=`${b?700:500} ${s}px Asap,sans-serif`;
const hist=[new Float32Array(12),new Float32Array(12)],TOP=40,BOT=26;
const sig=x=>1/(1+Math.exp(-x*2.6)),bell=(z,w)=>Math.exp(-(z*z)/(w*w)),form=(t,i,x)=>{const d=i-x;switch(t){case 0:return sig(d+.5);case 1:return bell(d,.6);case 2:return bell(d,1.3);case 3:return bell(d,2.5);case 4:return 1-bell(d,1.5);case 5:return Math.max(sig(x*.35-i),bell(d,.9));case 6:return Math.max(sig(x-2.6-i),sig(i-x-2.6));default:return sig(.5-d)}};
function drawBank(){const[g,w,h]=bC(),H=h-TOP-BOT,cw=w/12,yy=v=>TOP+H*(1-v);g.fillStyle=deep;g.fillRect(0,0,w,h);
 g.fillStyle='#1b6a90';g.fillRect(0,0,w,TOP);g.strokeStyle='#ffffff2e';g.lineWidth=1;for(let k=1;k<4;k++){g.beginPath();g.moveTo(0,yy(k/4));g.lineTo(w,yy(k/4));g.stroke()}
 // Sandbank = Bandregler
 const lv=[...Array(12)].map((_,b)=>V[ix.b1+b]),cx=b=>(b+.5)*cw,path=(f)=>{g.beginPath();g.moveTo(0,f(0));g.lineTo(cx(0),f(0));for(let b=0;b<11;b++){const m=(cx(b)+cx(b+1))/2;g.bezierCurveTo(m,f(b),m,f(b+1),cx(b+1),f(b+1))}g.lineTo(w,f(11))};
 path(b=>yy(lv[b]));g.lineTo(w,h);g.lineTo(0,h);g.fillStyle=land;g.fill();path(b=>yy(lv[b]));g.strokeStyle=ink;g.lineWidth=2;g.stroke();
 // was gerade klingt
 for(let b=0;b<12;b++){hist[0][b]=Math.max(M[17+b],hist[0][b]*.86);const e=clamp(Math.pow(hist[0][b],.6)*1.25,0,1);if(e>.01){g.fillStyle='#b3106c';g.globalAlpha=.9;const bw=Math.min(cw*.34,34);g.fillRect(cx(b)-bw/2,yy(e),bw,H*e);g.globalAlpha=1}}
 // Filterkurve
 const x=clamp(V[ix.cut],-.1,1.1)*13-1,t0=Math.min(6,Math.floor(V[ix.type])),tf=V[ix.type]-t0;g.beginPath();for(let i=0;i<=120;i++){const b=i/120*12-.5,y=yy((form(t0,b,x)*(1-tf)+form(t0+1,b,x)*tf)*.94);i?g.lineTo(i/120*w,y):g.moveTo(0,y)}g.strokeStyle='#fff';g.lineWidth=3;g.globalAlpha=Math.min(1,.25+2*(1-V[ix.mix]));g.stroke();g.globalAlpha=1;
 // Griffe
 for(let b=0;b<12;b++){const y=yy(lv[b]);g.fillStyle=paper;g.strokeStyle=ink;g.lineWidth=2;g.beginPath();g.arc(cx(b),y,8,0,7);g.fill();g.stroke()}
 font(g,cw<40?13:15,1);g.textAlign='center';g.fillStyle=ink;for(let b=0;b<12;b++)g.fillText(hz[b],cx(b),h-8);
 const bx=clamp((x+.5)*cw,12,w-12);g.strokeStyle='#fff';g.setLineDash([3,5]);g.lineWidth=1.5;g.beginPath();g.moveTo(bx,TOP);g.lineTo(bx,h-BOT);g.stroke();g.setLineDash([]);g.fillStyle='#e23b2e';g.beginPath();g.moveTo(bx-11,14);g.lineTo(bx+11,14);g.lineTo(bx+7,TOP-4);g.lineTo(bx-7,TOP-4);g.fill();g.fillStyle='#fff';g.fillRect(bx-9.5,21,19,5);font(g,15,1);g.textAlign=bx>w-90?'right':'left';g.fillText('Cutoff',bx+(bx>w-90?-18:18),28)}
function frame(id,f){const[g,w,h]=id();g.fillStyle=ink;g.fillRect(0,0,w,h);g.strokeStyle='#ffffff30';g.lineWidth=1;g.beginPath();g.moveTo(0,h/2);g.lineTo(w,h/2);g.stroke();f(g,w,h)}
const line=(g,w,f,c)=>{g.beginPath();for(let i=0;i<=200;i++){const y=f(i/200);i?g.lineTo(i/200*w,y):g.moveTo(0,y)}g.strokeStyle=c;g.lineWidth=2.5;g.lineJoin='round';g.stroke()};
const tri=x=>x<.25?4*x:x<.75?2-4*x:4*x-4,smp=[.3,-.7,.9,-.2,.55,-.9],lfoS=(s,x)=>{const c=Math.floor(x*4)%4,f=(x*4)%1;switch(s){case 0:return 1-2*f;case 1:return tri(f);case 2:return 2*f-1;case 3:return f<.5?1:-1;case 4:return smp[c+1];default:{const u=f*f*(3-2*f);return smp[c]+(smp[c+1]-smp[c])*u}}};
function drawSmall(){const co=clamp(V[ix.color]+M[1]*V[ix.l1color]*.5+M[2]*V[ix.l2color]*.5+M[3]*V[ix.ecolor],0,1),wv=V[ix.wave],t=wv<48?K.f(K.x.waveform(wv,co),128):null,tau=Math.PI*2;
 frame(wC,(g,w,h)=>{line(g,w,x=>{const q=(x*2)%1;let y;if(t)y=t[Math.floor(q*127.99)];else if(wv===48)y=q<.5-co*.46?.7:-.7;else if(wv===49)y=(2*q-1-co*(2*((q+.5*co)%1)-1))*.6;else if(wv<54)y=.75*Math.sin(tau*q+co*co*5*Math.sin(tau*q*[1,2,3.5,1.414][wv-50]));else if(wv===54){y=0;for(let k=0;k<5;k++)y+=(((q+k*co*.17)%1)*2-1)*.17}else y=((q<.5?1:-1)+((q*(1+co)%1)<.5?1:-1))*.35;return h/2-y*h*.5},land)});
 frame(eC,(g,w,h)=>{const a=Math.sqrt(V[ix.att]/8)*.3+.01,d=Math.sqrt(V[ix.dec]/12)*.35+.02,r=Math.sqrt(V[ix.rel]/12)*.3+.02,s=V[ix.sus],e=1-r;line(g,w,x=>{const y=x<a?x/a:x<e?s+(1-s)*Math.exp(-(x-a)/d*2.2):(s+(1-s)*Math.exp(-(e-a)/d*2.2))*Math.exp(-(x-e)/r*3);return h-6-y*(h-12)},land);if(M[3]>.01){g.fillStyle='#ff5fb0';g.fillRect(0,h-6-M[3]*(h-12),w,2)}});
 for(const n of[0,1])frame(lC[n],(g,w,h)=>{const s=V[ix['l'+(n+1)+'shape']],a=Math.min(4,Math.floor(s)),f=s-a;line(g,w,x=>h/2-(lfoS(a,x*.999)*(1-f)+lfoS(a+1,x*.999)*f)*h*.38,land);g.fillStyle='#ff5fb0';g.beginPath();g.arc(w/2,h/2-M[1+n]*h*.38,5,0,7);g.fill()})}

// ---------- Schritte
const rows=[0,1,2,14,13,12,11,10,9,8,7,6,5,4,3],tname=t=>t===0?'Notes':t===1?'Audio in':t===2?'Noise':hz[t-3]+(t<9?' Hz':'');let sel=0,page=0,edit=-1,strength=1;
const rb=rows.map(t=>{const b=mk('button','',$('#rows'),tname(t));b.onclick=()=>{sel=t;track()};return b});
for(let i=1;i<=64;i++){const o=mk('option','',$('#tlen'),i+(i===1?' step':' steps'));o.value=i}rates.forEach((r,i)=>{const o=mk('option','',$('#trate'),r);o.value=i});
const pb=[0,1,2,3].map(i=>{const b=mk('button','',$('#pages'),`${i*16+1}\u2013${i*16+16}`);b.onclick=()=>{page=i;pages()};return b}),ib=[['Soft',.4],['Medium',.7],['Full',1]].map(([n,v])=>{const b=mk('button','',$('#ink'),n);b.onclick=()=>{strength=v;pages()};b.v=v;return b});
function pages(){pb.forEach((b,i)=>b.setAttribute('aria-pressed',i===page));ib.forEach(b=>b.setAttribute('aria-pressed',b.v===strength))}
function track(){rows.forEach((t,i)=>{rb[i].setAttribute('aria-pressed',t===sel);rb[i].classList.toggle('off',!PT[t*TL])});const o=sel*TL;$('#tn').textContent=tname(sel);$('#ton').textContent=PT[o]?'On':'Off';$('#ton').setAttribute('aria-pressed',!!PT[o]);$('#tlen').value=PT[o+1];$('#trate').value=PT[o+2]}
$('#ton').onclick=()=>{push();putP(sel*TL,PT[sel*TL]?0:1);track()};$('#tlen').onchange=e=>{push();putP(sel*TL+1,+e.target.value)};$('#trate').onchange=e=>{push();putP(sel*TL+2,+e.target.value)};
const stepData=(t,s)=>{const a=[PT[t*TL+3+s]];if(t===0){for(let k=0;k<4;k++)a.push(PT[NA+s*4+k]);a.push(PT[TA+s])}return a},setStep=(t,s,a)=>{putP(t*TL+3+s,a[0]);if(t===0){for(let k=0;k<4;k++)putP(NA+s*4+k,a[1+k]);putP(TA+s,a[5])}};
const shift=d=>{push();const n=PT[sel*TL+1],a=[...Array(n)].map((_,s)=>stepData(sel,s));a.forEach((x,s)=>setStep(sel,(s+d+n)%n,x));noteBar()};$('#sl').onclick=()=>shift(-1);$('#sr').onclick=()=>shift(1);$('#tc').onclick=()=>{push();for(let s=0;s<S;s++)setStep(sel,s,[0,0,0,0,0,0]);noteBar()};
function noteBar(){const b=$('#note');b.hidden=edit<0;paintKeys();if(edit<0)return;b.textContent='';mk('span','lab',b,'Step '+(edit+1));const ns=[0,1,2,3].map(k=>PT[NA+edit*4+k]).filter(Boolean),onn=PT[3+edit]>0;mk('span','',b,onn&&ns.length?ns.map(n=>nname(n-4)).join('  '):'Rest');mk('span','',b,'Press keys below to set up to 4 notes.').style.flex='1';
 const tie=mk('button','',b,'Tie');tie.setAttribute('aria-pressed',!!PT[TA+edit]);tie.onclick=()=>{push();putP(TA+edit,PT[TA+edit]?0:1);noteBar()};const r=mk('button','',b,'Rest');r.onclick=()=>{push();setStep(0,edit,[0,0,0,0,0,0]);noteBar()};const n=mk('button','',b,'Next step');n.onclick=()=>{edit=(edit+1)%PT[1];page=Math.floor(edit/16);pages();noteBar()};const d=mk('button','',b,'Done');d.onclick=()=>{edit=-1;noteBar()}}
function drawGrid(){const[g,w,h]=gC(),rh=h/15,cw=w/16;g.fillStyle=ink;g.fillRect(0,0,w,h);rows.forEach((t,r)=>{const o=t*TL,len=PT[o+1],off=!PT[o],now=M[29+t],y=r*rh;for(let c=0;c<16;c++){const s=page*16+c,x=c*cw,v=PT[o+3+s],inl=s<len;g.fillStyle=!inl?'#1a2f3d':c%8<4?'#2b5d78':'#24506a';g.fillRect(x+1,y+1,cw-2,rh-2);if(v){g.globalAlpha=inl&&!off?1:.3;g.fillStyle=t===0?'#fffdf5':land;const hh=(rh-4)*(.25+.75*v/127);g.fillRect(x+2,y+rh-2-hh,cw-4,hh);if(t===0&&PT[TA+s])g.fillRect(x+cw/2,y+rh/2-2,cw/2+3,4);if(t===0&&cw>24){const n=PT[NA+s*4];if(n){g.fillStyle=ink;font(g,cw>34?13:11,1);g.textAlign='center';g.fillText(nname(n-4)+(PT[NA+s*4+1]?'+':''),x+cw/2,y+rh-7,cw-3)}}g.globalAlpha=1}
   if(s===now){g.strokeStyle='#ff5fb0';g.lineWidth=3;g.strokeRect(x+2.5,y+2.5,cw-5,rh-5)}if(t===0&&s===edit){g.strokeStyle='#e23b2e';g.lineWidth=3;g.strokeRect(x+1.5,y+1.5,cw-3,rh-3)}}})}
{const c=$('#gc');let val=null,row=-1,moved=false;const at=e=>{const b=c.getBoundingClientRect();return[Math.floor((e.clientY-b.top)/b.height*15),Math.floor((e.clientX-b.left)/b.width*16)]};
 c.addEventListener('pointerdown',e=>{if(e.button)return;const[r,q]=at(e),t=rows[r],s=page*16+q;if(t==null||q<0||q>15)return;c.setPointerCapture(e.pointerId);push();sel=t;row=r;moved=false;if(s>=PT[t*TL+1]&&t!==0)putP(t*TL+1,s+1);if(t===0){if(s>=PT[1])putP(1,s+1);edit=s;val=null;track();noteBar();return}const v=Math.round(127*strength);val=PT[t*TL+3+s]===v?0:v;putP(t*TL+3+s,val);track()});
 c.addEventListener('pointermove',e=>{if(val===null||!c.hasPointerCapture(e.pointerId))return;const[,q]=at(e);if(q<0||q>15)return;const t=rows[row],s=page*16+q;if(s<PT[t*TL+1])putP(t*TL+3+s,val)});const end=()=>{val=null};c.addEventListener('pointerup',end);c.addEventListener('pointercancel',end)}

// ---------- Filterbank ziehen
{const c=$('#bc');let m=0;const mv=e=>{const b=c.getBoundingClientRect(),x=e.clientX-b.left,y=e.clientY-b.top;if(m===1)setV(ix.cut,(x/(b.width/12)+.5)/13);else{const k=clamp(Math.floor(x/(b.width/12)),0,11);setV(ix.b1+k,1-(y-TOP)/(b.height-TOP-BOT))}};
 c.addEventListener('pointerdown',e=>{if(e.button)return;push();c.setPointerCapture(e.pointerId);m=e.clientY-c.getBoundingClientRect().top<TOP?1:2;mv(e)});c.addEventListener('pointermove',e=>{if(m&&c.hasPointerCapture(e.pointerId))mv(e)});const end=()=>{m=0};c.addEventListener('pointerup',end);c.addEventListener('pointercancel',end);c.addEventListener('dblclick',e=>{const b=c.getBoundingClientRect(),k=clamp(Math.floor((e.clientX-b.left)/(b.width/12)),0,11);if(e.clientY-b.top>TOP)setV(ix.b1+k,.8)})}

// ---------- Tasten
let oct=48,held=new Map();const nk=()=>innerWidth<720?15:innerWidth<1100?22:29;let keyEls={};
function build(){const k=$('#keys');k.textContent='';keyEls={};const n=nk(),W=[0,2,4,5,7,9,11];for(let i=0;i<n;i++){const q=oct+12*Math.floor(i/7)+W[i%7],e=mk('div','w',k,i%7===0?nname(q):'');e.dataset.n=q;keyEls[q]=e}for(let i=0;i<n-1;i++)if([0,1,3,4,5].includes(i%7)){const q=oct+12*Math.floor(i/7)+W[i%7]+1,e=mk('div','b',k);e.dataset.n=q;e.style.width=62/n+'%';e.style.left=(i+1)*100/n-31/n+'%';keyEls[q]=e}paintKeys()}
function paintKeys(){const s=new Set();if(edit>=0&&PT[3+edit])for(let k=0;k<4;k++)if(PT[NA+edit*4+k])s.add(PT[NA+edit*4+k]-4);const h=new Set(held.values());for(const n in keyEls){keyEls[n].classList.toggle('set',s.has(+n));keyEls[n].classList.toggle('on',h.has(+n))}}
const note=(n,v)=>{if(juce)emit({t:'note',n,v});else if(v>0)audio().then(()=>send({note:[n,v]}));else audio().then(()=>send({note:[n,0]}))};
function press(id,n,v){if(held.get(id)===n)return;lift(id);if(n<0||n>127)return;held.set(id,n);note(n,v);if(edit>=0&&v>0){push();const a=[0,1,2,3].map(k=>PT[NA+edit*4+k]).filter(x=>x&&PT[3+edit]),c=n+4,i=a.indexOf(c);if(i>=0)a.splice(i,1);else if(a.length<4)a.push(c);setStep(0,edit,[a.length?Math.round(127*strength):0,a[0]||0,a[1]||0,a[2]||0,a[3]||0,PT[TA+edit]]);noteBar()}else paintKeys()}
function lift(id){if(!held.has(id))return;const n=held.get(id);held.delete(id);if(![...held.values()].includes(n))note(n,0);paintKeys()}
{const k=$('#keys'),hit=e=>{const x=document.elementFromPoint(e.clientX,e.clientY);return x&&x.dataset&&x.dataset.n&&k.contains(x)?[+x.dataset.n,x]:null};k.addEventListener('pointerdown',e=>{e.preventDefault();k.setPointerCapture(e.pointerId);const h=hit(e);if(h){const b=h[1].getBoundingClientRect();press('p'+e.pointerId,h[0],clamp(.45+.55*(e.clientY-b.top)/b.height,.45,1))}});k.addEventListener('pointermove',e=>{if(!held.has('p'+e.pointerId)||edit>=0)return;const h=hit(e);if(h)press('p'+e.pointerId,h[0],.8)});for(const t of['pointerup','pointercancel'])k.addEventListener(t,e=>lift('p'+e.pointerId))}
$('#up').onclick=()=>{oct=Math.min(84,oct+12);build()};$('#dn').onclick=()=>{oct=Math.max(12,oct-12);build()};
const map={KeyA:0,KeyW:1,KeyS:2,KeyE:3,KeyD:4,KeyF:5,KeyT:6,KeyG:7,KeyY:8,KeyH:9,KeyU:10,KeyJ:11,KeyK:12,KeyO:13,KeyL:14};
addEventListener('keydown',e=>{if(/INPUT|SELECT/.test(e.target.tagName)||e.repeat)return;if((e.ctrlKey||e.metaKey)&&e.code==='KeyZ'){e.preventDefault();back();return}if(e.ctrlKey||e.metaKey||e.altKey||$('dialog[open]'))return;if(e.code in map)press(e.code,oct+12+map[e.code],.85);else if(e.code==='KeyZ')$('#dn').click();else if(e.code==='KeyX')$('#up').click();else if(e.code==='Space'){e.preventDefault();toggle()}else if(e.code==='KeyR')random();else if(e.code==='ArrowRight')hop(1);else if(e.code==='ArrowLeft')hop(-1)});
addEventListener('keyup',e=>lift(e.code));addEventListener('blur',()=>[...held.keys()].forEach(lift));

// ---------- Knoepfe oben
function setPlay(p){playing=p;$('#play').textContent=p?'Stop':'Play';$('#play').setAttribute('aria-pressed',p)}
function toggle(){const p=!playing;setPlay(p);if(juce)emit({t:'run',v:p?1:0});else audio().then(()=>send({play:p?1:0}))}
function back(){const u=undo.pop();if(!u)return;V=u.V;PT=u.PT;cur=u.cur;$('#undo').disabled=!undo.length;edit=-1;sendAll()}
$('#play').onclick=toggle;$('#rand').onclick=random;$('#prev').onclick=()=>hop(-1);$('#next').onclick=()=>hop(1);$('#undo').onclick=back;$('#host').onclick=()=>{const f=V[ix.follow]?0:1;setV(ix.follow,f);if(!juce){if(f)say(midiOk?'Follows incoming MIDI clock.':'No MIDI clock input found in this browser.');else ext=0}};
$('#fav').onclick=()=>{favs.has(cur.name)?favs.delete(cur.name):favs.add(cur.name);store.set('favs',[...favs]);saveUser();info()};
function saveUser(){if(juce)emit({t:'user',s:JSON.stringify({user,favs:[...favs]})});else if(!store.set('user',user))say('This browser blocks saving. The preset lasts until you close the page.')}
$('#save').onclick=()=>{$('#sn').value=cur.name;$('#sv').showModal();$('#sn').select()};$('#sv').onclick=e=>{if(e.target===$('#sv'))$('#sv').close()};
$('#sf').onsubmit=e=>{e.preventDefault();const n=$('#sn').value.trim()||'Untitled',v={};ids.forEach((id,i)=>{if(!keep.includes(i))v[id]=+V[i].toFixed(5)});const u={n,v,p:hex(PT)},k=user.findIndex(x=>x.n===n);if(k>=0)user[k]=u;else user.push(u);cur={c:'User',k:k>=0?k:user.length-1,name:n};saveUser();info();$('#sv').close();say('Saved to User: '+n)};
// Bibliothek
let lc='';const cats=['All','Favorites','User',...Gen.cats];
function lib(){const q=$('#q').value.trim().toLowerCase(),box=$('#list');box.textContent='';[...$('#cats').children].forEach(b=>b.setAttribute('aria-pressed',b.textContent===lc));const f=document.createDocumentFragment();let n=0,act=null;for(const[c,k]of flat()){const nm=c==='User'?user[k].n:BANK[c][k][2];if(q?!(nm+' '+c).toLowerCase().includes(q):lc==='Favorites'?!favs.has(nm):lc!=='All'&&lc!==c)continue;const b=mk('button','',f,(favs.has(nm)?'\u2605 ':'')+nm);b.title=c;b.onclick=()=>{load(c,k);box.querySelector('[aria-current]')?.removeAttribute('aria-current');b.setAttribute('aria-current','true')};if(c===cur.c&&k===cur.k){b.setAttribute('aria-current','true');act=b}n++}box.appendChild(f);if(!n)mk('p','',box,lc==='User'&&!q?'Nothing saved yet. Press Save to keep a sound here.':lc==='Favorites'&&!q?'No favorites yet. Press the star next to a preset name.':'No preset matches this search.');if(act)act.scrollIntoView({block:'center'})}
cats.forEach(c=>{const b=mk('button','',$('#cats'),c);b.onclick=()=>{lc=c;rcat=Gen.cats.includes(c)?c:null;$('#q').value='';lib()}});$('#pn').onclick=()=>{lc=lc||cur.c;$('#lib').showModal();lib();$('#cats [aria-pressed=true]')?.scrollIntoView({inline:'center',block:'nearest'})};$('#q').oninput=lib;$('#close').onclick=()=>$('#lib').close();$('#lib').onclick=e=>{if(e.target===$('#lib'))$('#lib').close()};
// Audio speichern (Browser)
function wav(bars=4){const sr=44100,k=new Kern(mod,sr);k.all(V);k.pat(PT);k.x.play(1);const len=Math.round(240/V[ix.bpm]*bars*sr),L=new Float32Array(len),R=new Float32Array(len),z=new Float32Array(512);for(let p=0;p<2;p++)for(let i=0;i<len;){const n=Math.min(512,len-i);k.run(p?L.subarray(i,i+n):z.subarray(0,n),p?R.subarray(i,i+n):z.subarray(0,n),n);i+=n}
 const b=new DataView(new ArrayBuffer(44+len*4)),s=(o,t)=>[...t].forEach((c,i)=>b.setUint8(o+i,c.charCodeAt(0)));s(0,'RIFF');b.setUint32(4,36+len*4,true);s(8,'WAVEfmt ');b.setUint32(16,16,true);b.setUint16(20,1,true);b.setUint16(22,2,true);b.setUint32(24,sr,true);b.setUint32(28,sr*4,true);b.setUint16(32,4,true);b.setUint16(34,16,true);s(36,'data');b.setUint32(40,len*4,true);for(let i=0;i<len;i++){b.setInt16(44+i*4,clamp(L[i],-1,1)*32767,true);b.setInt16(46+i*4,clamp(R[i],-1,1)*32767,true)}return new Blob([b],{type:'audio/wav'})}
let dl=null;if(window.claude&&window.claude.use)window.claude.use('downloads').then(d=>dl=d,()=>{});
$('#audio').onclick=async()=>{const f=`SANDBANK ${cur.name} ${Math.round(V[ix.bpm])} BPM.wav`;say('Rendering 4 bars ...');await new Promise(r=>setTimeout(r,40));const b=wav();if(dl){try{await dl.save({filename:f,data:b})}catch(_){say('The file was not saved.')}return}const a=mk('a','',document.body);a.href=URL.createObjectURL(b);a.download=f;a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),6e4);say('Saved 4 bars as WAV.')};
// Audio-Eingang (Browser)
$('#loadin').onclick=()=>$('#infile').click();$('#infile').onchange=async e=>{const f=e.target.files[0];if(!f)return;try{await audio();const b=await ctx.decodeAudioData(await f.arrayBuffer());if(src)try{src.stop();src.disconnect()}catch(_){}src=ctx.createBufferSource();src.buffer=b;src.loop=true;src.connect(node);src.start();$('#inname').textContent=f.name;if(V[ix.input]<.05)setV(ix.input,.8)}catch(_){say('This file could not be read as audio.')}};
// MIDI (Browser)
let midiOk=false,tick=0,t0=0;function midi(a){midiOk=[...a.inputs.values()].length>0;for(const i of a.inputs.values())i.onmidimessage=e=>{const[s,n,v]=e.data,c=s&0xf0;if(s===0xf8){if(!V[ix.follow])return;if(tick%24===0){if(t0){const b=6e4/(e.timeStamp-t0);if(b>30&&b<300){ext=b;setV(ix.bpm,b)}}t0=e.timeStamp}tick++}else if(s===0xfa||s===0xfb){if(V[ix.follow]&&!playing){tick=0;t0=0;toggle()}}else if(s===0xfc){if(V[ix.follow]&&playing)toggle()}else if(c===0x90&&v)press('m'+n,n,v/127);else if(c===0x80||c===0x90)lift('m'+n);else if(c===0xe0)audio().then(()=>send({bend:((v<<7|n)-8192)/8192}));else if(c===0xb0&&n===1)audio().then(()=>send({wheel:v/127}))}}
if(juce){$('#audio').hidden=true;$('#inrow').hidden=true}else if(navigator.requestMIDIAccess)navigator.requestMIDIAccess().then(a=>{midi(a);a.onstatechange=()=>midi(a)},()=>{});

// ---------- Plugin
let got=false;if(juce)juce.addEventListener('nat',o=>{if(o.say)say(o.say);if(o.user)try{const u=JSON.parse(o.user);if(Array.isArray(u.user))user=u.user;favs=new Set(u.favs||[])}catch(_){}if(o.all){let i=null;try{i=JSON.parse(o.i)}catch(_){}if(!i||!i.name){if(!got)load('Filter Grooves',0,true)}else{V=o.all.slice();if(o.pat)PT=unhex(o.pat);cur=i;edit=-1;showAll();info()}got=true}if(o.m){M=o.m;if(!!M[4]!==playing)setPlay(!!M[4])}if(o.p)for(const[i,v]of o.p){V[i]=v;show(i)}const b=V[ix.follow]&&o.bpm?o.bpm:0;if(b!==ext&&o.m){ext=b;show(ix.bpm)}});

let last=0;const loop=t=>{requestAnimationFrame(loop);if(t-last<30||document.hidden)return;last=t;drawBank();drawSmall();drawGrid();if(!juce&&!playing&&M[0]<1e-4)for(let i=29;i<44;i++)M[i]=-1};
build();let rw=nk();addEventListener('resize',()=>{if(nk()!==rw){rw=nk();build()}});for(let i=29;i<44;i++)M[i]=-1;
window.sbTest={get V(){return V},get PT(){return PT},get M(){return M},get name(){return cur.name},get playing(){return playing},ix,ids,flat,wav,load,get node(){return node}};
if(juce){pages();showAll();emit({t:'ready'})}else load('Filter Grooves',0,true);requestAnimationFrame(loop);
}
boot().catch(e=>{console.error(e);say('This browser cannot run the sound engine (WebAssembly is blocked).')});
}
