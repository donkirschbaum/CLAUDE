// Werksklaenge und Werkskits. Alles entsteht regelbasiert und immer gleich (fester Zufall), deshalb liegen keine Datenmengen bei.
if (typeof module !== 'undefined') Object.assign(globalThis, require('./params.js'));
const TI = {}, MI = {}; TPAR.forEach((d,i)=>TI[d[0]]=i); MPAR.forEach((d,i)=>MI[d[0]]=i);
const rnd = s => { let a = (s*2654435761)>>>0; return () => { a = (a+0x6D2B79F5)>>>0; let t = Math.imul(a^a>>>15, 1|a); t = t+Math.imul(t^t>>>7, 61|t)^t; return ((t^t>>>14)>>>0)/4294967296; }; };
const clamp = (x,a,b) => x<a?a:x>b?b:x;
const packStep = s => (((s.kind||0) | (s.vel??100)<<2 | ((s.note||0)+32)<<9 | (s.cond||0)<<15 | (s.rtg||0)<<20 | (s.curve||0)<<23 | ((s.micro||0)+32)<<25 | (s.slide?1:0)<<31)>>>0);
const unpackStep = x => ({kind:x&3, vel:x>>>2&127, note:(x>>>9&63)-32, cond:x>>>15&31, rtg:x>>>20&7, curve:x>>>23&3, micro:(x>>>25&63)-32, slide:x>>>31});
const EMPTY = packStep({}); const newPat = () => ({s:new Array(832).fill(EMPTY), l:new Array(13).fill(16), r:new Array(13).fill(4), m:0, k:[]});

