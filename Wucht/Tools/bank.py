# Werksbank: 10 Stile mit je 20 Klängen, jeder mit eigener Sequenz.
# Bass-Schreibweise: ".3" = 3 Pausen, Zahl = Halbtöne über dem Grundton. Anhang: ! laut  ' leise  _ lang (2)  = sehr lang (4)  , kurz  ~ Slide  * Doppelschlag
# Kick-Schreibweise: x voll, o mittel, - leise, r Doppelschlag. "/" trennt Takte.
KICKS = {
 'round':  dict(kpa1=38, kpd1=8, kpa2=12, kpd2=38, khld=25, kdec=300, kcur=.5, kcll=.3, kclt=0, kclp=3200, kcld=4, kdrv=.18, kcmp=.3),
 'sub':    dict(kpa1=22, kpd1=7, kpa2=7, kpd2=45, khld=30, kdec=520, kcur=.4, kcll=.08, kclt=2, kclp=900, kcld=8, kdrv=.06, klpf=5000),
 'soft':   dict(kpa1=26, kpd1=10, kpa2=9, kpd2=45, katt=1, khld=15, kdec=290, kcur=.45, kcll=.06, kclp=1500, klpf=1800, kdrv=.12, kdrt=2),
 'felt':   dict(kpa1=20, kpd1=14, kpa2=10, kpd2=55, katt=2, kdec=340, kcur=.55, kcll=.12, kclt=4, kclp=700, kcld=14, klpf=1200, knsl=.06, knsf=900, knsd=60),
 'tight':  dict(kpa1=44, kpd1=6, kpa2=14, kpd2=26, khld=18, kdec=170, kcur=.35, kcll=.4, kclt=0, kclp=4800, kcld=3, kdrv=.22, kcmp=.4),
 'house':  dict(kpa1=40, kpd1=9, kpa2=16, kpd2=32, khld=28, kdec=240, kcur=.4, kcll=.45, kclt=0, kclp=4200, kcld=5, ktkl=.12, ktkf=220, ktkd=40, kdrv=.2, kcmp=.4, kemf=380, kemg=-4),
 'knock':  dict(kpa1=34, kpd1=11, kpa2=15, kpd2=30, khld=20, kdec=210, kcur=.4, kcll=.25, kclt=4, kclp=1300, kcld=14, ktkl=.35, ktkf=260, ktkd=55, kdrv=.25, kdrt=2, kcmp=.35),
 'wood':   dict(kpa1=24, kpd1=12, kpa2=14, kpd2=30, kdec=230, kcur=.5, kcll=.4, kclt=4, kclp=900, kcld=22, ktkl=.3, ktkf=330, ktkd=70, kdrv=.12, klpf=7000),
 'mini':   dict(kpa1=36, kpd1=5, kpa2=8, kpd2=28, khld=22, kdec=190, kcur=.42, kcll=.22, kclt=2, kclp=2600, kcld=3, kdrv=.1, khpf=28, kcmp=.25),
 'dust':   dict(kpa1=30, kpd1=8, kpa2=10, kpd2=34, khld=12, kdec=230, kcur=.5, kcll=.18, kclt=3, kclp=1800, kcld=9, knsl=.1, knsf=2600, knsd=45, kcrs=.22, klpf=5200, kdrv=.18, kdrt=2),
 'techno': dict(kpa1=46, kpd1=9, kpa2=16, kpd2=40, khld=35, kdec=300, kcur=.42, kcll=.35, kclt=1, kclp=2800, kcld=4, kdrv=.38, kcmp=.45, klpf=9000),
 'rumble': dict(kpa1=44, kpd1=8, kpa2=14, kpd2=34, khld=24, kdec=230, kcur=.42, kcll=.28, kclt=0, kclp=3000, kcld=4, kdrv=.35, kcmp=.4, krul=.62, krud=1100, krut=130, krur=.45, kruk=.85, krps=1),
 'warehouse': dict(kpa1=40, kpd1=12, kpa2=18, kpd2=44, khld=30, kdec=340, kcur=.45, kcll=.22, kclt=3, kclp=2200, kcld=8, kdrv=.45, kdrt=2, kcmp=.5, krul=.45, krud=1800, krut=180, kruk=.8, klpf=7000),
 'hard':   dict(kpa1=52, kpd1=14, kpa2=20, kpd2=60, khld=60, kdec=380, kcur=.3, kcll=.4, kclt=1, kclp=2400, kcld=5, kdrv=.68, kdrt=1, kcmp=.55, kemf=900, kemg=3),
 'gabber': dict(kpa1=56, kpd1=26, kpa2=24, kpd2=110, khld=90, kdec=460, kcur=.2, kcll=.5, kclt=3, kclp=3600, kcld=8, kdrv=.9, kdrt=1, kcmp=.5, kemf=1400, kemg=4, kelo=2),
 'fold':   dict(kpa1=44, kpd1=18, kpa2=18, kpd2=70, khld=40, kdec=360, kcur=.35, kcll=.3, kclt=5, kclp=1700, kcld=10, kdrv=.55, kdrt=3, kcmp=.45, klpf=6500),
 'analog': dict(kpa1=30, kpd1=7, kpa2=5, kpd2=60, khld=10, kdec=600, kcur=.55, kcll=.3, kclt=1, kclp=1800, kcld=3, kdrv=.1),
 'boom':   dict(kpa1=26, kpd1=6, kpa2=4, kpd2=80, khld=40, kdec=1100, kcur=.5, kcll=.22, kclt=0, kclp=2600, kcld=4, kdrv=.16, kdrt=2),
 'zap':    dict(kpa1=66, kpd1=20, kpa2=12, kpd2=40, khld=15, kdec=260, kcur=.4, kcll=.15, kclt=2, kclp=6000, kcld=5, kdrv=.22),
 'metal':  dict(kpa1=42, kpd1=9, kpa2=16, kpd2=36, khld=24, kdec=260, kcur=.4, kcll=.35, kclt=5, kclp=900, kcld=24, kfma=.28, kfmr=2.7, kfmd=30, kdrv=.4, kcmp=.4),
 'drum':   dict(kpa1=16, kpd1=24, kpa2=9, kpd2=60, kdec=300, kcur=.55, kcll=.3, kclt=4, kclp=600, kcld=30, ktkl=.4, ktkf=190, ktkd=110, kshp=.18, klpf=4200, kdrv=.14, kdrt=2),
 'skin':   dict(kpa1=20, kpd1=16, kpa2=12, kpd2=45, kdec=260, kcur=.5, kcll=.35, kclt=3, kclp=1300, kcld=12, knsl=.14, knsf=1400, knsd=70, knsq=.5, ktkl=.3, ktkf=270, ktkd=80, klpf=5600, kdrv=.2, kdrt=2),
}
BASSES = {
 'dubsub':   dict(bo1w=0, bo1l=.9, bsbl=.35, bsbw=1, bcut=420, benv=.4, bres=.05, bade=600, basu=.8, bare=70, bdrv=.12, bdrt=2, bo2w=1, bo2l=.14, bo2o=1, bo2f=0),
 'roots':    dict(bo1w=1, bo1l=.85, bsbl=.5, bcut=330, benv=1, bfde=160, bres=.12, bade=500, basu=.7, bare=60, bdrv=.2, bdrt=2, bo2w=3, bo2l=.12, bo2o=1, bo2f=3),
 'warble':   dict(bo1w=2, bo1l=.6, bsbl=.6, bcut=300, bres=.35, benv=.8, bade=800, basu=.85, bare=90, bdrv=.15, bo1o=1),
 'deepsq':   dict(bo1w=3, bpw=.42, bo1l=.7, bsbl=.45, bcut=360, benv=1.8, bfde=170, bfsu=.1, bres=.18, bade=320, basu=.45, bare=45, bdrv=.1),
 'organ':    dict(bo1w=0, bo1l=.75, bo1o=1, bo2w=0, bo2o=2, bo2f=0, bo2l=.34, bsbl=.55, bcut=2400, benv=0, bres=0, bade=240, basu=.3, bare=35, bdrv=.22, bdrt=2, bpea=12, bped=8),
 'pluck':    dict(bo1w=2, bo1l=.7, bsbl=.4, bcut=240, benv=3.2, bfde=110, bfsu=0, bres=.25, bade=220, basu=.1, bare=40, bdrv=.12),
 'rubber':   dict(bo1w=3, bpw=.3, bo1l=.7, bsbl=.4, bcut=210, benv=3, bfde=90, bfsu=.05, bres=.48, bade=200, basu=.25, bare=30, bflt=1, bdrv=.2, bfdr=.3),
 'fmwood':   dict(bo1w=0, bo1l=.9, bo2w=0, bo2o=1, bo2l=0, bo2f=0, bfma=.08, bfme=.55, bfde=70, bfsu=0, bsbl=.25, bcut=3500, benv=0, bres=0, bade=230, basu=.2, bare=30, bdrv=.12),
 'fmgrowl':  dict(bo1w=0, bo1l=.9, bo2w=0, bo2o=1, bo2f=4, bo2l=0, bfma=.35, bfme=.35, bfde=240, bfsu=.3, bsbl=.3, bcut=2200, benv=.8, bres=.1, bade=300, basu=.6, bare=40, bdrv=.35, bdrt=2),
 'techh':    dict(bo1w=2, bo1l=.65, bo2w=3, bo2l=.4, bo2f=5, bsbl=.45, bcut=300, benv=2.6, bfde=130, bfsu=.08, bres=.3, bade=190, basu=.3, bare=30, bdrv=.3, bdrt=2, bcmp=.4, bfdr=.25),
 'donk':     dict(bo1w=0, bo1l=.95, bo2w=0, bo2o=2, bo2s=7, bo2f=0, bo2l=0, bfma=0, bfme=.7, bfde=45, bfsu=0, bsbl=.2, bcut=5000, benv=0, bade=170, basu=.15, bare=25, bpea=7, bped=12, bdrv=.2),
 'reese':    dict(bo1w=2, bo1l=.75, bun=3, bud=22, buw=.6, bsbl=.5, bcut=380, benv=.6, bres=.15, bade=900, basu=.9, bare=80, bdrv=.28, bdrt=2, bphr=0, bmon=150),
 'widereese':dict(bo1w=2, bo1l=.75, bun=5, bud=30, buw=.9, bo1o=1, bsbl=.6, bcut=700, benv=.8, bres=.2, bade=900, basu=.9, bare=90, bdrv=.35, bphr=0, bmon=170),
 'minisub':  dict(bo1w=0, bo1l=.95, bsbl=.2, bcut=900, benv=0, bres=0, bade=160, basu=.35, bare=25, bdrv=.16, bdrt=2, bo2w=1, bo2o=1, bo2l=.1, bo2f=0),
 'clicksub': dict(bo1w=1, bo1l=.85, bsbl=.35, bcut=190, benv=4, bfde=28, bfsu=.08, bres=.3, bade=170, basu=.3, bare=22, bdrv=.12, bnsl=.05),
 'romblob':  dict(bo1w=0, bo1l=.85, bo2w=1, bo2o=1, bo2l=.22, bo2f=3, bsbl=.3, bfol=.18, bcut=520, benv=1.6, bfde=80, bfsu=.1, bres=.35, bflt=1, bade=180, basu=.3, bare=35, bpea=-5, bped=40),
 'acid':     dict(bo1w=2, bo1l=.9, bo1o=1, bsbl=.12, bflt=5, bcut=260, bres=.78, benv=3.4, bfde=190, bfsu=0, bfdr=.35, bade=600, basu=.5, bare=15, bvfl=.6, bvel=.4, bgli=55, bdrv=.35, bdrt=1, bphr=0),
 'acidsq':   dict(bo1w=3, bo1l=.9, bo1o=1, bsbl=.12, bflt=5, bcut=300, bres=.72, benv=3, bfde=240, bfsu=0, bfdr=.3, bade=700, basu=.5, bare=15, bvfl=.6, bvel=.4, bgli=60, bdrv=.45, bdrt=2, bphr=0),
 'offbeat':  dict(bo1w=2, bo1l=.75, bun=2, bud=8, buw=.2, bsbl=.5, bcut=420, benv=2.2, bfde=140, bfsu=.15, bres=.2, bade=240, basu=.5, bare=30, bdrv=.4, bdrt=2, bcmp=.4),
 'drone':    dict(bo1w=2, bo1l=.55, bo2w=3, bo2l=.4, bo2f=9, bsbl=.6, bcut=260, benv=.4, bres=.4, bade=2000, basu=1, bare=200, baat=12, bdrv=.35, bdrt=2, bphr=0),
 'dark':     dict(bo1w=3, bpw=.2, bo1l=.65, bo2w=2, bo2l=.4, bo2f=-8, bsbl=.5, bcut=240, benv=2.4, bfde=120, bfsu=.1, bres=.4, bfdr=.5, bade=200, basu=.4, bare=30, bdrv=.5, bdrt=2),
 'indust':   dict(bo1w=3, bo1l=.6, bo2w=3, bo2o=1, bo2s=1, bo2l=.2, brng=.45, bsbl=.5, bcut=900, benv=1.8, bfde=90, bfsu=.1, bres=.25, bade=150, basu=.4, bare=20, bdrv=.65, bdrt=1, bcrs=.12),
 'foldbass': dict(bo1w=0, bo1l=.95, bfol=.55, bsbl=.35, bcut=1100, benv=1.8, bfde=150, bfsu=.2, bres=.15, bade=260, basu=.6, bare=30, bdrv=.35, bdrt=2),
 'electro':  dict(bo1w=3, bo1l=.75, bo1o=1, bo2w=3, bo2o=0, bo2l=.4, bo2f=4, bsbl=.4, bcut=480, benv=2.6, bfde=150, bfsu=.2, bres=.3, bade=240, basu=.5, bare=30, bdrv=.25, bflt=0, bchm=.2),
 'syncer':   dict(bo1w=2, bo1l=.35, bo2w=2, bo2s=7, bo2o=1, bo2l=.6, bsyn=1, bsbl=.55, bcut=1400, benv=1.6, bfde=180, bres=.2, bade=260, basu=.5, bare=30, bdrv=.3),
 'vowel':    dict(bo1w=2, bo1l=.9, bo1o=1, bun=2, bud=10, bsbl=.6, bflt=6, bcut=500, benv=1.6, bfde=200, bfsu=.3, bres=.6, bade=300, basu=.7, bare=40, bdrv=.4, bdrt=2),
 'tribal':   dict(bo1w=1, bo1l=.9, bsbl=.4, bcut=520, benv=1.8, bfde=70, bfsu=.1, bres=.22, bflt=1, bpea=9, bped=26, bade=200, basu=.2, bare=40, bdrv=.22, bdrt=2, bnsl=.04),
 'logdrum':  dict(bo1w=0, bo1l=.95, bo2w=0, bo2o=1, bo2s=0, bo2l=0, bo2f=0, bfma=.12, bfme=.5, bfde=60, bfsu=0, bsbl=.2, bcut=2600, benv=0, bpea=14, bped=22, bade=420, basu=.1, bare=80, bdrv=.35, bdrt=2, bfol=.12),
}
CATS = ['Dub', 'Dub Techno', 'Deep House', 'Tech House', 'Tribal', 'Rominimal', 'Techno', 'Hard Techno', 'Acid', 'Electro']
# Tempo von/bis, Swing, gemeinsame Klangwerte, Kick-Muster, LFO- und Lane-Ideen
STYLE = {
 'Dub': dict(bpm=(118, 142), sw=(.1, .3), common=dict(dtim=6, dfbk=.55, dton=1800, dhpf=350, rsiz=2.4, bdka=.45, bdkr=120, kdly=.0, krev=.06), k=['x...x...x...x...', 'x.......x.......', '........x.......', 'x...x...x...x..-', 'x.....x.x.......', 'x...x...x.-.x...', '........x.....o.', 'x..-....x..-..o.']),
 'Dub Techno': dict(bpm=(118, 126), sw=(0, .12), common=dict(dtim=6, dfbk=.62, dton=1500, dhpf=300, rsiz=4.5, rdmp=2600, bdka=.6, bdkr=180, krev=.1, brev=.06), k=['x...x...x...x...', 'x...x...x...x..-', 'x...x...x..-x...', 'x..-x...x...x.-.', 'x...x.-.x...x...', 'x...x...x...x.o.']),
 'Deep House': dict(bpm=(118, 124), sw=(.15, .38), common=dict(dtim=6, dfbk=.35, rsiz=1.6, bdka=.5, bdkr=110, krev=.05, brev=.03), k=['x...x...x...x...', 'x...x...x...x..-', 'x...x..-x...x...', 'x...x...x..ox...', 'x..-x...x...x.-.', 'x...x...x.-.x..o']),
 'Tech House': dict(bpm=(124, 130), sw=(.08, .28), common=dict(dtim=5, dfbk=.3, rsiz=.9, bdka=.7, bdkr=120, mglu=.35), k=['x...x...x...x...', 'x...x...x...x..o', 'x...x...x...x.-o', 'x...x..-x...x...', 'x...x...x..-x-..', 'x..ox...x...x...']),
 'Tribal': dict(bpm=(122, 129), sw=(.12, .32), common=dict(dtim=3, dfbk=.42, dton=2200, rsiz=1.4, bdka=.5, bdkr=100, krev=.08, kdly=.03), k=['x..-x.-.x..-x.-.', 'x..ox..-x..ox.-.', 'x.-.x..ox.-.x..o', 'x..-x-..x..-xo-.', 'x.-ox.-.x.-ox-o-', 'x...x..ox.-.x.o-']),
 'Rominimal': dict(bpm=(122, 128), sw=(.18, .45), common=dict(dtim=3, dfbk=.4, dton=2600, rsiz=1.1, bdka=.55, bdkr=90, kvlp=.5), k=['x...x...x...x...', 'x...x..-x...x...', 'x...x...x...x-..', 'x..-x...x.-.x...', 'x...x.-.x..-x...', 'x...x...x.-.x..-', 'x..-x..-x...x.-.']),
 'Techno': dict(bpm=(128, 138), sw=(0, .1), common=dict(dtim=3, dfbk=.45, rsiz=2.2, bdka=.8, bdkr=150, mdrv=.22, mglu=.4), k=['x...x...x...x...', 'x...x...x...x..-', 'x...x...x..-x...', 'x...x...x...x-..', 'x..-x...x..-x...', 'x...x.-.x...x.-.']),
 'Hard Techno': dict(bpm=(142, 158), sw=(0, .05), common=dict(dtim=2, dfbk=.4, rsiz=1.8, bdka=.9, bdkr=130, mdrv=.35, mglu=.5), k=['x...x...x...x...', 'x...x...x...x.o.', 'x...x...x...xoxo', 'x..ox...x..ox...', 'x...x..ox...x.xo', 'x...x...x.o.x.o.']),
 'Acid': dict(bpm=(124, 140), sw=(0, .18), common=dict(dtim=6, dfbk=.42, dton=3500, rsiz=1.5, bdka=.4, bdkr=90, bdly=.14, brev=.06), k=['x...x...x...x...', 'x...x...x...x..o', 'x...x..-x...x...', 'x...x...x..ox...', 'x...x...x...x.o-']),
 'Electro': dict(bpm=(118, 136), sw=(0, .15), common=dict(dtim=5, dfbk=.35, rsiz=1.3, bdka=.35, bdkr=90, brev=.05), k=['x.....x...x.....', 'x..x......x.....', 'x.....x.x.x...o.', 'x..x..x...x.....', 'x......x..x..o..', 'x.x.......x..x..', 'x.....x....x..x.', 'x..-..x...x.-...']),
}
BANK = {
'Dub': '''
Steppers Foundation; F; sub; dubsub; 0; 0_ . 0 . 3_ . 0 .3 -2_ . 0 .2
Kingston Night; G; soft; roots; 2; 0= .3 3 . 5_ . 3 . 0_ .
Echo Yard; A; sub; dubsub; 0; .2 0 . 0_ .2 7 . 5 . 3 . 0_ .
Heavy Weight; D; boom; dubsub; 1; 0= .3 -2 . 0_ . 3_ . 5 .
Lion Walk; E; analog; roots; 3; 0 . 0 . 3 . 5_ . 7 . 5 . 3 . -2 .
Tape Pressure; F#; felt; warble; 4; 0_ . 0' 3 . 3_ . 0 .2 -5_ . -2 .
Bassline Sermon; G; sub; roots; 0; 0_ . -5 . -2_ . 0 . 3_ . 0 . -2 -5 . 
Plate Rider; C; soft; dubsub; 5; .4 0_ . 0 . 3 . 0 -2_ . -5 .
Half Moon; F; boom; warble; 6; 0= .5 5_ . 3 . 0 .
Iron Gate; G#; analog; dubsub; 3; 0 0' . 0 .2 3_ . 5 . 3 0_ .2
Roots Controller; A; sub; roots; 1; 0_ . 7 . 5_ . 3 . 0_ . -2 . -5_ .
Slow Siren; D#; felt; warble; 2; .2 0_ . 0 .2 -2= .3 3 .
Sound Boy; E; sub; roots; 7; 0 . 12' . 0_ . 10 .2 7_ . 5 . 3 .
Channel Dubplate; F#; soft; dubsub; 0; 0_ .2 0 .2 3_ .2 5 . 3_ .
Low Tide; D; sub; dubsub; 5; 0= .4 0' . -5= .3 -2 .
Stone Love; A; analog; roots; 6; 0_ . 3 . 7_ . 5 .2 3 . 0 . -2_
Mirror Dub; G; felt; dubsub; 4; 0 .2 0 . 3 . 0 .2 -2_ . -5 . -2
Version Excursion; F; sub; warble; 3; .3 0_ . 0 3_ . 0 . -2 . 0_ .
Riddim Keeper; C#; soft; roots; 0; 0_ . 0 -2 . -5_ . 0_ . 3 5 . 3_ .
Last Transmission; E; boom; dubsub; 1; 0= .7 -4= .3''',
'Dub Techno': '''
Fog Bank; F; sub; dubsub; 0; .2 0_ . .2 0 . .2 0_ . .2 0' .
Basic Depth; D#; soft; minisub; 0; .2 0 .3 0 .3 0 .3 3 .
Harbour Haze; G; rumble; dubsub; 1; 0= .5 0' . 0= .4 -2
Grey Sea; A; felt; reese; 2; 0= .7 -2= .3
Pressure Field; F#; sub; minisub; 3; .3 0 .2 0 .4 0 .2 0' .
Distant Beacon; C; soft; dubsub; 0; .2 0_ .3 0 .5 3_ .
Cold Storage; D; rumble; minisub; 0; .2 0 0' .2 0 .3 0 0' .2 -2 .
Silt; E; felt; deepsq; 4; 0_ .4 0 . 0_ .3 -5 .2
Vapour Trail; G#; sub; reese; 5; .4 0= .3 .4 3_ . 0 .
Northern Pier; F; soft; dubsub; 1; 0 .2 0_ .3 0 .2 0' .2 -2_ .
Undertow; D; warehouse; dubsub; 0; .2 0= .5 0_ .3 -2_ .
Static Rain; A; dust; minisub; 2; .3 0' 0 .3 0' 0 .3 0 .2 3
Long Exposure; F#; sub; drone; 0; 0= .15
Ferry Lights; G; soft; deepsq; 3; .2 0 . 0' .2 0 .4 0 . 3' .
Submerged; C#; rumble; dubsub; 0; .2 0 .3 0_ .4 -2 .3
Lead Horizon; E; felt; reese; 1; .6 0= .3 .2 -4_ . 0'
Infinite Corridor; F; rumble; minisub; 5; 0' . 0 . 0' . 0 . 0' . 0 . 0' . 3 .
Oxide; D#; dust; dubsub; 4; .2 0_ . 0' .2 0 .2 0_ .3
Chain Reaction Room; G; sub; deepsq; 2; .3 0 . 0 .3 3 . 0 .2 -2 .
Afterglow; A#; soft; warble; 0; 0= .3 .4 0_ . 3_ . -2 .''',
'Deep House': '''
Velvet Room; F; round; organ; 0; 0 .2 0 . 0' 3 .2 5 . 3 . 0 -2 .
Sunday Service; A; house; deepsq; 1; 0_ . 0' .2 7 . 5 .2 3 . 0 . -2
Rhodes Avenue; G; soft; deepsq; 0; 0 .2 3 .2 5_ . 7 .2 5 . 3 .
Warm Lights; D; round; pluck; 2; .2 0 . 0 3 . 0 .2 -2 . 0 . 3 .
Midnight Loft; C; house; organ; 3; 0 . 0' 0 .2 7 .2 10 . 7 . 5 3 .
Chicago Rain; F#; analog; deepsq; 0; 0 .2 0 .2 12 . 0 . 10 . 7 . 5 .
Blue Smoke; E; soft; roots; 4; 0_ .2 0 . 3 . 0_ . -2 . -5 . -2
Garage Door; G; knock; organ; 1; .2 0 .2 0 3 . .2 0 . 5 3 . 0
Lowrider Soul; A#; round; rubber; 5; 0 . 3 0' .2 5 . 0 . 3 . -2 .2 0
Jazz Cellar; D; soft; fmwood; 0; 0 .2 7 . 5 . 3 0 .2 10 . 7 . 5
Amber; F; house; pluck; 2; .3 0 .2 0 . 0 .2 3 . 0 . -2
Slow Burner; G#; round; deepsq; 0; 0_ .3 0 . -2_ .3 -4 . -5 .
Paper Moon; A; wood; organ; 3; 0 . . 3 . . 5 . . 3 . . 0 . -2 .
Coastline; E; soft; minisub; 1; 0 .2 0 .2 7 .2 5 .2 3 .
Soft Focus; C#; round; warble; 0; 0_ . 0' 0 . 3_ .2 0_ . -2 0 .2
After Hours; F; knock; deepsq; 5; .2 0 0 .2 3 . 0 .2 0 -2 .2 -5
Brass Handle; D#; house; rubber; 0; 0 .2 0' 0 . 12 . .2 10 . 7 5 . 3
Golden Hour; G; analog; pluck; 4; 0 . 7 . 3 . 10 . 0 . 7 . 5 . 3 .
Satin; B; soft; organ; 2; 0 .3 0 . 3 5 .3 7 . 5 3
Homegrown; A; house; fmwood; 1; 0 . 0' . 3 .2 0 . 5 . 3 0' . -2 .''',
'Tech House': '''
Rolling Stock; G; house; techh; 0; .2 0 0 . 0 0' . .2 0 0 . 3 . 0
Peak Shift; F; tight; donk; 1; .2 0 . .2 0 0 .2 0 . .2 3 0
Jackin Crate; A; house; rubber; 0; 0 . 0 12 . 0 . 10 . 0 . 0 . 7 . 5
Terrace; F#; round; techh; 2; .3 0 .2 0 0 .2 0 . .2 0 3
Shuffle Permit; D; tight; organ; 3; .2 0 . . 0 3 . .2 0 . . 5 3 .
Snakes; E; knock; fmgrowl; 0; .2 0_ . .2 0 1 . .2 0_ . 3 1 .
Bounce Clause; G; house; donk; 4; .2 0 .3 0 . 0 .2 0 .2 7 . 
Low Rider Tool; C; tight; rubber; 5; .2 0 0' . 0 .2 0 . 0 0' . 0 . 3 -2
Side Room; F; house; techh; 0; .2 0 . 0 . 0 . .2 3 . 0 . -2 .
Percolate; G#; knock; fmwood; 1; 0' . 0 0 . 0 . 0 0' . 0 0 . 3 5 3
Pump Station; A; tight; offbeat; 0; .2 0_ . .2 0_ . .2 0_ . .2 0 0
Wiggle Room; D; house; fmgrowl; 3; .2 0 12 . .2 0 . .2 0 10 . .2 7
Ticket Tout; F#; round; rubber; 2; .3 0 . 0 . 0 .2 0 3 . 0 . -2
Hot Wax; E; knock; techh; 0; 0 .2 0 . .2 0 .3 0 0 . 3 5 .
Crowd Control; G; tight; foldbass; 4; .2 0 0 .2 0 0 .2 0 0 .2 3 1
Late Checkout; A#; house; organ; 1; .2 0 . 3 . 0 . .2 0 . 5 . 3 .
Concrete Pool; F; house; donk; 5; .3 0 0 .3 0 .3 0 0 .2 -2
Stomp Licence; C; tight; techh; 0; 0' . 0 . 0' 0 . 0 0' . 0 . 0' 0 3 0
Two Tone; D#; round; electro; 2; .2 0 . .2 12 . .2 0 . .2 10 7
Balcony Cut; B; knock; rubber; 3; .2 0 0 . 3 . 0 .2 0 0 . 5 . 3''',
'Tribal': '''
River Crossing; F; skin; tribal; 0; 0 .2 0 . 0' 3 .2 0 . 0' 0 . 3 .
Clay Pot; G; drum; logdrum; 1; .2 0 .2 0 . 3 .2 0 . 5 . 3 0'
Drum Circle; D; skin; tribal; 2; 0 . 0' 0 . 0 . 0' 0 . 0 3 . 0 . 0'
Dust Dance; A; wood; fmwood; 3; .2 0 0' . 0 .2 3 . 0 0' . 0 . 5
Ancestral Grid; E; drum; tribal; 4; 0 .2 0 .2 0 .2 3 .2 0 . -2 .
Monsoon; F#; skin; rubber; 0; .3 0 .2 0 0' .2 0 . 3 . 0 -2
Baobab; C; knock; logdrum; 5; 0 .3 .2 7 . 0 .3 .2 5 3
Firewalk; G; drum; techh; 1; .2 0 . 0 .2 0 . .2 0 0' 0 . 3 .
Copper Sun; A#; wood; tribal; 2; 0 . 3 . 0 . .2 0 . 3 . 5 . 3 .
Savanna Run; F; skin; logdrum; 3; .2 0 .2 0 . .2 0 .2 0 7 . 5
Stone Ritual; D; warehouse; tribal; 4; .2 0 0 . 0 . .2 0 0 . 3 . 1
Nomad; E; knock; minisub; 5; 0 .2 0 . .2 0 .2 0' 0 . 3 . 0'
Termite; G#; tight; fmwood; 0; 0 0' . 0 0' . 0 . 0 0' . 0 3 . 0 .
Congo Line; A; skin; rubber; 1; .2 0 12 .2 0 . 10 .2 0 7 .2 5 .
Night Market; C#; house; tribal; 2; .2 0 .2 0 3 . .2 0 .2 5 3 .
Delta; F; drum; dubsub; 3; 0_ . 0 .2 3 . 0_ . -2 .2 -5 .
Bone Flute; G; wood; logdrum; 4; 0 .2 3 .2 5 .2 7 .2 5 . 3 .
Canopy; B; skin; fmgrowl; 0; .2 0 . .2 0_ . .2 0 . 0' 3 1 .
Painted Desert; D; knock; tribal; 1; 0 . . 0 . . 0 . . 0 . . 3 . 5 .
Ten Thousand Steps; F#; drum; techh; 5; .2 0 0' 0 . 0 . 0' 0 . 0 0' 3 . 0''',
'Rominimal': '''
Bucharest 6 AM; F; mini; romblob; 0; .3 0 .2 0' . 0 .3 0 . 3' . 0
Microfunk; G; mini; clicksub; 1; .2 0 . 0' .3 0 . 0' .2 0 . -2
Tiny Objects; A; dust; minisub; 2; .3 0 0' .4 0 .2 0' .2 3
Endless Corridor; D; mini; minisub; 0; 0' .2 0 .2 0' .2 0 .2 0 . 0' .
Liquid Geometry; F#; soft; romblob; 3; .2 0 .2 0 .2 5' . 0 .2 3 . 0'
Wooden Clock; E; wood; clicksub; 4; .2 0' 0 . .2 0' . .2 0 . 0' . 3 .
Slow Pendulum; C; mini; warble; 0; 0_ .5 0' . -2_ .4 3'
Paper Cuts; G#; dust; clicksub; 5; .3 0 . 0' . 0 .2 0' . 0 .2 0' 1
Rubber Forest; F; mini; rubber; 6; .2 0 . .2 0' 0 . .3 0 . 7' . 5
Villa Afternoon; A#; soft; minisub; 0; .2 0_ .3 0 . 0' .3 -5 . -2 .
Loopkeeper; D; mini; romblob; 1; 0' . . 0 . . 0' . . 0 . . 3 . 0' .
Negative Space; G; mini; minisub; 2; .6 0 .4 0' . -2 .2
Old Cassette; E; dust; romblob; 3; .2 0 .4 0 .2 0' . 0 . 3 .2
Half Light; F#; soft; clicksub; 4; .3 0 .2 0' 0 .3 0 .2 0' 3 .
Sand Timer; A; mini; fmwood; 0; .2 0 .3 0' . 0 . 7' .2 0 . 3' .
Marble Run; C#; wood; minisub; 5; 0' . 0 .3 0' . 0 .3 5 3 . 0
Quiet Machinery; F; mini; clicksub; 6; .2 0 0' .2 0 .2 0' 0 .2 -2 .2
Curtain; D#; soft; romblob; 1; .4 0_ .3 .2 0' 0 . 3 . -2 .
Thin Ice; B; mini; minisub; 4; .3 0' . 0 . 0' .3 0 .2 1' 0 .
Three Day Loop; G; dust; rubber; 0; .2 0 . 0' . 0 .2 0' . 3 . 0 . -2'
''',
'Techno': '''
Rumble Theory; F; rumble; minisub; 0; .2 0 0' .2 0 0' .2 0 0' .2 0 0'
Steel Frame; G; techno; dark; 0; .2 0 0 .2 0 0 .2 0 0 .2 0 1
Control Room; D; warehouse; offbeat; 1; .2 0_ . .2 0_ . .2 0_ . .2 0_ .
Turbine; E; rumble; dubsub; 2; .2 0 .3 0 .3 0 .3 0 .
Night Shift; A; techno; reese; 0; 0' 0 0 0 0' 0 0 0 0' 0 0 0 0' 0 3 1
Grid Lock; F#; techno; dark; 3; .3 0 .2 0 0 .2 0 .3 0 0' .
Monolith; C; rumble; drone; 0; 0= .15
Pressure Valve; G#; warehouse; techh; 4; .2 0 . 0' . 0 . 0 . 0 . .2 0 3
Binary Sun; D#; techno; fmgrowl; 0; .2 0 .2 0 . .2 0 .2 0 . 1 .
Tunnel Vision; F; rumble; dark; 5; 0' 0 . 0 0' 0 . 0 0' 0 . 0 0' 0 . 3
Machine Prayer; B; warehouse; reese; 1; 0= .3 .4 -2= .3 .4
Kinetic; G; techno; foldbass; 0; .2 0 0 . 0 . 0 0 . 0 . 0 0 .
Substation; A; rumble; minisub; 2; .3 0 .3 0 .3 0 .2 0 0
Exit Sign; E; techno; offbeat; 3; .2 0 12' .2 0 . .2 0 12' .2 0 .
Fault Line; F#; warehouse; indust; 0; .2 0 . .3 0 .2 0 . .3 0 1
Vanishing Point; D; rumble; widereese; 0; .2 0_ . .2 0 0 .2 0_ . .2 3 1
Copper Coil; C#; metal; dark; 4; 0 . 0 0' . 0 0 . 0' 0 . 0 0 . 1 0
Parallel Lines; F; techno; syncer; 1; .2 0 0 . 0 0 .2 0 0 . 0 3 .
Red Light Mile; G; warehouse; dark; 5; .2 0 . 0 .2 0 . 0 .2 0 . -2 .2 1
Orbit Decay; A#; rumble; fmgrowl; 0; .3 0_ .3 0_ .2 0_ . 0 .2''',
'Hard Techno': '''
Sledge; F; hard; offbeat; 0; .2 0 0 .2 0 0 .2 0 0 .2 0 0
Blast Furnace; G; gabber; indust; 0; .2 0_ . .2 0_ . .2 0_ . .2 0_ .
Riot Gear; E; hard; dark; 1; 0' 0 0 0 0' 0 0 0 0' 0 0 0 0' 0 3 3
Overdrive Alley; F#; fold; foldbass; 0; .2 0 0 . 0 0 0 .2 0 0 . 1 1 0
Schranz Engine; A; hard; indust; 3; .2 0 0' .2 0 3 .2 0 0' .2 6 3
Nails; D; metal; dark; 0; .2 0 .3 0 0 .3 0 .3 1 0
Pile Driver; C; gabber; offbeat; 5; .2 0 . .2 0 . .2 0 . .2 0 .
Redline; G#; hard; reese; 4; .2 0_ . .2 0_ . .2 0_ . .2 3 1
Cement Mixer; F; warehouse; indust; 0; .2 0 0 .2 0 0 .2 -2 -2 .2 1 1
Siren District; E; hard; syncer; 2; .2 0 0 .2 0 12 .2 0 0 .2 10 7
Iron Lung; D#; fold; dark; 0; 0' 0 . 0 0' 0 . 0 0' 0 . 0 0' 0 . 1
Bunker Protocol; G; rumble; offbeat; 1; .2 0 0 .3 0 .2 0 0 .3 0
Stampede; A; gabber; fmgrowl; 3; .2 0 0* .2 0 0 .2 0 0* .2 3 0
Grinder; C#; metal; indust; 5; .2 0 . 0 .2 0 . 0 .2 0 . 0 .2 1
Voltage Spike; F; hard; foldbass; 0; .3 0 .2 0 0 .3 0 .2 3 3
Black Asphalt; B; warehouse; dark; 2; .2 0 0 . 0 0 0 . 0 0 0 . 0 1 0
Meltdown; F#; gabber; reese; 1; .2 0= .3 .2 0_ . .2 -2_ .
Razor Wire; G; hard; acid; 0; .2 0 12~ . 0 0 3~ . 0 12 . .2 1 0~
Shockwave; D; fold; offbeat; 4; .2 0 12 .2 0 12 .2 0 12 .2 0 10
Final Exit; A#; hard; widereese; 0; .2 0 0 .2 0 0 .2 3 3 .2 1 1''',
'Acid': '''
Silver Box; A; round; acid; 0; 0! 0 12 . 0~ 3 . 0! 0 . 12~ 10 0 . 3! 0~
Squelch Unit; F; house; acid; 0; 0 . 0! 0~ 12 . 0 . 0! 7~ 0 . 3 0 . 12!
Battery Leak; G; techno; acidsq; 1; 0! 12~ 0 0 . 0 3! . 0 12~ 0 . 10! 0 7~ 0
Yellow Smile; C; house; acid; 0; 0 0 . 12! . 0~ 0 . 3! . 0 5~ . 0 12 .
Resonant Behaviour; E; round; acid; 2; .2 0! . 12~ 0 . 0 .2 0! 3~ . 0 10
Rubber Duckling; D; analog; acidsq; 3; 0 . 12 . 0! . 10~ . 0 . 7 . 5! . 3~ .
Filter Fever; F#; techno; acid; 0; 0! 0 0 12~ 0 0! 0 0 0 12~ 0 0! 0 0 1~ 3
Slide Rule; G; house; acid; 4; 0! 3~ 5~ 0 . 0 7!~ 5~ 3~ 0 . 0! 12~ 10~ 7~ 5~
Sour Milk; A#; round; acidsq; 0; 0 . . 0! . . 0 . . 12! . . 7~ . 3 .
Neon Worm; D#; techno; acid; 1; 0 0 12! 0 0~ 0 . 3! 0 0 12~ 0 . 6! 0 0~
Dry Ice; B; house; acid; 2; .2 0! 0~ . 12 . 0 .2 0! 0~ . 10 . 7
Corrosion; F; warehouse; acidsq; 0; 0! 0 . 0 1~ 0 . 0! 0 . 0 13~ 12 . 0! 1
Phosphor; A; round; acid; 3; 0 7 12! 7~ 0 7 10! 7~ 0 5 12! 5~ 0 3 10! 3~
Litmus Test; C#; analog; acid; 0; 0! . 0 . 3~ . 0 . 12! . 0 . 5~ . 3 .
Toxic Tango; E; tight; acidsq; 4; .3 0! . 0 12~ . .2 0! . 3 10~ . 0
Voltage Garden; G; house; acid; 1; 0 12~ 0 . 0! . 12~ 0 . 0 3! . 12~ 0 . 5
Burnt Circuit; F#; techno; acidsq; 0; 0! 0 0! 0 12~ 0 0! 0 0 3~ 0! 0 12~ 0 1! 0
Afterburn; D; hard; acid; 0; 0! 0 12~ 0 0 0! 12~ 0 0 0 12!~ 0 3 1 12~ 0
Lemon Press; A; mini; acid; 2; .2 0 .2 0~ 3 .2 0! .2 12~ . 0'
Trip Wire; G#; round; acidsq; 3; 0 . 0~ 5! . 0 . 12~ . 0 7! . 0~ . 10 0''',
'Electro': '''
Robot Diplomacy; F; analog; electro; 0; 0 0 . 0 . 0 12 . 0 . 0 0 . 3 . 5
Vector City; D; boom; electro; 1; 0 . 0 12 . 0 . 0 10 . 0 . 7 . 5 3
Circuit Breaker; G; zap; syncer; 2; 0 0 12 . 0 . 0 0 12 . 3 . 5 . 3 0
Night Drive 88; A; analog; reese; 0; 0 0 0 0 0 0 0 0 -4 -4 -4 -4 -2 -2 -2 -2
Cold Chrome; E; tight; electro; 3; 0 . . 0 . . 12 . 0 . . 0 . 10 . 7
Submarine Code; C; boom; fmgrowl; 4; 0_ . 0 . .2 0 . 0_ . 3 . 1 .
Pixel Funk; F#; analog; rubber; 5; 0 . 12 0 . 0 . 10 0 . 12 . 7 . 3 5
Laser Harbour; G; zap; electro; 6; 0 0 . 0 0 . 0 . 3 3 . 3 5 . 7 .
Data Freight; A#; boom; foldbass; 0; 0_ . 0 0 . 12 . 0_ . 0 -2 . -5 .
Android Choir; D; analog; vowel; 1; 0_ . 0 . 3_ . 0 . -2_ . -2 . 5_ .
Magnetic Tape; F; tight; electro; 7; 0 . 0 . 12 0 . 0 . 0 12 . 0 . 10 12
Interface; B; zap; donk; 2; 0 .2 0 . 0 . 12 .2 0 . 7 . 3 0
Titanium Lake; E; boom; widereese; 3; 0= .3 0_ . -4= .3 -2_ .
Zero Gravity; G#; analog; electro; 4; 0 12 0 . 0 12 . 0 3 15 3 . -2 10 . -2
Mainframe; C#; metal; indust; 5; 0 . 0 0 . 0 . 1 0 . 0 0 . 6 . 1
Breaker One; G; tight; syncer; 0; 0 . . 0 0 . 12 . . 0 0 . 10 . 7 .
Night Bus; A; boom; deepsq; 6; 0 .2 0 . 3 .2 5 .2 3 . 0 -2
Solar Panel; F; analog; pluck; 1; 0 7 12 . 0 7 12 . -4 3 8 . -2 5 10 .
Deep Sea Cable; D#; boom; dubsub; 7; 0= .3 0 .2 -2= .3 -5
Synthetic Dawn; A; zap; electro; 0; 0 . 3 . 7 . 10 12 . 10 . 7 . 5 3 .''',
}
