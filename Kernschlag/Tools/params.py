#!/usr/bin/env python3
"""Eine Parameterliste für Klangkern, Plugin und Oberfläche. Erzeugt Source/Params.h und Web/params.js."""
import json, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
TYPES = ["Kick","Snare","Tom","Hi-Hat","Becken","Clap","Rim","Cowbell","Zap","FM-Perc","Noise","Bass","Saite","Glocke","Glitch","Sample"]
# key, Name, min, max, default, Ganzzahl
GLOBAL = [
 ("bpm","Tempo",40,220,124,1),("swing","Swing",0,1,0,0),("master","Master",0,1,.8,0),
 ("mdrive","Sättigung",0,1,.15,0),("comp","Kompressor",0,1,.3,0),("djf","DJ-Filter",0,1,.5,0),
 ("dtime","Delay-Zeit",1,16,3,1),("dfb","Delay-Feedback",0,.92,.4,0),("dtone","Delay-Farbe",0,1,.5,0),("dlvl","Delay-Pegel",0,1,.7,0),
 ("rsize","Hall-Größe",0,1,.5,0),("rdamp","Hall-Dämpfung",0,1,.4,0),("rlvl","Hall-Pegel",0,1,.6,0),
 ("morph","Morph A-B",0,1,0,0),("pdec","Pad Länge",0,1,.5,0),
 ("fill","Fill",0,1,0,1),("pattern","Pattern",0,7,0,1),("chain","Kette",0,255,0,1),("host","Host-Sync",0,1,1,1),
]
TRACK = [
 ("type","Instrument",0,15,0,1),("mode","Variante",0,3,0,1),
 ("pitch","Tonhöhe",0,1,.5,0),("decay","Ausklang",0,1,.4,0),("tone","Klangfarbe",0,1,.5,0),("shape","Wellenform",0,1,.2,0),
 ("fm","FM",0,1,0,0),("noise","Rauschen",0,1,.1,0),("sweep","Pitch-Hüllk.",0,1,.3,0),("swt","Sweep-Zeit",0,1,.3,0),("atk","Attack",0,1,0,0),
 ("cut","Cutoff",0,1,1,0),("res","Resonanz",0,1,.1,0),("ftype","Filtertyp",0,2,0,1),
 ("drive","Drive",0,1,0,0),("crush","Bitcrush",0,1,0,0),("level","Pegel",0,1,.8,0),("pan","Panorama",0,1,.5,0),
 ("sdly","Delay-Send",0,1,0,0),("srev","Hall-Send",0,1,0,0),
 ("lrate","LFO-Tempo",0,1,.3,0),("ldep","LFO-Tiefe",0,1,0,0),("ldest","LFO-Ziel",0,4,0,1),
 ("len","Länge",1,64,16,1),("pmode","Laufrichtung",0,3,0,1),("mute","Mute",0,1,0,1),("solo","Solo",0,1,0,1),
]
h = ["// Automatisch erzeugt von Tools/params.py - nicht von Hand ändern.","#pragma once","namespace ks {",
     "struct ParamInfo { const char* key; const char* name; float lo, hi, def; int isInt; };"]
for pre, lst in (("G", GLOBAL), ("T", TRACK)):
    h.append("enum { " + ", ".join(f"{pre}_{p[0]}" for p in lst) + f", N{pre} }};")
    h.append(f"static const ParamInfo {pre}INFO[N{pre}] = {{")
    h += [f'  {{"{k}", "{n}", {float(a)}f, {float(b)}f, {float(d)}f, {i}}},' for k,n,a,b,d,i in lst]
    h.append("};")
h.append("}")
(root/"Source/Params.h").write_text("\n".join(h)+"\n", encoding="utf-8")
(root/"Web/params.js").write_text("const TYPES=%s,GLOBAL=%s,TRACK=%s;\n" % tuple(json.dumps(x, ensure_ascii=False) for x in (TYPES, GLOBAL, TRACK)), encoding="utf-8")
