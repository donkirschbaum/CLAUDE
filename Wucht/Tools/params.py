# Alle Parameter an einer Stelle. Daraus entstehen Source/Params.h und der Datenteil der Oberfläche.
# (id, Name, Art, min, max, Grundwert, Info)   f linear, e exponentiell, i ganzzahlig, b Schalter, c Auswahl
# Reihenfolge nie ändern und Neues nur hinten anhängen: LFO-Ziele und gespeicherte Projekte zählen darauf.
NOTES = 'C|C#|D|D#|E|F|F#|G|G#|A|A#|B'
WAVES = 'Sine|Triangle|Saw|Pulse'
DRIVES = 'Soft|Hard|Tube|Fold|Rectify'
P = [
 ('Global', [
  ('bpm', 'Tempo', 'f', 60, 200, 128, 'BPM'), ('host', 'Host Sync', 'b', 0, 1, 1, ''), ('root', 'Root Key', 'c', 0, 11, 5, NOTES), ('gtun', 'Master Tune', 'f', -50, 50, 0, 'ct'),
  ('swng', 'Swing', 'f', 0, 1, 0, '%'), ('slot', 'Pattern Slot', 'i', 1, 8, 1, ''), ('kmut', 'Kick Mute', 'b', 0, 1, 0, ''), ('ksol', 'Kick Solo', 'b', 0, 1, 0, ''), ('bmut', 'Bass Mute', 'b', 0, 1, 0, ''), ('bsol', 'Bass Solo', 'b', 0, 1, 0, '')]),
 ('Kick Body', [
  ('kshp', 'Shape', 'f', 0, 1, 0, '%'), ('koct', 'Octave', 'i', -1, 2, 0, ''), ('ktun', 'Tune', 'i', -24, 24, 0, 'st'), ('kfin', 'Fine', 'f', -50, 50, 0, 'ct'),
  ('kbdl', 'Body Level', 'f', 0, 1, .9, '%'), ('kpha', 'Start Phase', 'f', 0, 1, 0, '%'), ('ksbl', 'Sub Level', 'f', 0, 1, 0, '%'), ('ksbd', 'Sub Decay', 'e', 30, 3000, 300, 'ms')]),
 ('Kick Amp', [
  ('katt', 'Attack', 'f', 0, 50, 0, 'ms'), ('khld', 'Hold', 'f', 0, 300, 20, 'ms'), ('kdec', 'Decay', 'e', 30, 4000, 320, 'ms'), ('kcur', 'Curve', 'f', 0, 1, .5, '%'), ('kvel', 'Velocity', 'f', 0, 1, .8, '%'), ('kvlp', 'Velocity to Punch', 'f', 0, 1, .3, '%')]),
 ('Kick Pitch', [
  ('kpa1', 'Punch', 'f', 0, 72, 36, 'st'), ('kpd1', 'Punch Time', 'e', 1, 200, 10, 'ms'), ('kpa2', 'Drop', 'f', 0, 48, 10, 'st'), ('kpd2', 'Drop Time', 'e', 10, 1500, 50, 'ms')]),
 ('Kick FM', [
  ('kfma', 'FM Amount', 'f', 0, 1, 0, '%'), ('kfmr', 'FM Ratio', 'e', .25, 12, 1.5, 'x'), ('kfmd', 'FM Decay', 'e', 2, 1000, 40, 'ms')]),
 ('Kick Click', [
  ('kclt', 'Click Type', 'c', 0, 5, 0, 'Tick|Pulse|Blip|Snap|Wood|Metal'), ('kcll', 'Click Level', 'f', 0, 1, .3, '%'), ('kclp', 'Click Tone', 'e', 200, 12000, 3000, 'Hz'), ('kcld', 'Click Decay', 'e', .5, 100, 6, 'ms')]),
 ('Kick Noise', [
  ('knsl', 'Noise Level', 'f', 0, 1, 0, '%'), ('knsf', 'Noise Tone', 'e', 80, 14000, 5000, 'Hz'), ('knsq', 'Noise Focus', 'f', 0, 1, .2, '%'), ('knsd', 'Noise Decay', 'e', 2, 1500, 50, 'ms')]),
 ('Kick Tok', [
  ('ktkl', 'Tok Level', 'f', 0, 1, 0, '%'), ('ktkf', 'Tok Pitch', 'e', 80, 2000, 240, 'Hz'), ('ktkd', 'Tok Decay', 'e', 5, 600, 60, 'ms')]),
 ('Kick Drive', [
  ('kdrt', 'Drive Type', 'c', 0, 4, 0, DRIVES), ('kdrv', 'Drive', 'f', 0, 1, .1, '%'), ('kdrm', 'Drive Mix', 'f', 0, 1, 1, '%'), ('kcrs', 'Crush', 'f', 0, 1, 0, '%')]),
 ('Kick Filter', [
  ('klpf', 'Low Pass', 'e', 60, 20000, 20000, 'Hz'), ('klpr', 'Resonance', 'f', 0, 1, .1, '%'), ('klpe', 'Filter Env', 'f', -6, 6, 0, 'oct'), ('klpd', 'Env Decay', 'e', 5, 2000, 80, 'ms'), ('khpf', 'High Pass', 'e', 10, 400, 20, 'Hz')]),
 ('Kick EQ', [
  ('kelo', 'Low', 'f', -12, 12, 0, 'dB'), ('kemf', 'Mid Freq', 'e', 120, 6000, 400, 'Hz'), ('kemg', 'Mid', 'f', -18, 12, 0, 'dB'), ('kehi', 'High', 'f', -12, 12, 0, 'dB'), ('kcmp', 'Compressor', 'f', 0, 1, .15, '%')]),
 ('Kick Rumble', [
  ('krul', 'Rumble Level', 'f', 0, 1, 0, '%'), ('krud', 'Rumble Decay', 'e', 100, 4000, 900, 'ms'), ('krut', 'Rumble Tone', 'e', 40, 1200, 140, 'Hz'), ('krur', 'Rumble Drive', 'f', 0, 1, .3, '%'), ('kruk', 'Rumble Duck', 'f', 0, 1, .8, '%'), ('krps', 'Rumble Timing', 'c', 0, 2, 0, 'Direct|1/16|1/8')]),
 ('Kick Out', [
  ('kdly', 'Delay Send', 'f', 0, 1, 0, '%'), ('krev', 'Reverb Send', 'f', 0, 1, 0, '%'), ('kvol', 'Kick Level', 'f', 0, 1, .8, '%')]),
 ('Bass Osc 1', [
  ('bo1w', 'Osc 1 Wave', 'c', 0, 3, 2, WAVES), ('bo1o', 'Osc 1 Octave', 'i', -2, 3, 0, ''), ('bo1l', 'Osc 1 Level', 'f', 0, 1, .8, '%'), ('bpw', 'Pulse Width', 'f', .05, .95, .5, '%'), ('bun', 'Unison', 'i', 1, 5, 1, ''), ('bud', 'Detune', 'f', 0, 100, 15, 'ct'), ('buw', 'Unison Width', 'f', 0, 1, .4, '%')]),
 ('Bass Osc 2', [
  ('bo2w', 'Osc 2 Wave', 'c', 0, 3, 3, WAVES), ('bo2o', 'Osc 2 Octave', 'i', -2, 3, 0, ''), ('bo2s', 'Osc 2 Semi', 'i', -12, 12, 0, 'st'), ('bo2f', 'Osc 2 Fine', 'f', -50, 50, 6, 'ct'), ('bo2l', 'Osc 2 Level', 'f', 0, 1, 0, '%'), ('brng', 'Ring Mod', 'f', 0, 1, 0, '%'), ('bsyn', 'Sync', 'b', 0, 1, 0, '')]),
 ('Bass Sub', [
  ('bsbw', 'Sub Wave', 'c', 0, 2, 0, 'Sine|Triangle|Square'), ('bsbo', 'Sub Octave', 'i', -2, 0, 0, ''), ('bsbl', 'Sub Level', 'f', 0, 1, .3, '%'), ('bnsl', 'Noise', 'f', 0, 1, 0, '%')]),
 ('Bass FM', [
  ('bfma', 'FM Amount', 'f', 0, 1, 0, '%'), ('bfme', 'FM Env', 'f', -1, 1, 0, '%'), ('bfol', 'Wavefold', 'f', 0, 1, 0, '%')]),
 ('Bass Pitch', [
  ('boct', 'Octave', 'i', -1, 3, 0, ''), ('btun', 'Tune', 'i', -24, 24, 0, 'st'), ('bfin', 'Fine', 'f', -50, 50, 0, 'ct'), ('bgli', 'Glide', 'e', 1, 1000, 60, 'ms'), ('bglm', 'Glide Mode', 'c', 0, 1, 0, 'Slide Steps|Always'), ('bpea', 'Pitch Env', 'f', -36, 36, 0, 'st'), ('bped', 'Pitch Decay', 'e', 2, 1000, 40, 'ms'), ('bphr', 'Phase Reset', 'b', 0, 1, 1, '')]),
 ('Bass Filter', [
  ('bflt', 'Filter Type', 'c', 0, 6, 0, 'Ladder 24|Low Pass 12|Band Pass|High Pass|Notch|Acid|Vowel'), ('bcut', 'Cutoff', 'e', 30, 18000, 600, 'Hz'), ('bres', 'Resonance', 'f', 0, 1, .2, '%'), ('bfdr', 'Filter Drive', 'f', 0, 1, .15, '%'), ('benv', 'Env Amount', 'f', -6, 6, 2, 'oct'), ('bktr', 'Key Track', 'f', 0, 1, .3, '%'), ('bvfl', 'Velocity to Filter', 'f', 0, 1, .3, '%')]),
 ('Bass Filter Env', [
  ('bfat', 'Attack', 'e', .5, 2000, 1, 'ms'), ('bfde', 'Decay', 'e', 5, 4000, 200, 'ms'), ('bfsu', 'Sustain', 'f', 0, 1, .2, '%'), ('bfre', 'Release', 'e', 5, 4000, 100, 'ms')]),
 ('Bass Amp', [
  ('baat', 'Attack', 'e', .5, 2000, 2, 'ms'), ('bade', 'Decay', 'e', 5, 4000, 300, 'ms'), ('basu', 'Sustain', 'f', 0, 1, .7, '%'), ('bare', 'Release', 'e', 3, 4000, 40, 'ms'), ('bvel', 'Velocity', 'f', 0, 1, .6, '%')]),
 ('Bass Drive', [
  ('bdrt', 'Drive Type', 'c', 0, 4, 0, DRIVES), ('bdrv', 'Drive', 'f', 0, 1, .1, '%'), ('bdrm', 'Drive Mix', 'f', 0, 1, 1, '%'), ('bcrs', 'Crush', 'f', 0, 1, 0, '%')]),
 ('Bass EQ', [
  ('bhpf', 'High Pass', 'e', 10, 500, 20, 'Hz'), ('belo', 'Low', 'f', -12, 12, 0, 'dB'), ('bemf', 'Mid Freq', 'e', 120, 6000, 700, 'Hz'), ('bemg', 'Mid', 'f', -18, 12, 0, 'dB'), ('behi', 'High', 'f', -12, 12, 0, 'dB'), ('bcmp', 'Compressor', 'f', 0, 1, .2, '%')]),
 ('Bass Motion', [
  ('bchm', 'Chorus', 'f', 0, 1, 0, '%'), ('bphm', 'Phaser', 'f', 0, 1, 0, '%'), ('bphs', 'Phaser Rate', 'e', .02, 8, .3, 'Hz'), ('bmon', 'Mono Below', 'e', 40, 400, 130, 'Hz')]),
 ('Bass Duck', [
  ('bdka', 'Duck Amount', 'f', 0, 1, .6, '%'), ('bdkh', 'Duck Hold', 'f', 0, 200, 20, 'ms'), ('bdkr', 'Duck Release', 'e', 20, 1000, 140, 'ms')]),
 ('Bass Out', [
  ('bdly', 'Delay Send', 'f', 0, 1, 0, '%'), ('brev', 'Reverb Send', 'f', 0, 1, 0, '%'), ('bvol', 'Bass Level', 'f', 0, 1, .8, '%')]),
 ('Delay', [
  ('dtim', 'Delay Time', 'c', 0, 10, 6, '1/32|1/16T|1/16|1/16D|1/8T|1/8|1/8D|1/4T|1/4|1/4D|1/2'), ('dfbk', 'Feedback', 'f', 0, 1, .45, '%'), ('dton', 'Delay Tone', 'e', 200, 12000, 2500, 'Hz'), ('dhpf', 'Delay Low Cut', 'e', 20, 2000, 250, 'Hz'), ('dwid', 'Ping-Pong', 'f', 0, 1, .7, '%'), ('dlev', 'Delay Level', 'f', 0, 1, .8, '%')]),
 ('Reverb', [
  ('rsiz', 'Reverb Time', 'e', .2, 12, 1.8, 's'), ('rdmp', 'Damping', 'e', 500, 16000, 5000, 'Hz'), ('rhpf', 'Reverb Low Cut', 'e', 20, 1500, 220, 'Hz'), ('rpre', 'Pre-Delay', 'f', 0, 120, 10, 'ms'), ('rlev', 'Reverb Level', 'f', 0, 1, .8, '%')]),
 ('Master', [
  ('mdjf', 'DJ Filter', 'f', -1, 1, 0, '%'), ('mdjr', 'DJ Resonance', 'f', 0, 1, .25, '%'), ('mdrv', 'Saturation', 'f', 0, 1, .1, '%'), ('mglu', 'Glue', 'f', 0, 1, .25, '%'), ('mwid', 'Width', 'f', 0, 1.5, 1, '%'), ('mvol', 'Master Level', 'f', 0, 1, .8, '%')]),
]
for n in range(1, 5):
    P.append((f'LFO {n}', [
        (f'l{n}on', 'On', 'b', 0, 1, 0, ''), (f'l{n}sh', 'Shape', 'c', 0, 6, 0, 'Sine|Triangle|Saw Up|Saw Down|Square|Random|Smooth Random'), (f'l{n}sy', 'Tempo Sync', 'b', 0, 1, 1, ''), (f'l{n}hz', 'Rate', 'e', .02, 40, 1, 'Hz'),
        (f'l{n}dv', 'Division', 'c', 0, 12, 3, '8 Bars|4 Bars|2 Bars|1 Bar|1/2|1/4D|1/4|1/4T|1/8D|1/8|1/8T|1/16|1/32'), (f'l{n}dp', 'Depth', 'f', -1, 1, .3, '%'), (f'l{n}ph', 'Phase', 'f', 0, 1, 0, '%'), (f'l{n}rt', 'Retrigger', 'c', 0, 3, 1, 'Free|Song|Kick|Bass'), (f'l{n}tg', 'Target', 'i', -1, 999, -1, '')]))
FLAT = [(g,) + p for g, ps in P for p in ps]
IDS = [p[1] for p in FLAT]
assert len(set(IDS)) == len(IDS)
# Nicht modulierbar: Transport, Slot und die LFO-Ziele selbst
NOMOD = {'bpm', 'host', 'slot'} | {f'l{n}{x}' for n in range(1, 5) for x in ('on', 'tg', 'sy', 'sh', 'rt')}
# Muster: 8 Kopfwerte, 4 x 4 Lane-Köpfe, 128 x 8 Kick, 128 x 8 Bass, 4 x 128 Lane-Werte (-1 = leer)
MAXSTEP, FIELDS, NLANE, NSLOT = 128, 8, 4, 8
OK_, OB_ = 24, 24 + 1024
OL_ = OB_ + 1024
PATN = OL_ + 512
STEPDEF = [0, .8, 0, 1, 1, 1, 0, 0]     # an, Velocity, Note, Länge, Chance, Roll, Slide, Versatz
