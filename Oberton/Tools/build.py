# Erzeugt Source/Params.h und Web/data.json aus params.py und (falls vorhanden) bank.json
import json, os
from params import T, G
os.chdir(os.path.dirname(os.path.abspath(__file__)) + '/..')
def tab(name, r): return f'static const Param {name}[] = {{\n' + ''.join('    { "%s", "%s", "%s", \'%s\', %sf, %sf, %sf, "%s", %s },\n' % (p['id'], p['g'], p['n'], p['k'], float(p['min']), float(p['max']), float(p['d']), p['u'], 'true' if p['h'] else 'false') for p in r) + '};\n'
s = '// Erzeugt von Tools/build.py – nicht von Hand ändern\n#pragma once\nnamespace ob {\nstruct Param { const char* id; const char* group; const char* name; char kind; float min, max, def; const char* info; bool host; };\n'
s += 'enum { ' + ', '.join('t_' + p['id'] for p in T) + ', NTP };\nenum { ' + ', '.join('g_' + p['id'] for p in G) + ', NGP };\n' + tab('kTrack', T) + tab('kGlobal', G) + '}\n'
open('Source/Params.h', 'w', encoding='utf-8').write(s)
bank = json.load(open('Tools/bank.json', encoding='utf-8')) if os.path.exists('Tools/bank.json') else dict(cats=[], snd=[], kits=[])
json.dump(dict(T=T, G=G, **bank), open('Web/data.json', 'w', encoding='utf-8'), ensure_ascii=False, separators=(',', ':'))
print(len(T), 'Spur-Regler,', len(G), 'globale,', len(bank['snd']), 'Sounds,', len(bank['kits']), 'Grooves')
