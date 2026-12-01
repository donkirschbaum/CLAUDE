#!/usr/bin/env python3
"""Generates Source/FactoryPresets.h – 200 factory presets in 10 categories.

Deterministic (fixed seed), so re-running gives identical presets.
Every preset starts from the parameter defaults, so only changed values are listed.
"""
import math
import random
from pathlib import Path

R = random.Random(20261130)
N = 16

# ------------------------------------------------------------------ helpers
def clamp(v, lo, hi):
    return max(lo, min(hi, v))

def bits(s):
    return [float(c) for c in s]

def rnd(lo, hi, q=None):
    v = R.uniform(lo, hi)
    if q:
        v = round(v / q) * q
    return round(v, 3)

def pick(seq):
    return R.choice(seq)

ONES = [1.0] * N
HALF = [0.5] * N

GATES = [
    "1011011010110101", "1010101010101010", "1111011111110110", "1001001010010010",
    "1110111011101110", "1101101101101101", "1000100010001000", "1011101110111011",
    "1100110011001100", "1111000011110000", "1010111010101110", "1001101110011011",
    "1110110111101101", "1011010110110101", "1101011011010110", "1111111011111010",
    "1010010110100101", "1110101111101011", "1001011010010110", "1100101011001010",
    "1011011110110111", "1101110111011101", "1001110010011100", "1111101011111010",
    "1010110110101101", "1110011011100110", "1000101010001010", "1101001011010010",
]

def gate_random(density):
    g = [1.0 if R.random() < density else 0.0 for _ in range(N)]
    g[0] = 1.0
    return g

def gate_accent(pattern, low):
    """binary pattern -> accented levels (off steps keep 'low' level)"""
    return [1.0 if v > 0.5 else low for v in pattern]

def shape(kind, lo=0.0, hi=1.0, period=16):
    out = []
    for i in range(N):
        ph = (i % period) / period
        if kind == "up":
            v = ph
        elif kind == "down":
            v = 1.0 - ph
        elif kind == "tri":
            v = 1.0 - abs(2.0 * ph - 1.0)
        elif kind == "sine":
            v = 0.5 + 0.5 * math.sin(2 * math.pi * ph)
        elif kind == "square":
            v = 1.0 if ph < 0.5 else 0.0
        elif kind == "alt":
            v = float(i % 2)
        elif kind == "stairs":
            v = math.floor(ph * 4) / 3.0
        else:
            v = R.random()
        out.append(round(lo + (hi - lo) * v, 3))
    return out

def arp(values):
    seq = [R.choice(values) for _ in range(4)]
    return [round(seq[i % 4] if R.random() > 0.15 else R.choice(values), 3) for i in range(N)]

def smooth_random(lo=0.0, hi=1.0):
    pts = [R.random() for _ in range(5)]
    out = []
    for i in range(N):
        x = i / N * 4
        a = int(x)
        f = x - a
        v = pts[a] * (1 - f) + pts[a + 1] * f
        out.append(round(lo + (hi - lo) * v, 3))
    return out

def pan_pattern(kind):
    if kind == "alt":
        return [0.0 if i % 2 == 0 else 1.0 for i in range(N)]
    if kind == "ping":
        return [[0.0, 0.5, 1.0, 0.5][i % 4] for i in range(N)]
    if kind == "circle":
        return shape("sine")
    if kind == "ramp":
        return shape("up", 0.0, 1.0, 8)
    if kind == "wide":
        return [[0.1, 0.9, 0.3, 0.7][i % 4] for i in range(N)]
    return [round(R.random(), 3) for _ in range(N)]

def grain_pattern(kind):
    if kind == "all":
        return ONES[:]
    if kind == "alt":
        return [float((i + 1) % 2) for i in range(N)]
    if kind == "offbeat":
        return [1.0 if i % 4 == 2 else 0.0 for i in range(N)]
    if kind == "every4":
        return [1.0 if i % 4 == 0 else 0.0 for i in range(N)]
    if kind == "lasthalf":
        return [1.0 if i >= 8 else 0.0 for i in range(N)]
    if kind == "fills":
        return [1.0 if i % 8 >= 5 else 0.0 for i in range(N)]
    if kind == "ramp":
        return shape("up")
    return [1.0 if R.random() < 0.45 else 0.0 for _ in range(N)]

