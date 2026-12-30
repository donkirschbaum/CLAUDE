# Klangrezepte: (lo, hi) gleichverteilt, (lo, hi, 'e') logarithmisch, [..] Auswahl, Zahl fest.
# Aus jedem Rezept entstehen Kandidaten; bank.py misst sie und behält die mit dem größten Abstand zueinander.
E = 'e'
R1 = [1, 1, 2]; HARM = [1, 2, 3, 4, 5, 6, 7, 8]; LOW = [.5, 1, 2, 3]; BELL = [1.41, 2.76, 3.5, 5.4, 7, 1.73, 3.14, 4.2, 9.2, 6.27]
DR = dict(mach=1, pmd2=1, aa=.001, ad=12, **{'as': 1}, ar=12, cut=18000, ft=2, res=0, fkt=0, vel=.7, rev=(0, .12))
def D(**k): return {**DR, **k}
FM = dict(mach=0, vel=.6); DU = dict(mach=2, vel=.5); FL = dict(mach=3, vel=.4)
SPACE = dict(rev=(.1, .45), **{'del': (0, .35)}, cho=(0, .4)); DRY = dict(rev=(0, .15), cho=(0, .2))
def J(*a, **k):
    o = {}
    for x in a: o.update(x)
    return {**o, **k}
C = {}
C['Kick'] = [
  D(oct=-2, tun=(-6, 0), pbl=1, pbd=(.18, .6, E), psw=(.35, .7), psd=(.02, .09, E), pcl=(0, .5), drv=(0, .3)),
  D(oct=-2, tun=(-7, -2), pbl=1, pbd=(.6, 1.8, E), psw=(.3, .55), psd=(.03, .08, E), pcl=(0, .3), pdr=(0, .3)),
  D(oct=-2, tun=(-6, 1), pbl=1, pbd=(.2, .5, E), psw=(.5, .85), psd=(.008, .035, E), pml=(.2, .7), pmr=(.7, 6, E), pmd=(.01, .08, E), pcl=(.2, .9), drv=(.1, .5)),
  D(oct=-2, tun=(-5, 0), pbl=1, pbd=(.25, .8, E), psw=(.4, .7), psd=(.03, .12, E), pdr=(.3, 1), drv=(.3, .8), pnl=(0, .25), pnd=(.02, .2, E), pnc=(800, 5000, E)),
  D(oct=-2, tun=(-6, 0), pbl=.9, pbd=(.15, .4, E), psw=(.4, .6), psd=(.02, .05, E), crs=(.3, .7), srr=(.1, .5), pcl=(.1, .6))]
C['Snare'] = [
  D(oct=-1, tun=(2, 11), pbl=(.4, .8), pbd=(.06, .22, E), psw=(.15, .4), psd=(.01, .04, E), ptn=(.3, .9), ptr=(1.4, 1.9), pnl=(.5, 1), pnd=(.09, .35, E), pnc=(1800, 7000, E), pnq=(0, .3), pcl=(0, .5)),
  D(oct=-1, tun=(0, 9), pbl=(.3, .7), pbd=(.05, .15, E), pml=(.3, .8), pmr=(1.3, 6, E), pmd=(.02, .12, E), pnl=(.6, 1), pnd=(.1, .5, E), pnc=(2500, 9000, E), pnq=(.1, .5), rev=(.1, .4)),
  D(oct=0, tun=(-8, 2), pbl=(.6, 1), pbd=(.03, .09, E), ptn=(.2, 1), ptr=(1.2, 3, E), pnl=(.1, .5), pnd=(.03, .12, E), pnc=(2000, 9000, E), pnq=(.3, .7), pcl=(.3, 1)),
  D(oct=-1, tun=(2, 10), pbl=(.4, .7), pbd=(.08, .2, E), pnl=(.7, 1), pnd=(.15, .4, E), pnc=(1500, 5000, E), crs=(.3, .75), srr=(.1, .5), drv=(.1, .5))]
