#!/usr/bin/env python3
"""catalogue lines (from Tools/catalogue.cpp) + plugin manifests -> Web/catalogue.json, sorted by maker and by type."""
import json,glob,sys,re
SRC=sys.argv[1]; L=[json.loads(l) for l in open(sys.argv[2])]
T={}
for f in glob.glob(SRC+'/Cardinal/plugins/*/plugin.json')+glob.glob(SRC+'/extra/*/plugin.json'):
    j=json.load(open(f,encoding='utf-8'))
    for m in j['modules']: T[(j['slug'],m['slug'])]=(j.get('brand') or j.get('name') or j['slug'],m.get('name') or m['slug'],[t.lower() for t in m.get('tags',[])],m.get('description') or '',j.get('license',''))
MAKER={'Audible Instruments':'Mutable Instruments (Audible Instruments)','Arable Instruments':'Mutable Instruments (Parasites firmware)','Parable Instruments':'Mutable Instruments (Parasites firmware)','VCV':'VCV Fundamental'}
HARD={'Str1ker','GATESEQ','META','SCANNER','SYNC','EightFace','EightFaceMk2','EightFaceX2','Strip','GrainEngineMK2Expander'}
PLUGIN_ONLY={'Bogaudio-Analyzer','Bogaudio-AnalyzerXL','Bogaudio-Ranalyzer','UniRhythm','UniversalRhythm','ShapeMaster','SickoLooper3','SickoLooper5'} # need threads or exceptions
PAN={}
if len(sys.argv)>4:
    for l in open(sys.argv[4]): x=json.loads(re.sub(r'-?(nan|inf)','0',l)); PAN[(x['p'],x['m'])]=[w for w in x['w'] if w]