# ------------------------------------------------------------------ names
used_names = set()

def name_from(adjs, nouns):
    for _ in range(500):
        n = f"{pick(adjs)} {pick(nouns)}"
        if n not in used_names:
            used_names.add(n)
            return n
    raise RuntimeError("ran out of names")

def fixed(n):
    assert n not in used_names, n
    used_names.add(n)
    return n

presets = []

def add(cat, name, gate=None, filt=None, pan=None, grain=None, **vals):
    presets.append(dict(category=cat, name=name,
                        gate=gate or ONES[:], filt=filt or HALF[:], pan=pan or HALF[:],
                        grain=grain or ONES[:], values=vals))

# common building blocks -------------------------------------------------
def fx_delay(mix=None, fb=None, t=None, ping=None):
    return dict(delayOn=1, delayTime=t if t is not None else pick([2, 4, 4, 5, 3]),
                delayFb=fb if fb is not None else rnd(0.25, 0.6),
                delayPing=ping if ping is not None else pick([1, 1, 0]),
                delayMix=mix if mix is not None else rnd(0.15, 0.4))

def fx_reverb(mix=None, size=None):
    return dict(revOn=1, revSize=size if size is not None else rnd(0.4, 0.9),
                revDamp=rnd(0.3, 0.7), revMix=mix if mix is not None else rnd(0.1, 0.3))

def gate_vals(depth=1.0, length=None, smooth=None, rate=3):
    return dict(gateOn=1, gateDepth=depth,
                gateLen=length if length is not None else rnd(0.5, 0.9),
                gateSmooth=smooth if smooth is not None else rnd(1.0, 6.0), rate=rate)

def filt_vals(ftype=None, cutoff=None, reso=None, depth=None, glide=None):
    return dict(filtOn=1, filtType=ftype if ftype is not None else pick([0, 0, 0, 1, 2]),
                cutoff=cutoff if cutoff is not None else rnd(200, 1500, 10),
                reso=reso if reso is not None else rnd(0.2, 0.75),
                filtDepth=depth if depth is not None else rnd(2.0, 5.0, 0.5),
                filtGlide=glide if glide is not None else rnd(3, 40))

def grain_vals(**kw):
    v = dict(grainOn=1, grainSize=rnd(40, 200), grainDensity=rnd(8, 25), grainSpray=rnd(0.1, 0.4),
             grainPos=rnd(20, 200), grainSpread=rnd(0.3, 0.9), grainMix=rnd(0.4, 0.7))
    v.update(kw)
    return v

# ============================================================ 1. Basics (20)
C = "Basics"
add(C, fixed("Init"))
add(C, fixed("Simple Gate 1/16"), gate=bits(GATES[1]), **gate_vals(length=0.6, smooth=2))
add(C, fixed("Simple Gate 1/8"), gate=bits("1111111111111111"), **gate_vals(length=0.5, smooth=3, rate=1))
add(C, fixed("Simple Gate 1/32"), gate=bits(GATES[1]), **gate_vals(length=0.6, smooth=0.8, rate=5))
add(C, fixed("Triplet Gate"), gate=bits("1101101101101101"), **gate_vals(length=0.7, smooth=2, rate=4))
add(C, fixed("Soft Tremolo"), gate=bits(GATES[1]), **gate_vals(depth=0.6, length=0.5, smooth=25))
add(C, fixed("LP Sweep Up"), filt=shape("up"), **filt_vals(0, 300, 0.4, 4, 20))
add(C, fixed("LP Sweep Down"), filt=shape("down"), **filt_vals(0, 300, 0.4, 4, 20))
add(C, fixed("HP Rise"), filt=shape("up"), **filt_vals(2, 200, 0.3, 4, 30))
add(C, fixed("BP Wobble"), filt=shape("tri", period=4), **filt_vals(1, 700, 0.6, 3, 15))
add(C, fixed("Auto Pan 1/8"), pan=pan_pattern("alt"), panOn=1, panDepth=1, rate=1)
add(C, fixed("Auto Pan 1/16"), pan=pan_pattern("alt"), panOn=1, panDepth=0.8)
add(C, fixed("Gentle Drive"), drive=0.25, out=-1.5)
add(C, fixed("Tape Crunch"), drive=0.5, bits=12, out=-3)
add(C, fixed("8-Bit"), bits=8, downsample=4)
add(C, fixed("Echo 1/8D"), **fx_delay(0.35, 0.45, 4, 1))
add(C, fixed("Room"), **fx_reverb(0.25, 0.5))
add(C, fixed("Hall"), **fx_reverb(0.4, 0.9))
add(C, fixed("Grain Basic"), **grain_vals(grainSize=80, grainDensity=12, grainSpray=0.2, grainPos=50, grainMix=0.5))
add(C, fixed("Grain Pad"), **grain_vals(grainSize=250, grainDensity=20, grainSpray=0.6, grainPos=300,
                                        grainMix=0.6), **fx_reverb(0.3, 0.85))