C['Clap'] = [
  D(oct=0, pbl=0, pnl=1, pnd=(.12, .5, E), pnc=(900, 2600, E), pnq=(.45, .8), pcl=0, lw1=2, lt1=4, lp1=(.6, 1), lm1=1, lr1=(28, 40), rev=(.1, .45)),
  D(oct=0, pbl=0, pnl=1, pnd=(.08, .25, E), pnc=(1000, 3500, E), pnq=(.3, .7), lw1=3, lt1=4, lp1=(-1, -.6), lm1=1, lr1=(30, 40), drv=(.1, .6), rev=(0, .4)),
  D(oct=0, pbl=(.05, .25), pbd=(.02, .05, E), pnl=1, pnd=(.2, .8, E), pnc=(800, 2200, E), pnq=(.5, .85), lw1=4, lt1=4, lp1=(.4, .9), lm1=1, lr1=(24, 40), **{'del': (0, .3)}, rev=(.2, .55))]
H = dict(pbl=0, chk=1, pcl=(0, .15))
C['Hat'] = [
  D(**H, oct=[0, 1], tun=(-6, 8), pmt=1, pnl=(0, .4), pnd=(.02, .07, E), pnc=(5500, 13000, E), pnq=(0, .4)),
  D(**H, oct=[0, 1], tun=(-6, 8), pmt=1, pnl=(0, .5), pnd=(.18, .7, E), pnc=(5000, 11000, E), pnq=(0, .35)),
  D(**H, pmt=0, pnl=1, pnd=(.015, .12, E), pnc=(5500, 14000, E), pnq=(.1, .6)),
  D(**H, oct=[0, 1], tun=(-6, 8), pmt=(.6, 1), pnl=(.2, .8), pnd=(.03, .3, E), pnc=(4000, 10000, E), pnq=(.2, .6), crs=(.2, .6), srr=(.1, .4)),
  J(FM, alg=[1, 5, 8], r1=[7.1, 9.3, 5.4], r2=[3.7, 5.9, 8.3], r3=[4.7, 11.3], r4=[6.3, 13.1], l2=(.5, 1), l3=(.5, 1), l4=(.4, 1), fb=(.4, 1), s1=1, s2=1, d1=1, d2=1, ad=(.03, .3, E), **{'as': 0}, ar=.1, ft=4, cut=(5000, 9000, E), fkt=0, kt=0, pmd2=1, chk=1)]
C['Cymbal'] = [
  D(pbl=0, oct=[0, 1], tun=(-6, 8), pmt=1, pnl=(.2, .8), pnd=(1, 3, E), pnc=(3500, 9000, E), pnq=(0, .3), rev=(.1, .3)),
  D(pbl=(.1, .3), pbd=(.5, 1.5, E), psw=0, oct=[2, 3], tun=(-6, 6), ptn=1, ptr=(1.3, 1.9), pml=(.5, 1), pmr=(1.4, 7, E), pmd=(.4, 1.5, E), pmt=(.3, 1), pnd=(.5, 2, E), pnc=(4000, 9000, E)),
  J(FM, alg=[1, 5, 6], r1=[3.3, 5.1], r2=[7.7, 4.3], r3=[9.1, 5.7], r4=[13.3, 6.1], l2=(.5, .9), l3=(.5, .9), l4=(.4, .9), fb=(.4, 1), s1=(.3, .8), s2=(.3, .8), d1=1.5, d2=1.5, ad=(.8, 3, E), **{'as': 0}, ar=(.8, 2, E), ft=4, cut=(2500, 6000, E), fkt=0, kt=0, pmd2=1, rev=(.1, .4))]
C['Percussion'] = [
  D(oct=[-1, 0], tun=(-6, 8), pbl=1, pbd=(.1, .5, E), psw=(.1, .4), psd=(.03, .12, E), pcl=(0, .4), pnl=(0, .15), pnd=(.02, .08, E)),
  D(oct=[1, 2], tun=(-6, 8), pbl=1, pbd=(.02, .1, E), psw=(0, .15), ptn=(0, 1), ptr=(1.3, 2.8, E), pml=(0, .5), pmr=(1.3, 5, E), pmd=(.01, .05, E), pcl=(0, .5)),
  D(oct=1, tun=(-2, 6), pbl=(.5, .8), pbd=(.1, .5, E), psw=0, ptn=1, ptr=(1.45, 1.55), pml=(0, .3), pmt=(0, .4), pnd=(.05, .3, E), pnc=(1500, 4000, E)),
  D(pbl=0, pnl=1, pnd=(.03, .15, E), pnc=(3000, 9000, E), pnq=(.3, .8), pcl=0, aa=(.004, .03, E)),
  J(FM, alg=[0, 1, 2, 5], r1=R1, r2=BELL, r3=BELL, r4=HARM, l2=(.3, .8), l3=(.2, .8), l4=(0, .6), d1=(.02, .15, E), s1=0, d2=(.02, .1, E), s2=0, ad=(.08, .4, E), **{'as': 0}, ar=(.08, .3, E), oct=[-1, 0, 1], rev=(0, .3))]