NEED_FILES={'BadIdea1800','GMO','DrumPlayer','DrumPlayerMk2','DrumPlayerPlus','DrumPlayerXtra','DrumPlayerMini','KeySampler','SickoPlayer','SickoSampler','SickoSampler2','Wavetabler','SickoLooper1Exp','AdvancedSampler','SampleGrid','PLAY','LIMONADE','EMILE','CANARD','OUAIVE','CHUTE'}
ORDER=[('Drums & percussion',{'drum','drums','percussion'}),('Synth voices',{'synth voice'}),('Granular & samplers',{'granular','sampler','recording'}),('Oscillators',{'oscillator','vco','noise'}),('Physical modeling',{'physical modeling'}),('Low pass gates & VCAs',{'low-pass gate','voltage-controlled amplifier','vca','amplifier'}),('Filters & EQ',{'filter','vcf','equalizer','eq'}),('Mixers & panning',{'mixer','panning'}),('Reverbs & delays',{'reverb','delay'}),('Distortion & wavefolders',{'distortion','waveshaper'}),('Dynamics',{'compressor','dynamics','limiter','envelope follower'}),('Effects',{'effect','chorus','flanger','phaser','ring modulator','vocoder'}),('Envelopes',{'envelope generator'}),('LFOs & functions',{'low-frequency oscillator','lfo','function generator','slew limiter'}),('Sequencers',{'sequencer','arpeggiator'}),('Clocks',{'clock generator','clock modulator','clock'}),('Random & chaos',{'random','sample and hold','s&h','sample & hold'}),('Quantizers & tuning',{'quantizer','tuner'}),('Logic & switches',{'logic','switch'}),('MIDI & external',{'midi','external','controller'})]
OV={('Venom','BenjolinOsc'):'Synth voices',('Venom','BenjolinGatesExpander'):'Synth voices',('Venom','BenjolinVoltsExpander'):'Synth voices'}
NAT={'Transport':('Clocks','Host-synced clock with swing'),'Keys':('MIDI & external','Polyphonic notes from the DAW, a MIDI keyboard or the computer keyboard'),'Pads':('MIDI & external','16 pads from MIDI notes to triggers'),'Grid8':('Sequencers','8 tracks x 16 steps, own length, rate and chance per track'),'Line16':('Sequencers','16-step melody with accents and slides'),'Euclid4':('Sequencers','Four Euclidean tracks for polyrhythms'),'Chords':('Quantizers & tuning','One note in, four-note chord out'),'Kick':('Drums & percussion','Kick drum'),'Snare':('Drums & percussion','Snare drum that morphs into a clap'),'Hats':('Drums & percussion','Closed and open hi-hat with choke'),'Perc':('Drums & percussion','Ten percussion models from tom to tabla'),'Voice':('Synth voices','Polyphonic subtractive voice'),'Echo':('Reverbs & delays','Tempo-synced tape echo'),'Room':('Reverbs & delays','Stereo reverb'),'Duck':('Dynamics','Trigger-driven ducking'),'Mix16':('Mixers & panning','16 stereo channels with mute, solo, two sends and stem taps')}
NN={'Keys':'MIDI Keys','Pads':'MIDI Pads','Grid8':'Grid 8','Line16':'Line 16','Euclid4':'Euclid 4','Snare':'Snare / Clap','Perc':'Percussion','Voice':'Poly Voice','Echo':'Dub Echo','Duck':'Ducker','Mix16':'Mixer 16'}
out=[]
for x in L:
    k=(x['p'],x['m'])
    if x['m'] in NEED_FILES or x['m'] in HARD or k==('Venom','Bypass') or (x['p']=='Starling_Via'): continue
    if x['p']=='Sammelsurium': mk,nm,tg,ds,li,ty='Sammelsurium',NN.get(x['m'],x['m']),[],NAT[x['m']][1],'GPL-3.0-or-later',NAT[x['m']][0]
    else:
        mk,nm,tg,ds,li=T[k]
        if 'blank' in tg or (not x['in'] and not x['out']): 
            continue
        ty=OV.get(k)
        if not ty:
            for n,s in ORDER:
                if s&set(tg) and not (n=='Drums & percussion' and 'sequencer' in tg and not x['out']): ty=n;break
        ty=ty or 'Utilities'
    ps=[p and [re.sub(r'\s+',' ',p[0]).strip()]+p[1:] for p in x['params']]
    # shorten: drop the trailing default display fields
    q=[]
    for p in ps:
        if p is None: q.append(0); continue
        p=list(p)
        if len(p)==9 and p[6:9]==[0,1,0]:
            p=p[:6]
            if p[5]=='': p=p[:5]
        q.append(p)
    e={}
    w=PAN.get(k)
    if w and x['p']!='Sammelsurium':
        row=lambda a:sorted(a,key=lambda z:(round(z[3]/34),z[2]))
        for kind,n,key,hid in(('p',len(q),'qo','hq'),('i',len(x['in']),'io','hi'),('o',len(x['out']),'oo','ho')):
            seen=[]
            for z in row([z for z in w if z[0]==kind]):
                if 0<=z[1]<n and z[1] not in seen: seen.append(z[1])
            if not seen and n and kind=='p': continue
            if not seen and n: continue
            h=[i for i in range(n) if i not in seen]
            if h: e[hid]=h
            if seen!=sorted(seen): e[key]=seen
        la=[z[1] for z in w if z[0]=='p' and z[4]==1]
        if la: e['la']=sorted(set(la))
    if x['m'] in PLUGIN_ONLY: e['po']=1
    out.append({**e,'p':x['p'],'m':x['m'],'n':nm,'b':MAKER.get(mk,mk),'t':ty,'d':ds[:140],'c':round(x['cpu'],1),'q':q,'i':x['in'],'o':x['out'],'l':x['l']})
out.sort(key=lambda m:(m['p']!='Sammelsurium',m['b'].lower(),m['n'].lower()))
open(sys.argv[3],'w').write('[\n'+',\n'.join(json.dumps(m,ensure_ascii=False,separators=(',',':')) for m in out)+'\n]\n')
from collections import Counter
print(len(out),'modules',len({m['b'] for m in out}),'makers'); print(Counter(m['t'] for m in out).most_common())
