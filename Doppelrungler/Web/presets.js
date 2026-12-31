// Presets: Name | Regler (nur Abweichungen vom Grundklang) | Kabel (Ausgang>Eingang)
// Regler ohne Vorsatz gelten fuer beide Einheiten.
const PRESETS = [
['Drones and textures', [
  ['First light', '', ''],
  ['Two rooms', 'A_f1=.46 B_f1=.36 A_f2=.3 B_f2=.24 r1=.25 sweep=.35 spread=.9', ''],
  ['Slow argument', 'A_f1=.5 B_f1=.44 A_f2=.45 B_f2=.38 r1=.5 res=.72 cut=.45 ab=.3 ba=.3', ''],
  ['Glass harbour', 'A_f1=.55 B_f1=.62 A_f2=.4 B_f2=.33 r1=.2 res=.92 cut=.6 rcut=.7 mode=1', ''],
  ['Low tide', 'A_f1=.18 B_f1=.23 A_f2=.36 B_f2=.29 r1=.12 x1=.05 cut=.36 res=.6 rcut=.5', ''],
  ['Beating heart', 'A_f1=.24 B_f1=.24 g2=1 A_f2=.241 B_f2=.243 r1=0 r2=0 x1=0 x2=0 rcut=0 sweep=.1 cut=.5', ''],
  ['Swarm at dusk', 'A_f1=.6 B_f1=.66 A_f2=.75 B_f2=.8 r1=.6 x1=.4 cut=.7 res=.4 ab=.5 ba=.5', ''],
  ['Folded hum', 'g2=1 A_f1=.2 B_f1=.27 A_f2=.35 B_f2=.42 x1=.5 x2=.3 r1=.1 r2=.1 cut=.5', 'A.TRI1>B.CV1 B.TRI1>A.CV1'],
  ['Cathedral pipe', 'A_f1=.36 B_f1=.44 r1=0 x1=0 A_f2=.3 B_f2=.36 res=.88 cut=.55 rcut=.35 mode=1', 'A.RUN>B.CVF B.RUN>A.CVF'],
]],
['Rungler patterns', [
  ['Counting to eight', 'A_f1=.4 B_f1=.28 f2=.72 loop=1 r1=.6 rcut=.5', ''],
  ['Clocked pair', 'A_f1=.42 B_f1=.3 r1=.6 rcut=.6 tempo=120', 'CLOCK>A.CLK CLOCK>B.CLK'],
  ['Sixteenth loops', 'A_f1=.38 B_f1=.26 r1=.7 rcut=.55 loop=1 tempo=128 res=.7', 'CLOCK>A.CLK CLOCK>B.CLK'],
  ['Borrowed bits', 'A_f1=.45 B_f1=.33 f2=.66 r1=.6', 'A.XOR>B.DATA B.XOR>A.DATA'],
  ['Shared clock', 'A_f1=.5 B_f1=.31 A_f2=.7 r1=.55 rcut=.5', 'A.PUL2>B.CLK A.BIT8>B.DATA'],
  ['Mirror steps', 'A_f1=.44 B_f1=.44 f2=.68 r1=0 c1=.6', 'A.RUN>A.CV1 A.INV>B.CV1 A.PUL2>B.CLK'],
  ['Sixteen stages', 'A_f1=.4 B_f1=.52 A_f2=.74 r1=.5 res=.75', 'A.BIT8>B.DATA B.BIT8>A.DATA A.PUL2>B.CLK'],
  ['Stumbling clock', 'A_f1=.42 B_f1=.36 f2=.65 r2=.8 r1=.5 rcut=.6', 'A.XOR>B.CLK'],
  ['Gated staircase', 'A_f1=.48 B_f1=.4 r1=.7 tempo=132 rcut=.6 res=.7', 'CLOCK>A.CLK CLOCK>B.CLK CLOCK>A.VCA A.BIT8>B.VCA'],
]],
['Rhythm and percussion', [
  ['Wooden machine', 'A_f1=.3 B_f1=.2 r1=.9 cut=.42 res=.93 rcut=.8 mode=1 tempo=125', 'CLOCK>A.CLK CLOCK>B.CLK A.XOR>A.VCA CLOCK>B.VCA'],
  ['Rubber kick', 'A_f1=.12 B_f1=.5 r1=.5 A_cut=.22 A_res=.95 A_rcut=.6 B_cut=.7 B_mode=2 tempo=128 B_level=.45', 'CLOCK>A.CLK CLOCK>B.CLK A.BIT8>A.VCA B.XOR>B.VCA'],
  ['Broken relay', 'A_f1=.7 B_f1=.55 f2=.8 r2=.7 r1=.8 cut=.6 res=.5', 'A.PUL2>B.VCA B.BIT8>A.VCA'],
  ['Tin rain', 'A_f1=.85 B_f1=.78 A_f2=.88 B_f2=.82 r1=.5 cut=.8 res=.85 rcut=.5 mode=1', 'A.XOR>B.VCA B.XOR>A.VCA'],
  ['Marching ants', 'A_f1=.65 B_f1=.72 r1=.3 cut=.75 mode=2 tempo=150 loop=1', 'CLOCK>A.CLK A.PUL2>B.CLK A.BIT8>A.VCA A.XOR>B.VCA'],
  ['Hollow log duet', 'g2=0 A_f1=.34 B_f1=.41 A_f2=.76 B_f2=.7 r1=.2 cut=.4 res=.97 rcut=.9 mode=1', 'A.PUL2>A.VCA B.PUL2>B.VCA'],
]],
['Noise and chaos', [
  ['Full contact', 'g2=1 A_f1=.6 B_f1=.5 A_f2=.7 B_f2=.62 r1=.8 r2=.8 x1=.7 x2=.7 cut=.75 rcut=.6', ''],
  ['Torn paper', 'g2=1 A_f1=.8 B_f1=.7 A_f2=.9 B_f2=.85 r1=1 r2=.6 x1=.4 cut=.85 res=.2 mode=2', ''],
  ['Radio between stations', 'A_f1=.72 B_f1=.8 g2=1 A_f2=.5 B_f2=.45 r1=.9 r2=.4 res=.9 cut=.65 rcut=.8 mode=1 ab=.4 ba=.6', 'A.LP>B.FIN'],
  ['Angry wasps', 'g2=1 A_f1=.5 B_f1=.52 A_f2=.3 B_f2=.32 r1=.4 x1=.9 x2=.5 cut=.7 res=.7', 'A.BP>B.CV1 B.BP>A.CV1'],
  ['Feedback house', 'A_f1=.35 B_f1=.45 g2=1 A_f2=.4 B_f2=.5 r1=.5 res=.8 cut=.55', 'A.BP>B.FIN B.BP>A.FIN A.PWM>A.FIN B.PWM>B.FIN'],
  ['Collapse', 'A_f1=.5 B_f1=.4 f2=.75 r1=1 r2=1 x1=.6 rcut=1 res=.75 ab=1 ba=1', 'A.RUN>ATT1 ATT1>B.CVF B.RUN>ATT2 ATT2>A.CVF'],
]],
['Play with MIDI', [
  ['Keys, gated', 'A_f1=.42 B_f1=.4205 c1=1 r1=0 x1=0 cut=.55 rcut=.35 res=.5 spread=.5', 'NOTE>A.CV1 NOTE>B.CV1 GATE>A.VCA GATE>B.VCA'],
  ['Rungled keys', 'A_f1=.42 B_f1=.32 c1=1 r1=.25 f2=.74 rcut=.6 res=.75', 'NOTE>A.CV1 NOTE>B.CV1 GATE>A.VCA GATE>B.VCA'],
  ['Transposed drone', 'A_f1=.4 B_f1=.296 c1=1 r1=.12 rcut=.5 res=.7', 'NOTE>A.CV1 NOTE>B.CV1'],
  ['Clocked keys', 'A_f1=.42 B_f1=.32 c1=1 r1=.33 rcut=.6 loop=1 res=.7 tempo=120', 'NOTE>A.CV1 NOTE>B.CV1 GATE>A.VCA GATE>B.VCA CLOCK>A.CLK CLOCK>B.CLK'],
]],
];