C['Zap & Noise'] = [
  D(oct=[0, 1], pbl=1, pbd=(.1, .5, E), psw=(.6, 1), psd=(.04, .3, E), pml=(0, .8), pmr=(.7, 8, E), pmd=(.05, .4, E), pdr=(0, .8), **{'del': (.1, .5)}),
  D(pbl=0, pnl=1, pnd=(.8, 3, E), pnc=(400, 3000, E), pnq=(.4, .9), aa=(.05, 1, E), lw1=[2, 3, 0], lt1=7, lp1=(-.6, .8), lr1=(.2, 2, E), lm1=2, rev=(.2, .6), **{'del': (0, .4)}),
  J(FM, alg=[0, 1, 3], r1=[.5, 1, 1.41], r2=BELL, r3=BELL, r4=BELL, l2=(.6, 1), l3=(.5, 1), l4=(.4, 1), fb=(.3, 1), d1=(.2, 2, E), s1=(0, .5), d2=(.1, 1, E), s2=(0, .5), ad=(.3, 2, E), **{'as': 0}, ar=(.2, 1, E), lw1=[2, 5, 3, 4], lt1=1, lp1=(-1, 1), lr1=(.5, 14, E), lm1=[1, 2], rev=(.1, .5), **{'del': (0, .5)}, crs=[0, 0, .4, .6]),
  J(DU, w1=(2, 7), w2=(2, 7), wmd=[1, 3], wma=(.6, 1), wns=(.2, 1), o2=[-11, 6, 13, 18], ad=(.2, 1.5, E), **{'as': 0}, ft=[3, 6, 7], cut=(200, 4000, E), res=(.4, .9), fen=(-.8, .8), fd=(.1, 1, E), rev=(.1, .5))]
BA = dict(oct=0, fkt=.2)
C['Bass'] = [
  J(FM, BA, alg=[0, 1, 2], r1=1, r2=[1, 1, 2, .5], r3=[1, 2, 3], r4=[1, 2, 5], l2=(.3, .7), l3=(0, .5), l4=(0, .4), fb=(0, .6), shp=(-.6, .8), d1=(.08, .7, E), s1=(0, .4), d2=(.03, .3, E), s2=(0, .2), cut=(600, 6000, E), res=(0, .3), fen=(0, .4), ad=(.3, 1.5, E), **{'as': (.3, .9)}, ar=(.05, .25, E), kt=.2, drv=(0, .3)),
  J(DU, BA, w1=(1.6, 4), w2=(1.6, 4), f2=(3, 12), wmx=(.2, .7), wsb=(.3, 1), cut=(150, 1200, E), res=(.05, .5), fen=(.1, .5), fd=(.08, .6, E), fs=(0, .3), **{'as': (.5, 1)}, ar=(.05, .25, E), pmd2=[1, 2], gld=[.001, .05, .09], fdr=(0, .5), drv=(0, .4)),
  J(FM, BA, alg=[2, 7, 9], r1=1, r2=[1, 2], r3=[.5, 1], r4=[1, 2], l2=(.1, .4), l3=(.2, .6), l4=(0, .3), xy=(.2, .5), shp=(-.3, .3), cut=(200, 1500, E), **{'as': (.7, 1)}, ar=(.08, .3, E), drv=(0, .4), pmd2=1),
  J(FL, BA, swv=(1.8, 4), sdt=(.15, .5), smx=(.4, .9), ssb=(.5, 1), cut=(200, 1800, E), res=(.1, .4), fen=(0, .4), fd=(.1, .8, E), hpf=30, **{'as': (.6, 1)}, ar=(.08, .3, E), drv=(.1, .6))]
