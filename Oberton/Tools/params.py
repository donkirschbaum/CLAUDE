# Alle Regler als Text: id | Gruppe | Name | Art | min | max | Grundwert | Einheit oder Auswahl | h = für die DAW sichtbar
# Art: f linear, e exponentiell, i ganzzahlig, c Auswahl, b Schalter
DEST = 'Off|Pitch|Cutoff|Resonance|Level|Pan|Mod 1|Mod 2|Shape|Feedback|X-Y Mix|Drive|Delay Send|Reverb Send'
TRACK = '''
mach|voice|Engine|c|||0|Operator|Strike|Duo Wave|Flock
alg|op|Algorithm|c|||0|1|2|3|4|5|6|7|8|9|10
r1|op|Ratio 1|e|.25|16|1|x
r2|op|Ratio 2|e|.25|16|1|x
r3|op|Ratio 3|e|.25|16|2|x
r4|op|Ratio 4|e|.25|16|1|x
dtn|op|Detune|f|0|1|.1|%
shp|op|Shape|f|-1|1|0|%
fb|op|Feedback|f|0|1|0|%
l2|op|Level 2|f|0|1|.4|%|h
l3|op|Level 3|f|0|1|.3|%|h
l4|op|Level 4|f|0|1|0|%|h
xy|op|X-Y Mix|f|0|1|0|%|h
a1|op|Env A Attack|e|.001|4|.001|s
d1|op|Env A Decay|e|.005|12|.5|s
s1|op|Env A End|f|0|1|.3|%
a2|op|Env B Attack|e|.001|4|.001|s
d2|op|Env B Decay|e|.005|12|.3|s
s2|op|Env B End|f|0|1|.2|%
kt|op|Key Soften|f|0|1|.4|%
pbl|st|Body|f|0|1|.9|%
pbd|st|Body Decay|e|.02|6|.3|s
psw|st|Sweep|f|0|1|.4|%
psd|st|Sweep Time|e|.003|.6|.03|s
pml|st|FM Amount|f|0|1|0|%
pmr|st|FM Ratio|e|.5|12|1.5|x
pmd|st|FM Decay|e|.005|2|.08|s
ptn|st|2nd Tone|f|0|1|0|%
ptr|st|2nd Ratio|e|1|4|1.5|x
pdr|st|Fold|f|0|1|0|%
pnl|st|Noise|f|0|1|0|%
pnd|st|Noise Decay|e|.005|3|.1|s
pnc|st|Noise Color|e|200|16000|4000|Hz
pnq|st|Noise Focus|f|0|1|.2|%
pmt|st|Metal|f|0|1|0|%
pcl|st|Click|f|0|1|.2|%
w1|du|Wave 1|f|0|7|2|
p1|du|Warp 1|f|-1|1|0|%
w2|du|Wave 2|f|0|7|2|
p2|du|Warp 2|f|-1|1|0|%
o2|du|Interval|i|-24|24|0|st
f2|du|Fine|f|-50|50|7|ct
wmx|du|Mix|f|0|1|.5|%
wmd|du|Interaction|c|||0|Off|Ring|Sync|FM
wma|du|Amount|f|0|1|.4|%
wsb|du|Sub|f|0|1|0|%
wns|du|Noise|f|0|1|0|%
swv|fl|Wave|f|0|7|2|
sdt|fl|Detune|f|0|1|.3|%
smx|fl|Side Voices|f|0|1|.7|%
sso|fl|Side Interval|i|-12|24|0|st
san|fl|Drift|f|0|1|.2|%
ssb|fl|Sub|f|0|1|.2|%
sns|fl|Noise|f|0|1|0|%
pmd2|voice|Voice Mode|c|||0|Poly|Mono|Legato
oct|voice|Octave|i|-3|3|0|
tun|voice|Tune|f|-12|12|0|st
gld|voice|Glide|e|.001|2|.001|s
ft|flt|Filter|c|||1|Off|LP 24|LP 12|Band Pass|High Pass|Notch|Comb +|Comb -
cut|flt|Cutoff|e|20|20000|12000|Hz|h
res|flt|Resonance|f|0|1|.1|%|h
fen|flt|Env Depth|f|-1|1|0|%|h
fkt|flt|Key Track|f|0|1|.3|%
fa|flt|Attack|e|.001|6|.001|s
fd|flt|Decay|e|.005|12|.4|s
fs|flt|Sustain|f|0|1|.2|%
fr|flt|Release|e|.005|12|.4|s
fdr|flt|Filter Drive|f|0|1|0|%
hpf|flt|Low Cut|e|10|2000|10|Hz
aa|amp|Attack|e|.001|6|.001|s|h
ad|amp|Decay|e|.005|12|.6|s|h
as|amp|Sustain|f|0|1|.7|%|h
ar|amp|Release|e|.005|12|.3|s|h
vel|amp|Velocity|f|0|1|.6|%
lev|mix|Level|f|0|1|.7|%|h
pan|mix|Pan|f|-1|1|0|%|h
mut|mix|Mute|b|||0||h
lw1|lfo|Wave|c|||0|Sine|Triangle|Saw|Ramp|Square|Random|Pluck
lr1|lfo|Rate|e|.02|40|2|Hz
ls1|lfo|Sync|c|||0|Free|4/1|2/1|1/1|1/2|1/4|1/8|1/8T|1/16|1/32
lp1|lfo|Depth|f|-1|1|0|%
lt1|lfo|Target|c|||0|@
lm1|lfo|Start|c|||0|Free|Per Note|One Shot
lw2|lfo|Wave|c|||0|Sine|Triangle|Saw|Ramp|Square|Random|Pluck
lr2|lfo|Rate|e|.02|40|.3|Hz
ls2|lfo|Sync|c|||0|Free|4/1|2/1|1/1|1/2|1/4|1/8|1/8T|1/16|1/32
lp2|lfo|Depth|f|-1|1|0|%
lt2|lfo|Target|c|||0|@
lm2|lfo|Start|c|||0|Free|Per Note|One Shot
lw3|lfo|Wave|c|||0|Sine|Triangle|Saw|Ramp|Square|Random|Pluck
lr3|lfo|Rate|e|.02|40|5|Hz
ls3|lfo|Sync|c|||0|Free|4/1|2/1|1/1|1/2|1/4|1/8|1/8T|1/16|1/32
lp3|lfo|Depth|f|-1|1|0|%
lt3|lfo|Target|c|||0|@
lm3|lfo|Start|c|||0|Free|Per Note|One Shot
drv|fx|Drive|f|0|1|0|%|h
crs|fx|Bit Crush|f|0|1|0|%
srr|fx|Downsample|f|0|1|0|%
cho|fx|Chorus Send|f|0|1|0|%|h
del|fx|Delay Send|f|0|1|0|%|h
rev|fx|Reverb Send|f|0|1|0|%|h
arm|arp|Arpeggio|c|||0|Off|Up|Down|Up-Down|Random|As Played
arr|arp|Arp Rate|c|||3|1/4|1/8|1/8T|1/16|1/32
aro|arp|Arp Octaves|i|1|4|1|
arg|arp|Arp Gate|f|.05|1|.6|%
chk|voice|Choke Group|c|||0|Off|1|2|3|4
'''.replace('@', DEST)
GLOBAL = '''
play|seq|Play|b|||0||h
hst|seq|Host Sync|b|||1||h
bpm|seq|Tempo|f|40|240|120|BPM|h
swg|seq|Swing|f|0|1|0|%|h
pat|seq|Pattern|i|1|8|1||h
fil|seq|Fill|b|||0||h
mch|seq|Keys Play|c|||0|Selected Track|MIDI Channel = Track|
key|seq|Root Key|c|||0|C|C#|D|D#|E|F|F#|G|G#|A|A#|B
scl|seq|Scale|c|||0|Chromatic|Major|Minor|Dorian|Phrygian|Mixolydian|Harmonic Minor|Minor Pentatonic|Major Pentatonic|Whole Tone
dtm|dly|Time|c|||5|1/32|1/16|1/16D|1/8T|1/8|1/8D|1/4|1/4D|1/2|h
dfb|dly|Feedback|f|0|1|.4|%|h
dwd|dly|Ping-Pong|f|0|1|.7|%
dlp|dly|High Cut|e|300|18000|5000|Hz|h
dhp|dly|Low Cut|e|20|3000|200|Hz
dmo|dly|Wobble|f|0|1|.1|%
dre|dly|To Reverb|f|0|1|.1|%
dlv|dly|Delay Level|f|0|1|.8|%|h
rdk|rev|Decay|e|.2|30|2.5|s|h
rsz|rev|Size|f|0|1|.6|%
rdm|rev|High Cut|e|500|18000|7000|Hz|h
rhp|rev|Low Cut|e|20|2000|150|Hz
rpd|rev|Pre-Delay|f|0|200|15|ms
rlv|rev|Reverb Level|f|0|1|.8|%|h
crt|cho|Rate|e|.02|8|.5|Hz
cdp|cho|Depth|f|0|1|.5|%
clv|cho|Chorus Level|f|0|1|.8|%|h
mdr|mas|Master Drive|f|0|1|.1|%|h
cmp|mas|Glue|f|0|1|.3|%|h
low|mas|Low Shelf|f|-12|12|0|dB|h
hig|mas|High Shelf|f|-12|12|0|dB|h
vol|mas|Volume|f|0|1|.75|%|h
'''
def rows(t):
    out = []
    for l in t.strip().split('\n'):
        f = l.split('|'); host = f[-1] == 'h' and len(f) > 8
        if host: f = f[:-1]
        i, g, n, k = f[:4]; info = '|'.join(x for x in f[7:]) if k == 'c' else (f[7] if len(f) > 7 else '')
        if k == 'c': info = info.strip('|'); mn, mx = 0, info.count('|')
        elif k == 'b': mn, mx = 0, 1
        else: mn, mx = float(f[4]), float(f[5])
        out.append(dict(id=i, g=g, n=n, k=k, min=mn, max=mx, d=float(f[6]), u=info, h=host))
    return out
T, G = rows(TRACK), rows(GLOBAL)
