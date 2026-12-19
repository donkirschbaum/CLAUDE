// Factory content: 50 rhythms, each in 4 written-out treatments (= 200 sequencer presets) and 4 sound worlds (= 200 global presets).
import {ENGINES,engineParams,TP,GP,ENUM,TRACKS,STEPS,DEF} from './spec.mjs';

// Lanes: 1 low drum, 2 mid drum, 3 high drum, 4 wood, 5 metal, 6 shaker / hat
// O/o open  S/s slap  M/m mute  B/b bass  L/l low drum of a pair  H/h high drum of a pair  0-9 melodic open notes. Capital = accent.
// [name, category, bpm, swing, groove, engines, lanes, {options}, [4 preset names]]
const C32='x..x..x...x.x...', C23='..x.x...x..x..x.', R32='x..x...x..x.x...', BOS='x..x..x...x..x..';
const K={ // kit shorthands
  cub:['Cajon','Conga','Bongo','Clave','Cowbell','Shaker'], tim:['Conga','Conga','Timbale','Clave','Cowbell','Guiro'], afr:['Surdo','Djembe','Djembe','Woodblock','Agogo','Shaker'],
  bra:['Surdo','Conga','Cuica','Woodblock','Agogo','Tambourine'], mid:['Frame Drum','Darbuka','Darbuka','Woodblock','Triangle','Tambourine'], ind:['Udu','Tabla','Tabla','Clave','Triangle','Shaker'],
  fla:['Cajon','Cajon','Bongo','Clap','Woodblock','Shaker'], ele:['Kick','Snare','Conga','Woodblock','Cowbell','Hi-Hat'], hou:['Kick','Clap','Bongo','Clave','Agogo','Hi-Hat'], mel:['Udu','Marimba','Kalimba','Woodblock','Triangle','Shaker']};