C['Growl & Acid'] = [
  J(DU, BA, w1=(2, 3.3), wmx=0, cut=(120, 500, E), res=(.6, .92), fen=(.35, .75), fd=(.08, .5, E), fs=0, **{'as': (.6, 1)}, ar=.06, pmd2=2, gld=(.03, .09), fdr=(.3, 1), drv=(.1, .7), vel=.8),
  J(FM, BA, alg=[0, 1, 4], r1=1, r2=[1, .5, 2], r3=[1, 2, 3], r4=[1, 3, 5], l2=(.5, .9), l3=(.2, .7), l4=(0, .6), fb=(.2, .8), s1=(.5, 1), s2=(.4, 1), lw1=[0, 1, 2], lt1=[6, 7, 9], lp1=(.2, .5), ls1=[5, 6, 7, 8], lt2=2, lp2=(.1, .4), ls2=[5, 6], cut=(300, 2500, E), res=(.2, .6), drv=(.2, .7), pmd2=1, **{'as': 1}, ar=.1),
  J(DU, BA, w1=(2, 6), w2=(2, 6), wmd=[2, 3], wma=(.3, .9), o2=[0, 7, 12], wsb=(.3, .8), ft=[1, 3, 5], cut=(250, 2000, E), res=(.3, .7), lw1=[0, 1, 5], lt1=2, lp1=(.2, .5), ls1=[5, 6, 7, 8], drv=(.2, .7), pmd2=1, **{'as': 1}, ar=.1, crs=[0, 0, .3])]
C['Keys'] = [
  J(FM, alg=[2, 7], r1=1, r2=[1, 14, 7, 1], r3=1, r4=[1, 14, 10, 3], l2=(.15, .45), l3=(.4, .8), l4=(.15, .45), xy=(.2, .6), dtn=(.1, .3), d1=(.3, 2, E), s1=(0, .1), d2=(.1, 1, E), s2=(.1, .4), ad=(1.5, 5, E), **{'as': 0}, ar=(.2, .6, E), cho=(.1, .5), vel=.8, rev=(.05, .3)),
  J(FM, alg=[9, 7, 6], r1=[.5, 1], r2=[1, 1.5, 2], r3=[2, 3, 4], r4=[4, 5, 6, 8], l2=(.4, 1), l3=(.3, .9), l4=(.05, .5), xy=(.3, .6), s1=1, s2=(.5, 1), d2=(.1, .5, E), kt=0, **{'as': 1}, ar=(.03, .15, E), cho=(.2, .7), vel=.2, drv=(0, .3)),
  J(FM, alg=[0, 1, 5], r1=1, r2=[1, 2, 3], r3=[3, 5, 7], r4=[1, 2, 4], l2=(.25, .55), l3=(.1, .4), l4=(0, .3), d1=(.2, 1, E), s1=(0, .2), d2=(.05, .4, E), s2=0, ad=(.7, 2.5, E), **{'as': 0}, ar=(.1, .4, E), cut=(3000, 14000, E), vel=.8, rev=(0, .25)),
  J(DU, w1=[3, 4, 6], w2=[2, 4, 6], p1=(-.3, .6), o2=[0, 12], wmx=(.2, .6), cut=(900, 5000, E), fen=(.1, .4), fd=(.1, .8, E), ad=(.6, 2.5, E), **{'as': (0, .3)}, ar=(.1, .4, E), cho=(.1, .5), vel=.7)]
C['Bell & Mallet'] = [
  J(FM, SPACE, alg=[2, 5, 7], r1=[1, 2], r2=BELL, r3=[1, 2, 3, 4], r4=BELL, l2=(.2, .5), l3=(.2, .7), l4=(.2, .5), xy=(.1, .5), d1=(.6, 4, E), s1=0, d2=(.3, 3, E), s2=0, ad=(1.5, 6, E), **{'as': 0}, ar=(1, 4, E)),
  J(FM, alg=[2, 5, 9], r1=1, r2=[4, 3.98, 10], r3=[3.93, 4, 9.6], r4=[9.2, 10, 6], l2=(.15, .5), l3=(.1, .5), l4=(.1, .4), xy=(0, .4), d1=(.03, .2, E), s1=0, d2=(.03, .25, E), s2=0, ad=(.3, 1.4, E), **{'as': 0}, ar=(.3, 1, E), rev=(.05, .35)),
  J(DU, SPACE, w1=[0, 7], w2=[0, 7, 6], o2=[12, 19, 24], wmx=(.2, .6), wmd=[0, 1], wma=(.2, .7), ad=(.8, 4, E), **{'as': 0}, ar=(.6, 3, E), cut=(3000, 12000, E))]