# ============================================================ 2. Trance Gates (20)
C = "Trance Gates"
add(C, fixed("Trance Gate"), gate=bits("1011011010110101"),
    **gate_vals(1, 0.75, 3, 3), **fx_delay(0.25, 0.35, 4, 1), **fx_reverb(0.15, 0.6))
adj = ["Neon", "Euphoric", "Laser", "Midnight", "Rave", "Hyper", "Crystal", "Pulse", "Velvet", "Arena",
       "Night", "Strobe", "Solar", "Ultra", "Electric"]
noun = ["Gate", "Chopper", "Pumper", "Stab", "Rush", "Sequence", "Motion", "Lift", "Driver", "Anthem"]
for i in range(19):
    g = bits(GATES[(i * 3 + 2) % len(GATES)]) if i % 3 else gate_random(rnd(0.55, 0.8))
    if i % 5 == 4:
        g = gate_accent(g, 0.35)
    v = gate_vals(1, rnd(0.55, 0.9), rnd(1.5, 5), pick([3, 3, 3, 4, 5]))
    v.update(fx_delay(rnd(0.15, 0.35), rnd(0.25, 0.5), pick([2, 4, 4, 5]), 1))
    if R.random() < 0.7:
        v.update(fx_reverb(rnd(0.1, 0.25)))
    filt = None
    if R.random() < 0.35:
        filt = shape(pick(["up", "tri", "sine"]))
        v.update(filt_vals(0, rnd(600, 2500, 10), rnd(0.2, 0.5), rnd(1.5, 3, 0.5), 30))
    if R.random() < 0.3:
        v.update(swing=rnd(0.05, 0.2))
    add(C, name_from(adj, noun), gate=g, filt=filt, **v)

# ============================================================ 3. Filter Motion (20)
C = "Filter Motion"
add(C, fixed("Filter Walk"), filt=[0.1, 0.3, 0.6, 0.9, 0.2, 0.5, 0.8, 0.4, 0.1, 0.7, 0.3, 1.0, 0.5, 0.2, 0.9, 0.6],
    **filt_vals(0, 250, 0.65, 5, 15), drive=0.2)
adj = ["Acid", "Liquid", "Rubber", "Squelch", "Vowel", "Wah", "Resonant", "Moving", "Talking", "Sweeping",
       "Bubbling", "Analog", "Morph", "Formant", "Wobble"]
noun = ["Walk", "Steps", "Arp", "Sweep", "Stairs", "Ladder", "Bounce", "Shift", "Curve", "Wave"]
kinds = ["up", "down", "tri", "sine", "stairs", "square", "arp", "smooth", "random"]
for i in range(19):
    k = kinds[i % len(kinds)]
    if k == "arp":
        f = arp([0.0, 0.25, 0.5, 0.75, 1.0])
    elif k == "smooth":
        f = smooth_random()
    else:
        f = shape(k, period=pick([4, 8, 16]))
    v = filt_vals(pick([0, 0, 1, 2, 1]), rnd(150, 1200, 10), rnd(0.35, 0.85),
                  rnd(2.5, 5.5, 0.5) * pick([1, 1, 1, -1]), rnd(2, 60))
    v["rate"] = pick([1, 3, 3, 3, 4])
    if R.random() < 0.4:
        v["drive"] = rnd(0.1, 0.35)
    if R.random() < 0.35:
        v.update(gate_vals(rnd(0.5, 1.0), rnd(0.6, 0.95), rnd(2, 8)))
        g = bits(pick(GATES))
    else:
        g = None
    if R.random() < 0.4:
        v.update(fx_delay(rnd(0.1, 0.3)))
    add(C, name_from(adj, noun), gate=g, filt=f, **v)

