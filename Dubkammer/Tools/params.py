# Einzige Quelle für alle Parameter. Daraus entstehen Source/Params.h und die Daten der Oberfläche.
DIV = "1/32|1/16T|1/16|1/8T|1/16D|1/8|1/4T|1/8D|1/4|1/2T|1/4D|1/2|1/1"
WAV = "Saw|Pulse|Triangle|Sine|Supersaw|Organ|FM Bell"
LFO = "Sine|Triangle|Ramp Down|Square|Random"
CHORDS = [("Single Note",[0]),("Fifth",[0,7]),("Octave",[0,12]),("m",[0,3,7]),("m7",[0,3,7,10]),("m9",[0,3,7,10,14]),
 ("m11",[0,3,7,10,14,17]),("m6",[0,3,7,9]),("m(add9)",[0,3,7,14]),("m7b5",[0,3,6,10]),("maj",[0,4,7]),("maj7",[0,4,7,11]),
 ("maj9",[0,4,7,11,14]),("6/9",[0,4,7,9,14]),("7",[0,4,7,10]),("9",[0,4,7,10,14]),("7#9",[0,4,7,10,15]),("sus2",[0,2,7]),
 ("sus4",[0,5,7]),("7sus4",[0,5,7,10]),("9sus4",[0,5,7,10,14]),("Quartal",[0,5,10,15]),("dim7",[0,3,6,9]),("aug",[0,4,8]),
 ("m7 open",[0,10,15]),("mMaj7",[0,3,7,11])]
CH = "|".join(c[0] for c in CHORDS)
P = []
def g(group, *rows):
    for r in rows: P.append((group,)+r)