C['Pluck'] = [
  J(FM, alg=[0, 1, 4, 5], r1=1, r2=HARM, r3=HARM, r4=HARM, l2=(.25, .65), l3=(.1, .6), l4=(0, .5), fb=(0, .4), d1=(.05, .35, E), s1=0, d2=(.02, .2, E), s2=0, ad=(.2, 1, E), **{'as': 0}, ar=(.1, .6, E), rev=(.05, .35), **{'del': (0, .35)}),
  J(DU, w1=(1, 7), w2=(1, 7), o2=[0, 0, 7, 12], wmx=(.2, .7), cut=(250, 1800, E), res=(.1, .6), fen=(.3, .7), fd=(.04, .35, E), fs=0, ad=(.2, 1, E), **{'as': 0}, ar=(.1, .6, E), rev=(.05, .35), **{'del': (0, .35)}),
  J(DU, w1=0, wmx=0, wns=(.6, 1), ft=6, cut=261.6, fkt=1, res=(.75, 1), ad=(.5, 3, E), **{'as': 0}, ar=(.3, 1.5, E), p1=(-.5, .5), rev=(.05, .4), wsb=(0, .2)),
  J(FL, swv=(2, 6), sdt=(.1, .5), smx=(.4, .9), cut=(300, 1500, E), res=(0, .4), fen=(.3, .65), fd=(.05, .4, E), fs=0, ad=(.25, 1.2, E), **{'as': 0}, ar=(.15, .7, E), rev=(.1, .4), **{'del': (0, .35)})]
VIB = dict(lw3=0, lt3=1, lp3=(.03, .1), lr3=(4, 6.5), lm3=1)
C['Lead'] = [
  J(DU, VIB, w1=(2, 4), w2=(2, 4), f2=(4, 14), wmx=(.3, .6), cut=(1500, 9000, E), res=(.05, .4), fen=(0, .3), pmd2=[1, 2], gld=(.02, .1, E), **{'as': (.7, 1)}, ar=(.08, .4, E), **{'del': (.1, .45)}, rev=(.05, .3), drv=(0, .4)),
  J(DU, VIB, w1=(2, 5), w2=(2, 7), wmd=2, wma=(.2, .9), wmx=(.6, 1), cut=(1500, 9000, E), fen=(0, .4), pmd2=2, gld=(.02, .1, E), **{'as': (.7, 1)}, ar=.15, **{'del': (.1, .4)}, drv=(.1, .5)),
  J(FM, VIB, alg=[0, 1, 3, 5], r1=1, r2=[1, 2, 3], r3=[1, 2, 4], r4=[1, 3, 5], l2=(.3, .65), l3=(.1, .5), l4=(0, .4), fb=(0, .6), s1=(.4, .9), s2=(.3, .8), dtn=(.1, .4), pmd2=[0, 1, 2], gld=(.01, .08, E), **{'as': (.7, 1)}, ar=(.08, .5, E), **{'del': (.1, .45)}, rev=(.05, .35)),
  J(FL, VIB, swv=(1.8, 4.5), sdt=(.2, .55), smx=(.6, 1), sso=[0, 0, 12, 7], cut=(2500, 14000, E), **{'as': (.8, 1)}, ar=(.1, .5, E), **{'del': (.1, .4)}, rev=(.1, .4))]
C['Brass & Reed'] = [
  J(FM, alg=[0, 2, 4], r1=1, r2=1, r3=[1, 2], r4=[1, 2, 3], l2=(.4, .65), l3=(.1, .5), l4=(.1, .4), xy=(0, .5), fb=(.1, .5), a1=(.02, .12, E), d1=(.3, 1, E), s1=(.5, .85), a2=(.01, .08, E), s2=(.3, .7), dtn=(.1, .4), aa=(.01, .06, E), **{'as': (.7, 1)}, ar=(.08, .3, E), rev=(.05, .35)),
  J(FM, alg=[0, 1, 5], r1=1, r2=[2, 3], r3=[1, 2, 4], r4=[1, 3], l2=(.25, .5), l3=(.05, .35), l4=(0, .25), s1=(.6, 1), s2=(.4, .9), a1=(.01, .06, E), aa=(.02, .08, E), **{'as': (.8, 1)}, ar=(.05, .2, E), lw3=0, lt3=1, lp3=(.03, .08), lr3=5, rev=(.05, .35)),
  J(FL, swv=(1.9, 2.6), sdt=(.1, .4), smx=(.5, .9), cut=(300, 1200, E), res=(0, .3), fen=(.3, .6), fa=(.02, .15, E), fd=(.3, 1.2, E), fs=(.3, .7), **{'as': (.8, 1)}, aa=.01, ar=(.1, .4, E), rev=(.1, .4), cho=(0, .4))]