# ============================================================ 4. Stutter & Chop (20)
C = "Stutter & Chop"
add(C, fixed("Lo-Fi Chop"), gate=bits("1110110110111110"),
    filt=[1, 0.4, 0.7, 0.2] * 4, **gate_vals(1, 0.8, 2, 3), **filt_vals(0, 600, 0.3, 4, 5),
    **fx_reverb(0.12, 0.4), drive=0.45, bits=8, downsample=6, out=-2)
adj = ["Glitch", "Machine", "Broken", "Rapid", "Shredded", "Micro", "Digital", "Choppy", "Stuttering",
       "Jittery", "Sliced", "Frantic", "Tight", "Snappy", "Gated"]
noun = ["Chop", "Stutter", "Slicer", "Cutter", "Roll", "Buzz", "Splice", "Edit", "Hack", "Tick"]
for i in range(19):
    g = gate_random(rnd(0.45, 0.75)) if i % 2 else bits(pick(GATES))
    v = gate_vals(1, rnd(0.25, 0.6), rnd(0.3, 1.5), pick([3, 4, 5, 5]))
    if R.random() < 0.4:
        v["length"] = pick([3, 5, 6, 7, 12])
    grain = None
    if R.random() < 0.45:   # grain stutter repeats
        grain = grain_pattern(pick(["fills", "every4", "random", "offbeat"]))
        v.update(grain_vals(grainSize=rnd(20, 70), grainDensity=rnd(25, 50), grainSpray=rnd(0.0, 0.1),
                            grainPos=rnd(0, 30), grainSpread=rnd(0.2, 0.6), grainMix=rnd(0.7, 1.0)))
    if R.random() < 0.35:
        v.update(panOn=1, panDepth=rnd(0.6, 1.0))
        pan = pan_pattern(pick(["alt", "random", "wide"]))
    else:
        pan = None
    if R.random() < 0.3:
        v.update(bits=rnd(6, 11, 1), downsample=rnd(1, 6, 1))
    add(C, name_from(adj, noun), gate=g, pan=pan, grain=grain, **v)

# ============================================================ 5. Stereo Motion (20)
C = "Stereo Motion"
add(C, fixed("Stutter Pan"), gate=bits("1101101111010111"), pan=[0, 1, 0, 1, 0.2, 0.8, 0.2, 0.8, 0, 1, 0, 1, 0.5, 0, 1, 0.5],
    **gate_vals(1, 0.5, 1, 5), panOn=1, panDepth=1)
adj = ["Orbit", "Spinning", "Wide", "Rotating", "Floating", "Panoramic", "Bouncing", "Swirling", "Spatial",
       "Drifting", "Circular", "Ping-Pong", "Dancing", "Tilted", "Hovering"]
noun = ["Pan", "Space", "Field", "Orbit", "Swing", "Stage", "Spin", "Mover", "Dimension", "Halo"]
for i in range(19):
    p = pan_pattern(["alt", "ping", "circle", "ramp", "wide", "random"][i % 6])
    v = dict(panOn=1, panDepth=rnd(0.6, 1.0), rate=pick([1, 2, 3, 3, 4]))
    g = None
    if R.random() < 0.45:
        g = bits(pick(GATES))
        v.update(gate_vals(rnd(0.4, 1.0), rnd(0.6, 0.95), rnd(2, 10), v["rate"]))
    if R.random() < 0.5:
        v.update(fx_delay(rnd(0.2, 0.4), rnd(0.3, 0.6), pick([2, 4, 5]), 1))
    if R.random() < 0.5:
        v.update(fx_reverb(rnd(0.15, 0.3)))
    grain = None
    if R.random() < 0.3:
        v.update(grain_vals(grainSpread=1.0, grainMix=rnd(0.3, 0.5)))
    add(C, name_from(adj, noun), gate=g, pan=p, grain=grain, **v)