# id, Name, min, max, Grundwert, Art (f linear, e exponentiell, c Auswahl, b Schalter), Einheit oder Auswahl
g("osc1",("o1w","Wave 1",0,6,0,"c",WAV),("o1o","Octave 1",-2,2,0,"i",""),("o1s","Semitone 1",-12,12,0,"i","st"),("o1d","Detune 1",0,50,0,"f","ct"),("o1l","Level 1",0,1,.8,"f","%"))
g("osc2",("o2w","Wave 2",0,6,1,"c",WAV),("o2o","Octave 2",-2,2,0,"i",""),("o2s","Semitone 2",-12,12,0,"i","st"),("o2d","Detune 2",0,50,8,"f","ct"),("o2l","Level 2",0,1,.6,"f","%"))
g("mix",("sub","Sub",0,1,.2,"f","%"),("noi","Noise",0,1,0,"f","%"),("pw","Pulse Width",.05,.95,.5,"f","%"),("fat","Supersaw Spread",0,1,.35,"f","%"),("dri","Analog Drift",0,1,.25,"f","%"),("spr","Stereo Spread",0,1,.4,"f","%"))
g("filter",("fty","Type",0,4,1,"c","Low-Pass 12|Low-Pass 24|Band-Pass|High-Pass|Notch"),("cut","Cutoff",30,18000,900,"e","Hz"),("res","Resonance",0,1,.25,"f","%"),("fdr","Drive",0,1,.15,"f","%"),("fen","Envelope",-1,1,.4,"f","%"),("fky","Key Track",0,1,.3,"f","%"),("fve","Velocity",0,1,.35,"f","%"))
g("fenv",("fa","Attack",.001,4,.002,"e","s"),("fd","Decay",.01,8,.3,"e","s"),("fs","Sustain",0,1,.1,"f","%"),("fr","Release",.01,10,.3,"e","s"))
g("aenv",("aa","Attack",.001,4,.002,"e","s"),("ad","Decay",.01,8,.4,"e","s"),("as","Sustain",0,1,.3,"f","%"),("ar","Release",.01,10,.35,"e","s"))
g("lfo1",("l1w","Shape",0,4,0,"c",LFO),("l1r","Rate",.02,20,.3,"e","Hz"),("l1c","To Cutoff",0,1,.1,"f","%"),("l1p","To Pulse Width",0,1,.2,"f","%"))
g("lfo2",("l2w","Shape",0,4,0,"c",LFO),("l2r","Rate",.02,20,4.5,"e","Hz"),("l2p","To Pitch",0,1,0,"f","%"),("l2a","To Volume",0,1,0,"f","%"))
g("chord",("cty","Chord",0,25,5,"c",CH),("cin","Inversion",0,4,0,"i",""),("csp","Voicing",0,3,0,"c","Close|Open|Wide|Drop 2"),("cst","Strum",0,120,0,"f","ms"),("coc","Octave",-2,2,0,"i",""),("cba","Root in Bass",0,1,0,"b",""),("gli","Glide",0,.6,0,"f","s"))
g("drive",("don","Drive",0,1,1,"b",""),("dam","Amount",0,1,.2,"f","%"),("dto","Tone",0,1,.6,"f","%"),("dmi","Mix",0,1,1,"f","%"))
g("phaser",("pon","Phaser",0,1,0,"b",""),("pra","Rate",.02,8,.2,"e","Hz"),("pde","Depth",0,1,.7,"f","%"),("pfb","Feedback",0,.95,.5,"f","%"),("pmi","Mix",0,1,.5,"f","%"))
g("chorus",("con","Chorus",0,1,0,"b",""),("cra","Rate",.05,8,.6,"e","Hz"),("cde","Depth",0,1,.4,"f","%"),("cmi","Mix",0,1,.5,"f","%"))
g("reverse",("ron","Reverse",0,1,0,"b",""),("rti","Length",0,12,8,"c",DIV),("rse","Send",0,1,.6,"f","%"),("rfb","Feedback",0,.95,.2,"f","%"),("rle","Level",0,1,.6,"f","%"))
g("echo",("eon","Space Echo",0,1,1,"b",""),("emo","Heads",0,6,6,"c","1|2|3|1+2|2+3|1+3|1+2+3"),("eti","Head Spacing",0,12,2,"c",DIV),("efb","Intensity",0,1.1,.5,"f","%"),("eba","Bass",0,1,.4,"f","%"),("etr","Treble",0,1,.45,"f","%"),("ewo","Wow & Flutter",0,1,.3,"f","%"),("ese","Send",0,1,.5,"f","%"),("ele","Level",0,1,.6,"f","%"),("esp","Spring Reverb",0,1,.2,"f","%"))
g("tape",("ton","Tape Delay",0,1,0,"b",""),("ttl","Time Left",0,12,7,"c",DIV),("ttr","Time Right",0,12,8,"c",DIV),("tfb","Feedback",0,1.05,.5,"f","%"),("tpp","Ping-Pong",0,1,1,"b",""),("thp","Low Cut",20,2000,220,"e","Hz"),("tlp","High Cut",400,16000,3500,"e","Hz"),("tsa","Saturation",0,1,.3,"f","%"),("two","Wow & Flutter",0,1,.2,"f","%"),("tse","Send",0,1,.5,"f","%"),("tle","Level",0,1,.5,"f","%"),("tdu","Ducking",0,1,.2,"f","%"))
g("reverb",("von","Reverb",0,1,1,"b",""),("vsi","Size",0,1,.6,"f","%"),("vde","Decay",.3,30,3.5,"e","s"),("vda","Damping",0,1,.5,"f","%"),("vlo","Low Cut",20,1000,180,"e","Hz"),("vpr","Pre-Delay",0,200,20,"f","ms"),("vsh","Shimmer",0,1,0,"f","%"),("vmo","Modulation",0,1,.3,"f","%"),("vmi","Level",0,1,.3,"f","%"))
g("pan",("aon","Auto-Pan",0,1,0,"b",""),("ara","Rate",0,12,8,"c",DIV),("ade","Depth",0,1,.5,"f","%"),("apa","Tremolo / Pan",0,1,1,"f","%"))
g("pump",("uon","Pump",0,1,0,"b",""),("ude","Depth",0,1,.5,"f","%"),("ura","Rate",0,12,8,"c",DIV),("ush","Release",0,1,.5,"f","%"))
g("lofi",("lon","Lo-Fi",0,1,0,"b",""),("lbi","Bits",4,16,12,"f","bit"),("lra","Sample Rate",1000,44100,22000,"e","Hz"),("lhi","Tape Hiss",0,1,.15,"f","%"),("lcr","Crackle",0,1,.15,"f","%"),("lmi","Mix",0,1,.6,"f","%"))
g("out",("hpf","Low Cut",20,4000,20,"e","Hz"),("lpf","High Cut",200,20000,20000,"e","Hz"),("hre","Cut Resonance",0,1,.2,"f","%"),("dry","Dry Level",0,1,1,"f","%"),("wid","Width",0,2,1.1,"f","%"),("glu","Compressor",0,1,.3,"f","%"),("lev","Sound Level",-30,24,0,"f","dB"))
# Ab hier nicht Teil eines Klang-Presets
g("seq",("sra","Rate",0,12,2,"c",DIV),("sle","Sequence Length",1,64,16,"i",""),("ssw","Swing",0,1,0,"f","%"),("sga","Gate",.1,2,1,"f","%"),("bpm","Tempo",40,220,122,"f","BPM"),
  ("mvo","Velocity Mod",0,1,0,"b",""),("mvl","Velocity Mod Steps",1,64,16,"i",""),("mvd","Velocity Mod Depth",0,1,1,"f","%"),
  ("mlo","Step Length Mod",0,1,0,"b",""),("mll","Step Length Mod Steps",1,64,16,"i",""),("mld","Step Length Mod Depth",0,1,1,"f","%"))
g("global",("son","Sequencer Run",0,1,0,"b",""),("hst","Host Sync",0,1,1,"b",""),("sro","Root Note",36,72,53,"i","Note"),("ske","Keys While Running",0,1,0,"c","Transpose|Play Along"),("hol","Hold Chord",0,1,0,"b",""),("thr","Echo Throw",0,1,0,"b",""),("frz","Freeze Reverb",0,1,0,"b",""),("kil","FX Only",0,1,0,"b",""),("vol","Volume",0,1,.7,"f","%"),
  ("tun","Global Tune",-24,24,0,"i","st"),("gsl","Global Step Length",.1,64,1,"e","x"),("koc","Keyboard Octave",-2,2,0,"i",""),
  ("dft","Dub Filter Type",0,3,2,"c","Off|LP|HP|BP"),("dfc","Dub Filter Cutoff",20,20000,20,"e","Hz"),("dfr","Dub Filter Resonance",0,1,.25,"f","%"))
SOUND = [p for p in P if p[0] not in ("seq","global")]
SEQ = [p for p in P if p[0]=="seq"]
IDS = [p[1] for p in P]
assert len(set(IDS))==len(IDS)