C['Strings'] = [
  J(FL, swv=(1.7, 2.8), sdt=(.2, .5), smx=(.6, 1), san=(.2, .7), cut=(1200, 7000, E), hpf=(60, 250, E), aa=(.05, .7, E), ar=(.3, 1.8, E), **{'as': 1}, cho=(.1, .7), rev=(.15, .5)),
  J(DU, w1=(1.8, 4), w2=(1.8, 4), f2=(6, 18), cut=(900, 5000, E), aa=(.04, .5, E), ar=(.3, 1.5, E), **{'as': 1}, hpf=(60, 200, E), cho=(.4, 1), rev=(.15, .5), lw1=0, lt1=1, lp1=(.03, .07), lr1=(4, 6)),
  J(FM, alg=[0, 2, 3], r1=1, r2=1, r3=[1, 2], r4=[1, 2], l2=(.35, .55), l3=(.2, .6), l4=(.1, .45), xy=(.2, .6), fb=(.1, .5), dtn=(.3, .6), s1=(.7, 1), s2=(.6, 1), a1=.2, a2=.2, aa=(.06, .5, E), ar=(.3, 1.5, E), **{'as': 1}, cho=(.3, .9), rev=(.15, .5))]
SL = dict(aa=(.2, 2, E), ar=(1, 4.5, E), **{'as': 1}, vel=.2)
MOV = dict(lw1=[0, 1], lr1=(.05, .5, E), lt1=[2, 6, 7], lp1=(.08, .3), lw2=[0, 1], lr2=(.04, .3, E), lt2=[10, 5, 6, 2], lp2=(.1, .4))
C['Pad'] = [
  J(FM, SL, SPACE, MOV, alg=[2, 3, 6, 7], r1=1, r2=[1, 2, 3], r3=[1, 2, .5], r4=[1, 2, 4, 5], l2=(.2, .5), l3=(.3, .7), l4=(.1, .5), xy=(.3, .7), dtn=(.2, .55), s1=(.5, 1), s2=(.5, 1), a1=(.1, 2, E), a2=(.1, 2, E), cut=(1200, 9000, E)),
  J(FL, SL, SPACE, MOV, swv=(0, 7), sdt=(.2, .6), smx=(.5, 1), sso=[0, 0, 0, 12, 7], san=(.2, .8), cut=(500, 5000, E), res=(0, .35), hpf=(40, 200, E)),
  J(DU, SL, SPACE, MOV, w1=(0, 7), w2=(0, 7), p1=(-.4, .6), p2=(-.4, .6), f2=(4, 16), o2=[0, 0, 12, -12, 7], cut=(500, 5000, E), res=(0, .4), wns=[0, 0, .15])]
C['Texture & Drone'] = [
  J(FM, SL, alg=[1, 3, 5, 6], r1=[.5, 1], r2=BELL, r3=[1, 2, 3], r4=BELL, l2=(.2, .6), l3=(.2, .7), l4=(.2, .6), xy=(.2, .8), dtn=(.3, .8), s1=(.5, 1), s2=(.5, 1), lw1=0, lr1=(.03, .3, E), lt1=[6, 7], lp1=(.15, .4), lw2=5, lr2=(.3, 6, E), lt2=[2, 5, 7], lp2=(.1, .5), cut=(400, 5000, E), rev=(.4, .8), **{'del': (.1, .5)}),
  J(DU, SL, w1=(0, 7), w2=(0, 7), wmd=[1, 3], wma=(.3, 1), o2=[-12, 7, 12, 19, 5], wns=(0, .8), ft=[3, 6, 7, 5], cut=(200, 3000, E), res=(.3, .8), lw1=[0, 5], lr1=(.05, 3, E), lt1=[2, 6], lp1=(.2, .6), rev=(.4, .8), **{'del': (.1, .5)}, crs=[0, 0, .4]),
  J(FL, SL, swv=(0, 7), sdt=(.5, 1), smx=1, sso=[-12, -5, 7, 12, 19], san=(.5, 1), sns=(0, .6), ft=[1, 3, 6], cut=(250, 3000, E), res=(.2, .6), lw1=[0, 1], lr1=(.03, .4, E), lt1=2, lp1=(.2, .5), rev=(.4, .8))]