// Grundklaenge je Maschine: Name, Tonhoehe, Ausklang, Makro A-E, Zusaetze
const S = [
 [['Amboss',0,.42,.55,.35,.35,.3,.15],['Ramme',-3,.55,.7,.28,.5,.6,.3],['Presse',2,.3,.45,.2,.2,.1,.05],['Dampfhammer',-1,.62,.62,.45,.45,.85,.4,'drv=.25']],
 [['Tiefbau',0,.55,.18,.25,.25,.1,.2],['Grube',-2,.8,.1,.3,.1,.05,.1],['Pochwerk',3,.35,.3,.2,.5,.4,.5],['Fundament',-4,.68,.22,.4,.3,.6,.3]],
 [['Funkenschlag',0,.4,.5,.4,.45,.3,.1],['Kolben',2,.35,.6,.65,.7,.2,.4],['Generator',-3,.55,.45,.12,.8,.5,.2],['Turbine',4,.3,.7,.85,.35,.15,.7]],
 [['Bakelit',0,.4,.4,.3,.3,.1,.2],['Gummi',-2,.5,.55,.5,.1,.3,.45],['Hartplast',5,.28,.35,.2,.6,.5,.3],['Spule',1,.45,.7,.6,.2,.7,.6]],
 [['Filz',0,.5,.35,.3,.3,.2,.1],['Samt',-3,.62,.25,.4,.15,.1,.3],['Watte',2,.4,.45,.2,.55,.35,.05],['Nebelkick',-1,.7,.3,.5,.4,.5,.6]],
 [['Nadel',0,.4,.5,.25,.5,.3,.2],['Meissel',2,.32,.65,.2,.8,.55,.35],['Sägeblatt',-2,.5,.5,.4,.4,.8,.7,'drv=.2'],['Nagel',5,.25,.8,.15,.6,.2,.1]],
 [['Holzkessel',0,.45,.4,.35,.3,.2,.3],['Probenraum',2,.4,.6,.5,.45,.5,.2],['Pauke',-4,.65,.25,.6,.6,.3,.5],['Trockenraum',4,.3,.5,.2,.1,.05,.15]],
 [['Schmiede',0,.4,.45,.6,.4,.5,.3],['Blechschere',4,.3,.6,.8,.3,.75,.5],['Bolzen',-3,.35,.35,.45,.25,.35,.2],['Schlagbohrer',1,.5,.7,.7,.6,.6,.4,'drv=.25']],
 [['Zeche',0,.35,.3,.55,.4,.5,.2],['Kohle',-3,.45,.2,.7,.55,.3,.3],['Funken',5,.25,.6,.6,.25,.8,.1],['Schacht',-1,.5,.4,.4,.7,.4,.6]],
 [['Relais',0,.35,.4,.4,.5,.35,.2],['Trafo',-4,.45,.7,.2,.4,.5,.5],['Kontakt',6,.25,.55,.7,.6,.25,.15],['Kurzschluss',2,.4,.9,.85,.45,.4,.4]],
 [['Ahorn',0,.4,.6,.3,.45,.5,.3],['Birke',3,.35,.75,.5,.35,.65,.4],['Buche',-3,.45,.5,.2,.5,.35,.2],['Kiefer',5,.28,.65,.7,.25,.55,.5]],
 [['Werkhalle',0,.4,.55,.4,.5,.5,.3],['Kellerraum',-2,.45,.65,.25,.75,.4,.25],['Messing',3,.35,.45,.8,.3,.6,.4],['Gemeindesaal',1,.5,.7,.5,.9,.45,.2]],
 [['Neunzehn',0,.35,.4,.6,.35,.45,.4],['Schnalle',4,.25,.5,.5,.2,.7,.7],['Volldampf',-2,.45,.6,.8,.55,.5,.5],['Halbschuh',2,.3,.25,.4,.3,.35,.2]],
 [['Handwerk',0,.35,.3,.45,.3,.15,.2],['Belegschaft',-3,.45,.7,.7,.5,.1,.6],['Klatschbrett',4,.2,.1,.3,.1,.4,.1],['Kantine',0,.5,.5,.55,.75,.2,.4]],
 [['Finger',0,.3,.4,.6,.2,.4,.1],['Zunge',4,.25,.6,.8,.1,.6,0],['Schnalzer',-5,.35,.3,.4,.4,.5,.5],['Knöchel',-2,.3,.2,.5,.15,.3,.3]],
 [['Zollstock',0,.4,.4,.5,.3,.2,.2],['Winkel',5,.3,.7,.6,.5,.4,.1],['Kantholz',-5,.45,.5,.3,.2,.1,.6],['Schraubstock',2,.35,.9,.7,.4,.7,.3]],
 [['Kante',0,.35,.4,.4,.35,.15,.1],['Leiste',7,.25,.6,.5,.3,.3,.05],['Türrahmen',-7,.5,.3,.3,.4,.2,.5],['Scharnier',3,.4,.5,.75,.2,.7,.1]],
 [['Klotz',0,.35,.3,.2,.3,.2,.2],['Bambus',5,.4,.5,.1,.15,.5,.3],['Tempel',-6,.5,.4,.15,.2,.7,.4],['Dübel',10,.2,.2,.4,.4,.1,.1]],
 [['Bottich',0,.45,.35,.35,.2,.15,.2],['Kessel',-4,.55,.45,.5,.3,.3,.3],['Fass',5,.4,.3,.3,.15,.4,.15],['Trog',9,.35,.55,.4,.25,.2,.4]],
 [['Eimer',0,.4,.3,.3,.15,.4,.2],['Kanister',-5,.5,.4,.45,.25,.3,.4],['Kübel',5,.35,.3,.25,.2,.5,.3],['Tonne',-9,.6,.45,.5,.3,.2,.5]],
 [['Leder',0,.4,.4,.3,.25,.4,.2],['Fell',-5,.5,.5,.15,.35,.3,.1],['Handkante',4,.25,.3,.8,.2,.6,.5],['Trommelfell',7,.35,.6,.4,.5,.5,.3]],
 [['Zischer',0,.35,.2,.55,.3,.2,.1],['Zünder',3,.2,.1,.7,.5,.1,.3],['Ventil',-4,.45,.4,.4,.2,.4,.2],['Düse',1,.28,.6,.65,.15,.3,0]],
 [['Blechhut',0,.35,.5,.5,.3,.6,.2],['Uhrwerk',4,.2,.7,.65,.5,.7,.05],['Spänehut',-3,.4,.4,.35,.2,.5,.5],['Federstahl',2,.3,.85,.8,.35,.65,.15]],
 [['Prüfstand',0,.35,.5,.55,.4,.3,.15],['Messgerät',5,.25,.8,.7,.2,.6,.05],['Kaltlicht',-4,.4,.3,.6,.6,.2,.35],['Röntgen',2,.3,.65,.8,.1,.8,.25]],
 [['Dampf',0,.45,.25,.55,.25,.2,.1],['Ablass',-3,.6,.5,.45,.2,.3,.1],['Sauger',3,.35,.15,.7,.35,.1,.3],['Überdruck',1,.7,.35,.6,.3,.5,.2]],
 [['Blechdach',0,.45,.5,.5,.25,.6,.2],['Rüttler',4,.35,.75,.65,.4,.7,.1],['Wellblech',-4,.6,.6,.3,.2,.45,.35],['Schleifer',2,.5,.9,.8,.3,.65,.5]],
 [['Gusseisen',0,.45,.5,.5,.3,.3,.2],['Scheibe',-3,.6,.3,.45,.4,.5,.1],['Deckel',4,.35,.7,.6,.5,.2,.35],['Schwungrad',-1,.75,.6,.55,.2,.6,.3]],
 [['Zinkblech',0,.45,.5,.45,.3,.6,.25],['Kupferplatte',-5,.6,.35,.3,.2,.5,.1],['Chrom',4,.4,.8,.7,.4,.7,.2],['Rost',-2,.7,.9,.6,.3,.4,.55]],
 [['Kesselrand',0,.45,.5,.6,.35,.3,.1],['Signal',4,.35,.8,.5,.5,.2,.05],['Kufe',-3,.6,.3,.7,.25,.5,.2],['Drehscheibe',1,.7,.4,.55,.4,.4,.3]],
 [['Pausenglocke',0,.35,.4,.45,.2,.1,.2],['Kuhweide',-5,.45,.5,.35,.3,.15,.4],['Zählwerk',7,.25,.3,.6,.4,.3,.1],['Ampel',3,.4,.7,.5,.1,.5,.3]],
 [['Hupe',0,.35,.4,.35,.2,.2,.3],['Rohrpost',-7,.5,.6,.5,.15,.4,.5],['Klangstab',9,.4,.25,.6,.1,.1,.4],['Schweissnaht',2,.45,.9,.75,.35,.6,.3]],
 [['Lüftung',0,.4,.1,.6,.15,.5,0],['Bandsäge',-3,.5,.5,.55,.5,.7,.2],['Staubwolke',2,.6,.2,.75,.1,.35,.6],['Störung',0,.35,.85,.5,.6,.2,.3]],
 [['Schalter',0,.3,.4,.4,0,.1,.3],['Zähler',5,.4,.6,.7,.5,.3,.2],['Ticker',10,.2,.75,.5,.8,.15,.1],['Klopfgeist',-4,.5,.35,.85,.3,.6,.5]],
 [['Sandkiste',0,.4,.4,.5,.2,.2,0],['Granulat',3,.3,.2,.65,.5,.3,.4],['Kies',-4,.45,.6,.35,.7,.2,.3],['Reis',5,.25,.3,.75,.1,.5,.2]],
 [['Fliessband',0,.45,.5,0,.25,0,.4,'cut=.5;fen=.25;fdc=.35;res=.3'],['Dieselbass',-12,.5,.8,0,.4,.1,.5,'cut=.42;fen=.3;fdc=.3;res=.25;drv=.3'],['Quintkran',0,.5,.3,.292,.2,0,.5,'cut=.55;fen=.2'],['Oktavpumpe',0,.35,.6,.5,.15,.15,.45,'cut=.48;fen=.35;fdc=.25;res=.45']],
 [['Rechenzentrum',0,.4,.4,0,.5,.1,0,'cut=.8'],['Automat',12,.35,.7,.55,.7,0,0,'cut=.85'],['Lochkarte',0,.3,.2,.2,.6,.3,.15],['Steuerung',-12,.45,.6,0,.5,.15,.05,'cut=.6;fen=.2']],
 [['Rohstahl',0,.45,.1,.4,.05,0,.1,'cut=.45;fen=.35;fdc=.3;res=.35'],['Säurebad',0,.4,.05,0,0,0,0,'cut=.36;fen=.45;fdc=.3;res=.75;drv=.35'],['Schlacke',-12,.55,.6,.6,.15,.1,.5,'cut=.5;fen=.2;drv=.3'],['Walzwerk',-12,.5,.3,.7,0,.2,.3,'cut=.4;fen=.3;res=.2']],
 [['Lichtbogen',0,.35,.6,.35,.1,.3,.1],['Laserschnitt',12,.25,.8,.2,.3,.5,0],['Bremsspur',-5,.6,.5,.6,.2,.2,.25],['Entladung',0,.45,.9,.5,.6,.7,.4]],
 [['Schichtende',0,.5,.35,.5,.5,.1,.2],['Kristall',12,.55,.5,.86,.3,.05,.3],['Stimmgabel',0,.6,.15,.22,.6,0,.1],['Hüttenglocke',-12,.7,.6,.36,.5,.3,.6]],
 [['Betonstab',0,.35,.25,0,.5,.3,.35,'cut=.75'],['Hallendach',0,.6,.45,.3,.4,.6,.25,'rev=.4;dly=.3'],['Nachtschicht',-12,.5,.65,.6,.6,.4,.3,'cut=.6;dly=.35'],['Werkssirene',0,.4,.75,0,.9,.5,.6]],
];
const TREAT = [ ['',()=>{}], ['kurz',p=>{p.dec*=.55;p.adc=.45;}], ['lang',p=>{p.dec=Math.min(1,p.dec*1.35+.08);p.rev=(p.rev||0)+.15;}], ['tief',(p,m)=>{p.tune=clamp(p.tune-5,-24,24);if(m<21||m>30)p.cut=Math.min(p.cut??1,.82);}], ['hell',p=>{p.tune=clamp(p.tune+4,-24,24);p.mc=Math.min(1,p.mc+.2);p.res=.25;}],
 ['verzerrt',(p,m)=>{p.drv=.55;if(m<21||m>30)p.cut=Math.min(p.cut??1,.85);p.vol=.72;}], ['im Raum',p=>{p.rev=.5;p.dly=Math.max(p.dly||0,.15);}], ['geschichtet',(p,m,r)=>{const f=MACHINES[m][2];const q={kick:[3,5,37,45],snare:[4,38,39,3],clap:[39,3,14],rim:[4,2,15],tom:[43,5,45],hat:[2,11,10],ohat:[11,10,32],cym:[32,13,14],bell:[12,13,15],noise:[6,7,36],synth:[24,27,25,17]}[f];p.smp=q[r()*q.length|0];p.sml=.5;p.spt=Math.round(r()*6-3);}] ];
