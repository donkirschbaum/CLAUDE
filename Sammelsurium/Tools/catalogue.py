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
    for l in open(sys.argv[4]): x=json.loads(re.sub(r'-?\b(nan|inf)\b','0',l)); PAN[(x['p'],x['m'])]=x
NEED_FILES={'BadIdea1800','GMO','DrumPlayer','DrumPlayerMk2','DrumPlayerPlus','DrumPlayerXtra','DrumPlayerMini','KeySampler','SickoPlayer','SickoSampler','SickoSampler2','Wavetabler','SickoLooper1Exp','AdvancedSampler','SampleGrid','PLAY','LIMONADE','EMILE','CANARD','OUAIVE','CHUTE'}
NO_SOUND={'Osc_3Ch_Widget', 'ASAF8', 'MasterClockx4', 'PingPong_Widget', 'Maude221', 'StepDelay', 'Lorenz', 'ARP700', 'Compressor1'} # mscHack: process() only starts once the original window exists
ORDER=[('Drums & percussion',{'drum','drums','percussion'}),('Synth voices',{'synth voice'}),('Granular & samplers',{'granular','sampler','recording'}),('Oscillators',{'oscillator','vco','noise'}),('Physical modeling',{'physical modeling'}),('Low pass gates & VCAs',{'low-pass gate','voltage-controlled amplifier','vca','amplifier'}),('Filters & EQ',{'filter','vcf','equalizer','eq'}),('Mixers & panning',{'mixer','panning'}),('Reverbs & delays',{'reverb','delay'}),('Distortion & wavefolders',{'distortion','waveshaper'}),('Dynamics',{'compressor','dynamics','limiter','envelope follower'}),('Effects',{'effect','chorus','flanger','phaser','ring modulator','vocoder'}),('Envelopes',{'envelope generator'}),('LFOs & functions',{'low-frequency oscillator','lfo','function generator','slew limiter'}),('Sequencers',{'sequencer','arpeggiator'}),('Clocks',{'clock generator','clock modulator','clock'}),('Random & chaos',{'random','sample and hold','s&h','sample & hold'}),('Quantizers & tuning',{'quantizer','tuner'}),('Logic & switches',{'logic','switch'}),('MIDI & external',{'midi','external','controller'})]
OV={('Venom','BenjolinOsc'):'Synth voices',('Venom','BenjolinGatesExpander'):'Synth voices',('Venom','BenjolinVoltsExpander'):'Synth voices'}
NAT={'Transport':('Clocks','Host-synced clock with swing'),'Keys':('MIDI & external','Polyphonic notes from the DAW, a MIDI keyboard or the computer keyboard'),'Pads':('MIDI & external','16 pads from MIDI notes to triggers'),'Grid8':('Sequencers','8 tracks x 16 steps, own length, rate and chance per track'),'Line16':('Sequencers','16-step melody with accents and slides'),'Euclid4':('Sequencers','Four Euclidean tracks for polyrhythms'),'Chords':('Quantizers & tuning','One note in, four-note chord out'),'Kick':('Drums & percussion','Kick drum'),'Snare':('Drums & percussion','Snare drum that morphs into a clap'),'Hats':('Drums & percussion','Closed and open hi-hat with choke'),'Perc':('Drums & percussion','Ten percussion models from tom to tabla'),'Voice':('Synth voices','Polyphonic subtractive voice'),'Echo':('Reverbs & delays','Tempo-synced tape echo'),'Room':('Reverbs & delays','Stereo reverb'),'Duck':('Dynamics','Trigger-driven ducking'),'Mix16':('Mixers & panning','16 mono channels with pan with mute, solo, two sends and stem taps')}
NN={'Keys':'MIDI Keys','Pads':'MIDI Pads','Grid8':'Grid 8','Line16':'Line 16','Euclid4':'Euclid 4','Snare':'Snare / Clap','Perc':'Percussion','Voice':'Poly Voice','Echo':'Dub Echo','Duck':'Ducker','Mix16':'Mixer 16'}
out=[]
for x in L:
    k=(x['p'],x['m'])
    if x['m'] in NEED_FILES or x['m'] in HARD or (x['p']=='mscHack' and x['m'] in NO_SOUND) or k==('Venom','Bypass') or (x['p']=='Starling_Via'): continue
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
    if w and x['p']!='Sammelsurium' and w['W']>=15:
        # where things sit on the original panel, in Rack pixels (1 HP = 15, height 380)
        W=w['W']; z=[v for v in w['w'] if v]; n={'p':len(q),'i':len(x['in']),'o':len(x['out']),'l':x['l']}; g={}; ok=True
        for kind in 'piol':
            seen=set(); r=[]
            for v in z:
                if v[0]!=kind or not 0<=v[1]<n[kind] or v[1] in seen: continue
                if kind!='l' and not v[7]: continue
                if not(-5<=v[2]<=W+5 and -5<=v[3]<=385): continue
                seen.add(v[1]); r.append([v[1],v[2],v[3],v[4] or 20,v[5] or 20,v[6]] if kind=='p' else [v[1],v[2],v[3]] if kind!='l' else [v[1],v[2],v[3],v[4],v[5],v[8]])
            g[kind]=[y for t in r for y in t]
            if kind in 'io' and n[kind] and not r: ok=ok and n[kind]==0 or bool(g.get('p'))
        if g['i'] or g['o'] or g['p']: e={'W':W,'g':g}
    if x['m'] in PLUGIN_ONLY: e['po']=1
    out.append({**e,'p':x['p'],'m':x['m'],'n':nm,'b':MAKER.get(mk,mk),'t':ty,'d':ds[:140],'c':round(x['cpu'],1),'q':q,'i':x['in'],'o':x['out'],'l':x['l']})
out.sort(key=lambda m:(m['p']!='Sammelsurium',m['b'].lower(),m['n'].lower()))
open(sys.argv[3],'w').write('[\n'+',\n'.join(json.dumps(m,ensure_ascii=False,separators=(',',':')) for m in out)+'\n]\n')
from collections import Counter
print(len(out),'modules',len({m['b'] for m in out}),'makers'); print(Counter(m['t'] for m in out).most_common())