C['Stab & Chord'] = [
  J(FL, swv=(1.8, 5), sdt=(.2, .5), smx=(.5, 1), cut=(400, 2500, E), res=(.1, .5), fen=(.2, .5), fd=(.1, .5, E), fs=(0, .2), ad=(.2, .7, E), **{'as': (0, .2)}, ar=(.1, .6, E), rev=(.15, .5), **{'del': (.1, .5)}),
  J(DU, w1=(2, 5), w2=(2, 5), f2=(5, 15), wmx=.5, cut=(300, 1800, E), res=(.2, .6), fen=(.2, .5), fd=(.08, .4, E), fs=0, ad=(.15, .6, E), **{'as': (0, .1)}, ar=(.1, .6, E), rev=(.2, .5), **{'del': (.2, .6)}, cho=(0, .5)),
  J(FM, alg=[0, 2, 3, 5], r1=1, r2=[1, 2, 3], r3=[1, 2, 4], r4=[1, 3, 5], l2=(.3, .7), l3=(.3, .7), l4=(.1, .5), xy=(0, .5), fb=(0, .5), d1=(.08, .5, E), s1=0, d2=(.05, .4, E), s2=0, ad=(.2, .7, E), **{'as': 0}, ar=(.1, .5, E), rev=(.1, .5), **{'del': (.1, .5)})]
C['Arp & Sequence'] = [
  J(FM, alg=[0, 1, 2, 5], r1=1, r2=HARM, r3=HARM, r4=HARM, l2=(.25, .6), l3=(.1, .5), l4=(0, .5), d1=(.05, .4, E), s1=(0, .2), d2=(.03, .3, E), s2=(0, .2), ad=(.2, .8, E), **{'as': (0, .3)}, ar=(.08, .4, E), arm=[1, 2, 3, 4], arr=[1, 2, 3], aro=[1, 2, 3], arg=(.3, .8), **{'del': (.15, .5)}, rev=(.05, .35)),
  J(DU, w1=(1, 7), w2=(1, 7), o2=[0, 7, 12], wmx=(.2, .6), cut=(300, 2500, E), res=(.1, .6), fen=(.2, .6), fd=(.05, .4, E), fs=0, ad=(.2, .8, E), **{'as': (0, .3)}, ar=(.08, .4, E), arm=[1, 2, 3, 4], arr=[1, 2, 3], aro=[1, 2, 3], arg=(.3, .8), lw1=0, lt1=2, lp1=(.1, .3), ls1=[1, 2, 3], **{'del': (.15, .5)}, rev=(.05, .35))]
C['Vocal & Organ'] = [
  J(DU, w1=(4.5, 6), w2=(4.5, 6), p1=(-.5, .7), p2=(-.5, .7), f2=(3, 14), ft=[3, 5, 1], cut=(500, 2500, E), res=(.2, .6), aa=(.02, .3, E), **{'as': 1}, ar=(.1, .8, E), lw1=[0, 1], lr1=(.1, 5, E), lt1=[2, 6], lp1=(.05, .3), cho=(.1, .7), rev=(.1, .5)),
  J(FM, alg=[9, 7, 6], r1=[.5, 1], r2=[1, 1.5, 3], r3=[2, 3, 5], r4=[4, 6, 8], l2=(.3, 1), l3=(.3, 1), l4=(.2, 1), xy=(.3, .6), s1=1, s2=1, kt=0, dtn=(0, .3), **{'as': 1}, ar=(.03, .2, E), cho=(.2, .9), drv=(0, .5), rev=(.05, .4), vel=.1)]
