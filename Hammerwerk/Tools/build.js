// Erzeugt Source/Params.h aus params.js (und mgain.json, falls vorhanden)
const fs=require('fs'),path=require('path'),P=require('./params.js');const D=__dirname;
const mg=fs.existsSync(D+'/mgain.json')?JSON.parse(fs.readFileSync(D+'/mgain.json')):P.MACHINES.map(()=>1);
const f=x=>Number.isInteger(x)?x+'':x+'f',q=s=>JSON.stringify(s);
const row=d=>`{ ${q(d[0])}, ${q(d[1])}, ${f(d[2])}, ${f(d[3])}, ${f(d[4])}, '${d[5]}', ${q((d[6]||[]).join('|'))} }`;
const to=[0,'TUNE','DEC','MA','MB','MC','MD','ME','SLV','SPT','SBR','SST','CUT','RES','FEN','DRV','PAN','VOL','DLY','REV'];
fs.writeFileSync(D+'/../Source/Params.h',`#pragma once
// Automatisch erzeugt von Tools/build.js - nicht von Hand aendern.
namespace hw {
struct Def { const char* id; const char* name; float lo, hi, def; char kind; const char* choices; };
enum { ${P.TPAR.map(d=>d[0].toUpperCase()).join(', ')}, NT };
enum { ${P.MPAR.map(d=>d[0].toUpperCase()).join(', ')}, NM };
constexpr int Base = 12 * NT, NP = Base + NM, NumMach = ${P.MACHINES.length};
inline const Def tdefs[NT] = {
  ${P.TPAR.map(row).join(',\n  ')} };
inline const Def mdefs[NM] = {
  ${P.MPAR.map(row).join(',\n  ')} };
inline const Def& defOfP (int i) { return i < Base ? tdefs[i % NT] : mdefs[i - Base]; }
inline float loOf (int i) { return defOfP (i).lo; }
inline float hiOf (int i) { return defOfP (i).hi; }
inline float defOf (int i) { return defOfP (i).def; }
constexpr int lfoTo[20] = { ${to.join(', ')} };
constexpr float mgain[NumMach] = { ${mg.map(x=>f(+x.toFixed(3))).join(', ').replace(/(^|, )(\d+)(?=,|$)/g,'$1$2')} };
}
`);console.log('Params.h',P.NP,'Parameter');