const R=[
['Son Montuno','Latin',96,0,2,K.cub,['....B.....b.B...','mmSmmmOOmmSmmLLO','OmsmOmsmOmsmOhsh',C32,'X.x.X.x.X.x.X.xx','x.xxx.xxx.xxx.xx'],{},['Havana Courtyard','Wooden Porch','Malecon at Night','Circuit Son']],
['Salsa Romantica','Latin',92,0,2,K.tim,['......L.......L.','mmSmmmOOmmSmmmOO','x.x.xx.xx.xx.x.x',C23,'X...x.x.X...x.x.','O.mmO.mmO.mmO.mm'],{},['Velvet Salon','Bandstand Close','Late Table','Neon Tropic']],
['Guaguanco','Latin',104,0,2,['Conga','Conga','Conga','Clave','Woodblock','Cabasa'],['....L.......L.l.','..S...HH..s...H.','h.s.S.hSh.sSS.hs',R32,'x.xx.x.xx.x.xx.x','x...x...x...x...'],{},['Solar del Barrio','Three Drums Bare','Harbour Rumba','Tin Guaguanco']],
['Yambu','Latin',78,.1,2,['Cajon','Cajon','Bongo','Clave','Woodblock','Shaker'],['B.....b.B.......','..S.oo....S.oo.s','h..sh..sh..shhs.',C32,'x.x.x.xxx.x.x.xx','x.x.x.x.x.x.x.x.'],{},['Old Box Rumba','Elbow Room','Slow Harbour','Box Machine']],
['Mambo','Latin',102,0,2,K.tim,['L.....LLL.....LL','mmSmmmOOmmSmmmOO','X.xxX.xxX.xxX.xx',C23,'X.xxx.xxX.xxx.xx','O.mmO.mmO.mmO.mm'],{},['Palladium Floor','Section Rehearsal','Midnight Mambo','Chrome Mambo']],
['Cha Cha','Latin',62,0,0,K.tim,['......LL......LL','m.S.m.OOm.S.m.OO','x...x...x...x.xx','x...x...x...x...','X.x.X.x.X.x.X.x.','O...o.o.O...o.o.'],{},['Tea Dance','Dry Guiro','Blue Ballroom','Plastic Cha']],
['Bolero','Latin',76,0,7,['Conga','Conga','Bongo','Clave','Triangle','Shaker'],['........L.....LL','m.S.m.OOm.S.m.O.','OmmmOmmmOmmmOhhm','x.....x.x...x...','x.......x.......','x.xxx.x.x.xxx.x.'],{},['Slow Candle','Whisper Skins','Moon Over Sea','Dream Bolero']],
['Songo','Latin',100,0,5,['Kick','Conga','Snare','Woodblock','Cowbell','Hi-Hat'],['...X..x....X..x.','mmSmmmOOmmSmOmOO','..x..xX.x.x..xX.',R32,'X.x.X.x.X.x.X.x.','x.x.x.x.x.x.x.x.'],{},['Van of Sound','Tight Songo','Deep Songo','Volt Songo']],
['Mozambique','Latin',110,0,2,K.tim,['L..L..L...LL....','S.mOO.mSm.OO.mS.','X.xX.xX.xXx.X.x.',R32,'X.X.xX.xX.xX.X.x','x.x.x.x.x.x.x.x.'],{},['Parade Block','Bell Forward','Distant Comparsa','Steel Parade']],
['Conga de Comparsa','Latin',122,0,2,['Surdo','Conga','Conga','Agogo','Cowbell','Shaker'],['X...X...X...X.XX','..S...OO..S.S.OO','h.hsh.hsh.hsh.hs','..x.x..x..x.x.x.','X.xxX.xxX.xxX.xx','xxxxxxxxxxxxxxxx'],{},['Carnival Street','Marching Dry','Street Echo','Robot Comparsa']],
['Merengue','Latin',124,0,0,['Conga','Conga','Timbale','Woodblock','Cowbell','Guiro'],['L.......L...L.L.','S.mmS.mmS.mmOOOO','x...x...x.xxxxxx','x.x.x.x.x.x.x.x.','X...X...X...X...','O.mmO.mmO.mmO.mm'],{},['Tambora Town','Quick Hands','Night Bus','Turbo Merengue']],
['Cumbia','Latin',94,.12,7,['Surdo','Conga','Bongo','Woodblock','Cowbell','Guiro'],['X.......X.......','..S...O...S..OO.','h.h...h.h.h..hh.','x...x...x...x...','X...X...X...X...','O.mmO.mmO.mmO.mm'],{},['River Delta','Guacharaca Dry','Dub Cumbia','Synth Cumbia']],
['Bachata','Latin',126,0,0,['Conga','Bongo','Bongo','Woodblock','Cowbell','Guiro'],['L.....L.L...L.LL','OmsmOmsmOmsmHHOm','h...s...h...s.hh','x...x...x...x...','............X.X.','O.mmO.mmO.mmO.mm'],{},['Beach Bar','Bongo Solo Chair','Lonely Coast','Pop Bachata']],
['Plena','Latin',98,0,2,['Frame Drum','Frame Drum','Frame Drum','Clave','Cowbell','Guiro'],['O...o...O...o...','..oo..O...oo..O.','s.hhs.h.ss.hh.hS',C23,'x...x...x...x...','O.mmO.mmO.mmO.mm'],{},['Three Panderetas','Skin and Rim','Evening Plena','Plena Circuit']],
['Samba Batucada','Brazil',126,0,3,K.bra,['M...O...M...O.oo','m.Omm.Omm.OmO.Om','h..L..h.l.h..Lh.','x.x.xx.x.x.xx.x.','H.H.LL.H.H.LL.L.','XxxXXxxXXxxXXxxX'],{},['Avenue Batucada','Rehearsal Hall','Far Parade','Laser Samba']],
['Partido Alto','Brazil',98,0,3,['Surdo','Conga','Frame Drum','Woodblock','Agogo','Tambourine'],['M...O...M...O...','..S..O.S..S.O..S','.xx.x.x.xx.x.x.x','.x.x..x.x.x..x.x','H..H.L..H.H.L.L.','XxxXXxxXXxxXXxxX'],{},['Backyard Pagode','Table Percussion','Slow Partido','Partido Plus']],
['Bossa Nova','Brazil',70,0,0,['Kick','Conga','Bongo','Clave','Triangle','Shaker'],['X..xX..xX..xX..x','..m...O...m..O..','h.......h.....h.',BOS,'x.......x.......','XxxxXxxxXxxxXxxx'],{},['Ipanema Window','Close Shaker','Rain in Rio','Lounge Circuit']],
['Baiao','Brazil',104,0,3,['Surdo','Conga','Cuica','Woodblock','Triangle','Shaker'],['X..X....X..X....','..s..sS...s..sS.','........h..l..h.','x..x..x.x..x..x.','mmOmmmOmmmOmmmOm','XxxXXxxXXxxXXxxX'],{},['Northeast Fair','Triangle Up Front','Dry Season','Baiao Voltage']],
['Maracatu','Brazil',92,0,3,['Surdo','Surdo','Snare','Woodblock','Agogo','Shaker'],['X..X..X...X.X...','..O..O..O..O..O.','XxxXxxXxXxxXxXxx','x..x..x.x..x..x.','H.HL.LH.H.LL.LH.','X.xxX.xxX.xxX.xx'],{},['Royal Court','Rope Drums','Nation in Fog','Iron Maracatu']],
['Samba Reggae','Brazil',88,.08,3,['Surdo','Surdo','Snare','Timbale','Agogo','Shaker'],['X.......X.......','....X.......X.XX','..Xx..X...Xx..XX','x..x..x...x.x...','H..H..L...L.L...','xxxxxxxxxxxxxxxx'],{},['Pelourinho','Five Surdos','Salvador Dusk','Reggae Grid']],
['Afoxe','Brazil',96,0,3,['Conga','Conga','Conga','Woodblock','Agogo','Cabasa'],['L...L.L.L...L.L.','..S..OO...S..OO.','s.hhs.h.s.hhs.hh','x..x..x.x..x..x.','H.H.LLL.HHH.LL.L','XxxxXxxxXxxxXxxx'],{},['Ijexa Morning','Hands and Beads','Temple Steps','Afoxe Pulse']],
['Bembe 6/8','Africa',112,0,4,['Conga','Conga','Conga','Woodblock','Agogo','Shaker'],['L.....L..L..','..O.OO..O.OO','h.sh.sh.sh.s','x..x..x..x..','X.x.xx.x.x.x','X.xX.xX.xX.x'],{rate:2},['Bembe Circle','Iron Bell Dry','Night Ceremony','Triplet Engine']],
['Djembe Kuku','Africa',118,.08,4,K.afr,['X.....X.X.......','S..SO.S.S..SO.OO','s.oo..s.s.oo..ss','x..x..x.x..x..x.','x.x.x.xxx.x.x.xx','X.xxX.xxX.xxX.xx'],{},['Village Kuku','Goat Skin','Kuku at Dusk','Kuku Bass']],
['Djole','Africa',110,.06,4,K.afr,['X..X..X.X..X....','S..S..OOS.OO..OO','..oo..s...oo..s.','x.xx.x.xx.xx.x.x','H...H.L.H...H.L.','XxxxXxxxXxxxXxxx'],{},['Mask Dance','Ring of Drums','Coastal Djole','Djole Drive']],
['Sofa 6/8','Africa',126,0,4,K.afr,['X.....X...X.','O.sS.sO.sS.s','b.s.oob.s.oo','x.xx.x.x.xx.','X..x..X..x..','X.xX.xX.xX.x'],{rate:2},['Warrior Circle','Close Djembes','Horsemen Far','Sofa Reactor']],
['Gahu','Africa',108,0,4,['Surdo','Djembe','Talking Drum','Woodblock','Agogo','Shaker'],['..O...O...O...O.','S..OO..sS..OO..s','h..l..h...l.h...','x...x...x...x...','X..x...x...x..x.','XxxxXxxxXxxxXxxx'],{},['Gahu Bell','Social Dance','Lagoon','Gahu Mutant']],
['Afrobeat','Africa',108,0,6,['Kick','Conga','Snare','Clave','Agogo','Hi-Hat'],['X..x..x.X..x..x.','mmSm.mOOmmS.mmOO','..x...x..x....x.','x..x..x...x.x...','H.hL..H.L.hH..L.','x.xXx.xXx.xXx.xX'],{},['Shrine Rehearsal','Tight Pocket','Lagos 3 AM','Afro Machine']],
['Highlife','Africa',116,.05,6,['Surdo','Conga','Bongo','Clave','Cowbell','Cabasa'],['X...X...X...X...','..O.S.OO..O.S.OO','h.h..h.hh.h..h.h','x..x..x...x.x...','..X...X...X...X.','X.x.X.x.X.x.X.x.'],{},['Palm Wine','Guitar Band Out','Accra Evening','High Voltage']],
['Soukous','Africa',126,0,6,['Kick','Conga','Snare','Woodblock','Cowbell','Hi-Hat'],['X...X...X...X...','L.SsO.L.S.sOO.HH','x..x..x...x.x...','x..x..x...x.x...','X.x.X.x.X.x.X.x.','x.x.x.x.x.x.x.x.'],{},['Kinshasa Dance','Sebene','River Station','Soukous Synth']],
['Talking Drums','Africa',98,.1,4,['Udu','Talking Drum','Talking Drum','Woodblock','Agogo','Shaker'],['B..b..B...b.B...','0.4.2...7.40..2.','..7..5..4...9.7.','x.x..x.xx.x..x.x','X.xx.x.xX.xx.x.x','x.xxx.xxx.xxx.xx'],{key:1,scale:'Minor Pentatonic'},['Two Speakers','Palace Messengers','Message at Night','Talk Synth']],
['Gnawa','Africa',100,0,4,['Frame Drum','Darbuka','Bongo','Clap','Cowbell','Tambourine'],['O..O..O.O...','..s.oS..s.oS','h..h.hh..h.h','x.....x.....','X.xX.xX.xX.x','XxxXxxXxxXxx'],{rate:2},['Marrakech Roofs','Iron Castanets','Desert Trance','Gnawa Grid']],
['Buleria','Flamenco',106,0,0,K.fla,['b..B..b.B.b.','o.sS.sS.S.S.','..h..h.hh.h.','x.xX.xX.X.X.','x.....x.....','x.xx.xx.xx.x'],{rate:2},['Jerez Patio','Palmas Close','Cave Buleria','Buleria Bits']],
['Tangos Flamencos','Flamenco',92,.05,10,K.fla,['B.....b.B.......','..s.S..s..s.S.ss','h...h.hhh...h.hh','..x.X.x...x.X.xx','x...x...x...x...','x.xxx.xxx.xxx.xx'],{},['Triana Bridge','Box and Palms','Gypsy Moon','Flamenco House']],
['Rumba Flamenca','Flamenco',112,0,10,K.fla,['B..b..B.B..b..B.','..sS..s...sS..s.','h..h..h.h..h..hh','..xx..x...xx..x.','x.......x.......','XxxXxxXxXxxXxxXx'],{},['Seaside Rumba','Cajon Portrait','Campfire','Rumba Electrica']],
['Cajon Funk','Flamenco',98,.15,1,['Cajon','Cajon','Bongo','Clap','Cowbell','Shaker'],['B..b..B...b.B...','s.s.S.ss.s.sS.ss','......h..h....hh','....X.......X...','x...x...x...x...','XxxxXxxxXxxxXxxx'],{},['Street Corner','Dry Box Funk','Subway Echo','Crunch Box']],
['Maqsum','Middle East',104,0,11,K.mid,['B.......B.......','B.s...s.B...s.ss','.hs.hhshh.hss.sh','x...x...x...x...','x.......x.......','XxxxXxxxXxxxXxxx'],{},['Cairo Cafe','Doum and Tek','Nile Barge','Maqsum Matrix']],
['Saidi','Middle East',96,.05,11,K.mid,['B.......B.B.....','B.s...B.B...s.ss','hhs.hhs.h.hhs.hh','x..x..x.x..x..x.','x...x...x...x...','X.xxX.xxX.xxX.xx'],{},['Upper Egypt','Cane Dance','Temple Wind','Saidi Stomp']],
['Malfuf','Middle East',124,0,11,K.mid,['B.......B.......','B..s..s.B..s..s.','.hh.hh.h.hh.hhsh','x...x...x...x...','X...x...X...x...','XxxXxxXxXxxXxxXx'],{},['Entrance Music','Fast Fingers','Veil','Malfuf Motor']],
['Ayyub','Middle East',116,0,11,['Frame Drum','Darbuka','Frame Drum','Clap','Triangle','Tambourine'],['B..bB...B..bB...','B..sB.s.B..sB.s.','...h..hh...h.hh.','....x.......x...','x.......x.......','XxxxXxxxXxxxXxxx'],{},['Zar Circle','Frame Drum Pair','Whirling','Ayyub Techno']],
['Samai 10/8','Middle East',118,0,0,K.mid,['B....B....','B..s.BBs..','.hh.s..hhs','x..x.xxx..','X....X....','XxxXxXXXxx'],{rate:1},['Courtly Ten','Riq Detail','Garden Samai','Ten Step']],
['Teental','India',84,0,0,K.ind,['B...B.......B...','O.sSO.sSO.ss..sS','h..hh..hh.hhh.hh','X...x...o...x...','x...............','x.x.x.x.x.x.x.x.'],{},['Evening Raga','Fingers on Skin','Monsoon','Teental Glitch']],
['Keherwa','India',98,.12,7,K.ind,['B.....b.B.....b.','O.s.s.S.O.ssS.s.','h.hs..hhh.hs.hh.','x...x...x...x...','X.x.X.x.X.x.X.x.','X.xxX.xxX.xxX.xx'],{},['Bazaar','Baithak Room','Ganges Fog','Bhangra Bot']],
['Dadra','India',94,0,0,K.ind,['B.....b.....','O.s.s.o.S.s.','h.hh.hh.hh.h','x.....x.....','x...........','x.x.x.x.x.x.'],{rate:2},['Six Petals','Near Tabla','River Steps','Waltz Circuit']],
['House Percussion','Electronic',122,.2,1,K.hou,['X...X...X...X...','....X.......X...','..h..h.hs..h..hs','x..x..x...x..x..','H..h..L...H.l...','..X...X...X...Xx'],{},['Warehouse Hands','Dry Club Tool','Dub Cellar','Acid Wood']],
['Afro House','Electronic',120,.1,6,['Kick','Conga','Djembe','Woodblock','Agogo','Shaker'],['X...X...X...X...','..mS.mO...mS.OOm','S..o..s.o.Sooo.s','..x..x.x..x..xx.','H..L..H...L.H...','xxXxxxXxxxXxxxXx'],{},['Sunrise Set','Skin Tools','Deep Savanna','Tribal Current']],
['Minimal Techno','Electronic',128,.05,0,['Kick','Udu','Woodblock','Clave','Triangle','Hi-Hat'],['X...X...X...X...','..b..o....b.oo..','...x..x....x..x.','......x.......x.','............x...','..X...X...X...X.'],{},['Click Theory','Wood Grid','Concrete Dub','Micro Voltage']],
['Amapiano','Electronic',113,.18,6,['Kick','Talking Drum','Conga','Woodblock','Cowbell','Shaker'],['X.......X.......','..0..0.2...0.5.7','m.S.m.OOm.S.m.O.','x..x..x..x..x.x.','..x...x...x...x.','XxxxXxxxXxxxXxxx'],{key:1,scale:'Minor'},['Soweto Sunday','Log and Skin','Private School','Log Circuit']],
['Reggaeton','Electronic',94,0,0,['Kick','Snare','Bongo','Woodblock','Cowbell','Hi-Hat'],['X...X...X...X...','...X..X....X..X.','h..h..s.h..h..sh','..x...x...x...x.','x.......x.......','x.x.x.x.x.x.x.xx'],{},['San Juan Block','Dembow Dry','Island Dub','Perreo Chrome']],
['Broken Beat','Electronic',108,.25,9,['Kick','Snare','Conga','Clave','Agogo','Hi-Hat'],['X..x...x..X..x..','....X..x.x..X..x','m.SmO.mSm.OmmSOO','x..x....x..x..x.','H....L..H..L....','xXxxxXxxxXxxxXxx'],{},['West London','Loose Kit','Basement Haze','Bruised Circuits']],
['Kalimba Garden','Melodic',92,.1,4,K.mel,['B.....b.B...b...','0...4...2...5...','7.4.9.7.4.5.2.4.','x..x..x...x.x...','x.......x.......','x.xxx.xxx.xxx.xx'],{key:1,scale:'Minor Pentatonic'},['Thumb Garden','Close Tines','Lake Mirror','Glass Kalimba']],
];
if(R.length!==50) console.warn('rhythms',R.length);
const VAR=['Main','Busy','Sparse','Poly'], WORLD=['Natural','Close','Deep','Hybrid'];
export const pack=s=>((s.on?1:0)|Math.round(s.vel*127)<<1|(s.pitch+24)<<8|Math.round(s.chance*100)<<14|(s.ratchet-1)<<21|s.stroke<<23|(Math.round(s.micro*64)+32)<<25)>>>0;
export const unpack=u=>({on:!!(u&1),vel:(u>>>1&127)/127,pitch:(u>>>8&63)-24,chance:(u>>>14&127)/100,ratchet:(u>>>21&3)+1,stroke:u>>>23&3,micro:((u>>>25&63)-32)/64});
export const blank=()=>({on:false,vel:.8,pitch:0,chance:1,ratchet:1,stroke:0,micro:0});
export const rng=seed=>()=>{seed=seed+0x6D2B79F5|0;let t=Math.imul(seed^seed>>>15,1|seed);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};
const DEG=[0,2,3,5,7,8,10,12,14,15], STR={o:[0,0],x:[0,0],s:[1,0],m:[2,0],b:[3,0],l:[0,-5],h:[0,4]};
const parse=str=>[...str].map(c=>{const s=blank();if(c==='.')return s;s.on=true;if(/\d/.test(c)){s.pitch=DEG[+c];s.vel=.78;return s}const[k,p]=STR[c.toLowerCase()];s.stroke=k;s.pitch=p;s.vel=c===c.toUpperCase()?.96:k===2?.5:.64;return s});

