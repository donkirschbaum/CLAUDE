# Einzige Quelle für alle Parameter. Daraus entstehen Source/Params.h und die Daten der Oberfläche.
DIV = "1/32|1/16T|1/16|1/8T|1/16D|1/8|1/4T|1/8D|1/4|1/2T|1/4D|1/2|1/1"
WAV = "Säge|Puls|Dreieck|Sinus|Supersäge|Orgel|FM-Glocke"
LFO = "Sinus|Dreieck|Säge ab|Rechteck|Zufall"
CHORDS = [("Einzelton",[0]),("Quinte",[0,7]),("Oktave",[0,12]),("m",[0,3,7]),("m7",[0,3,7,10]),("m9",[0,3,7,10,14]),
 ("m11",[0,3,7,10,14,17]),("m6",[0,3,7,9]),("m(add9)",[0,3,7,14]),("m7b5",[0,3,6,10]),("Dur",[0,4,7]),("maj7",[0,4,7,11]),
 ("maj9",[0,4,7,11,14]),("6/9",[0,4,7,9,14]),("7",[0,4,7,10]),("9",[0,4,7,10,14]),("7#9",[0,4,7,10,15]),("sus2",[0,2,7]),
 ("sus4",[0,5,7]),("7sus4",[0,5,7,10]),("9sus4",[0,5,7,10,14]),("Quarten",[0,5,10,15]),("dim7",[0,3,6,9]),("aug",[0,4,8]),
 ("m7 offen",[0,10,15]),("mMaj7",[0,3,7,11])]
CH = "|".join(c[0] for c in CHORDS)
P = []
def g(group, *rows):
    for r in rows: P.append((group,)+r)