const parseX = x => { const o = {}; (x||'').split(';').forEach(q=>{ const [k,v]=q.split('='); if (k) o[k]=+v; }); return o; };
const FAMNAME = {kick:'Kick',snare:'Snare',clap:'Clap',rim:'Rim',tom:'Tom',hat:'Hi-Hat zu',ohat:'Hi-Hat offen',cym:'Becken',bell:'Glocken',noise:'Geräusch',synth:'Synth',user:'Eigene'};
const basePoint = (m,i) => { const q = S[m][i]; return Object.assign({mach:m,tune:q[1],dec:q[2],ma:q[3],mb:q[4],mc:q[5],md:q[6],me:q[7]}, parseX(q[8])); };
const soundParams = o => { const p = TPAR.map(d=>d[4]); for (const k in o) p[TI[k]] = o[k]; return p; };
const SOUNDS = []; S.forEach((list,m)=>list.forEach((q,i)=>TREAT.forEach((t,j)=>SOUNDS.push({n:q[0]+(t[0]?' '+t[0]:''), f:MACHINES[m][2], m, i, j}))));
const sound = k => { const s = SOUNDS[k], o = basePoint(s.m,s.i); TREAT[s.j][1](o,s.m,rnd(k+1)); return soundParams(o); };

// Kits. Zeichen: X betont, x normal, o leise, ? halbe Chance, r Wirbel; Noten 0-9 a b c = Halbtoene, m -2, n -5, q -12
const ROLES = ['Kick','Snare','Clap','Rim','Tom','Hat zu','Hat offen','Becken','Percussion','Bass','Synth','Textur'];
const PT = (...a) => a; const no = '................';
const LIB = {
 four:PT('X...X...X...X...','X...X...X...X..o','X...X...X..xX...','X...X.o.X...X...'), broken:PT('X......x..X.....','X..x..X...x.....','X.....X...X..x..','X..X......X..o..'), electro:PT('X.....x...X.....','X..x......X.x...','X.x.......X..x..','X.....X..x.....x'),
 hiphop:PT('X.......x.X.....','X..x....X.......','X.....x.X..x....','X......xx.......'), trapk:PT('X.....x...x.....','X..x......x..x..','X.........X.x...','X......x..x...x.'), dnbk:PT('X.........X.....','X.x.......x.....','X.........X..x..','X..x......X.....'), halfk:PT('X...............','X.....x.........','X..........x....','X..x............'),
 back:PT('....X.......X...','....X.......X..o','....X..o....X...','....X..o.o..X..o'), half:PT('........X.......','........X......o','.......oX.......'), dnbs:PT('....X.......X...','....X..o.o..X...','....X..o.o..X..o'), off:PT('..x...x...x...x.','..X...X...X...X.','..x...x...x..xx.'),
 h16:PT('xoxoxoxoxoxoxoxo','XoxoXoxoXoxoXoxo','x.xxx.xxx.xxx.xx','xxoxxxoxxxoxxxox'), h8:PT('x.x.x.x.x.x.x.x.','X.x.X.x.X.x.X.x.','x.x.x.xox.x.x.xx'), trap:PT('x.x.x.x.x.x.r.x.','x.xxx.x.x.r.x.xx','x.x.r.x.x.xxx.r.','xxx.x.x.x.x.xxr.'), hsparse:PT('..x...x...x...x.','x..x..x..x..x...','..x..x....x..x..'),
 perc:PT('...x..x....x..x.','..x..x..x..x..x.','x..x..x...x.x...','.x..x.....x..x..','......x..x......'), clave:PT('x..x..x...x.x...','x..x...x..x.x...','..x.x...x..x..x.'), rare:PT('..............x.','.......x........','...........x..x.','......x.........'), tomf:PT('..........x..x.x','......x.......x.','x..x..x.........','............xxxx'),
 one:PT('X...............','x...............'), stab:PT('...0......0.....','0..0..0.........','..0..0....0..0..','0.......0..0....','......0...0.....'), dub:PT('..0.............','...0......3.....','..0.......0.....','0...............'),
 roll:PT('.00..00..00..00.','..0...0...0...0.','.000.000.000.000','..00..03..00..m0'), acid:PT('0.0c00.30.0c0.a0','00.0c.003.00a.0c','0..00c0..03.0c.5','0c0.00a.0c0.3.50'), deepb:PT('0..0..0...3..m..','0.....0..0....n.','0..3..5.....0...','0...0..m....0.3.'), subl:PT('0.......0.......','0.........3.....','0...............','0.....0...m.....'), eb:PT('0.0..0.30.0..m.0','0..00.0.3..00.m.','00.0.c0.0..3.5.0'), reese:PT('0.........3.....','0.......m.......','0.....3...m.....'),
 mel:PT('0..3..7..a..7...','c...a...7...3...','0.7.3.a.7.c.3.7.','..7..a..c....7..','0...3.5.7...5.3.'), arp:PT('037c037c037a037a','0.3.7.a.0.3.7.c.','07c707c703a703a7'),
};
const Z = null;
// Genre: Tempo, Swing, je Rolle [Muster, Wahrscheinlichkeit, Maschinen]
const GEN = [
 ['Techno',[126,134],[0,.12],{k:['four',1,[0,2,5,1]],s:['rare',.4,[7,9,12]],c:['back',.7,[13]],r:['perc',.7,[15,16,17]],t:['tomf',.4,[18,19]],h:['h16',.9,[21,22,23]],o:['off',.95,[24,25]],y:['h8',.35,[28,26]],p:['perc',.6,[30,32,20,29]],b:['roll',.85,[36,34]],m:['stab',.7,[39,38,34]],x:['one',.5,[31,37]]},.3,.35],
 ['Hard Techno',[142,154],[0,.05],{k:['four',1,[0,5,2]],s:['rare',.3,[7,12]],c:['back',.6,[13]],r:['perc',.6,[15,16]],t:['tomf',.5,[18]],h:['h16',.9,[21,23,22]],o:['off',1,[24,25]],y:['h8',.6,[28,27]],p:['perc',.5,[32,30]],b:['roll',.9,[36]],m:['stab',.6,[37,34,39]],x:['one',.6,[31]]},.25,.6],
 ['Dub Techno',[118,125],[.05,.2],{k:['four',1,[4,1,3]],s:Z,c:['back',.4,[13,14]],r:['rare',.7,[16,17]],t:['tomf',.25,[19]],h:['hsparse',.8,[21,22]],o:['off',.8,[24]],y:Z,p:['perc',.5,[32,33]],b:['subl',.95,[36,34]],m:['dub',1,[39]],x:['one',.8,[31]]},.7,.1],
 ['Minimal',[122,128],[.1,.35],{k:['four',1,[1,3,4]],s:['rare',.5,[8,10]],c:['back',.5,[14,13]],r:['clave',.8,[16,17]],t:['perc',.5,[20,19]],h:['hsparse',.9,[21,23]],o:['off',.6,[24]],y:['h16',.3,[33]],p:['perc',.85,[32,29,38]],b:['deepb',.9,[34,36]],m:['rare',.6,[35,38,37]],x:['rare',.5,[31,37]]},.25,.1],
 ['House',[120,126],[.15,.4],{k:['four',1,[0,1,3,6]],s:['rare',.3,[12]],c:['back',1,[13]],r:['clave',.5,[16,15]],t:['perc',.4,[20,19]],h:['h16',.9,[21]],o:['off',1,[24]],y:['h16',.5,[33]],p:['perc',.5,[29,20]],b:['deepb',1,[34,36]],m:['stab',.95,[39]],x:['rare',.2,[31]]},.35,.2],
 ['Deep House',[118,123],[.2,.45],{k:['four',1,[1,4,3]],s:['rare',.4,[10,8]],c:['back',.8,[14,13]],r:['clave',.7,[16,17]],t:['perc',.6,[20]],h:['h16',.8,[21]],o:['off',.8,[24]],y:['h16',.7,[33]],p:['perc',.5,[20,17]],b:['deepb',1,[34]],m:['stab',1,[39]],x:['one',.4,[31]]},.5,.08],
 ['Tech House',[124,129],[.1,.35],{k:['four',1,[0,3,5]],s:['rare',.5,[7,12]],c:['back',1,[13]],r:['perc',.7,[15,16]],t:['tomf',.6,[19,20]],h:['h16',.9,[21,22]],o:['off',1,[24]],y:['h16',.6,[33]],p:['clave',.8,[20,17,29]],b:['roll',1,[34,36]],m:['rare',.6,[35,37,39]],x:['rare',.3,[31]]},.2,.3],
 ['Acid',[124,136],[0,.15],{k:['four',1,[0,1]],s:['back',.5,[12]],c:['back',.7,[13]],r:['perc',.4,[16]],t:['tomf',.5,[19]],h:['h16',.95,[21]],o:['off',.95,[24]],y:['h8',.25,[28]],p:['perc',.4,[29]],b:['acid',1,[36],1],m:['acid',.35,[36],1],x:Z},.25,.4],
 ['Electro',[122,134],[0,.1],{k:['electro',1,[1,0,2]],s:['back',1,[8,12,7]],c:['back',.7,[13]],r:['perc',.5,[16,15]],t:['tomf',.5,[19,18]],h:['h16',.95,[21,23]],o:['rare',.7,[24]],y:Z,p:['clave',.7,[29,30]],b:['eb',1,[36,35]],m:['mel',.8,[35,38]],x:['rare',.4,[37]]},.3,.25],
 ['Breakbeat',[126,138],[.1,.3],{k:['broken',1,[6,0,1]],s:['back',1,[11,10,12]],c:['rare',.4,[13]],r:['rare',.5,[15,16]],t:['tomf',.4,[19,18]],h:['h8',1,[21,22]],o:['rare',.7,[24]],y:['one',.4,[26]],p:['perc',.6,[20,29]],b:['eb',.9,[34,36]],m:['stab',.7,[39]],x:['one',.9,'brk']},.3,.35],
 ['Drum and Bass',[168,176],[0,.15],{k:['dnbk',1,[6,0,3]],s:['dnbs',1,[11,7,12]],c:['rare',.2,[13]],r:['rare',.5,[15]],t:['tomf',.3,[18]],h:['h8',1,[21,22]],o:['rare',.6,[24]],y:['h8',.6,[28]],p:['perc',.4,[20,32]],b:['reese',1,'rse'],m:['rare',.6,[39,38]],x:['one',.7,'brk']},.35,.4],
 ['Hip-Hop',[82,96],[.3,.6],{k:['hiphop',1,[6,1,4]],s:['back',1,[11,10]],c:['back',.4,[13]],r:['rare',.6,[16]],t:Z,h:['h8',1,[21]],o:['rare',.7,[24]],y:Z,p:['perc',.4,[20,33]],b:['subl',1,[36,34]],m:['mel',.7,[39,38]],x:['one',.8,'vin']},.3,.25],
 ['Trap',[136,150],[0,.1],{k:['trapk',1,[1,0]],s:['half',1,[8,12]],c:['half',.8,[13]],r:['rare',.5,[16]],t:['tomf',.3,[19]],h:['trap',1,[21]],o:['rare',.8,[24]],y:['one',.3,[26]],p:['rare',.6,[29,14]],b:['subl',1,'sub'],m:['mel',.9,[38,35]],x:Z},.4,.3],
 ['Downtempo',[88,106],[.15,.45],{k:['hiphop',1,[4,1,6]],s:['back',.9,[10,8]],c:['rare',.4,[14]],r:['clave',.6,[17,16]],t:['tomf',.4,[20]],h:['h8',.8,[21,33]],o:['rare',.5,[24]],y:['one',.3,[27]],p:['perc',.7,[20,17]],b:['subl',.95,[34,36]],m:['mel',.95,[38,39]],x:['one',.7,[31]]},.65,.12],
 ['Industrial',[110,138],[0,.05],{k:['four',1,[5,2,0]],s:['back',.9,[9,7]],c:['rare',.5,[13]],r:['perc',.7,[15]],t:['tomf',.7,[18]],h:['h16',.7,[23,22]],o:['off',.6,[25]],y:['one',.6,[27]],p:['perc',.9,'met'],b:['roll',.9,[36]],m:['rare',.6,[37,30]],x:['one',.8,[31]]},.45,.8],
 ['IDM',[96,164],[0,.3],{k:['broken',1,[2,3,6]],s:['back',.9,[9,10]],c:['rare',.6,[14]],r:['perc',.9,[15,17,32]],t:['perc',.6,[20,19]],h:['h16',.9,[23,22]],o:['rare',.6,[25]],y:['rare',.4,[27]],p:['clave',.9,[32,30]],b:['deepb',.8,[35,34]],m:['mel',1,[38,35]],x:['perc',.6,[31,37]]},.5,.3],
 ['Afro',[116,124],[.1,.35],{k:['four',1,[1,3,6]],s:['rare',.5,[10]],c:['back',.5,[14,13]],r:['clave',1,[17,16]],t:['perc',1,[20]],h:['h16',.7,[21]],o:['off',.6,[24]],y:['h16',1,[33]],p:['clave',1,[20,29]],b:['deepb',.8,[34]],m:['mel',.5,[38,39]],x:['one',.4,'cng']},.35,.15],
 ['Synthwave',[88,118],[0,.05],{k:['four',1,[0,6]],s:['back',1,[12,11]],c:['back',.6,[13]],r:Z,t:['tomf',.8,[18,19]],h:['h8',1,[21]],o:['rare',.6,[24]],y:['one',.6,[26]],p:['rare',.3,[29]],b:['roll',1,[36,34]],m:['arp',.9,[34,35]],x:Z},.5,.25],
];
const WA = ['Roter','Stiller','Kalter','Grauer','Langer','Heißer','Alter','Neuer','Tiefer','Heller','Dunkler','Schwerer','Leichter','Blauer','Rauer','Feiner','Später','Früher','Schneller','Müder','Wilder','Glatter','Nasser','Leerer','Ferner','Naher','Offener','Zweiter','Letzter','Erster','Goldener','Eiserner'];
const WB = ['Kran','Ofen','Kessel','Schlot','Gleisplan','Bolzen','Hebel','Motor','Zylinder','Förderkorb','Lichthof','Pförtner','Stapler','Schacht','Damm','Kanal','Speicher','Funke','Trichter','Riemen','Schieber','Kolben','Draht','Stahl','Nebel','Hof','Tunnel','Turm','Takt','Hammer','Amboss','Schaltplan'];
const PERKIT = 32, NKIT = GEN.length*PERKIT; const KEYR = 'kscrthoypbmx';
const NOTE = c => c>='0'&&c<='9' ? +c : c==='a'?10:c==='b'?11:c==='c'?12:c==='m'?-2:c==='n'?-5:c==='q'?-12:0;
const KITS = Array.from({length:NKIT},(_,i)=>{ const g = i/PERKIT|0, k = i%PERKIT; return {n:WA[(k*7+g*11)%32]+' '+WB[(k*13+g*5)%32], g:GEN[g][0]}; });
const PERFN = ['Filter zu','Filterfahrt','Mehr Raum','Echo','Kürzer','Länger','Hoch','Tief','Schmutz','Druck','Drums weg','Wirbelstrom'];
const SCENEN = ['Ohne Kick','Nur Kick','Nur Drums','Dumpf','Großer Raum','Staubtrocken','Kurz und knapp','Verzerrt','Echowolke','Tiefer gelegt','Nur Hats','Breakdown'];
function macros(p) {
  const T = (t,k) => t*NT+TI[k], M = k => 12*NT+MI[k], all = [...Array(12).keys()], v = (t,k) => p[T(t,k)], u = l => l.filter(Boolean).slice(0,24);
  const scene = [[[T(0,'mut'),1]], all.slice(1).map(t=>[T(t,'mut'),1]), [9,10,11].map(t=>[T(t,'mut'),1]), all.map(t=>[T(t,'cut'),t?.5:.42]), [...all.slice(1).map(t=>[T(t,'rev'),.6]),[M('rdc'),.8]], [...all.map(t=>[T(t,'rev'),0]),...all.map(t=>[T(t,'dly'),0])],
    all.map(t=>[T(t,'dec'),v(t,'dec')*.4]), [...all.map(t=>[T(t,'drv'),Math.max(v(t,'drv'),.5)]),[M('dst'),.45]], [...all.slice(1).map(t=>[T(t,'dly'),.55]),[M('dfb'),.72]], all.map(t=>[T(t,'tune'),clamp(v(t,'tune')-7,-24,24)]), all.filter(t=>t<5||t>7).map(t=>[T(t,'mut'),1]), [[T(0,'mut'),1],[T(9,'mut'),1],...all.filter(t=>t&&t!==9).map(t=>[T(t,'rev'),.55]),...all.filter(t=>t&&t!==9).map(t=>[T(t,'cut'),.62])]];
  const perf = [all.map(t=>[T(t,'cut'),-.7]), all.slice(1).map(t=>[T(t,'cut'),-.55]).concat(all.slice(1).map(t=>[T(t,'res'),.35])), [...all.map(t=>[T(t,'rev'),.6]),[M('rdc'),.3]], [...all.slice(1).map(t=>[T(t,'dly'),.6]),[M('dfb'),.35]], all.map(t=>[T(t,'dec'),-.45]), all.map(t=>[T(t,'dec'),.4]), all.map(t=>[T(t,'tune'),.25]), all.map(t=>[T(t,'tune'),-.25]), [...all.map(t=>[T(t,'drv'),.6]),...all.map(t=>[T(t,'sbr'),.7])], [[M('dst'),.5],[M('cth'),.4],[M('cmu'),.15]], [0,1,2,3,4].map(t=>[T(t,'vol'),-1]), [...all.map(t=>[T(t,'ldp'),.25]),[M('dfb'),.45],[T(1,'dly'),.7],[T(2,'dly'),.7]]];
  return {scene:scene.map(u), perf:perf.map(u)};
}
function kit(i, LV) {
  const r = rnd(i*77+5), gi = i/PERKIT|0, G = GEN[gi], p = [], R = (a,b) => a+(b-a)*r(), pick = a => a[r()*a.length|0], par = MPAR.map(d=>d[4]);
  const pats = [newPat(),newPat(),newPat(),newPat()], root = pick([0,0,-2,-4,3,5,-5]), space = G[4], dirt = G[5], on = [];
  const set = (pt,t,n,o) => { pt.s[t*64+n] = packStep(o); }, lock = (pt,t,n,k,v) => { pt.k.push([t*64+n,TI[k],Math.round(v*1000)/1000]); };
  for (let t=0;t<12;t++) {
    const d = G[3][KEYR[t]], act = d && r()<d[1]; on[t] = act; let o;
    const smp = {brk:[40,41,42],rse:[28],sub:[27,27,29],vin:[6],met:[13,14,9],cng:[43,44]}[d&&d[2]]; const mach = d && !smp ? pick(d[2]) : d ? {rse:36,sub:1,brk:31,vin:31,met:30,cng:33}[d[2]] : [0,8,13,16,19,21,24,26,20,34,39,31][t];
    o = basePoint(mach, r()*4|0); for (const k of ['ma','mb','mc','md','me']) if (!(mach>33 && (k==='ma'||k==='mb')) ) o[k] = clamp(o[k]+R(-.12,.12),0,1); o.dec = clamp(o.dec+R(-.08,.1),.05,1);
    const fam = MACHINES[mach][2]; o.vol = [.86,.74,.7,.58,.64,.56,.56,.46,.56,.74,.6,.42][t]; o.pan = [0,0,0,-.35,.3,.12,-.12,.25,-.4,0,.1,0][t]*R(.4,1.3); if (fam!=='synth') o.tune += Math.round(R(-2,2)*2)/2;
    if (smp) { o.smp = pick(smp); o.sml = {brk:.62,rse:.8,sub:.95,vin:.5,met:.6,cng:.55}[d[2]]; o.slv = d[2]==='met' ? .5 : 0; o.vol = d[2]==='sub'?.85 : o.vol; if (d[2]==='brk'||d[2]==='cng') { o.spt = 12*Math.log2(0); } if (d[2]==='rse') { o.adc=.75; o.cut=.45; o.fen=.15; o.slp=1; o.aho=.45; } if (d[2]==='vin') { o.slp=1; o.adc=1; o.vol=.5; } }
    if (t===0) { o.tune = clamp(root*.5+R(-1.5,1.5),-5,5); if (gi===1||gi===14) o.drv = R(.25,.6); else o.drv = dirt*R(0,.5); o.dec = clamp(o.dec,.2,gi===12?.85:.62); }
    if (t===1||t===2) o.rev = space*R(.15,.7); if (t===3||t===8) { o.dly = space*R(.1,.9); o.rev = space*R(0,.7); } if (t===5) { o.dec = R(.15,.4); o.chk = 1; } if (t===6) { o.dec = R(.35,.6); o.chk = 1; o.rev = space*R(0,.3); }
    if (t===7) o.dec = mach===33 ? R(.15,.35) : o.dec; if (t===4) o.rev = space*R(.1,.6);
    if (t===9) { o.tune = (mach===35?-12:0)+(mach===36||mach===34?(o.tune<=-12?-12:0):0)+root; o.pan = 0; o.chk = 0; if (!smp) { o.dec = clamp(o.dec,.2,.6); o.cut = clamp((o.cut??.6)+R(-.08,.1),.28,.8); o.fen = o.fen??R(.1,.35); } else { o.spt = root; } if (d&&d[3]) { o.cut=R(.28,.42); o.res=R(.6,.82); o.fen=R(.3,.5); o.fdc=R(.2,.4); o.drv=R(.2,.5); o.tune=root; o.slv=.8; } }
    if (t===10) { o.tune = root+(d&&d[3]?12:mach===38||mach===35?(o.tune>0?12:0):0); o.dly = space*R(.4,1); o.rev = space*R(.3,.9); o.lrt = pick([3,4,5,7]); o.lwv = pick([0,1,2]); o.lds = pick([12,12,16,3]); o.ldp = o.lds===16?.5:R(.08,.3); if (mach===39) { o.mc = R(.2,.8); o.me = R(.15,.5); if (gi===2) { o.dec = R(.35,.55); o.dly=R(.6,.8); o.rev=R(.5,.75); o.cut=R(.5,.7); } } }
    if (t===11&&!smp) { o.dec = R(.5,.8); o.cut = R(.45,.8); o.fty = pick([2,0,4]); if (o.fty===4) o.cut=R(.3,.5); o.rev = space; o.dly = space*.6; o.lds = 12; o.ldp = R(.1,.35); o.lrt = pick([2,3,4]); }
    if (d&&(d[2]==='brk'||d[2]==='cng')) delete o.spt;
    if (fam==='hat'&&r()<.35) { o.lds = pick([2,4,16]); o.lwv = pick([0,1,4]); o.lrt = pick([4,5,3]); o.ldp = R(.08,.25); }
    const tp = soundParams(o); p.push(...tp); if (!act) continue;
    const key = d[0], lib = LIB[key], A = pick(lib), poly = (gi===15&&t>2&&r()<.5)||((gi===3||gi===16||gi===0)&&(t===8||t===3)&&r()<.35), plen = poly?pick([12,10,14,7,11]):16;
    for (let q=0;q<4;q++) {
      const pt = pats[q]; let str = q===2 ? pick(lib) : A; const two = q===1||q===3; pt.l[t] = poly?plen:two?32:16; if (poly) pt.m = 64;
      const drop = q===3&&(t===0||t===9)&&r()<.75 || q===1&&t>6&&!on[t]; if (drop&&t===0) str = 'X...............'; else if (drop) str = no; if (!drop&&q===1&&!poly) str = str+(r()<.6?str:pick(lib)); else if (two&&!poly) str = str+(drop?no:str);
      for (let n=0;n<Math.min(pt.l[t],str.length);n++) {
        const c = str[n]; if (c==='.') continue; const s = {kind:1,vel:c==='X'?118:c==='o'?52:c==='?'?90:98};
        if (key==='roll'||key==='acid'||key==='deepb'||key==='subl'||key==='eb'||key==='reese'||key==='mel'||key==='arp'||key==='stab'||key==='dub') { s.note = NOTE(c); s.vel = 84+(r()*36|0); if (key==='acid') { if (r()<.3) s.slide = 1; if (r()<.4) lock(pt,t,n,'cut',clamp(tp[TI.cut]+R(-.08,.2),0,1)); if (r()<.25) s.vel = 124; } if (key==='stab'&&r()<.25) lock(pt,t,n,'cut',clamp(tp[TI.cut]-R(.1,.3),0,1)); if (key==='dub'&&r()<.6) lock(pt,t,n,'dly',.9); }
        else { s.vel = clamp(s.vel+Math.round(R(-7,7)),20,127); if (c==='r') { s.rtg = pick([2,3,4]); s.curve = pick([0,1,2]); } }
        if (t>2&&t<9&&r()<.06) s.cond = pick([4,6,16,17,21,24]); if (t===5&&r()<.12) lock(pt,t,n,'dec',R(.35,.55)); if ((t===3||t===8)&&r()<.15) lock(pt,t,n,'tune',clamp(tp[1]+pick([-5,-3,3,5,7]),-24,24)); if ((t===3||t===4||t===8)&&r()<.2) s.micro = Math.round(R(-3,5));
        if ((gi===15)&&t!==0&&r()<.12) { s.rtg = pick([2,3,4,5]); s.curve = pick([0,1,2]); } set(pt,t,n,s);
      }
      if (t===1&&key!=='rare'||t===5) if (!poly&&r()<.5&&two) { const n = pt.l[t]-1-(r()*2|0); set(pt,t,n,{kind:1,vel:88,rtg:pick([1,3,4]),curve:1,cond:r()<.5?17:0}); }
      if (t===2&&q!==3) { const n = pick([7,9,14,15]); if (r()<.5) set(pt,t,n,{kind:1,vel:55,cond:pick([17,24,2])}); }
      if (t===0&&q===2) set(pt,0,15,{kind:1,vel:90,cond:17});
      if (t===1&&q===2) for (let n=12;n<16;n++) if (r()<.6) set(pt,1,n,{kind:1,vel:70+n*3,cond:8,rtg:n===15?3:0}); if (d[2]==='brk'&&q!==0) for (const n of [4,8,12]) if (r()<.6) { set(pt,t,n,{kind:1,vel:100,cond:r()<.4?17:0}); lock(pt,t,n,'sst',pick([0,.25,.5,.75])); }
    }
  }
  const mset = (k,v) => par[MI[k]] = v; const bpm = Math.round(R(G[1][0],G[1][1])); mset('bpm',bpm); mset('swg',R(G[2][0],G[2][1])); mset('dtm',pick([4,5,7,7,8])); mset('dfb',R(.25,.45)+space*.3); mset('dlv',.7); mset('rdc',.25+space*R(.3,.7)); mset('rlp',R(.4,.7)); mset('rhp',R(.35,.5)); mset('dst',dirt*R(.1,.55)); mset('cth',R(.2,.5)); mset('crt',R(.2,.5)); mset('cmx',R(.7,1)); mset('cmu',.2);
  for (let t=0;t<12;t++) { const s = p[t*NT+TI.smp]; if (s>=40&&s<=44) p[t*NT+TI.spt] = clamp(Math.round(12*Math.log2(bpm/125)*100)/100,-12,12); }
  if (r()<.3) { mset('xds',pick([1,3,4])); mset('xdp',R(.1,.3)); mset('xrt',pick([1,2,3])); }
  p.push(...par); if (LV) p[12*NT+MI.mvl] = clamp(.75*Math.sqrt(LV[i]/100),.3,1); const mc = macros(p);
  return {p:p.map(x=>Math.round(x*1000)/1000), pats, scene:mc.scene, perf:mc.perf, sn:SCENEN.slice(), pn:PERFN.slice()};
}
if (typeof module !== 'undefined') module.exports = {SOUNDS,sound,KITS,kit,NKIT,TI,MI,packStep,unpackStep,newPat,EMPTY,MACHINES,NT,NP,TPAR,MPAR,GEN,PERKIT};