C['Lo-Fi & Glitch'] = [
  J(FM, alg=[0, 1, 2, 5], r1=1, r2=HARM, r3=BELL, r4=HARM, l2=(.2, .7), l3=(.1, .5), l4=(0, .5), d1=(.05, 1, E), s1=(0, .5), ad=(.2, 2, E), **{'as': (0, .5)}, ar=(.1, .8, E), crs=(.4, .8), srr=(.2, .65), lw1=5, lt1=[1, 2, 5], lp1=(.05, .3), lr1=(1, 16, E), rev=(0, .4), **{'del': (0, .4)}),
  J(DU, w1=(0, 7), w2=(0, 7), wmx=(.2, .7), o2=[0, 12, 7], cut=(800, 6000, E), ad=(.2, 2, E), **{'as': (0, .6)}, ar=(.1, .8, E), crs=(.4, .8), srr=(.2, .65), lw1=[0, 5], lt1=1, lp1=(.05, .15), lr1=(.4, 6, E), rev=(0, .4), cho=(0, .5))]
CATS = list(C)
DRUM = {'Kick', 'Snare', 'Clap', 'Hat', 'Cymbal', 'Percussion', 'Zap & Noise'}
NOUN = {
 'Kick': 'Hammer Anvil Boulder Piston Thud Mortar Heartbeat Basement Pile Boot Ram Quake', 'Snare': 'Whip Slat Rimfire Brush Crack Shard Gravel Snap Paper Twig Ruler Latch', 'Clap': 'Palms Crowd Applause Slap Splash Burst Gym Hall Spray Volley Hands Echoes', 'Hat': 'Foil Needle Tick Sand Zipper Spark Pin Sieve Cricket Glint Grain Tin', 'Cymbal': 'Disc Halo Sheet Gong Wash Corona Shimmer Plate Mist Sunbeam Rim Saucer',
 'Percussion': 'Pebble Bamboo Knuckle Barrel Bead Crate Acorn Bongo Coconut Seed Tabletop Hollow', 'Zap & Noise': 'Laser Meteor Geyser Static Siren Comet Ricochet Blaster Gust Fuse Portal Whirl', 'Bass': 'Cellar Keel Root Submarine Tar Granite Rubber Trunk Tunnel Anchor Engine Mole', 'Growl & Acid': 'Snarl Chainsaw Wasp Beast Solvent Vinegar Gargoyle Turbine Badger Lime Venom Grit', 'Keys': 'Lounge Parlor Suitcase Ivory Ballroom Tine Velvet Diner Cabinet Reel Mahogany Salon',
 'Bell & Mallet': 'Chime Icicle Carillon Marble Lantern Vial Dewdrop Temple Goblet Xylem Prism Tower', 'Pluck': 'Harp Thorn Wire Kalimba Raindrop Lute Droplet Sprig Lattice Banjo Spindle Peg', 'Lead': 'Falcon Torch Laserline Rocket Arrow Beacon Blade Mercury Flare Whistle Pilot Neon', 'Brass & Reed': 'Fanfare Bugle Harbor Parade Oboe Herald Foghorn Copper Reedbed Trumpeter Clarion Stag', 'Strings': 'Quartet Silk Horizon Bow Curtain Orchestra Ribbon Meadow Cello Overture Tide Satin',
 'Pad': 'Cloud Aurora Lagoon Dawn Glacier Nebula Moss Drift Canopy Lullaby Harbour Twilight', 'Texture & Drone': 'Cavern Monolith Abyss Reactor Swamp Orbit Fog Ruins Magnet Tundra Dynamo Eclipse', 'Stab & Chord': 'Warehouse Smoke Pier Strobe Subway Dubplate Mirror Lighthouse Concrete Rave Balcony Terrace', 'Arp & Sequence': 'Runner Carousel Ladder Clockwork Ripple Domino Escalator Pinwheel Zigzag Stairway Relay Loom', 'Vocal & Organ': 'Choir Chapel Vowel Monk Cathedral Pipe Mantra Whisper Siren Hymn Drawbar Gospel', 'Lo-Fi & Glitch': 'Cassette Modem Pixel Floppy Arcade Dial-Up Bitrot Walkie Vinyl Cartridge Fax Toybox'}
BRIGHT = 'Black Deep Dusky Murky Muted Warm Amber Plain Clear Silver Bright Electric Icy White Blazing'.split()
FAST = 'Tiny Dry Quick Tight Short Nimble'.split(); SLOW = 'Long Slow Endless Wide Lazy Floating'.split()
