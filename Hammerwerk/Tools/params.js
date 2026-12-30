// Alle Parameter, Maschinen und Listen an einer Stelle. Tools/build.js erzeugt daraus Source/Params.h; die Oberflaeche liest dieselbe Datei.
// [id, Name, min, max, Grundwert, Art (f = stufenlos, i = ganzzahlig, c = Auswahl, b = Schalter), Auswahl]
const MACHINES = [ // Name, Kuerzel, Familie, Makro A-E
  ['Kick Hart','KH','kick','Sweep','Sweep-Zeit','Klick','Form','Halten'],
  ['Kick Klassik','KK','kick','Sweep','Sweep-Zeit','Klick','Sättigung','Punch'],
  ['Kick FM','KF','kick','Sweep','Verhältnis','FM-Tiefe','FM-Zeit','Feedback'],
  ['Kick Plastik','KP','kick','Sweep','Sweep-Zeit','Klick','Faltung','Knick'],
  ['Kick Seide','KS','kick','Sweep','Sweep-Zeit','Staub','Wärme','Atem'],
  ['Kick Spitz','KZ','kick','Sweep','Sweep-Zeit','Spitze','Falten','Knurren'],
  ['Kick Akustik','KA','kick','Schlägel','Fell','Resonanz','Raum','Biegung'],
  ['Snare Hart','SH','snare','Biegung','Rauschen','Rauschzeit','Farbe','Oberton'],
  ['Snare Klassik','SK','snare','Ton','Rauschen','Rauschzeit','Farbe','Verstimmung'],
  ['Snare FM','SF','snare','FM-Tiefe','Verhältnis','Rauschen','Rauschzeit','FM-Zeit'],
  ['Snare Natur','SN','snare','Teppich','Spannung','Rauschzeit','Farbe','Anschlag'],
  ['Snare Akustik','SA','snare','Teppich','Ring','Raum','Farbe','Anschlag'],
  ['Snare Neun','S9','snare','Biegung','Rauschen','Rauschzeit','Farbe','Schnapp'],
  ['Clap','CP','clap','Anzahl','Abstand','Raum','Resonanz','Streuung'],
  ['Schnipp','SC','clap','Ton','Schärfe','Raum','Resonanz','Doppel'],
  ['Rim Hart','RH','rim','Härte','Oberton','Klick','Verstimmung','Körper'],
  ['Rim Klassik','RK','rim','Mischung','Oberton','Klick','Ringmod','Körper'],
  ['Holz','HO','rim','Oberton','Härte','Klick','Hohlraum','Biegung'],
  ['Tom Tief','TT','tom','Sweep','Sweep-Zeit','Rauschen','Form','Klick'],
  ['Tom Klassik','TK','tom','Sweep','Sweep-Zeit','Rauschen','Farbe','Oberton'],
  ['Conga','CO','tom','Oberton','Slap','Biegung','Fell','Hand'],
  ['Hat Klassik','HK','hat','Rauschen','Farbe','Klick','Verstimmung','Ringmod'],
  ['Hat Metall','HM','hat','FM-Tiefe','Verhältnis','Klick','Farbe','Rauschen'],
  ['Hat Labor','HL','hat','Spreizung','Farbe','Puls','Ringmod','Rauschen'],
  ['Hat Offen','HO','ohat','Rauschen','Farbe','Klick','Verstimmung','Ringmod'],
  ['Hat Offen Metall','OM','ohat','FM-Tiefe','Verhältnis','Klick','Farbe','Rauschen'],
  ['Becken Klassik','BK','cym','Tief/Hoch','Farbe','Schlag','Verstimmung','Rauschen'],
  ['Becken Metall','BM','cym','FM-Tiefe','Verhältnis','Schlag','Farbe','Rauschen'],
  ['Ride','RI','cym','Glocke','Farbe','Schlag','Verstimmung','Rauschen'],
  ['Glocke Klassik','GK','bell','Mischung','Farbe','Klick','Verstimmung','Nachklang'],
  ['Glocke Metall','GM','bell','FM-Tiefe','Verhältnis','Klick','Verstimmung','Nachklang'],
  ['Rauschen','RA','noise','Körnung','Farbe','Resonanz','Sweep','Knistern'],
  ['Impuls','IM','noise','Farbe','Resonanz','Anzahl','Abstand','Härte'],
  ['Shaker','SR','noise','Schwung','Farbe','Körnung','Resonanz','Doppel'],
  ['Synth Doppel','SD','synth','Welle','Intervall','Schwebung','Tonhöhen-Hülle','Balance'],
  ['Synth Chip','CH','synth','Pulsbreite','Arpeggio','Arp-Tempo','Vibrato','Bitrauschen'],
  ['Synth Roh','RO','synth','Welle','Sub','Rauschen','Tonhöhen-Hülle','Falten'],
  ['Zap','ZA','synth','Sweep','Sweep-Zeit','FM-Tiefe','Verhältnis','Rauschen'],
  ['FM-Glocke','FG','synth','FM-Tiefe','Verhältnis','FM-Zeit','Feedback','Verstimmung'],
  ['Akkord','AK','synth','Akkord','Umkehrung','Welle','Schwebung','Helligkeit'],
];
const SAMPLES = ['Aus','Eigenes','Klick','Knack','Stock','Stoß','Vinyl','Bandrauschen','Regen','Kette','Tamburin','Schellen','Glas','Stahlrohr','Blech','Tropfen','Atem','Ah','Oh','Hu','Moll-Stab','Dur-Stab','Septakkord','Nonakkord','Orgel','Streicher','Zupfbass','Subbass','Reese','Subfall','Anstieg','Rückwärts','Crash','Gong','Laser','Alarm','Funkgerät','Echte Kick','Echte Snare','Raumklatschen','Break Eins','Break Zwei','Break Drei','Conga-Loop','Shaker-Loop','Kistenschlag'];
const RATES = ['8 Takte','4 Takte','2 Takte','1 Takt','1/2','1/4','1/4T','1/8','1/8T','1/16','1/16T','1/32','1/64'];
const WAVES = ['Sinus','Dreieck','Säge','Rechteck','Zufall','Rampe','Drift'];
const LDEST = ['Aus','Tonhöhe','Ausklang','Makro A','Makro B','Makro C','Makro D','Makro E','Synth-Pegel','Sample-Tonhöhe','Bitcrush','Sample-Start','Cutoff','Resonanz','Filter-Hülle','Drive','Pan','Volume','Delay-Send','Hall-Send'];
const XDEST = ['Aus','Delay-Feedback','Delay-Pegel','Hall-Länge','Hall-Pegel','Verzerrer','Kompressor','Master'];
const TPAR = [
  ['mach','Maschine',0,MACHINES.length-1,0,'c',MACHINES.map(m=>m[0])],
  ['tune','Tonhöhe',-24,24,0,'f'],['dec','Ausklang',0,1,.45,'f'],
  ['ma','Makro A',0,1,.5,'f'],['mb','Makro B',0,1,.4,'f'],['mc','Makro C',0,1,.3,'f'],['md','Makro D',0,1,.3,'f'],['me','Makro E',0,1,.2,'f'],
  ['slv','Synth-Pegel',0,1,.8,'f'],
  ['smp','Sample',0,SAMPLES.length-1,0,'c',SAMPLES],
  ['spt','Sample-Tonhöhe',-24,24,0,'f'],['sbr','Bitcrush',0,1,0,'f'],['sst','Start',0,1,0,'f'],['sen','Ende',0,1,1,'f'],['slp','Loop',0,1,0,'b'],['sml','Sample-Pegel',0,1,.7,'f'],
  ['fty','Filter',0,6,0,'c',['Tiefpass 12','Tiefpass 6','Bandpass','Hochpass 6','Hochpass 12','Bandsperre','Peak']],
  ['cut','Cutoff',0,1,1,'f'],['res','Resonanz',0,1,.1,'f'],['fen','Filter-Hülle',-1,1,0,'f'],['fat','Filter-Attack',0,1,0,'f'],['fdc','Filter-Decay',0,1,.4,'f'],
  ['aat','Attack',0,1,0,'f'],['aho','Hold',0,1,.2,'f'],['adc','Decay',0,1,1,'f'],['drv','Drive',0,1,0,'f'],
  ['dly','Delay-Send',0,1,0,'f'],['rev','Hall-Send',0,1,0,'f'],['pan','Pan',-1,1,0,'f'],['vol','Volume',0,1,.8,'f'],
  ['lrt','LFO-Tempo',0,RATES.length-1,5,'c',RATES],['lwv','LFO-Welle',0,WAVES.length-1,0,'c',WAVES],['lmd','LFO-Modus',0,4,0,'c',['Frei','Trig','Halten','Einmal','Halb']],
  ['lds','LFO-Ziel',0,LDEST.length-1,0,'c',LDEST],['ldp','LFO-Tiefe',-1,1,0,'f'],['lfd','LFO-Fade',-1,1,0,'f'],
  ['chk','Choke-Gruppe',0,4,0,'i'],['mut','Stumm',0,1,0,'b'],
];
const MPAR = [
  ['bpm','Tempo',40,240,125,'f'],['swg','Swing',0,1,0,'f'],['mvl','Master',0,1,.75,'f'],
  ['dtm','Delay-Zeit',0,9,4,'c',['1/32','1/16T','1/16','1/8T','1/16.','1/8','1/4T','1/8.','1/4','1/2']],
  ['dfb','Delay-Feedback',0,1,.4,'f'],['dhp','Delay-Hochpass',0,1,.25,'f'],['dlp','Delay-Tiefpass',0,1,.7,'f'],['dwd','Delay-Breite',0,1,.7,'f'],['dtr','Delay in Hall',0,1,.1,'f'],['dlv','Delay-Pegel',0,1,.7,'f'],
  ['rpd','Vorverzögerung',0,1,.1,'f'],['rdc','Hall-Länge',0,1,.45,'f'],['rhp','Hall-Hochpass',0,1,.3,'f'],['rlp','Hall-Tiefpass',0,1,.65,'f'],['rlv','Hall-Pegel',0,1,.7,'f'],
  ['dst','Verzerrer',0,1,.1,'f'],['dsy','Symmetrie',-1,1,0,'f'],
  ['cth','Schwelle',0,1,.3,'f'],['cat','Komp-Attack',0,1,.4,'f'],['crl','Komp-Release',0,1,.4,'f'],['crt','Verhältnis',0,1,.35,'f'],['cmu','Aufholpegel',0,1,.2,'f'],['csc','Sidechain-Hochpass',0,1,.3,'f'],['cmx','Komp-Mix',0,1,1,'f'],
  ['xrt','FX-LFO-Tempo',0,RATES.length-1,3,'c',RATES],['xwv','FX-LFO-Welle',0,WAVES.length-1,0,'c',WAVES],['xds','FX-LFO-Ziel',0,XDEST.length-1,0,'c',XDEST],['xdp','FX-LFO-Tiefe',-1,1,0,'f'],
  ['hst','DAW-Sync',0,1,1,'b'],['fil','Fill',0,1,0,'b'],['scn','Szene',0,12,0,'i'],
  ...Array.from({length:12},(_,i)=>['pf'+(i+1),'Performance '+(i+1),0,1,0,'f']),
];
const CONDS = ['Immer','10 %','25 %','33 %','50 %','66 %','75 %','90 %','Fill','Kein Fill','Vorige','Nicht vorige','Nachbar','Nicht Nachbar','Erster','Nicht erster','1:2','2:2','1:3','2:3','3:3','1:4','2:4','3:4','4:4','1:6','6:6','1:8','3:8','5:8','7:8','8:8'];
const SPEEDS = ['1/8x','1/4x','1/2x','3/4x','1x','3/2x','2x'];
const NT = TPAR.length, NM = MPAR.length, NP = 12*NT+NM;
if (typeof module !== 'undefined') module.exports = {MACHINES,SAMPLES,RATES,WAVES,LDEST,XDEST,TPAR,MPAR,CONDS,SPEEDS,NT,NM,NP};