# ============================================================ 6. Dub & Echo (20)
C = "Dub & Echo"
add(C, fixed("Dub Space"), gate=bits("1001001010010010"), filt=[0.8, 0.6, 0.4, 0.2] * 4,
    **gate_vals(0.85, 0.6, 6, 3), **filt_vals(1, 400, 0.5, 3, 40),
    **fx_delay(0.5, 0.65, 4, 1), **fx_reverb(0.3, 0.85), drive=0.1)
adj = ["Dub", "Tape", "Steppers", "Roots", "Echo", "Spring", "Studio", "Siren", "Heavy", "Smoky", "King",
       "Deep", "Shadow", "Riddim", "Version"]
noun = ["Echo", "Chamber", "Throw", "Siren", "Skank", "Dub", "Delay", "Space", "Tunnel", "Plate"]
for i in range(19):
    g = bits(pick(["1001001010010010", "0010001000100010", "1000100010001000", "0010000000100000",
                   "1010001010100010", "0001000100010001"]))
    g[0] = max(g[0], 1.0)
    v = gate_vals(rnd(0.7, 1.0), rnd(0.3, 0.7), rnd(3, 10), pick([1, 3, 3]))
    v.update(fx_delay(rnd(0.4, 0.7), rnd(0.55, 0.85), pick([2, 4, 4, 5, 6]), pick([1, 1, 0])))
    v.update(fx_reverb(rnd(0.2, 0.4), rnd(0.7, 0.95)))
    f = None
    if R.random() < 0.6:
        f = shape(pick(["down", "tri", "sine", "up"]), period=pick([8, 16]))
        v.update(filt_vals(pick([1, 2, 0]), rnd(300, 1200, 10), rnd(0.4, 0.7), rnd(2, 4, 0.5), rnd(20, 80)))
    grain = None
    if R.random() < 0.3:
        grain = grain_pattern(pick(["lasthalf", "every4", "ramp"]))
        v.update(grain_vals(grainSize=rnd(120, 300), grainDensity=rnd(6, 14), grainPos=rnd(200, 800),
                            grainReverse=rnd(0.2, 0.6), grainMix=rnd(0.3, 0.5)))
    if R.random() < 0.4:
        v["drive"] = rnd(0.1, 0.3)
    add(C, name_from(adj, noun), gate=g, filt=f, grain=grain, **v)

# ============================================================ 7. Lo-Fi & Crush (20)
C = "Lo-Fi & Crush"
adj = ["Dusty", "Cassette", "Vinyl", "Crushed", "Retro", "Gameboy", "Worn", "Broken", "Sampler", "Old",
       "Gritty", "Bitten", "Warped", "Faded", "Rusty"]
noun = ["Crush", "Tape", "Radio", "Sampler", "Chip", "Dust", "Grit", "Memory", "Console", "Lofi"]
for i in range(20):
    v = dict(drive=rnd(0.2, 0.7), bits=rnd(4, 12, 1), downsample=rnd(1, 12, 1))
    v["out"] = round(-1.0 - v["drive"] * 4, 1)
    f = None
    if R.random() < 0.7:
        f = shape(pick(["tri", "sine", "down", "random"]), period=pick([8, 16]))
        v.update(filt_vals(0, rnd(800, 3500, 10), rnd(0.1, 0.4), rnd(1, 3, 0.5), rnd(20, 80)))
    g = None
    if R.random() < 0.5:
        g = bits(pick(GATES))
        v.update(gate_vals(rnd(0.5, 1.0), rnd(0.5, 0.9), rnd(2, 8)))
    if R.random() < 0.4:
        v.update(fx_reverb(rnd(0.1, 0.25), rnd(0.3, 0.6)))
    grain = None
    if R.random() < 0.3:
        v.update(grain_vals(grainJitter=rnd(0.1, 0.5), grainSize=rnd(60, 150), grainMix=rnd(0.3, 0.5)))
    add(C, name_from(adj, noun), gate=g, filt=f, grain=grain, **v)

