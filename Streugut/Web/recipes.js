// Rezepte fuer Presets und Zufall. Wird im Browser, im Plugin-Fenster und vom Bank-Werkzeug benutzt.
const Recipes = (() => {
  let P = [], IDX = {};
  const setup = params => { P = params; IDX = {}; params.forEach((p, i) => IDX[p.id] = i); };

  const toNorm = (i, v) => {
    const p = P[i]; v = Math.min(p.max, Math.max(p.min, v));
    if (p.k === 1) return Math.log(v / p.min) / Math.log(p.max / p.min);
    if (p.k === 2) return Math.sqrt(v / p.max);
    if (p.k === 3) return Math.cbrt(v / p.max) * .5 + .5;
    return (v - p.min) / (p.max - p.min);
  };
  const toValue = (i, n) => {
    const p = P[i];
    if (p.k === 1) return p.min * Math.pow(p.max / p.min, n);
    if (p.k === 2) return p.max * n * n;
    if (p.k === 3) { const b = n * 2 - 1; return p.max * b * b * b; }
    const v = p.min + (p.max - p.min) * n; return p.k >= 4 ? Math.round(v) : v;
  };

  // Zufall mit Startwert, damit die Werksbank immer gleich herauskommt
  const rng = seed => {
    let s = seed >>> 0 || 1;
    const u = () => { s = s + 0x6D2B79F5 >>> 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
    const r = { u, R: (a, b) => a + (b - a) * u(), X: (a, b) => a * Math.pow(b / a, u()), pick: a => a[Math.floor(u() * a.length)], ch: p => u() < p, sign: () => u() < .5 ? -1 : 1 };
    r.I = (a, b) => Math.floor(r.R(a, b + 1)); return r;
  };

  // Quellen in Gruppen (Reihenfolge wie Sources.h) und Versatz bis zur notierten Tonhoehe
  const G = n => [0, 1, 2, 3].map(i => n * 4 + i);
  const STR = G(0), CHO = G(1), BEL = G(2), PIA = G(3), EKY = G(4), PLU = G(5), MAL = G(6), ORG = G(7), WIN = G(8), BRA = G(9), SPE = G(10), ANA = G(11), DIG = G(12), NAT = G(13), CRE = G(14), MAC = G(15), DRU = G(16), TAP = G(17);
  const OCT = [12,12,12,24, 0,0,24,0, -12,0,0,24, 12,12,12,-12, 0,0,0,12, 12,0,12,12, 12,0,0,-12, 12,12,12,12, 0,0,12,12, 12,12,12,24, 12,24,12,12, 12,12,24,12, 12,24,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 12,0,12,0];
  const PITCHED = [...STR, ...CHO, ...ORG, ...WIN, ...BRA, 44, 45, 47, 48, 51, 68, 25, 8, 9];
  // Einschwinger liegen an bekannten Stellen
  const ONSET = { bells: [0, .333, .667], piano: [0, .25, .5, .75], pluck: [0, .125, .25, .375, .5], mallet: [0, .0833, .1667, .25, .333, .5] };
  const onsets = s => { const g = s >> 2; return g === 2 ? (s === 9 ? [0, .5] : s === 11 ? [0] : ONSET.bells) : g === 3 || g === 4 ? [0, .25, .5] : g === 5 ? ONSET.pluck : ONSET.mallet; };
  // Halbton der jeweiligen Stelle, damit der Grundton stimmt
  const strike = (r, s) => { const g = s >> 2; const k = g === 2 || g === 3 || g === 4 ? (r.ch(.75) ? 0 : 1) : 0, o = onsets(s); return { pos: o[Math.min(k, o.length - 1)] + .001, up: k && (g === 3 || g === 4) ? -12 : k && s === 8 ? -12 : 0 }; };

  const TGT = { off: 0, pos: 1, spray: 2, size: 3, dens: 4, pitch: 5, pspray: 6, pan: 7, cut: 8, res: 9, lev: 10 };
  const lfo = (o, n, tgt, shape, rate, amt, div) => { o['l' + n + 'tgt'] = tgt; o['l' + n + 'shape'] = shape; o['l' + n + 'rate'] = rate; o['l' + n + 'amt'] = amt; o['l' + n + 'sync'] = div == null ? 0 : 1; if (div != null) o['l' + n + 'div'] = div; };
  const DIV = { bar4: 0, bar2: 1, bar: 2, d2: 3, d4d: 5, d4: 6, d4t: 7, d8d: 8, d8: 9, d8t: 10, d16d: 11, d16: 12, d16t: 13, d32: 14, d32t: 15, d64: 16 };
  const space = (o, r, wet, delay) => { o.rmix = r.R(wet * .6, Math.min(1, wet * 1.3)); o.rsize = r.R(.45, .95); o.rtone = r.R(.3, .85); o.dmix = r.ch(.7) ? r.R(0, delay) : 0; o.dfb = r.R(.2, .7); o.ddiv = r.pick([6, 8, 8, 9, 10, 5]); o.dtone = r.R(.3, .8); };

  const pad = (r, pool, o = {}) => {
    const s = r.pick(pool), v = { smp: s, pos: r.R(.05, .9), spray: r.X(.01, .25), density: r.X(14, 70), size: r.X(140, 700), scan: r.ch(.6) ? r.R(-.35, .35) : 0, shape: r.R(.7, 1), tune: OCT[s] - (r.ch(.35) ? 12 : 0), a1: r.X(250, 2600), d1: r.X(500, 4000), s1: r.R(.65, 1), r1: r.X(900, 6000), panspray: r.R(.4, 1), lspray: r.R(.1, .5), jitter: r.R(.2, .8),
      ftype: r.pick([0, 0, 1, 1, 2]), cutoff: r.X(900, 9000), reso: r.R(0, .4), fenv: r.R(-.1, .35), a2: r.X(300, 4000), d2: r.X(600, 6000), s2: r.R(.2, .8), chorus: r.ch(.6) ? r.R(.2, .8) : 0, ospray: r.ch(.35) ? r.R(.05, .35) : 0, pspray: r.ch(.4) ? r.R(.03, .15) : 0, sub: r.ch(.3) ? r.R(.03, .2) : 0 };
    if (v.ftype === 2) { v.cutoff = r.X(500, 2500); v.reso = r.R(0, .25); }
    lfo(v, 1, r.pick([TGT.pos, TGT.pos, TGT.cut, TGT.size]), r.pick([0, 1, 5]), r.X(.03, .4), r.R(.08, .4) * r.sign());
    if (r.ch(.7)) lfo(v, 2, r.pick([TGT.cut, TGT.pan, TGT.spray, TGT.lev]), r.pick([0, 1, 5]), r.X(.05, 1.2), r.R(.08, .35) * r.sign());
    if (r.ch(.35)) lfo(v, 3, TGT.pitch, 0, r.R(4, 6), r.R(.06, .13));
    space(v, r, .55, .3); return Object.assign(v, o);
  };
  // Anschlag: Lesekopf laeuft mit, dadurch klingt die Quelle dekonstruiert, aber erkennbar
  const struck = (r, pool, o = {}) => {
    const s = r.pick(pool), k = strike(r, s), v = { smp: s, pos: k.pos, spray: r.ch(.6) ? r.X(.0004, .004) : r.X(.004, .03), density: r.X(35, 110), size: r.X(35, 140), scan: r.pick([1, 1, .5, .3, .75]) * r.R(.8, 1.1), shape: r.R(.6, 1), tune: OCT[s] + k.up, a1: r.X(1, 6), d1: r.X(600, 3500), s1: r.ch(.6) ? 0 : r.R(.05, .4), r1: r.X(150, 1500), vel: r.R(.4, .9), panspray: r.R(.1, .7), lspray: r.R(0, .3), jitter: r.R(0, .4),
      ftype: r.pick([0, 0, 1]), cutoff: r.X(1200, 9000), reso: r.R(0, .35), fenv: r.R(0, .5), a2: 1, d2: r.X(100, 1200), s2: r.R(0, .3), fkey: r.R(.2, .7), chorus: r.ch(.4) ? r.R(.15, .6) : 0, ospray: r.ch(.25) ? r.R(.05, .3) : 0 };
    if (r.ch(.45)) lfo(v, 1, r.pick([TGT.cut, TGT.pan, TGT.lev]), r.pick([0, 1]), r.X(.2, 6), r.R(.08, .3));
    space(v, r, .4, .35); return Object.assign(v, o);
  };
  const wild = (r, pool, o = {}) => {
    const s = r.pick(pool), v = { smp: s, pos: r.R(0, .95), spray: r.X(.03, .9), density: r.X(4, 90), size: r.X(30, 900), scan: r.R(-1, 1), shape: r.R(.3, 1), skew: r.R(-.8, .8), tune: r.pick([0, 0, 12, -12, 7, -5, 5]), pspray: r.ch(.5) ? r.X(.1, 12) : 0, ospray: r.ch(.4) ? r.R(.1, .6) : 0, reverse: r.ch(.6) ? r.R(.1, 1) : 0, panspray: r.R(.6, 1), lspray: r.R(.2, .9), jitter: r.R(.3, 1),
      a1: r.X(20, 2500), d1: r.X(500, 5000), s1: r.R(.5, 1), r1: r.X(700, 7000), ftype: r.pick([0, 1, 2, 3, 4]), cutoff: r.X(600, 9000), reso: r.R(0, .5), fenv: r.R(-.3, .4), a2: r.X(50, 4000), d2: r.X(300, 5000), s2: r.R(0, .8), e2tgt: r.pick([0, 0, 1, 2, 3, 4]), e2amt: r.R(-.5, .5) };
    if (v.ftype === 3) v.cutoff = r.X(120, 900); if (v.ftype === 2) v.cutoff = r.X(400, 3000);
    lfo(v, 1, r.pick([1, 1, 3, 4, 8]), r.pick([0, 1, 4, 5]), r.X(.03, 3), r.R(.1, .7) * r.sign()); lfo(v, 2, r.pick([2, 3, 4, 7, 8, 9]), r.pick([0, 1, 2, 5]), r.X(.05, 6), r.R(.1, .5) * r.sign());
    if (r.ch(.4)) lfo(v, 3, r.pick([6, 10, 7]), r.pick([0, 3, 4, 5]), r.X(.1, 9), r.R(.1, .5));
    space(v, r, .6, .4); return Object.assign(v, o);
  };
  const arp = (r, v) => Object.assign(v, { arp: 1, arpmode: r.pick([0, 0, 1, 2, 2, 3, 4]), arpdiv: r.pick([9, 12, 12, 12, 10, 13, 8]), arpoct: r.pick([1, 2, 2, 3]), arpgate: r.R(.25, .95), arpswing: r.ch(.3) ? r.R(.1, .6) : 0, arpprob: r.ch(.3) ? r.R(.7, .95) : 1, dmix: r.R(.1, .45), ddiv: r.pick([8, 8, 6, 9]), dfb: r.R(.3, .7) });

  const CATS = [
    { name: 'Pads', a: 'Soft Slow Pale Velvet Silver Distant Woven Hazy Tidal Amber Quiet Drifting Folded Milk Northern Feather Open Dusky Lunar Gentle', n: 'Snowfield Veil Horizon Blanket Harbor Morning Lagoon Canopy Halo Meadow Cloudbank Breath Shoreline Linen Aurora Plateau', make: r => pad(r, [0, 1, 2, 4, 5, 7, 28, 30, 36, 37, 44, 45, 68, 32]) },
    { name: 'Drones', a: 'Endless Buried Iron Black Static Deep Hollow Frozen Heavy Ancient Slow Grey Submerged Magnetic Solemn Rusted Humming Lost Vast Dim', n: 'Tunnel Monolith Glacier Engine Cavern Bedrock Furnace Pylon Abyss Quarry Ballast Reactor Undertow Hull Substation Basin', make: r => pad(r, [3, 6, 11, 29, 30, 41, 44, 48, 49, 51, 60, 68, 70, 59, 9], { a1: r.X(900, 5000), r1: r.X(3000, 12000), size: r.X(500, 3500), density: r.X(4, 22), sub: r.R(.05, .35), cutoff: r.X(300, 3500), scan: r.R(-.15, .15), s1: 1 }) },
    { name: 'Strings', a: 'Bowed Rosin Cold Silk Torn Tender Autumn Cinema Nordic Paper Gliding Frayed Chamber Bright Sighing Solo Swelling Dark Wooden Golden', n: 'Ensemble Cellos Violas Legato Section Quartet Harmonics Tremor Adagio Overture Strands Bridge Glissando Nocturne Sustain Elegy', make: r => pad(r, [0, 0, 1, 1, 2, 3], { a1: r.X(60, 1200), r1: r.X(300, 2200), spray: r.X(.005, .08), size: r.X(90, 350), density: r.X(30, 90), tune: undefined }) },
    { name: 'Choirs', a: 'Sacred Whispered Broken Angel Lonely Frosted Children Monastic Glass Vapor Sleeping Winter Floating Alien Chanting Pure Faded Humming Mirror Midnight', n: 'Vespers Voices Chapel Psalm Congregation Canticle Requiem Oratory Vowels Hymnal Nave Murmur Echoes Cloister Litany Ghosts', make: r => pad(r, [4, 4, 5, 5, 6, 7, 41], { a1: r.X(60, 1600), spray: r.X(.01, .12), size: r.X(90, 400), density: r.X(25, 80) }) },
    { name: 'Keys', a: 'Dusty Felted Cracked Warm Cassette Blurred Late Wistful Cloudy Worn Mellow Sunday Tiny Crystal Lazy Sunken Smoky Paper Attic Shy', n: 'Piano Rhodes Upright Tines Ivories Parlor Wurli Clavier Stage Chords Hammers Etude Lounge Sonata Pedals Notes', make: r => struck(r, [12, 12, 13, 13, 14, 16, 16, 17, 17, 18, 19]) },
    { name: 'Plucks', a: 'Snapped Bright Tight Bamboo Wired Rubber Copper Dry Sparkling Nimble Knotted Quick Sandy Lucid Sharp Bouncing Ripe Brisk Tangled Crisp', n: 'Harp Koto Strings Zither Pluck Twang Thorn Lute Spark Seeds Fingers Thread Needle Pebble Thumb Twig', make: r => struck(r, [20, 21, 21, 22, 22, 23, 24, 26, 19], { d1: r.X(180, 1100), s1: 0, r1: r.X(120, 900) }) },
    { name: 'Bells', a: 'Frozen Tiny Bronze Winter Holy Shattered Crystal Moonlit Singing Icy Distant Sleeping Temple Golden Haunted Falling Starry Clear Porcelain Swinging', n: 'Bells Chimes Carillon Glass Icicles Gong Gamelan Tower Celesta Music Box|Icebox Vibes Toll Bowls Prism Glimmer', make: r => struck(r, [8, 8, 9, 10, 10, 11, 25, 26, 27, 27, 18], { d1: r.X(1200, 6000), r1: r.X(700, 5000), rmix: r.R(.35, .75) }) },
    { name: 'Leads', a: 'Screaming Liquid Neon Lonely Solar Sliding Hot Piercing Electric Sweet Feral Rubber Whistling Laser Proud Nasal Burning Curved Silver Restless', n: 'Lead Solo Siren Serpent Reed Whistle Voice Arrow Comet Ribbon Beam Horn Wire Falcon Spirit Flare', make: r => pad(r, [32, 33, 34, 36, 38, 44, 45, 47, 1, 4, 51], { a1: r.X(3, 80), r1: r.X(100, 700), size: r.X(40, 140), density: r.X(50, 130), spray: r.X(.002, .03), glide: r.ch(.6) ? r.R(40, 250) : 0, cutoff: r.X(2200, 12000), panspray: r.R(.05, .5), ospray: 0, pspray: 0, drive: r.ch(.5) ? r.R(.1, .5) : 0, tune: undefined, rmix: r.R(.15, .45), dmix: r.R(.05, .35) }) },
    { name: 'Basses', a: 'Fat Muddy Concrete Sub Growling Round Filthy Rolling Elastic Low Black Punchy Grinding Hollow Tarmac Thick Wobbling Rumbling Short Diesel', n: 'Bass Floor Weight Anchor Boulder Piston Hammer Ground Trunk Root Tremor Boots Ditch Gravel Load Axle', make: r => { const v = pad(r, [3, 39, 39, 44, 45, 46, 49, 49, 47, 60, 6], { a1: r.X(1, 25), d1: r.X(200, 1500), s1: r.R(.2, .9), r1: r.X(60, 350), size: r.X(50, 160), density: r.X(45, 110), spray: r.X(.001, .04), scan: r.ch(.5) ? r.R(-.3, .3) : 0, cutoff: r.X(180, 1800), ftype: r.pick([0, 1, 1]), reso: r.R(.05, .55), fdrive: r.ch(.6) ? r.R(.1, .6) : 0, fenv: r.R(.1, .6), a2: r.X(1, 20), d2: r.X(80, 700), s2: r.R(0, .4), sub: r.R(.15, .6), suboct: 1, panspray: r.R(0, .3), ospray: 0, pspray: 0, rmix: r.R(0, .2), dmix: r.ch(.3) ? r.R(.05, .2) : 0, drive: r.ch(.5) ? r.R(.1, .5) : 0, l3amt: 0 }); v.tune = OCT[v.smp] - 12; return v; } },
    { name: 'Arps', a: 'Running Clicking Neon Cascading Busy Spinning Morning Zigzag Digital Dancing Skipping Hypnotic Climbing Orbital Pulsing Endless Ticking Winding Glassy Rapid', n: 'Staircase Sequence Orbit Ladder Fountain Carousel Lattice Helix Circuit Ripples Spokes Pattern Chain Motor Lights Relay', make: r => arp(r, r.ch(.75) ? struck(r, [8, 12, 15, 16, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27], { d1: r.X(150, 1500), s1: r.R(0, .3), r1: r.X(80, 900) }) : pad(r, [4, 32, 34, 38, 44, 45, 47, 51], { a1: r.X(1, 15), d1: r.X(100, 600), s1: r.R(.1, .6), r1: r.X(80, 600), size: r.X(40, 120), density: r.X(50, 110), fenv: r.R(.2, .6), a2: 1, d2: r.X(80, 500), s2: .1, cutoff: r.X(700, 5000) })) },
    { name: 'Rhythmic', a: 'Chopped Stuttering Broken Marching Swung Gated Mechanical Jumping Loose Galloping Factory Syncopated Hammered Bouncing Wired Jagged Steady Shuffled Loaded Cut', n: 'Pulse Breaks Gate Loop Engine Groove Conveyor Tracks Steps Ratchet Shuffle Drill Tape Machine Tick Convoy', make: r => { const g = r.pick([9, 12, 12, 12, 10, 13, 14, 11]), drum = r.ch(.5), v = wild(r, drum ? [64, 64, 65, 66, 67, 60, 63] : [0, 2, 5, 28, 40, 42, 44, 46, 48, 50, 53, 68, 70]); Object.assign(v, { gsync: 1, gdiv: g, size: [0,0,0,0,0,0,0,0,300,230,160,170,130,95,75][g] * r.R(.4, 1.8), shape: r.R(.1, .6), skew: r.R(-.95, -.3), a1: r.X(1, 10), s1: r.R(.8, 1), r1: r.X(100, 900), scan: r.pick([0, 0, .25, .5, 1]), spray: r.ch(.5) ? r.R(.2, 1) : r.X(.005, .05), pspray: r.ch(.25) ? r.pick([5, 7, 12]) : 0, tune: drum ? r.pick([0, 0, -5, 5, 12, -12]) : OCT[v.smp], ftype: r.pick([0, 0, 1, 2, 3]), rmix: r.R(.05, .4), e2tgt: 0 }); if (v.ftype === 3) v.cutoff = r.X(80, 500); else if (v.ftype < 2) v.cutoff = r.X(1500, 12000); lfo(v, 1, r.pick([1, 1, 8]), r.pick([2, 3, 4, 4, 0]), 1, r.R(.2, .9) * r.sign(), r.pick([12, 9, 6, 2, 1])); lfo(v, 2, r.pick([8, 7, 3, 10]), r.pick([0, 2, 3, 4]), 1, r.R(.15, .5) * r.sign(), r.pick([6, 9, 8, 3, 2])); return v; } },
    { name: 'Textures', a: 'Sandy Crumbling Woolen Electric Moss Porous Rough Flickering Powder Splintered Oily Dry Bubbling Scattered Fuzzy Crawling Mineral Wet Dense Loose', n: 'Gravel Dust Fabric Swarm Lichen Foam Grit Static Granules Pollen Shingle Bark Ash Frost Crumbs Sediment', make: r => wild(r, [50, 52, 55, 57, 65, 67, 69, 71, 71, 43, 48, 70, 7]) },
    { name: 'Soundscapes', a: 'Abandoned Infinite Sunken Twilight Foggy Remote Forgotten Arctic Violet Weightless Silent Polar Fading Unknown Radiant Empty Wandering Celestial Desert Misty', n: 'Observatory Valley Station Coastline Orbit Ruins Tundra Lighthouse Corridor Island Atmosphere Ravine Archive Crater Fjord Airfield', make: r => wild(r, [0, 5, 6, 7, 10, 11, 28, 32, 33, 41, 53, 54, 56, 59, 61, 62, 68], { a1: r.X(500, 5000), r1: r.X(3000, 12000), size: r.X(250, 2500), density: r.X(5, 35), scan: r.R(-.4, .4), shape: 1, ftype: r.pick([0, 0, 1]), cutoff: r.X(1200, 9000), rmix: r.R(.5, .95), rsize: r.R(.7, 1), pspray: r.ch(.4) ? r.pick([.1, 7, 12]) : 0 }) },
    { name: 'Nature', a: 'Rainy Mossy Stormy Dawn Swampy Autumn Muddy Tropical Coastal Alpine Buzzing Leafy Wild Riverside Summer Snowy Rustling Midnight Flooded Smoldering', n: 'Forest Marsh Shore Thicket Creek Campfire Canopy Pond Hollow Reef Storm Aviary Grove Delta Clearing Burrow', make: r => wild(r, [52, 53, 54, 55, 56, 56, 57, 58, 59, 59, 33], { size: r.X(120, 1500), density: r.X(6, 45), scan: r.R(-.6, 1), shape: r.R(.7, 1), pspray: r.ch(.4) ? r.X(.2, 7) : 0, tune: r.pick([0, 0, 0, -12, -7, -5, 5]), ftype: r.pick([0, 0, 3, 4]) }) },
    { name: 'Glitch', a: 'Corrupt Skipping Frantic Binary Overloaded Faulty Jittery Pixel Crashed Unstable Random Scrambled Twitchy Voltage Null Damaged Spliced Hyper Nervous Fractured', n: 'Buffer Modem Kernel Packet Relay Sector Error Protocol Robot Circuit Bitstream Terminal Fault Cursor Firmware Signal', make: r => { const v = wild(r, [40, 42, 43, 46, 47, 50, 50, 51, 62, 63, 63, 64, 67, 70], { size: r.X(8, 150), density: r.X(8, 200), shape: r.R(0, .5), scan: r.R(-3, 3), a1: r.X(1, 30), r1: r.X(60, 1500), crush: r.ch(.6) ? r.R(.15, .7) : 0, drive: r.ch(.4) ? r.R(.1, .5) : 0, rmix: r.R(0, .45) }); if (r.ch(.5)) { v.gsync = 1; v.gdiv = r.pick([12, 13, 14, 15, 16]); v.size = r.X(20, 160); } lfo(v, 3, r.pick([1, 5, 6, 3]), 4, r.X(2, 16), r.R(.2, .8), r.ch(.5) ? r.pick([9, 12, 14]) : null); return v; } },
    { name: 'Cinematic', a: 'Rising Ominous Collapsing Epic Tense Colossal Wounded Final Creeping Descending Sinister Heroic Apocalyptic Secret Burning Fallen Imminent Thundering Tragic Shadow', n: 'Impact Reveal Pursuit Descent Trailer Omen Eclipse Aftermath Awakening Threat Empire Vault Reckoning Titans Verdict Exodus', make: r => { const v = wild(r, [3, 6, 9, 11, 14, 36, 37, 39, 41, 48, 49, 59, 60, 61, 1, 2], { tune: r.pick([0, 0, -12]), reverse: r.ch(.4) ? r.R(.3, 1) : 0, pspray: r.ch(.3) ? r.pick([.15, 7, 12]) : 0, sub: r.R(.05, .4), suboct: r.pick([1, 2]), ftype: r.pick([0, 1, 1]), cutoff: r.X(400, 5000), fenv: r.R(-.3, .6), drive: r.ch(.5) ? r.R(.1, .5) : 0, rmix: r.R(.4, .85), rsize: r.R(.7, 1), spray: r.X(.01, .3), r1: r.X(2000, 9000) }); if (r.ch(.35)) { v.e2tgt = 5; v.e2amt = r.R(-1, 1); v.a2 = r.X(1500, 7000); v.s2 = 1; } return v; } },
  ];

  // Aus Klartextwerten wird ein vollstaendiger Reglersatz (0..1)
  const complete = v => {
    const s = v.smp; if (v.tune === undefined) v.tune = OCT[s];
    const out = P.map(p => p.def);
    for (const k in v) if (k !== 'smp' && v[k] !== undefined) out[IDX[k]] = Math.min(1, Math.max(0, toNorm(IDX[k], v[k])));
    return { smp: s, v: out };
  };
  const make = (cat, seed) => complete(CATS[cat].make(rng(seed)));

  // Wuerfel fuer eine Sektion: nimmt die Werte eines passenden Rezepts, gemischt mit freiem Zufall
  const FREE = {
    scatter: r => ({ pspray: r.ch(.5) ? r.X(.05, 12) : 0, ospray: r.ch(.5) ? r.R(0, .7) : 0, panspray: r.R(0, 1), lspray: r.R(0, .8), reverse: r.ch(.5) ? r.R(0, 1) : 0, jitter: r.R(0, 1) }),
    grain: r => ({ pos: r.R(0, 1), spray: r.X(.001, 1), density: r.X(3, 160), size: r.X(15, 1500), scan: r.ch(.7) ? r.R(-1.5, 1.5) : 0, shape: r.R(0, 1), skew: r.R(-.9, .9), gsync: r.ch(.3) ? 1 : 0, gdiv: r.I(6, 15) }),
    pitch: r => ({ tune: r.pick([-24, -12, -12, 0, 0, 0, 7, 12, 12, 24]), fine: r.ch(.7) ? 0 : r.R(-15, 15), glide: r.ch(.6) ? 0 : r.R(20, 500), sub: r.ch(.5) ? 0 : r.R(.02, .5), suboct: r.I(0, 2) }),
    filter: r => ({ ftype: r.I(0, 4), cutoff: r.X(300, 12000), reso: r.R(0, .7), fdrive: r.ch(.5) ? 0 : r.R(0, .7), fenv: r.R(-.5, .8), fkey: r.R(0, 1) }),
    amp: r => ({ a1: r.X(1, 2500), d1: r.X(100, 4000), s1: r.R(.2, 1), r1: r.X(80, 6000), vel: r.R(.2, .9) }),
    mod: r => ({ a2: r.X(1, 3000), d2: r.X(50, 4000), s2: r.R(0, 1), r2: r.X(50, 4000), e2tgt: r.I(0, 10), e2amt: r.R(-1, 1) }),
    lfo: r => ({ tgt: r.I(1, 10), shape: r.I(0, 5), rate: r.X(.04, 14), sync: r.ch(.5) ? 1 : 0, div: r.I(0, 15), amt: r.R(-.8, .8) }),
    wheel: r => ({ whtgt: r.I(1, 10), whamt: r.R(-1, 1) }),
    arp: r => ({ arp: 1, arpmode: r.I(0, 5), arpdiv: r.pick([6, 8, 9, 10, 12, 12, 13, 14]), arpoct: r.I(1, 4), arpgate: r.R(.1, 1), arpswing: r.ch(.5) ? 0 : r.R(0, .8), arpprob: r.ch(.5) ? 1 : r.R(.5, 1) }),
    fx: r => ({ drive: r.ch(.4) ? 0 : r.R(0, .7), crush: r.ch(.6) ? 0 : r.R(.1, .7), chorus: r.ch(.4) ? 0 : r.R(0, 1) }),
    delay: r => ({ dmix: r.R(0, .6), dfb: r.R(.1, .85), dtime: r.X(40, 1200), dsync: r.ch(.75) ? 1 : 0, ddiv: r.I(5, 13), dtone: r.R(.1, 1) }),
    reverb: r => ({ rmix: r.R(0, .9), rsize: r.R(0, 1), rtone: r.R(.1, 1) }),
  };
  const section = (group, seed) => {
    const r = rng(seed), g = group.startsWith('lfo') ? 'lfo' : group, v = FREE[g](r), out = {};
    for (const k in v) { const i = IDX[g === 'lfo' ? 'l' + group[3] + k : k]; out[i] = toNorm(i, v[k]); }
    return out;
  };

  // Lautheit eines Klangs: lautestes 0,4-s-Fenster eines kurzen Akkords
  const loudness = (core, preset, bass, seconds = 3) => {
    const x = core.x, vol = IDX.volume; preset.v.forEach((v, i) => { if (P[i].g !== 'global') x.set(i, v); });
    x.set(vol, .25); x.set(IDX.level, toNorm(IDX.level, 1)); x.set(IDX.bpm, toNorm(IDX.bpm, 120)); x.panic(); const n = Math.floor(core.rate * .1), l = new Float32Array(n), r = new Float32Array(n);
    core.run(l, r); for (const k of bass ? [36, 43] : [48, 55, 60]) x.note(k, .85);
    const w = []; let peak = 0; for (let i = 0; i < seconds * 10; i++) { core.run(l, r); let s = 0; for (let j = 0; j < n; j++) { s += l[j] * l[j] + r[j] * r[j]; peak = Math.max(peak, Math.abs(l[j]), Math.abs(r[j])); } w.push(s / n / 2); }
    let best = 0; for (let i = 0; i + 4 <= w.length; i++) best = Math.max(best, (w[i] + w[i + 1] + w[i + 2] + w[i + 3]) / 4);
    x.panic(); core.run(new Float32Array(n * 3), new Float32Array(n * 3)); return { rms: Math.sqrt(best), peak };
  };
  // Pegel so einstellen, dass alle Klaenge aehnlich laut sind
  const autolevel = (core, preset, bass, seconds) => {
    const m = loudness(core, preset, bass, seconds), g = Math.min(5.9, Math.max(.04, Math.min(.021 / Math.max(1e-5, m.rms), .11 / Math.max(1e-5, m.peak))));
    preset.v[IDX.level] = toNorm(IDX.level, g); return Object.assign(m, { gain: g });
  };
  return { setup, toNorm, toValue, make, section, autolevel, loudness, rng, CATS, get IDX() { return IDX; } };
})();
