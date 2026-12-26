// Eigene, frei erfundene Stimm-Charaktere (keine Nachbildung realer Personen).
// k = Kokoro-Stimme (synthetisch), semi = Grundtonhoehe, speed = Sprechtempo, fx = Startwerte
const VOICES = [
 {id:'preacher', name:'The Preacher',    style:'Chicago Sermon',     k:'am_onyx',    semi:-2, speed:0.90, fx:{reverb:.25,drive:.15}},
 {id:'priestess',name:'Jazz Priestess',  style:'Dunkel & erhaben',   k:'af_kore',    semi:-4, speed:0.80, fx:{reverb:.35,tape:.15}},
 {id:'diva',     name:'Garage Diva',     style:'Hell & druckvoll',   k:'af_bella',   semi:2,  speed:1.00, fx:{reverb:.2,delay:.15}},
 {id:'poet',     name:'Deep Poet',       style:'Spoken Word',        k:'am_michael', semi:-3, speed:0.85, fx:{reverb:.15,delay:.2}},
 {id:'disco',    name:'Disco Queen',     style:'Warm & sonnig',      k:'af_heart',   semi:1,  speed:1.00, fx:{chorus:.3,reverb:.2}},
 {id:'acid',     name:'Acid Jack',       style:'Jackin\' Chicago',   k:'am_fenrir',  semi:-1, speed:1.05, fx:{drive:.35,delay:.15}},
 {id:'uksoul',   name:'London Soul',     style:'UK Deep House',      k:'bm_george',  semi:0,  speed:0.92, fx:{reverb:.25}},
 {id:'whisper',  name:'Warehouse Whisper',style:'Nah & hauchig',     k:'af_nicole',  semi:0,  speed:0.90, fx:{pingpong:.25,reverb:.2}},
 {id:'robo',     name:'Robo Unit',       style:'Vocoder Maschine',   k:'am_puck',    semi:0,  speed:0.95, fx:{vocoder:.85,delay:.15}},
 {id:'ibiza',    name:'Island Host',     style:'Terrace MC',         k:'bf_emma',    semi:0,  speed:1.05, fx:{delay:.25,reverb:.25}},
 {id:'ballroom', name:'Ballroom Icon',   style:'Vogue Ansage',       k:'af_nova',    semi:-1, speed:1.10, fx:{delay:.2}},
 {id:'mc',       name:'Old School MC',   style:'Block Party',        k:'am_echo',    semi:0,  speed:1.08, fx:{drive:.2,delay:.1}},
 {id:'choir', name:'Sunday Choir', style:'Gospel Lead', k:'af_aoede', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'neon', name:'Neon Vocal', style:'Electro Pop', k:'af_alloy', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'radio', name:'Radio Host', style:'On Air', k:'af_jessica', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'river', name:'River Flow', style:'Organic House', k:'af_river', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'soft', name:'Soft Sister', style:'Lofi House', k:'af_sarah', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'sky', name:'Sky High', style:'Progressive', k:'af_sky', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'boss', name:'Warehouse Boss', style:'Tech House', k:'am_adam', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'latedj', name:'Late Night DJ', style:'After Hours', k:'am_eric', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'raver', name:'Young Raver', style:'Rave Call', k:'am_liam', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'bigdaddy', name:'Big Daddy Bass', style:'Tiefe Ansage', k:'am_santa', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'soho', name:'Soho Girl', style:'UK Garage', k:'bf_alice', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'velvet', name:'Velvet Lounge', style:'Soulful House', k:'bf_isabella', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'peak', name:'Peak Time Angel', style:'Vocal House', k:'bf_lily', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'brixton', name:'Brixton Voice', style:'UK Bass', k:'bm_daniel', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'teller', name:'Storyteller', style:'Spoken Deep', k:'bm_fable', semi:0, speed:1.00, fx:{reverb:.18}},
 {id:'basement', name:'Basement Gent', style:'Minimal', k:'bm_lewis', semi:0, speed:1.00, fx:{reverb:.18}}
];

