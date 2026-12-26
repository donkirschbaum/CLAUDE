(() => {
const $ = s => document.querySelector(s), $$ = s => [...document.querySelectorAll(s)];
const juce = window.__JUCE__ && window.__JUCE__.backend && window.__JUCE__.initialisationData ? window.__JUCE__.backend : null;
if (juce) document.body.classList.add('plugin');
const clamp = DSP.clamp, say = t => { $('#status').textContent = t; };

const fx = {
  grain:{on:false,mix:.6,mode:'live',size:80,density:20,position:0,spray:.2,scan:.5,pitch:0,pitchRand:0,scale:'oct',reverse:0,spread:.6,shape:'hann',sync:0,seed:1},
  vocoder:{on:false,mix:.85,smooth:.25,shift:0,note:45,chord:'min7',bands:22,q:6,noise:.35,detune:.35,attack:.003,wave:'saw'},
  drive:{on:false,type:'soft',amount:.3,tone:16000,bias:0,mix:1}, crush:{on:false,bits:8,down:3,mix:1},
  filter:{on:false,type:'lp',slope:24,cutoff:6000,res:.2,drive:0,lfoRate:4,lfoDepth:0,mix:1},
  delay:{on:false,mix:.25,fb:.35,div:.75,locut:20,hicut:16000,spread:0,duck:0},
  pingpong:{on:false,mix:.25,fb:.4,div:.5,locut:120,hicut:9000,width:1,duck:0},
  tape:{on:false,mix:.25,fb:.5,div:1,locut:100,hicut:2500,wow:.35,sat:.3,duck:0},
  chorus:{on:false,mix:.5,rate:.8,depth:.5,time:12,fb:0,width:1},
  reverb:{on:true,mix:.18,size:.6,damp:.4,predelay:0,locut:20,hicut:16000,width:1}
};
const isPhone = navigator.maxTouchPoints > 1 && Math.min(screen.width, screen.height) < 600;
const S = { engine:isPhone && !juce ? 'offline' : 'natural', voice:'preacher', semi:0, speed:1, text:'', bpm:124, bars:2, autofit:true, choke:true, host:false, master:1,
  chopped:false, arranged:false, markers:[{id:1,pos:0}], clips:[], nextId:2 };
let raw = null, rawSr = 24000, outSr = 48000, phrase = null, slices = [], loop = null, playing = false, sel = 1, selClip = -1;

/* ---------- Knobs ---------- */
const knobs = [];
function knob(parent, label, o) {
  const d = document.createElement('div'); d.className = 'knob'; d.title = 'Ziehen · Doppelklick = Standard';
  d.innerHTML = `<svg viewBox="0 0 40 40"><path class="bg" fill="none" stroke="#1a1e26" stroke-width="4"/><path class="fg" fill="none" stroke="var(--c)" stroke-width="3"/><circle cx="20" cy="20" r="12" fill="#2a2f39"/><line x1="20" y1="20" x2="20" y2="8" stroke="#fff" stroke-width="2.5" stroke-linecap="round"/></svg><label>${label}</label><output></output>`;
  parent.appendChild(d);
  const toN = v => o.log ? Math.log(v / o.min) / Math.log(o.max / o.min) : (v - o.min) / (o.max - o.min);
  const fromN = n => { let v = o.log ? o.min * Math.pow(o.max / o.min, n) : o.min + n * (o.max - o.min); return o.step ? Math.round(v / o.step) * o.step : v; };
  const arc = (a, b) => { const p = t => [20 + 16 * Math.sin(t), 20 - 16 * Math.cos(t)]; const [x1, y1] = p(a), [x2, y2] = p(b); return `M${x1} ${y1}A16 16 0 ${b - a > Math.PI ? 1 : 0} 1 ${x2} ${y2}`; };
  const draw = () => { const n = clamp(toN(o.get()), 0, 1), a = -2.4 + n * 4.8;
    d.querySelector('.bg').setAttribute('d', arc(-2.4, 2.4)); d.querySelector('.fg').setAttribute('d', arc(-2.4, Math.max(-2.39, a)));
    d.querySelector('line').setAttribute('transform', `rotate(${a * 180 / Math.PI} 20 20)`); d.querySelector('output').textContent = o.fmt ? o.fmt(o.get()) : Math.round(n * 100) + '%'; };
  const set = v => { o.set(v); draw(); changed(o.phrase); };
  d.onpointerdown = e => { d.setPointerCapture(e.pointerId); let y = e.clientY, n = toN(o.get());
    d.onpointermove = m => { n = clamp(n + (y - m.clientY) / (m.shiftKey ? 600 : 140), 0, 1); y = m.clientY; set(fromN(n)); };
    d.onpointerup = d.onpointercancel = () => { d.onpointermove = null; }; };
  d.ondblclick = () => set(o.def);
  knobs.push(draw); draw();
}
const ranges = {};
function fxKnob(name, key, label, extra = {}) {
  (ranges[name] = ranges[name] || []).push(Object.assign({ key, min:0, max:1 }, extra));
  const el = $(`[data-knobs="${name}"]`);
  knob(el, label, Object.assign({ min:0, max:1, def:fx[name][key], get:() => fx[name][key], set:v => { fx[name][key] = v; if (!fx[name].on) { fx[name].on = true; syncUI(); } } }, extra));
}
knob($('#kTune'), 'Tune', { min:-12, max:12, step:1, def:0, phrase:true, get:() => S.semi, set:v => S.semi = v, fmt:v => (v > 0 ? '+' : '') + v + ' st' });
knob($('#kTune'), 'Speed', { min:.5, max:2, log:true, def:1, phrase:true, get:() => S.speed, set:v => S.speed = v, fmt:v => v.toFixed(2) + '×' });
knob($('#kMaster'), 'Level', { min:0, max:1.1, def:1, get:() => S.master, set:v => S.master = v });
const pct = v => Math.round(v * 100) + '%';
const hz = v => v < 1000 ? Math.round(v) + ' Hz' : (v / 1000).toFixed(1) + ' k';
const LO = { min:20, max:2000, log:true, fmt:hz }, HI = { min:500, max:16000, log:true, fmt:hz };
fxKnob('vocoder','mix','Mix'); fxKnob('vocoder','smooth','Release'); fxKnob('vocoder','attack','Attack',{min:.001,max:.05,log:true,fmt:v=>Math.round(v*1000)+' ms'});
fxKnob('vocoder','shift','Shift',{min:-12,max:12,step:1,fmt:v=>v+' st'}); fxKnob('vocoder','bands','Bänder',{min:8,max:40,step:1,fmt:v=>v});
fxKnob('vocoder','q','Schärfe',{min:2,max:14,fmt:v=>v.toFixed(1)}); fxKnob('vocoder','noise','Zischen'); fxKnob('vocoder','detune','Detune');
fxKnob('drive','amount','Drive'); fxKnob('drive','tone','Tone',HI); fxKnob('drive','bias','Bias'); fxKnob('drive','mix','Mix');
fxKnob('crush','bits','Bits',{min:3,max:16,step:1,fmt:v=>v+' bit'}); fxKnob('crush','down','Downsmpl',{min:1,max:24,step:1,fmt:v=>v+'×'}); fxKnob('crush','mix','Mix');
fxKnob('filter','cutoff','Freq',{min:80,max:16000,log:true,fmt:hz}); fxKnob('filter','res','Res'); fxKnob('filter','drive','Drive');
fxKnob('filter','lfoDepth','LFO Tiefe'); fxKnob('filter','mix','Mix');
for (const n of ['delay','pingpong','tape']) { fxKnob(n,'mix','Mix',{max:.8}); fxKnob(n,'fb','Fdback',{max:.9}); fxKnob(n,'locut','Low Cut',LO); fxKnob(n,'hicut','High Cut',HI); fxKnob(n,'duck','Ducking'); }
fxKnob('delay','spread','Spread'); fxKnob('pingpong','width','Breite'); fxKnob('tape','wow','Wow'); fxKnob('tape','sat','Sättig.');
fxKnob('grain','mix','Mix'); fxKnob('grain','size','Korn',{min:10,max:400,log:true,fmt:v=>Math.round(v)+' ms'}); fxKnob('grain','density','Dichte',{min:2,max:60,log:true,fmt:v=>Math.round(v)+'/s'});
fxKnob('grain','position','Position',{fmt:pct}); fxKnob('grain','spray','Spray'); fxKnob('grain','scan','Scan',{max:2,fmt:v=>v.toFixed(2)+'×'});
fxKnob('grain','pitch','Pitch',{min:-24,max:24,step:1,fmt:v=>(v>0?'+':'')+v+' st'}); fxKnob('grain','pitchRand','Pitch Zuf.',{min:0,max:24,step:1,fmt:v=>'±'+v});
fxKnob('grain','reverse','Reverse'); fxKnob('grain','spread','Stereo');
fxKnob('chorus','mix','Mix'); fxKnob('chorus','rate','Rate',{min:.1,max:5,log:true,fmt:v=>v.toFixed(1)+' Hz'}); fxKnob('chorus','depth','Depth');
fxKnob('chorus','time','Delay',{min:2,max:30,fmt:v=>v.toFixed(0)+' ms'}); fxKnob('chorus','fb','Fdback',{max:.85}); fxKnob('chorus','width','Breite');
fxKnob('reverb','mix','Mix'); fxKnob('reverb','size','Size'); fxKnob('reverb','damp','Damp');
fxKnob('reverb','predelay','Predelay',{min:0,max:150,fmt:v=>Math.round(v)+' ms'}); fxKnob('reverb','locut','Low Cut',LO); fxKnob('reverb','hicut','High Cut',HI); fxKnob('reverb','width','Breite');

/* ---------- Zufall je Effekt ---------- */
const rand = (a, b) => a + Math.random() * (b - a), pick = a => a[Math.random() * a.length | 0];
function randomize(name) {
  const f = fx[name], mixes = { vocoder:[.5,1], drive:[.4,1], crush:[.3,1], filter:[.6,1], grain:[.4,.9] };
  for (const r of ranges[name] || []) {
    let a = r.min, b = r.max;
    if (r.key === 'mix') [a, b] = mixes[name] || [.2, .5];
    else if (r.key === 'fb') b = Math.min(b, .7);
    else if (r.key === 'locut') [a, b] = [20, 600];
    else if (r.key === 'hicut') [a, b] = [2000, 16000];
    else if (r.key === 'cutoff') [a, b] = f.type === 'hp' ? [80, 1500] : [400, 12000];
    else if (r.key === 'tone') a = 2000;
    let v = r.log ? a * Math.pow(b / a, Math.random()) : rand(a, b);
    if (r.step) v = Math.round(v / r.step) * r.step;
    f[r.key] = v;
  }
  $$(`[data-sel^="${name}."]`).forEach(el => { const k = el.dataset.sel.split('.')[1], v = pick([...el.options]).value; f[k] = isNaN(+v) ? v : +v; });
  const d = $(`[data-div="${name}"]`); if (d) f.div = +pick([...d.options].slice(0, 6)).value;
  if (name === 'grain') f.seed = 1 + Math.random() * 1e6 | 0;
  f.on = true; syncUI(); changed();
}
$$('.dice').forEach(b => b.onclick = () => randomize(b.dataset.rnd));

/* ---------- Controls ---------- */
$$('[data-div]').forEach(s => { [['1/16',.25],['1/8T',1/3],['1/8',.5],['1/8.',.75],['1/4',1],['1/4.',1.5],['1/2',2]].forEach(([n,v]) => s.add(new Option(n, v))); s.onchange = () => { fx[s.dataset.div].div = +s.value; fx[s.dataset.div].on = true; syncUI(); changed(); }; });
$$('.pw').forEach(b => b.onclick = () => { fx[b.dataset.fx].on = !fx[b.dataset.fx].on; syncUI(); changed(); });
$$('[data-sel]').forEach(s => s.onchange = () => { const [n, k] = s.dataset.sel.split('.'); fx[n][k] = isNaN(+s.value) ? s.value : +s.value; fx[n].on = true; syncUI(); changed(); });
['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'].forEach((n, i) => $('#vNote').add(new Option(n, 36 + i)));
Object.keys(DSP.CHORDS).forEach(c => $('#vChord').add(new Option(c, c)));
for (const v of VOICES) $('#voice').add(new Option(v.name, v.id));
function chooseVoice(id) {
  const v = VOICES.find(x => x.id === id); S.voice = id;
  // Natuerliche Stimmen nicht nachtraeglich verbiegen: das Sprechtempo macht das Modell selbst
  const offline = S.engine === 'offline'; S.semi = offline ? v.semi : 0; S.speed = offline ? v.speed : 1;
  for (const k of ['vocoder','drive','delay','pingpong','tape','chorus','reverb','crush','filter']) fx[k].on = k in v.fx;
  for (const [k, val] of Object.entries(v.fx)) fx[k][k === 'drive' ? 'amount' : 'mix'] = val;
  if ('drive' in v.fx) fx.drive.mix = Math.min(1, v.fx.drive * 2.5);
  syncUI(); changed(true);
}
$('#voice').onchange = e => chooseVoice(e.target.value);

const phrases = buildPhrases(), psel = $('#phrases');
psel.add(new Option('200 fertige Phrasen…', ''));
for (const v of [...VOICES, null]) { const g = document.createElement('optgroup'); g.label = v ? v.name : 'Zufällig generiert';
  phrases.forEach((p, i) => { if (p.voice === (v && v.id)) g.appendChild(new Option(p.text, i)); }); psel.appendChild(g); }
psel.onchange = () => { const p = phrases[+psel.value]; if (psel.value === '' || !p) return; $('#text').value = p.text; if (p.voice) chooseVoice(p.voice); };
$('#dice').onclick = () => { $('#text').value = randomPhrase(); };

[1,2,4,8].forEach(n => { const b = document.createElement('button'); b.textContent = n; b.title = n + ' Takte'; b.onclick = () => { S.bars = n; if (!S.arranged) layout(); syncUI(); changed(true); }; $('#bars').appendChild(b); });
$('#bpm').onchange = e => { S.bpm = clamp(+e.target.value || 124, 60, 200); syncUI(); changed(true); };
$('#autofit').onclick = () => { S.autofit = !S.autofit; syncUI(); changed(true); };
$('#choke').onclick = () => { S.choke = !S.choke; syncUI(); changed(); };

function syncUI() {
  $('#voice').value = S.voice; const v = VOICES.find(x => x.id === S.voice); $('#voiceStyle').textContent = v.style + ' · synthetisch';
  $('#engine').value = S.engine; $('#eleven').hidden = S.engine !== 'eleven'; $('#voice').hidden = S.engine === 'eleven';
  $('#bpm').value = +S.bpm.toFixed(1); $$('#bars button').forEach(b => b.classList.toggle('on', +b.textContent === S.bars));
  for (const k of ['host','autofit','choke']) $('#' + k).classList.toggle('on', S[k]);
  $$('.pw').forEach(b => b.classList.toggle('on', fx[b.dataset.fx].on));
  $$('[data-div]').forEach(s => s.value = fx[s.dataset.div].div);
  $$('[data-sel]').forEach(s => { const [n, k] = s.dataset.sel.split('.'); s.value = fx[n][k]; });
  $('#play').textContent = playing ? '■ STOP' : '▶ PLAY'; $('#play').classList.toggle('on', playing);
  knobs.forEach(d => d());
}

/* ---------- Audio-Pipeline ---------- */
let timer = 0, phraseDirty = true;
function changed(rebuildPhrase) { if (rebuildPhrase) phraseDirty = true; clearTimeout(timer); timer = setTimeout(render, 140); }
function process() {
  const up = DSP.resample(raw, rawSr / outSr);
  let p = DSP.pitchSpeed(up, S.semi, S.speed, outSr);
  const max = DSP.loopSamples(S.bpm, S.bars, outSr);
  if (S.autofit && p.length > max) p = DSP.pitchSpeed(up, S.semi, S.speed * p.length / max * 1.002, outSr);
  return p;
}
function sliceList() {
  const m = [...S.markers].sort((a, b) => a.pos - b.pos), n = phrase.length;
  return m.map((x, i) => ({ id:x.id, a:Math.round(x.pos * n), b:i + 1 < m.length ? Math.round(m[i + 1].pos * n) : n }));
}
function layout() {
  S.arranged = false; selClip = -1;
  if (!phrase) { S.clips = []; return; }
  const st = DSP.stepSamples(S.bpm, outSr); let last = -1;
  S.clips = sliceList().map(s => { const step = Math.max(last + 1, Math.round(s.a / st)); last = step; return { slice:s.id, step, semi:0, rev:false, mute:false }; });
  // Rundung darf die letzte Slice nicht aus dem Loop schieben
  for (let i = S.clips.length - 1, lim = S.bars * 16 - 1; i >= 0; i--, lim--) if (S.clips[i].step > lim && phrase.length <= DSP.loopSamples(S.bpm, S.bars, outSr) * 1.01) S.clips[i].step = lim;
}
function render() {
  if (!raw) { draw(); return; }
  if (phraseDirty) { phrase = process(); phraseDirty = false; if (!S.arranged) layout(); }
  slices = sliceList();
  const o = { sr:outSr, bpm:S.bpm, bars:S.bars, choke:S.choke, master:S.master };
  loop = DSP.renderLoop(DSP.renderDry(phrase, slices, S.clips, o), fx, o);
  const lost = S.clips.filter(c => c.step >= S.bars * 16).length;
  if (lost) say(`${lost} Slice(s) liegen hinter dem Loop – AUTO-FIT einschalten oder mehr Takte wählen.`);
  if (juce) { juce.emitEvent('loop', { sr:outSr, bars:S.bars, bpm:S.bpm, pcm:b64(interleave(loop[0], loop[1])) }); }
  else { makeExport(); if (playing) startSource(phaseNow()); }
  draw(); save();
}

/* ---------- Wiedergabe ---------- */
let ctx = null, src = null, t0 = 0, dur = 1, hostPhase = 0;
function audio() { if (navigator.audioSession) navigator.audioSession.type = 'playback'; /* iPhone: auch im Lautlos-Modus */ if (!ctx) { ctx = new (window.AudioContext || window.webkitAudioContext)(); if (ctx.sampleRate !== outSr) { outSr = ctx.sampleRate; phraseDirty = true; } } ctx.resume(); return ctx; }
function buffer(L, R) { const b = audio().createBuffer(2, L.length, outSr); b.getChannelData(0).set(L); b.getChannelData(1).set(R); return b; }
function phaseNow() { if (juce) return hostPhase; return src ? ((ctx.currentTime - t0) / dur) % 1 : 0; }
function stopSource() { if (src) { try { src.stop(); } catch (e) {} src = null; } }
function startSource(phase = 0) {
  stopSource(); if (!loop) return;
  const b = buffer(loop[0], loop[1]); src = ctx.createBufferSource(); src.buffer = b; src.loop = true; src.connect(ctx.destination);
  dur = b.duration; t0 = ctx.currentTime - phase * dur; src.start(0, phase * dur);
}
function setPlay(on) {
  if (on && !raw) { generate(true); return; }
  playing = on;
  if (juce) juce.emitEvent('play', { on });
  else if (on) { audio(); if (phraseDirty) render(); startSource(0); } else stopSource();
  syncUI();
}
$('#play').onclick = () => setPlay(!playing);
function audition(i) {
  const s = slices[i]; if (!s) return;
  const seg = phrase.slice(s.a, s.b);
  if (juce) juce.emitEvent('audition', { sr:outSr, pcm:b64(interleave(seg, seg)) });
  else { const n = audio().createBufferSource(); n.buffer = buffer(seg, seg); n.connect(ctx.destination); n.start(); }
}

/* ---------- Sprachsynthese (Kokoro, laeuft lokal im Browser) ---------- */
const LIB = 'https://cdn.jsdelivr.net/npm/kokoro-js@1.2.1/dist/kokoro.web.js', MODEL = 'onnx-community/Kokoro-82M-v1.0-ONNX';
const workerCode = `let tts;onmessage=async e=>{const{id,text,voice,speed}=e.data;try{if(!tts){const{KokoroTTS}=await import('${LIB}');
tts=await KokoroTTS.from_pretrained('${MODEL}',{dtype:'q8',device:'wasm',progress_callback:p=>{if(p.status==='progress'&&/onnx/.test(p.file))postMessage({progress:p.progress,file:p.file})}});}
const a=await tts.generate(text,{voice,speed});postMessage({id,audio:a.audio,sr:a.sampling_rate});}catch(err){postMessage({id,error:String(err&&err.message||err)})}};`;
let worker = null, mainTts = null, jobs = 0, pending = new Map();
const progress = p => (lastProgress = Date.now()) && say(`Stimmen-Modell wird geladen (einmalig ca. 90 MB)… ${Math.round(p)}%${p >= 99.5 ? ' – Stimme wird berechnet…' : ''}`);
async function synthMain(text, voice, speed) {
  if (!mainTts) { const { KokoroTTS } = await import(LIB);
    mainTts = await KokoroTTS.from_pretrained(MODEL, { dtype:'q8', device:'wasm', progress_callback:p => p.status === 'progress' && /onnx/.test(p.file) && progress(p.progress) }); }
  const a = await mainTts.generate(text, { voice, speed }); return { audio:a.audio, sr:a.sampling_rate };
}
function synth(text, voice, speed) {
  if (worker === false) return synthMain(text, voice, speed);
  return new Promise((ok, fail) => {
    const fallback = () => { worker = false; pending.clear(); synthMain(text, voice, speed).then(ok, fail); };
    try {
      if (!worker) { worker = new Worker(URL.createObjectURL(new Blob([workerCode], { type:'text/javascript' })), { type:'module' });
        worker.onmessage = e => { const m = e.data; if (m.progress != null) return progress(m.progress); const j = pending.get(m.id); pending.delete(m.id); if (j) m.error ? j.fallback() : j.ok(m); }; }
      worker.onerror = () => [...pending.values()].forEach(j => j.fallback());
      const id = ++jobs; pending.set(id, { ok, fallback }); worker.postMessage({ id, text, voice, speed });
    } catch (e) { fallback(); }
  });
}
// Offline-Stimme (eSpeak): liegt in der Datei, braucht kein Internet und klingt robotisch
const OFFLINE = { preacher:['m3',28,135], priestess:['f2',22,120], diva:['f3',62,160], poet:['m7',25,130], disco:['f4',55,155], acid:['m4',38,165],
  uksoul:['m2',40,140,'en/en-rp'], whisper:['whisper',50,135], robo:['croak',35,145], ibiza:['f1',52,165,'en/en-rp'], ballroom:['f5',45,170], mc:['m1',48,170],
  choir:['f2',48,135], neon:['f3',55,165], radio:['f1',48,170], river:['f4',38,135], soft:['f2',52,140], sky:['f5',65,160], boss:['m1',22,155], latedj:['m2',30,130], raver:['m4',55,180], bigdaddy:['m7',8,120], soho:['f1',58,170,'en/en-rp'], velvet:['f4',35,130,'en/en-rp'], peak:['f5',60,160,'en/en-rp'], brixton:['m5',35,155,'en/en-rp'], teller:['m6',32,125,'en/en-rp'], basement:['m3',18,140,'en/en-rp'] };
function synthOffline(text, id) {
  const [variant, pitch, speed, voice] = OFFLINE[id];
  const w = meSpeak.speak(text, { rawdata:'array', variant, pitch, speed, voice:voice || 'en/en-us' });
  if (!w || w.length < 100) throw new Error('Offline-Stimme lieferte kein Audio');
  const d = new DataView(Uint8Array.from(w).buffer), sr = d.getUint32(24, true), n = (w.length - 44) >> 1, audio = new Float32Array(n);
  for (let i = 0; i < n; i++) audio[i] = d.getInt16(44 + i * 2, true) / 32768;
  return { audio, sr };
}
let naturalFailed = false, lastProgress = 0;
function synthNatural(text, voice, speed) { // bricht ab, wenn lange nichts passiert
  return new Promise((ok, fail) => {
    lastProgress = Date.now();
    const watch = setInterval(() => { if (Date.now() - lastProgress > 40000) { clearInterval(watch); fail(new Error('Zeitüberschreitung')); } }, 1000);
    synth(text, voice, speed).then(r => { clearInterval(watch); ok(r); }, e => { clearInterval(watch); fail(e); });
  });
}
let busy = false;
async function generate(thenPlay, thenChop) {
  const text = $('#text').value.trim();
  if (!text) return say('Bitte erst eine Phrase eingeben oder auswählen.');
  if (busy) return say('Stimme wird noch erzeugt…');
  busy = true; $('#gen').disabled = $('#load').disabled = true; say('Stimme wird erzeugt…');
  if (!juce) audio();
  try {
    let r = null, note = '';
    const v = VOICES.find(x => x.id === S.voice);
    if (S.engine === 'eleven') r = await synthEleven(text);
    else if (S.engine === 'natural' && !naturalFailed) {
      try { r = await synthNatural(text.toLowerCase(), v.k, v.speed); }
      catch (e) { naturalFailed = true; note = ' Die natürliche Stimme ließ sich nicht laden, das ist die Offline-Stimme.'; }
    }
    if (!r) { r = synthOffline(text.toLowerCase(), S.voice); if (S.engine === 'natural') { S.semi = v.semi; S.speed = v.speed; syncUI(); } }
    setSource(r.audio, r.sr, text);
    if (thenChop) chop();
    say((thenChop ? 'In den Editor geladen.' : 'Fertig.') + note);
    if (thenPlay || !juce) setPlay(true);
  } catch (e) { say('Fehler bei der Stimme: ' + e.message + (e instanceof TypeError ? ' (keine Verbindung)' : '')); }
  busy = false; $('#gen').disabled = $('#load').disabled = false;
}
$('#gen').onclick = () => generate(false);
$('#load').onclick = () => generate(false, true);
$('#engine').onchange = e => { S.engine = e.target.value; naturalFailed = false; chooseVoice(S.voice); if (S.engine === 'eleven') loadEleven(); };

/* ---------- ElevenLabs (optional, eigener Zugang) ---------- */
// Der Schluessel bleibt nur auf diesem Rechner und wird nie im Projekt gespeichert
const elKey = () => $('#elKey').value.trim();
try { $('#elKey').value = localStorage.getItem('housevox-el') || ''; } catch (e) {}
async function eleven(path, body) {
  if (!elKey()) throw new Error('Bitte zuerst deinen ElevenLabs API-Key eintragen.');
  const r = await fetch('https://api.elevenlabs.io/v1/' + path, { method:body ? 'POST' : 'GET', headers:Object.assign({ 'xi-api-key':elKey() }, body && { 'content-type':'application/json' }), body:body && JSON.stringify(body) });
  if (!r.ok) throw new Error('ElevenLabs antwortet mit Fehler ' + r.status + (r.status === 401 ? ' (API-Key prüfen)' : ''));
  return r;
}
async function loadEleven() {
  if (!elKey()) return say('ElevenLabs: API-Key eintragen, dann erscheinen deine Stimmen.');
  try {
    const list = (await (await eleven('voices')).json()).voices || [], sel = $('#elVoice'); sel.textContent = '';
    list.forEach(v => sel.add(new Option(v.name, v.voice_id)));
    try { localStorage.setItem('housevox-el', elKey()); } catch (e) {}
    say(list.length + ' ElevenLabs-Stimmen geladen.');
  } catch (e) { say(e.message); }
}
$('#elKey').onchange = loadEleven;
async function synthEleven(text) {
  if (!$('#elVoice').value) await loadEleven();
  if (!$('#elVoice').value) throw new Error('Keine ElevenLabs-Stimme ausgewählt.');
  const r = await eleven('text-to-speech/' + $('#elVoice').value + '?output_format=mp3_44100_128', { text, model_id:'eleven_multilingual_v2' });
  const c = new (window.AudioContext || window.webkitAudioContext)(), b = await c.decodeAudioData(await r.arrayBuffer()); c.close();
  return { audio:Float32Array.from(b.getChannelData(0)), sr:b.sampleRate };
}
function setSource(audioData, sr, text) {
  raw = DSP.trim(Float32Array.from(audioData), sr); rawSr = sr; S.text = text || '';
  S.markers = [{ id:1, pos:0 }]; S.nextId = 2; S.chopped = false; S.arranged = false; sel = 1; phraseDirty = true; clearTimeout(timer); render();
}
function chop() {
  if (!raw) { say('Erst GENERATE drücken oder Audio laden.'); return; }
  const m = S.text ? DSP.wordMarkers(raw, rawSr, S.text) : DSP.onsets(raw, rawSr);
  S.markers = m.map((p, i) => ({ id:i + 1, pos:p / raw.length })); S.nextId = m.length + 1; S.chopped = true; S.arranged = false;
  phraseDirty = true; render(); say(`${m.length} Slices gesetzt. Linien verschieben, Doppelklick für neue.`);
  $('#editor').scrollIntoView({ block:'nearest', behavior:'smooth' });
}
$('#chop').onclick = chop;
$('#import').onclick = () => $('#file').click();
async function loadFile(f) {
  if (!f) return;
  try {
    const c = new (window.AudioContext || window.webkitAudioContext)(), b = await c.decodeAudioData(await f.arrayBuffer()); c.close();
    if (b.duration > 30) return say('Bitte höchstens 30 Sekunden laden.');
    const m = Float32Array.from(b.getChannelData(0));
    if (b.numberOfChannels > 1) { const r = b.getChannelData(1); for (let i = 0; i < m.length; i++) m[i] = (m[i] + r[i]) / 2; }
    setSource(m, b.sampleRate, ''); say(f.name + ' geladen. ✂ CHOP setzt Slices an den Anschlägen.');
  } catch (e) { say('Datei konnte nicht gelesen werden.'); }
}
$('#file').onchange = e => { loadFile(e.target.files[0]); e.target.value = ''; };
addEventListener('dragover', e => e.preventDefault());
addEventListener('drop', e => { e.preventDefault(); if (e.dataTransfer.files[0]) loadFile(e.dataTransfer.files[0]); });

/* ---------- Slice-Editor ---------- */
const wave = $('#wave'), grid = $('#grid');
function prep(c) { const r = c.getBoundingClientRect(), d = devicePixelRatio || 1; c.width = r.width * d; c.height = r.height * d; const g = c.getContext('2d'); g.scale(d, d); return [g, r.width, r.height]; }
const COL = ['#e8b04a','#e8764e','#58b6d8','#8a63d8','#d65fae','#6fcf97'];
const colOf = id => COL[(id - 1) % COL.length];
const clipLen = c => { if (c.len) return c.len; const s = slices.find(k => k.id === c.slice); return s ? (s.b - s.a) / DSP.stepSamples(S.bpm, outSr) : 1; };
function draw() {
  let [g, w, h] = prep(wave);
  if (!phrase) { g.fillStyle = '#959caa'; g.textAlign = 'center'; g.fillText('GENERATE oder Audio hierher ziehen', w / 2, h / 2); }
  else {
    const n = phrase.length;
    slices.forEach((s, i) => {
      const x0 = s.a / n * w, x1 = s.b / n * w;
      if (s.id === sel) { g.fillStyle = '#ffffff14'; g.fillRect(x0, 0, x1 - x0, h); }
      g.fillStyle = colOf(s.id);
      for (let x = Math.floor(x0); x < x1; x++) { let p = 0; for (let k = x / w * n | 0, e = (x + 1) / w * n | 0; k < e; k += 4) p = Math.max(p, Math.abs(phrase[k] || 0)); const y = Math.min(1, p * 1.4) * (h / 2 - 14); g.fillRect(x, h / 2 - y, 1, y * 2 + 1); }
      g.fillText(i + 1, x0 + 4, h - 5);
      if (i) { g.fillStyle = '#fff'; g.fillRect(x0 - .75, 0, 1.5, h); g.beginPath(); g.moveTo(x0 - 7, 0); g.lineTo(x0 + 7, 0); g.lineTo(x0, 11); g.fill(); }
    });
    if (S.chopped && S.text) { g.fillStyle = '#e8eaf0'; g.textAlign = 'left'; const words = S.text.split(/\s+/); if (words.length === slices.length) slices.forEach((s, i) => g.fillText(words[i], s.a / n * w + 5, 22, Math.max(1, (s.b - s.a) / n * w - 8))); }
  }
  [g, w, h] = prep(grid);
  const steps = S.bars * 16, sw = w / steps;
  for (let i = 0; i <= steps; i++) { g.fillStyle = i % 16 === 0 ? '#8a93a5' : i % 4 === 0 ? '#454c5a' : '#232833'; if (i % 4 === 0 || sw > 5) g.fillRect(i * sw, 0, 1, h); }
  if (phrase) S.clips.forEach((c, i) => {
    const s = slices.find(x => x.id === c.slice); if (!s) return;
    const x = c.step * sw, cw = Math.max(8, clipLen(c) * sw), y = 8 + (i % 3) * 26;
    g.globalAlpha = c.mute ? .25 : .85; g.fillStyle = colOf(c.slice); g.fillRect(x + 1, y, cw - 2, 23); g.globalAlpha = 1;
    if (i === selClip) { g.strokeStyle = '#fff'; g.lineWidth = 2; g.strokeRect(x + 1, y, cw - 2, 23); }
    g.fillStyle = '#ffffffb0'; g.fillRect(x + cw - 5, y + 5, 2, 13); // Griff zum Dehnen
    g.fillStyle = '#10131a'; g.fillText(`${slices.indexOf(s) + 1}${c.rev ? ' ◀' : ''}${c.semi ? ' ' + (c.semi > 0 ? '+' : '') + c.semi : ''}`, x + 4, y + 15);
  });
}
const pos = (c, e) => { const r = c.getBoundingClientRect(); return [e.clientX - r.left, e.clientY - r.top, r.width, r.height]; };
function markerAt(x, w) { return slices.findIndex((s, i) => i && Math.abs(s.a / phrase.length * w - x) < 10); }
let lastTap = 0, lastX = 0;
wave.onpointerdown = e => {
  if (!phrase) return; const [x, , w] = pos(wave, e); wave.setPointerCapture(e.pointerId);
  const i = markerAt(x, w);
  if (e.timeStamp - lastTap < 320 && Math.abs(x - lastX) < 8 && i < 0) { lastTap = 0; addMarker(x / w); return; }
  lastTap = e.timeStamp; lastX = x;
  if (i > 0) {
    sel = slices[i].id; const m = S.markers.find(k => k.id === sel);
    const min = slices[i - 1].a / phrase.length + .004, max = slices[i].b / phrase.length - .004;
    let moved = false;
    wave.onpointermove = ev => { moved = true; m.pos = clamp(pos(wave, ev)[0] / w, min, max); slices = sliceList(); draw(); };
    wave.onpointerup = wave.onpointercancel = () => { wave.onpointermove = null; if (moved) changed(); };
    draw();
  } else { const j = slices.findIndex(s => x / w * phrase.length < s.b); sel = slices[Math.max(0, j)].id; draw(); audition(Math.max(0, j)); }
};
function addMarker(frac) {
  if (!phrase || S.markers.some(m => Math.abs(m.pos - frac) < .005)) return;
  const old = slices.find(s => frac * phrase.length < s.b) || slices[slices.length - 1], id = S.nextId++;
  const offset = (frac * phrase.length - old.a) / DSP.stepSamples(S.bpm, outSr);
  S.markers.push({ id, pos:frac }); slices = sliceList(); sel = id; S.chopped = true;
  if (!S.arranged) layout();
  else S.clips.filter(c => c.slice === old.id).forEach(c => S.clips.push({ slice:id, step:Math.min(S.bars * 16 - 1, Math.round(c.step + offset)), semi:c.semi, rev:c.rev, mute:c.mute }));
  render();
}
function removeMarker() {
  const i = slices.findIndex(s => s.id === sel); if (i <= 0) return say('Zum Löschen eine Slice ab Nummer 2 antippen.');
  S.markers = S.markers.filter(m => m.id !== sel); S.clips = S.clips.filter(c => c.slice !== sel); sel = slices[i - 1].id; selClip = -1;
  slices = sliceList(); if (!S.arranged) layout(); render();
}
$('#addSlice').onclick = () => { const s = slices.find(x => x.id === sel) || slices[0]; if (s) addMarker((s.a + s.b) / 2 / phrase.length); };
$('#delSlice').onclick = removeMarker;

/* ---------- Loop-Grid ---------- */
grid.onpointerdown = e => {
  if (!phrase) return; const [x, y, w] = pos(grid, e), sw = w / (S.bars * 16), edge = e.pointerType === 'mouse' ? 8 : 14;
  let hit = -1, resize = false;
  S.clips.forEach((c, i) => { if (!slices.some(k => k.id === c.slice)) return; const cx = c.step * sw, cw = Math.max(8, clipLen(c) * sw), cy = 8 + (i % 3) * 26;
    if (x >= cx && x < cx + cw + 4 && y >= cy && y < cy + 23) { hit = i; resize = x > cx + cw - Math.min(edge, cw / 2); } });
  selClip = hit; if (hit < 0) return draw();
  if (e.altKey && !resize) { S.clips.push(Object.assign({}, S.clips[hit])); selClip = S.clips.length - 1; }
  const c = S.clips[selClip], off = x - c.step * sw, startLen = clipLen(c); sel = c.slice; let moved = e.altKey && !resize;
  grid.setPointerCapture(e.pointerId);
  grid.onpointermove = ev => {
    const q = ev.shiftKey ? .25 : 1, px = pos(grid, ev)[0];
    if (resize) { if (Math.abs(px - x) < 4 && !moved) return; const len = clamp(Math.round((px / sw - c.step) / q) * q, q, S.bars * 16); if (len !== c.len) { c.len = len; moved = true; draw(); } return; }
    const s = clamp(Math.round((px - off) / sw / q) * q, 0, S.bars * 16 - q); if (s !== c.step) { c.step = s; moved = true; draw(); }
  };
  grid.onpointerup = grid.onpointercancel = () => { grid.onpointermove = null; if (moved) { S.arranged = true; changed(); } else audition(slices.findIndex(s => s.id === c.slice)); };
  draw();
};
function editClip(f) { const c = S.clips[selClip]; if (!c) return say('Erst einen Block im Loop-Raster antippen.'); f(c); S.arranged = true; render(); }
$('#cLong').onclick = () => editClip(c => c.len = Math.min(S.bars * 16, Math.floor(clipLen(c)) + 1));
$('#cShort').onclick = () => editClip(c => c.len = Math.max(1, Math.ceil(clipLen(c)) - 1));
$('#cOrig').onclick = () => editClip(c => delete c.len);
$('#cDup').onclick = () => editClip(c => { const len = Math.max(1, Math.round(clipLen(c))); S.clips.push(Object.assign({}, c, { step:(c.step + len) % (S.bars * 16) })); selClip = S.clips.length - 1; });
$('#cRev').onclick = () => editClip(c => c.rev = !c.rev);
$('#cMute').onclick = () => editClip(c => c.mute = !c.mute);
$('#cUp').onclick = () => editClip(c => c.semi = Math.min(12, c.semi + 1));
$('#cDown').onclick = () => editClip(c => c.semi = Math.max(-12, c.semi - 1));
$('#cDel').onclick = () => editClip(() => { S.clips.splice(selClip, 1); selClip = -1; });
$('#cFill').onclick = () => {
  if (!phrase || !S.clips.length) return;
  const end = Math.max(...S.clips.map(c => c.step + clipLen(c)));
  const len = Math.ceil(end / 16) * 16, base = S.clips.filter(c => c.step < len);
  for (let o = len; o < S.bars * 16; o += len) for (const c of base) if (!S.clips.some(k => k.step === c.step + o)) S.clips.push(Object.assign({}, c, { step:c.step + o }));
  S.arranged = true; render(); if (len >= S.bars * 16) say('Die Phrase füllt den Loop schon – mehr Takte wählen.');
};
$('#cShuffle').onclick = () => { if (!phrase) return; const ids = S.clips.map(c => c.slice); for (let i = ids.length - 1; i > 0; i--) { const j = Math.random() * (i + 1) | 0; [ids[i], ids[j]] = [ids[j], ids[i]]; } S.clips.forEach((c, i) => c.slice = ids[i]); S.arranged = true; render(); };
$('#cReset').onclick = () => { layout(); render(); };
addEventListener('keydown', e => {
  if (/TEXTAREA|INPUT|SELECT/.test(e.target.tagName)) return;
  if (e.code === 'Space') { e.preventDefault(); setPlay(!playing); }
  else if (e.key === 'Delete' || e.key === 'Backspace') { e.preventDefault(); selClip >= 0 ? $('#cDel').onclick() : removeMarker(); }
  else if (/^[1-9]$/.test(e.key)) audition(+e.key - 1);
});

/* ---------- Export ---------- */
let exportUrl = null;
const fileName = () => `HouseVox_${(S.text || 'loop').replace(/[^\p{L}\p{N}]+/gu, '-').slice(0, 30)}_${Math.round(S.bpm)}bpm_${S.bars}bar.wav`;
function makeExport() { if (exportUrl) URL.revokeObjectURL(exportUrl); exportUrl = URL.createObjectURL(new Blob([DSP.wav(loop[0], loop[1], outSr)], { type:'audio/wav' })); }
$('#save').onclick = () => { if (!exportUrl) return say('Noch kein Loop.'); const a = document.createElement('a'); a.href = exportUrl; a.download = fileName(); a.click(); };
$('#dragTile').ondragstart = e => { if (!exportUrl) return e.preventDefault(); e.dataTransfer.setData('DownloadURL', `audio/wav:${fileName()}:${exportUrl}`); e.dataTransfer.effectAllowed = 'copy'; };

/* ---------- Host-Sync ---------- */
let midi = null, ticks = [], tickCount = 0;
$('#host').onclick = async () => {
  S.host = !S.host; syncUI();
  if (juce) { juce.emitEvent('sync', { on:S.host }); return; }
  if (!S.host) { if (midi) midi.inputs.forEach(i => i.onmidimessage = null); return say('Host-Sync aus.'); }
  if (!navigator.requestMIDIAccess) { S.host = false; syncUI(); return say('Dieser Browser kann kein MIDI. Host-Sync geht im Plugin oder in Chrome per MIDI-Clock.'); }
  try {
    midi = await navigator.requestMIDIAccess();
    midi.inputs.forEach(i => i.onmidimessage = m => {
      const b = m.data[0];
      if (b === 0xFA) { tickCount = 0; ticks = []; setPlay(true); }
      else if (b === 0xFC) setPlay(false);
      else if (b === 0xF8) { ticks.push(m.timeStamp); if (ticks.length > 49) ticks.shift(); if (++tickCount % 48 === 0 && ticks.length > 24) { const bpm = Math.round(60000 / ((ticks[ticks.length - 1] - ticks[0]) / (ticks.length - 1) * 24) * 10) / 10; if (Math.abs(bpm - S.bpm) > .3) { S.bpm = bpm; syncUI(); changed(true); } } }
    });
    say('Wartet auf MIDI-Clock: in der DAW Sync an den IAC-Bus senden.');
  } catch (e) { S.host = false; syncUI(); say('MIDI-Zugriff abgelehnt.'); }
};

/* ---------- Speichern ---------- */
function interleave(L, R) { const a = new Int16Array(L.length * 2); for (let i = 0; i < L.length; i++) { a[2 * i] = clamp(L[i], -1, 1) * 32767; a[2 * i + 1] = clamp(R[i], -1, 1) * 32767; } return a; }
function b64(a) { const u = new Uint8Array(a.buffer, a.byteOffset, a.byteLength); let s = ''; for (let i = 0; i < u.length; i += 32768) s += String.fromCharCode.apply(null, u.subarray(i, i + 32768)); return btoa(s); }
function unb64(s) { const b = atob(s), u = new Uint8Array(b.length); for (let i = 0; i < b.length; i++) u[i] = b.charCodeAt(i); return new Int16Array(u.buffer); }
let saveTimer = 0;
function snapshot() { return JSON.stringify({ S:Object.assign({}, S, { text:S.text, box:$('#text').value }), fx, rawSr, raw:raw ? b64(Int16Array.from(raw, v => clamp(v, -1, 1) * 32767)) : null }); }
function save() { clearTimeout(saveTimer); saveTimer = setTimeout(() => { const s = snapshot(); if (juce) juce.emitEvent('state', { json:s }); else try { localStorage.setItem('housevox', s); } catch (e) {} }, 400); }
function restore(json) {
  try {
    const d = JSON.parse(json); Object.assign(S, d.S); for (const k in fx) Object.assign(fx[k], d.fx[k]);
    if (!juce) S.host = false;
    if (d.S.box) $('#text').value = d.S.box;
    if (d.raw) { raw = Float32Array.from(unb64(d.raw), v => v / 32767); rawSr = d.rawSr; phraseDirty = true; }
    syncUI(); render();
  } catch (e) {}
}

/* ---------- Visualizer ---------- */
const viz = $('#viz').getContext('2d');
function animate(t) {
  const amt = k => fx[k].on ? (k === 'drive' || k === 'crush' ? fx[k].amount : k === 'filter' ? .7 : Math.min(1, fx[k].mix * 1.4)) : .05;
  const axes = [['V', amt('vocoder'), '#8a63d8'], ['F', amt('filter'), '#58b6d8'], ['R', amt('reverb'), '#6fcf97'], ['E', Math.max(amt('delay'), amt('pingpong'), amt('tape')), '#d65fae'], ['D', Math.max(amt('drive'), amt('crush')), '#e8b04a']];
  let level = 0;
  if (playing && loop) { const p = phaseNow() * loop[0].length | 0; for (let i = p; i < p + 1024; i += 8) level = Math.max(level, Math.abs(loop[0][i] || 0)); }
  viz.clearRect(0, 0, 440, 440); viz.lineWidth = 1.2;
  for (let ring = 14; ring > 0; ring--) {
    viz.beginPath(); viz.strokeStyle = axes[ring % 5][2]; viz.globalAlpha = .25 + ring / 22;
    for (let i = 0; i <= 120; i++) {
      const a = i / 120 * Math.PI * 2 - Math.PI / 2, u = i / 24 % 5, j = u | 0, f = u - j;
      const v = axes[j % 5][1] * (1 - f) + axes[(j + 1) % 5][1] * f, spike = Math.pow(Math.abs(Math.cos(u * Math.PI)), 3);
      const r = ring / 14 * (60 + v * 90 * (.35 + .65 * spike) + level * 45) + Math.sin(a * 7 + t / 700 + ring) * (3 + level * 12);
      viz.lineTo(220 + r * Math.cos(a), 220 + r * Math.sin(a));
    }
    viz.stroke();
  }
  viz.globalAlpha = 1; viz.font = '18px sans-serif'; viz.textAlign = 'center';
  axes.forEach(([n, , c], i) => { const a = i / 5 * Math.PI * 2 - Math.PI / 2; viz.fillStyle = c; viz.fillText(n, 220 + 205 * Math.cos(a), 226 + 205 * Math.sin(a)); });
  if (playing && phrase) { draw(); const [g, w, h] = [grid.getContext('2d'), grid.getBoundingClientRect().width, grid.getBoundingClientRect().height]; g.fillStyle = '#fff'; g.fillRect(phaseNow() * w, 0, 2, h); }
  requestAnimationFrame(animate);
}

/* ---------- Trackliste ---------- */
function list(q = '') { const ol = $('#tracks'); ol.textContent = ''; TRACKS.forEach(([t, a, v], i) => { if (!(t + a + v).toLowerCase().includes(q.toLowerCase())) return; const li = document.createElement('li'); li.value = i + 1; li.textContent = `${t} – ${a} `; const s = document.createElement('small'); s.textContent = `(${v})`; li.appendChild(s); ol.appendChild(li); }); }
$('#trackSearch').oninput = e => list(e.target.value);

/* ---------- Start ---------- */
addEventListener('resize', draw);
list(); syncUI(); draw(); requestAnimationFrame(animate);
if (juce) {
  juce.addEventListener('restore', d => { if (d.sr) outSr = d.sr; if (d.json) restore(d.json); });
  juce.addEventListener('host', d => {
    hostPhase = d.phase;
    if (d.sr && d.sr !== outSr) { outSr = d.sr; changed(true); }
    if (S.host && d.bpm && Math.abs(d.bpm - S.bpm) > .05) { S.bpm = d.bpm; syncUI(); changed(true); }
    if (d.running !== playing) { playing = d.running; syncUI(); if (!playing) draw(); }
  });
  juce.emitEvent('ready', {});
} else { try { ctx = new (window.AudioContext || window.webkitAudioContext)(); outSr = ctx.sampleRate; } catch (e) {} try { const s = localStorage.getItem('housevox'); if (s) restore(s); } catch (e) {} }
window.HV = { setSource, chop, S, fx, render, get loop() { return loop; }, get slices() { return slices; } };
})();