# id, Name, min, max, Grundwert, Art (f linear, e exponentiell, c Auswahl, b Schalter), Einheit oder Auswahl
g("osc1",("o1w","Welle 1",0,6,0,"c",WAV),("o1o","Oktave 1",-2,2,0,"i",""),("o1l","Pegel 1",0,1,.8,"f","%"))
g("osc2",("o2w","Welle 2",0,6,1,"c",WAV),("o2o","Oktave 2",-2,2,0,"i",""),("o2s","Halbton 2",-12,12,0,"i","st"),("o2d","Verstimmung",0,50,8,"f","ct"),("o2l","Pegel 2",0,1,.6,"f","%"))
g("mix",("sub","Sub",0,1,.2,"f","%"),("noi","Rauschen",0,1,0,"f","%"),("pw","Pulsweite",.05,.95,.5,"f","%"),("fat","Breite der Supersäge",0,1,.35,"f","%"),("dri","Analog-Drift",0,1,.25,"f","%"),("spr","Stereo-Breite",0,1,.4,"f","%"))
g("filter",("fty","Filter",0,4,1,"c","Tiefpass 12|Tiefpass 24|Bandpass|Hochpass|Kerbe"),("cut","Cutoff",30,18000,900,"e","Hz"),("res","Resonanz",0,1,.25,"f","%"),("fdr","Filter-Drive",0,1,.15,"f","%"),("fen","Hüllkurve",-1,1,.4,"f","%"),("fky","Tastenfolge",0,1,.3,"f","%"),("fve","Anschlag",0,1,.35,"f","%"))
g("fenv",("fa","Attack",.001,4,.002,"e","s"),("fd","Decay",.01,8,.3,"e","s"),("fs","Sustain",0,1,.1,"f","%"),("fr","Release",.01,10,.3,"e","s"))
g("aenv",("aa","Attack",.001,4,.002,"e","s"),("ad","Decay",.01,8,.4,"e","s"),("as","Sustain",0,1,.3,"f","%"),("ar","Release",.01,10,.35,"e","s"))
g("lfo1",("l1w","Form",0,4,0,"c",LFO),("l1r","Tempo",.02,20,.3,"e","Hz"),("l1c","Auf Cutoff",0,1,.1,"f","%"),("l1p","Auf Pulsweite",0,1,.2,"f","%"))
g("lfo2",("l2w","Form",0,4,0,"c",LFO),("l2r","Tempo",.02,20,4.5,"e","Hz"),("l2p","Auf Tonhöhe",0,1,0,"f","%"),("l2a","Auf Lautstärke",0,1,0,"f","%"))
g("chord",("cty","Akkord",0,25,5,"c",CH),("cin","Umkehrung",0,4,0,"i",""),("csp","Lage",0,3,0,"c","Eng|Offen|Weit|Drop 2"),("cst","Strum",0,120,0,"f","ms"),("coc","Oktave",-2,2,0,"i",""),("cba","Grundton im Bass",0,1,0,"b",""),("gli","Glide",0,.6,0,"f","s"))
g("drive",("don","Drive",0,1,1,"b",""),("dam","Stärke",0,1,.2,"f","%"),("dto","Ton",0,1,.6,"f","%"),("dmi","Mix",0,1,1,"f","%"))
g("phaser",("pon","Phaser",0,1,0,"b",""),("pra","Tempo",.02,8,.2,"e","Hz"),("pde","Tiefe",0,1,.7,"f","%"),("pfb","Feedback",0,.95,.5,"f","%"),("pmi","Mix",0,1,.5,"f","%"))
g("chorus",("con","Chorus",0,1,0,"b",""),("cra","Tempo",.05,8,.6,"e","Hz"),("cde","Tiefe",0,1,.4,"f","%"),("cmi","Mix",0,1,.5,"f","%"))
g("reverse",("ron","Reverse",0,1,0,"b",""),("rti","Länge",0,12,8,"c",DIV),("rse","Send",0,1,.6,"f","%"),("rfb","Feedback",0,.95,.2,"f","%"),("rle","Pegel",0,1,.6,"f","%"))
g("echo",("eon","Space Echo",0,1,1,"b",""),("emo","Köpfe",0,6,6,"c","1|2|3|1+2|2+3|1+3|1+2+3"),("eti","Kopf-Abstand",0,12,2,"c",DIV),("efb","Intensität",0,1.1,.5,"f","%"),("eba","Bass",0,1,.4,"f","%"),("etr","Höhen",0,1,.45,"f","%"),("ewo","Wow & Flutter",0,1,.3,"f","%"),("ese","Send",0,1,.5,"f","%"),("ele","Pegel",0,1,.6,"f","%"),("esp","Federhall",0,1,.2,"f","%"))
g("tape",("ton","Tape Delay",0,1,0,"b",""),("ttl","Zeit links",0,12,7,"c",DIV),("ttr","Zeit rechts",0,12,8,"c",DIV),("tfb","Feedback",0,1.05,.5,"f","%"),("tpp","Ping-Pong",0,1,1,"b",""),("thp","Tiefen weg",20,2000,220,"e","Hz"),("tlp","Höhen weg",400,16000,3500,"e","Hz"),("tsa","Sättigung",0,1,.3,"f","%"),("two","Gleichlauf",0,1,.2,"f","%"),("tse","Send",0,1,.5,"f","%"),("tle","Pegel",0,1,.5,"f","%"),("tdu","Ducking",0,1,.2,"f","%"))
g("reverb",("von","Hall",0,1,1,"b",""),("vsi","Größe",0,1,.6,"f","%"),("vde","Nachhall",.3,30,3.5,"e","s"),("vda","Dämpfung",0,1,.5,"f","%"),("vlo","Tiefen weg",20,1000,180,"e","Hz"),("vpr","Vorlauf",0,200,20,"f","ms"),("vsh","Shimmer",0,1,0,"f","%"),("vmo","Bewegung",0,1,.3,"f","%"),("vmi","Pegel",0,1,.3,"f","%"))
g("pan",("aon","Auto-Pan",0,1,0,"b",""),("ara","Tempo",0,12,8,"c",DIV),("ade","Tiefe",0,1,.5,"f","%"),("apa","Tremolo / Pan",0,1,1,"f","%"))
g("pump",("uon","Pump",0,1,0,"b",""),("ude","Tiefe",0,1,.5,"f","%"),("ura","Tempo",0,12,8,"c",DIV),("ush","Rückkehr",0,1,.5,"f","%"))
g("lofi",("lon","Lo-Fi",0,1,0,"b",""),("lbi","Bits",4,16,12,"f","bit"),("lra","Abtastung",1000,44100,22000,"e","Hz"),("lhi","Bandrauschen",0,1,.15,"f","%"),("lcr","Knistern",0,1,.15,"f","%"),("lmi","Mix",0,1,.6,"f","%"))
g("out",("hpf","Dub-Filter Hochpass",20,4000,20,"e","Hz"),("lpf","Dub-Filter Tiefpass",200,20000,20000,"e","Hz"),("hre","Dub-Filter Resonanz",0,1,.2,"f","%"),("dry","Direktsignal",0,1,1,"f","%"),("wid","Breite",0,2,1.1,"f","%"),("glu","Kompressor",0,1,.3,"f","%"),("lev","Klangpegel",-30,24,0,"f","dB"))
# Ab hier nicht Teil eines Klang-Presets
g("seq",("sra","Raster",0,12,2,"c",DIV),("sle","Sequenz-Länge",1,64,16,"i",""),("ssw","Swing",0,1,0,"f","%"),("sga","Notenlänge",.1,2,1,"f","%"),("bpm","Tempo",40,220,122,"f","BPM"))
g("global",("son","Sequencer läuft",0,1,0,"b",""),("hst","Host-Sync",0,1,1,"b",""),("sro","Grundton",36,72,53,"i","Note"),("ske","Tasten bei laufendem Sequencer",0,1,0,"c","Transponieren|Mitspielen"),("hol","Halten",0,1,0,"b",""),("thr","Echo-Wurf",0,1,0,"b",""),("frz","Hall einfrieren",0,1,0,"b",""),("kil","Nur Effekte",0,1,0,"b",""),("vol","Lautstärke",0,1,.7,"f","%"))
SOUND = [p for p in P if p[0] not in ("seq","global")]
SEQ = [p for p in P if p[0]=="seq"]
IDS = [p[1] for p in P]
assert len(set(IDS))==len(IDS)