function treat(lanes,v,r,rate){ // the four treatments of a rhythm
  return lanes.map((a,t)=>{
    let st=a.map(s=>({...s})),n=st.length,dir=0;
    if(v===1){ st=[...st,...st.map(s=>({...s}))]; n*=2; st.forEach((s,i)=>{ const strong=i%(rate===2?3:4)===0;
        if(!s.on&&!strong&&[1,2,5].includes(t)&&r()<(t===5?.5:.3)) Object.assign(s,{on:true,stroke:t===5?0:2,vel:.22+r()*.16,chance:r()<.4?.7:1});
        if(i>=n-n/8&&t>0&&t<4&&r()<.55) Object.assign(s,{on:true,stroke:r()<.5?1:0,vel:.6+r()*.3,ratchet:r()<.3?2:1}); }); }
    if(v===2) st.forEach((s,i)=>{ const keep=i===a.findIndex(q=>q.on); if(!keep&&s.on&&s.vel<.7&&r()<(t===5?.35:.5)) s.on=false; if(s.on) s.chance=!keep&&s.vel<.7?.8:1; if(!keep&&t===4&&i>=n/2) s.on=false; });
    if(v===3){ const L=rate===2?[n,9,7,n,n*2,5]:[n,n,12,n,n*2-(n>12?4:0),7]; const m=Math.min(64,L[t]); st=Array.from({length:m},(_,i)=>({...st[i%n]})); n=m; if(t===2) dir=2; st.forEach((s,i)=>{ if(s.on&&t!==0&&r()<.1) s.ratchet=2; }); }
    return {len:n,rate:rate??3,dir,groove:1,steps:st.map(pack)};
  });
}
export const SEQ_PRESETS=R.flatMap((x,i)=>VAR.map((v,k)=>({name:`${x[0]} ${v}`,cat:x[1],i,k})));
export const GLOBAL_PRESETS=R.flatMap((x,i)=>x[8].map((name,k)=>({name,cat:x[1],sub:`${x[0]} · ${WORLD[k]}`,i,k})));
export function seqPreset(i,k){
  const x=R[i],o=x[7],r=rng(i*97+k*13+1);
  return {g:{bpm:x[2],swing:x[3],gtype:x[4],gamt:.75},tr:treat(x[6].map(parse),k,r,o.rate)};
}
const clampP=(id,v)=>{const p=TP.find(p=>p.id===id);v=Math.min(p.max,Math.max(p.min,v));return p.curve==='int'||p.curve==='enum'||p.curve==='bool'?Math.round(v):v};
const fx=(q,n,type,a,b,c,m)=>Object.assign(q,{[`e${n}t`]:ENUM.fx.indexOf(type),[`e${n}a`]:a,[`e${n}b`]:b,[`e${n}c`]:c,[`e${n}m`]:m});
export function globalPreset(i,k){
  const x=R[i],o=x[7],r=rng(i*613+k*71+9),j=a=>1+(r()*2-1)*a,s=seqPreset(i,k);
  const pan=[0,-.12,.22,-.35,.4,.3].map(v=>i%2?-v:v);
  const root=[0,2,5,7,9,10,3][i%7];
  const tr=x[5].map((name,t)=>{
    const p=engineParams(name),same=x[5].slice(0,t).filter(n=>n===name).length;
    // repeated drums in one kit are tuned as a set
    if(name==='Conga') p.tune=[52,56,60][t>2?1:t]; else if(name==='Surdo'&&t) p.tune+=7; else if(same&&p.tune<70) p.tune+=4*same+(name==='Cajon'?3:0); else if((name==='Djembe'||name==='Darbuka')&&t===2) p.tune+=5;
    for(const id of['m_decay','m_pos','x_hard','x_ncol','b_freq','n_tone','n_dec','o_decay','m_bend']) if(p[id]) p[id]=clampP(id,p[id]*j(.13));
    const mix={level:[.82,.76,.7,.55,.52,.56][t],pan:pan[t],srev:[.12,.3,.34,.4,.42,.25][t],sdly:0};
    if(k===0){ fx(p,1,t<3?'EQ':'Off',.52,.48,.56,1); p.a_human=clampP('a_human',.35); }
    if(k===1){ mix.srev*=.35; p.x_level=clampP('x_level',p.x_level*1.25); p.b_mix=clampP('b_mix',p.b_mix*.8); p.a_width=clampP('a_width',p.a_width*1.4); fx(p,1,'Transient',.62+r()*.15,.45,.48,.8); if(t<3) fx(p,2,'Compressor',.62,.3,.3,.6); }
    if(k===2){ p.tune=clampP('tune',p.tune-(t<3?[3,5,4][i%3]:2)); p.m_decay=clampP('m_decay',p.m_decay*1.55); p.n_dec=clampP('n_dec',p.n_dec*1.3); mix.srev=Math.min(.75,mix.srev*1.8); mix.sdly=[0,.25,.45,.5,.4,.12][t]; fx(p,1,'Tape',.3+r()*.3,.35,.45,.8); if(t===2||t===4) fx(p,2,['Chorus','Phaser','Room'][(i+t)%3],.35,.5,.4,.45); }
    if(k===3){ const pick=[['Drive',.45,.6,.5,.55],['Bitcrusher',.5,.75,.8,.5],['Ring Mod',.55,.15,.7,.28],['Resonator',(root+12)/48,.6,.4,.35],['Flanger',.25,.6,.55,.5],['Filter',.62,.4,.2,.6]][(i*5+t*7)%6]; fx(p,1,...pick); if(t===1||t===3) fx(p,2,'Delay',[.3,.5,.7][i%3],.35,.55,.35);
      if(p.m_on&&!p.o_on&&t<3){ Object.assign(p,{o_on:1,o_wave:[0,1,2][i%3],o_level:.3,o_penv:12,o_ptime:18,o_decay:.18,o_fm:.3*r(),o_ratio:[1,1.4,2,3.5][i%4]}); }
      Object.assign(p,{q1s:2,q1d:[2,3,7][t%3],q1a:.25,q2s:3,q2d:8,q2a:t>2?.4:0,lfo:.6+r()*3}); p.a_drive=clampP('a_drive',p.a_drive+.18); }
    return {engine:name,p:{...p,...mix},...s.tr[t]};
  });
  const g={...s.g,keyon:o.key?1:0,root,scale:ENUM.scale.indexOf(o.scale??'Minor Pentatonic'),gtune:0,master:.8,rsize:[.4,.2,.72,.5][k]*j(.15),rdamp:[.45,.6,.5,.3][k],rpre:[12,4,28,10][k],rlev:.6,dtime:[5,5,7,7][(i+k)%4],dfb:[.3,.2,.5,.4][k],dtone:[.5,.5,.35,.6][k],dlev:.6,glue:[.2,.35,.3,.45][k],sat:[.05,.1,.15,.3][k]};
  return {name:x[8][k],g,tr};
}
// ---- Random. Values stay near what the engine was built for, so results remain playable.
const VARY={tune:['st',5],x_hard:.25,x_noise:.35,x_level:.3,x_ndec:.6,x_ncol:.5,m_decay:.7,m_damp:.35,m_stretch:['+',.06],m_pos:.6,m_bright:['+',.35],m_spread:.6,m_bend:.8,m_btime:.6,b_freq:.35,b_res:.5,b_mix:.5,o_fm:['+',.2],o_ratio:.5,o_penv:['+',6],o_ptime:.5,o_decay:.6,o_level:.2,n_dens:.5,n_tone:.4,n_res:.5,n_dec:.6,n_att:.5,f_cut:.3,f_res:.5,a_drive:['+',.12],a_width:.4,lfo:.8,menv:.8};
export function randomSound(name,r=Math.random){
  const p=engineParams(name);
  for(const[id,v]of Object.entries(VARY)){ if(p[id]===undefined)continue; const d=r()*2-1; if(Array.isArray(v)) p[id]=clampP(id,v[0]==='st'?Math.round(p[id]+d*v[1]):p[id]+d*v[1]); else p[id]=clampP(id,p[id]*Math.pow(2,d*v)); }
  if(p.m_on&&r()<.2) p.b_type=Math.floor(r()*5);
  if(p.m_on&&!p.o_on&&r()<.2) Object.assign(p,{o_on:1,o_wave:Math.floor(r()*4),o_level:.12+r()*.25,o_penv:Math.round(r()*18),o_decay:.05+r()*.3,o_ratio:clampP('o_ratio',.5+r()*3),o_fm:r()*.5});
  if(r()<.5) Object.assign(p,{q1s:[1,2,5][Math.floor(r()*3)],q1d:[2,3,4,1][Math.floor(r()*4)],q1a:(r()-.5)*.8});
  for(const n of[1,2]) if(r()<.45){ const t=1+Math.floor(r()*15); fx(p,n,ENUM.fx[t],.3+r()*.4,.3+r()*.4,.3+r()*.4,.2+r()*.35); } else p[`e${n}t`]=0;
  return p;
}
const euclid=(k,n,rot)=>Array.from({length:n},(_,i)=>((i+rot)*k)%n<k);
export function randomSeq(role,r=Math.random,poly=.3){
  const n=r()<poly?[12,14,10,7,9,24,20][Math.floor(r()*7)]:r()<.3?32:16, dens=[[2,5],[5,9],[4,8],[3,6],[2,5],[8,15]][role]??[3,8], k=Math.round((dens[0]+r()*(dens[1]-dens[0]))*n/16);
  const h=euclid(Math.max(1,Math.min(n,k)),n,role===0?0:Math.floor(r()*n));
  const steps=Array.from({length:STEPS},(_,i)=>{const s=blank();if(i>=n)return pack(s);const q=i%4===0; s.on=h[i]; s.vel=s.on?(q?.85:.55)+r()*.15:.8;
    if(s.on&&role<3){const z=r(); s.stroke=role===0?(z<.4?3:0):z<.3?1:z<.5?2:z<.58?3:0; s.pitch=role&&r()<.25?[-5,4,3,-2][Math.floor(r()*4)]:0;}
    if(!s.on&&role&&role!==3&&!q&&r()<.15) Object.assign(s,{on:true,vel:.25+r()*.12,stroke:role<3?2:0});
    if(s.on&&r()<.08) s.ratchet=2+Math.floor(r()*2); if(s.on&&!q&&r()<.15) s.chance=.5+r()*.4; return pack(s)});
  return {len:n,rate:3,dir:r()<.12?Math.floor(r()*4):0,groove:1,steps};
}