# ============================================================ 8. Granular Clouds (20)
C = "Granular Clouds"
adj = ["Ambient", "Misty", "Ethereal", "Frozen", "Celestial", "Dreamy", "Hazy", "Nebula", "Silk", "Glacial",
       "Floating", "Soft", "Endless", "Distant", "Aurora"]
noun = ["Cloud", "Haze", "Fog", "Drift", "Texture", "Veil", "Bloom", "Mist", "Ocean", "Choir"]
for i in range(20):
    v = grain_vals(grainSize=rnd(150, 500), grainDensity=rnd(10, 40), grainSpray=rnd(0.4, 1.0),
                   grainPos=rnd(100, 1500), grainJitter=rnd(0, 0.4), grainReverse=rnd(0, 0.5),
                   grainSpread=rnd(0.6, 1.0), grainMix=rnd(0.5, 0.85), grainPitch=pick([0, 0, 0, 12, -12, 7]))
    v.update(fx_reverb(rnd(0.25, 0.5), rnd(0.75, 0.98)))
    if R.random() < 0.4:
        v.update(fx_delay(rnd(0.15, 0.3), rnd(0.4, 0.7), pick([4, 5, 6, 7])))
    f = None
    if R.random() < 0.4:
        f = smooth_random(0.3, 0.8)
        v.update(filt_vals(0, rnd(1500, 5000, 10), rnd(0.1, 0.3), rnd(1, 2, 0.5), rnd(100, 200)))
    grain = None
    if R.random() < 0.35:
        grain = shape(pick(["sine", "tri"]), 0.4, 1.0)
    add(C, name_from(adj, noun), filt=f, grain=grain, **v)

# ============================================================ 9. Granular Glitch (20)
C = "Granular Glitch"
adj = ["Particle", "Scatter", "Fractured", "Quantum", "Shattered", "Pixel", "Spliced", "Granular", "Erratic",
       "Atomic", "Crackling", "Swarm", "Splinter", "Binary", "Chaotic"]
noun = ["Glitch", "Grains", "Swarm", "Debris", "Burst", "Spray", "Shards", "Scatter", "Pieces", "Static"]
for i in range(20):
    grain = grain_pattern(["random", "alt", "offbeat", "fills", "every4", "lasthalf", "all"][i % 7])
    v = grain_vals(grainSize=rnd(10, 80), grainDensity=rnd(15, 60), grainSpray=rnd(0.1, 0.8),
                   grainPos=rnd(0, 400), grainJitter=rnd(0, 7), grainReverse=rnd(0.2, 0.8),
                   grainSpread=rnd(0.5, 1.0), grainMix=rnd(0.7, 1.0),
                   grainPitch=pick([0, 0, 12, -12, 7, 5, -5, 24]))
    v["rate"] = pick([3, 3, 4, 5])
    g = None
    if R.random() < 0.5:
        g = gate_random(rnd(0.5, 0.8))
        v.update(gate_vals(rnd(0.6, 1.0), rnd(0.4, 0.8), rnd(0.5, 3), v["rate"]))
    if R.random() < 0.35:
        v.update(bits=rnd(6, 12, 1))
    if R.random() < 0.4:
        v.update(fx_delay(rnd(0.15, 0.3), rnd(0.2, 0.5), pick([0, 1, 2])))
    if R.random() < 0.3:
        pan = pan_pattern("random")
        v.update(panOn=1, panDepth=rnd(0.5, 1.0))
    else:
        pan = None
    add(C, name_from(adj, noun), gate=g, pan=pan, grain=grain, **v)

# ============================================================ 10. Pitch Grains (20)
C = "Pitch Grains"
named = [("Octave Up Shimmer", 12), ("Octave Down Sub", -12), ("Fifth Above", 7), ("Fourth Below", -5),
         ("Two Octaves Up", 24), ("Two Octaves Down", -24), ("Minor Third", 3), ("Major Third", 4),
         ("Fifth Below", -7), ("Octave Plus Fifth", 19)]