// 104 handgeschriebene, zu den Charakteren passende Phrasen (8 pro + Extras)
const CURATED = {
 preacher:['In the beginning there was the kick','Brothers and sisters, the groove is here tonight','Lift your hands and let the bass set you free','This house was built for every single one of you','Can I get a witness on the dance floor','Leave your troubles at the door and come inside','The spirit moves in four four time','Testify, testify, the night is still young','No one is a stranger under this roof'],
 priestess:['I remember the river and the rhythm','Freedom is a drum that never sleeps','Black velvet night, carry me home','She walked in slow and the whole room turned','My soul keeps dancing when my feet are tired','Ain\'t nobody gonna dim this light','Deep water, deep love, deep sound','Sing it low, sing it like you mean it','The moon knows my name tonight'],
 diva:['Give me that love, give it to me now','You got me higher than I have ever been','Don\'t stop, I need this feeling','Take me up, take me all the way up','Tonight I\'m gonna shine for me','Boy you know you can\'t resist this groove','Say you want me, say it again','I found my heaven on the floor','Hold on tight, here comes the drop'],
 poet:['Close your eyes and listen to the low end','There is a place where time forgets to move','I get lost somewhere between the snare and the sky','This music speaks when words run out','Every record tells a story you already know','Deep inside the night I found myself','Feel it in your chest before you hear it','We are all just echoes in a basement','Let the needle tell you the truth'],
 disco:['Dance with me until the sun comes up','Love is in the air and on the floor','Mirror ball, spin me around again','Good times are calling your name','Everybody clap your hands together','Sweet sensation, all night long','Put on your shoes, we are going dancing','Summer in the city, music in my veins','Feel the sunshine in the middle of the night'],
 acid:['Jack your body to the beat','Work it, twist it, push it down','Acid rain falling on the floor','Jack it up, jack it up, do not quit','Squeeze that box and make it scream','Move your feet, forget your name','Can you feel the machine','Get down low and jack','Three oh three is calling me'],
 uksoul:['Late night London, lights down low','I have been waiting for you all week','Slow it down and let it breathe','Rain on the window, warmth in the room','You and me and a record on repeat','Keep it moving, keep it mellow','Nothing matters when the chords come in','Meet me where the music never ends','Lately I have been thinking about you'],
 whisper:['Come closer, can you hear it','Just you, just me, just the groove','Shh, let the bass do the talking','One more time before the lights come on','I know what you came here for','Breathe in, breathe out, let go','Keep this secret between us and the night','Softly now, softly','Stay with me until the morning'],
 robo:['System online, initiating groove','Human, please report to the dance floor','Bass level critical, do not adjust','I am programmed to make you move','Music is the code, you are the machine','Loading rhythm, please wait','Error, cannot stop dancing','Activate the night sequence','Digital love on an analog beat'],
 ibiza:['Are you ready for the sunset','Make some noise if you feel alive','This one goes out to the terrace','From the beach to the booth, we ride together','Hands in the air, let me see them','Welcome to the best night of your summer','We are only getting started','One love, one island, one sound','The sky is turning pink, turn it up'],
 ballroom:['Strike a pose and hold it','The category is pure attitude','Walk for me, walk like you own it','Serve it, darling, serve it','Face, body, rhythm, perfection','Snatch the trophy and take a bow','Spin, dip, and give me drama','Legends only on this runway','Work the floor like it pays you'],
 mc:['Check one two, is this thing on','Throw your hands up like you just got paid','To the left, to the right, now drop it','Party people in the place to be','DJ bring that beat back one time','Rock the house, rock it to the ground','If you came to dance then say yeah','We got the sound that makes the walls sweat','Somebody scream']
};

// 96+ zufaellig generierte Phrasen (fester Startwert = immer dieselbe Liste)
const GEN = {
 a:['Feel','Move to','Surrender to','Get lost in','Ride','Believe in','Turn up','Follow','Breathe in','Give in to','Jack to','Love'],
 b:['the groove','the bassline','the rhythm','the music','the night','that feeling','the piano','the drum','the sound','your soul','the underground','the heat'],
 c:['all night long','till the morning light','like never before','and set yourself free','one more time','deep down inside','with everybody','until we fly','right here, right now','don\'t let it stop','from the heart','in this house']
};
function rng(seed){return()=>(seed=(seed*16807)%2147483647)/2147483647;}
function randomPhrase(r=Math.random){const p=k=>GEN[k][Math.floor(r()*GEN[k].length)];return `${p('a')} ${p('b')}, ${p('c')}`;}
function buildPhrases(){
  const out=[];for(const v of VOICES)for(const t of CURATED[v.id]||[])out.push({text:t,voice:v.id,type:'passend'});
  const r=rng(1987),seen=new Set(out.map(p=>p.text));
  while(out.length<200){const t=randomPhrase(r);if(!seen.has(t)){seen.add(t);out.push({text:t,voice:null,type:'zufall'});}}
  return out;
}