for nm, st in named:
    v = grain_vals(grainPitch=st, grainSize=rnd(60, 200), grainDensity=rnd(15, 35), grainSpray=rnd(0.05, 0.4),
                   grainPos=rnd(10, 150), grainJitter=rnd(0, 0.15), grainSpread=rnd(0.4, 0.9),
                   grainMix=rnd(0.35, 0.6))
    if st > 0:
        v.update(fx_reverb(rnd(0.2, 0.4), rnd(0.7, 0.95)))
    add(C, fixed(nm), **v)
adj = ["Shimmer", "Harmonic", "Detuned", "Choral", "Angelic", "Sub", "Chromatic", "Prism", "Octave", "Crystal",
       "Organ", "Glass", "Bell", "Ghost", "Rising"]
noun = ["Grains", "Harmony", "Choir", "Ladder", "Shimmer", "Chord", "Pitch", "Bells", "Steps", "Voices"]
for i in range(10):
    grain = grain_pattern(pick(["all", "alt", "every4", "ramp", "lasthalf"]))
    v = grain_vals(grainPitch=pick([12, -12, 7, -5, 5, 24, -24, 3, -9, 10]), grainSize=rnd(40, 250),
                   grainDensity=rnd(10, 40), grainSpray=rnd(0.1, 0.6), grainPos=rnd(20, 500),
                   grainJitter=rnd(0, 0.6), grainReverse=rnd(0, 0.3), grainSpread=rnd(0.5, 1.0),
                   grainMix=rnd(0.4, 0.75))
    if R.random() < 0.5:
        v.update(fx_delay(rnd(0.15, 0.35), rnd(0.3, 0.6)))
    if R.random() < 0.6:
        v.update(fx_reverb(rnd(0.15, 0.35)))
    g = None
    if R.random() < 0.4:
        g = bits(pick(GATES))
        v.update(gate_vals(rnd(0.5, 0.9), rnd(0.6, 0.95), rnd(2, 8)))
    add(C, name_from(adj, noun), gate=g, grain=grain, **v)

# ------------------------------------------------------------------ checks + output
assert len(presets) == 200, len(presets)

# Loudness matching: tools/levels.json holds the RMS and peak each preset produced in the offline test
# (saw + noise input, RMS ~0.17) *before* this correction. Pull every preset part of the way
# towards a common level so browsing does not jump in volume; rhythmic gaps stay audible.
LEVELS = Path(__file__).resolve().parent / "levels.json"
if LEVELS.exists():
    import json
    measured = json.loads(LEVELS.read_text())
    for i, p in enumerate(presets):
        m = measured.get(str(i))
        if not m or p["name"] == "Init":
            continue
        corr = 0.6 * 20.0 * math.log10(0.15 / m["rms"])
        corr = min(corr, 20.0 * math.log10(0.7 / m["peak"]))   # keep test peaks below ~ -3 dBFS
        corr = clamp(corr, -6.0, 9.0)
        if abs(corr) >= 0.5:
            p["values"]["out"] = round(p["values"].get("out", 0.0) + corr, 1)

RANGES = {
    "rate": (0, 5), "length": (1, 16), "swing": (0, 0.5),
    "gateOn": (0, 1), "gateDepth": (0, 1), "gateLen": (0.05, 1), "gateSmooth": (0.2, 50),
    "filtOn": (0, 1), "filtType": (0, 2), "cutoff": (20, 20000), "reso": (0, 1), "filtDepth": (-6, 6),
    "filtGlide": (0.5, 200), "panOn": (0, 1), "panDepth": (0, 1),
    "grainOn": (0, 1), "grainSize": (10, 500), "grainDensity": (1, 60), "grainPitch": (-24, 24),
    "grainJitter": (0, 12), "grainSpray": (0, 1), "grainPos": (0, 2000), "grainReverse": (0, 1),
    "grainSpread": (0, 1), "grainFreeze": (0, 1), "grainMix": (0, 1),
    "drive": (0, 1), "bits": (2, 16), "downsample": (1, 32),
    "delayOn": (0, 1), "delayTime": (0, 7), "delayFb": (0, 0.95), "delayPing": (0, 1), "delayMix": (0, 1),
    "revOn": (0, 1), "revSize": (0, 1), "revDamp": (0, 1), "revMix": (0, 1),
    "mix": (0, 1), "out": (-24, 12),
}

# ------------------------------------------------------------------ per-lane clock
# The sequencer used to have one global step rate ("rate", old index list) and pattern length
# ("length"). Since 1.2 every lane has its own; presets written with the global keys are expanded
# here. A separate RNG adds a few polymetric variations without disturbing the main sequence.
LANES = ["gate", "filt", "pan", "grain"]
OLD_RATE_TO_NEW = [4, 7, 8, 10, 11, 12]          # 1/4 1/8 1/8T 1/16 1/16T 1/32 -> new list index
R2 = random.Random(1202)
POLY = {
    "Filter Motion":   [("filt", "Steps", [12, 6, 5, 7]), ("filt", "Rate", [7, 8])],
    "Granular Glitch": [("grain", "Steps", [12, 7, 5, 6]), ("grain", "Rate", [11, 12])],
    "Stutter & Chop":  [("grain", "Steps", [3, 5, 7])],
    "Stereo Motion":   [("pan", "Steps", [12, 6, 3]), ("pan", "Rate", [7, 9])],
}
for p in presets:
    v = p["values"]
    rate = v.pop("rate", None)
    length = v.pop("length", None)
    for lane in LANES:
        if rate is not None:
            v.setdefault(lane + "Rate", OLD_RATE_TO_NEW[int(rate)])
        if length is not None:
            v.setdefault(lane + "Steps", length)
    for lane, kind, options in POLY.get(p["category"], []):
        if R2.random() < 0.35:
            v[lane + kind] = R2.choice(options)

for lane in LANES:
    RANGES[lane + "Rate"] = (0, 14)
    RANGES[lane + "Steps"] = (1, 16)


def cfloat(v):
    s = f"{float(v):.4f}".rstrip("0").rstrip(".")
    if "." not in s:
        s += ".0"
    return s + "f"

def arr(a):
    assert len(a) == N
    return "{ " + ", ".join(cfloat(clamp(x, 0, 1)) for x in a) + " }"

def cstr(s):
    return '"' + s.replace('"', '\\"') + '"'

lines = ["// Generated by tools/gen_presets.py – do not edit by hand.", "#pragma once", "",
         "namespace pf", "{",
         "    struct PresetValue { const char* id; float value; };", "",
         "    struct FactoryPreset", "    {",
         "        const char* category;", "        const char* name;",
         "        float gate[16], filt[16], pan[16], grain[16];",
         "        const PresetValue* values;", "        int numValues;", "    };", ""]

for i, p in enumerate(presets):
    vals = []
    for k, v in p["values"].items():
        lo, hi = RANGES[k]
        vals.append((k, clamp(v, lo, hi)))
    p["_vals"] = vals
    if vals:
        lines.append(f"    static const PresetValue presetValues{i}[] = {{ " +
                     ", ".join(f"{{ {cstr(k)}, {cfloat(v)} }}" for k, v in vals) + " };")
lines.append("")
lines.append(f"    constexpr int kNumFactoryPresets = {len(presets)};")
lines.append("")
lines.append("    static const FactoryPreset factoryPresets[kNumFactoryPresets] =")
lines.append("    {")
for i, p in enumerate(presets):
    vref = f"presetValues{i}, {len(p['_vals'])}" if p["_vals"] else "nullptr, 0"
    lines.append(f"        {{ {cstr(p['category'])}, {cstr(p['name'])},\n"
                 f"          {arr(p['gate'])},\n          {arr(p['filt'])},\n"
                 f"          {arr(p['pan'])},\n          {arr(p['grain'])},\n          {vref} }},")
lines.append("    };")
lines.append("}")
lines.append("")

out = Path(__file__).resolve().parent.parent / "Source" / "FactoryPresets.h"
out.write_text("\n".join(lines))

cats = {}
for p in presets:
    cats.setdefault(p["category"], 0)
    cats[p["category"]] += 1
print(f"wrote {out} with {len(presets)} presets")
for c, n in cats.items():
    print(f"  {c:18s} {n}")
