// VIERKLANG – eigene Werksbank: 128 Klänge in 8 Gruppen. Format: Name;Regler=Wert ...;[Sequenz]
// Sequenz: Steps durch Komma, "-" = Pause, "60" Note, "60+64" Akkord, "!" = Akzent, "_" = gebunden. Spur: @regler:werte
#pragma once
#include "Patterns.h"
#include <algorithm>
#include <cstdlib>
#include "Presets2.inc"

namespace vk {

static const char* const kCats[NGROUPS] = {"Bass","Lead","Pads","Keys","Plucks","Strings & Brass","Sequence & Arp","Percussion & FX","Dub Chords","Stabs","FX","Percussion","Dub Bass","Risers"};
// Gruppe eines Klangs: 16 je Gruppe bei 0-127, danach 34 je Gruppe (die letzte hat 30)
inline int catOf(int i) { return i < 128 ? i / 16 : 8 + std::min(5, (i - 128) / 34); }
inline int catFirst(int g) { return g < 8 ? g * 16 : 128 + (g - 8) * 34; }
inline int catCount(int g) { return g < 8 ? 16 : g == 13 ? 30 : 34; }
static const char* const kBank[128] = {
// ---- Bass
"Kellergewölbe;v1oct=0 mix2=.6 v2wave=0 v2oct=0 v2pitch=-8 cut=.34 res=.2 eint=.35 ed=.42 drive=1 as=.6 ar=.2",
"Gummiband;v1wave=0 v1shape=.25 cut=.28 res=.45 eint=.5 ed=.36 drive=1 as=.4 vmode=1 vdepth=.05 glide=.2 legato=1 ar=.18",
"Säuretest;v1oct=0 cut=.3 res=.82 eint=.48 ed=.4 drive=2 as=.7 ar=.12 vmode=1 glide=.22 legato=1 cvel=.5",
"Tiefgang;v1wave=1 v1oct=0 v1shape=.12 mix1=.95 cut=.36 res=.05 as=.9 ar=.22 vmode=1 drive=1",
"Stahlträger;v1oct=0 mix3=.7 mtype=1 mvpm=12 mshape=.65 moct=0 cut=.5 eint=.3 ed=.35 ad=.4 as=.3 ar=.2",
"Klempner;v1wave=0 v1oct=0 mix2=.7 v2wave=0 v2oct=1 v2pitch=700 v2shape=.4 cut=.33 res=.35 eint=.4 ed=.3 as=.2 ad=.38",
"Breitmaul;v1oct=0 v2oct=0 mix2=.8 v2pitch=12 vmode=1 vdepth=.35 cut=.42 res=.15 eint=.25 ed=.45 mfon=1 mftype=0 mfdepth=.4 drive=1",
"Schlafwandler;v1wave=1 v1oct=0 mix3=.4 mtype=0 mnoise=1 mshape=.2 cut=.4 lint=.22 lrate=.3 aa=.2 ar=.4 as=.9",
"Knurrhahn;v1oct=0 xmod=.45 mix2=.75 v2wave=1 v2oct=0 cut=.45 res=.3 lint=.35 lrate=.55 drive=2 as=.8 vmode=1",
"Holzbass;v1wave=1 v1oct=0 v1shape=.2 mix3=.5 mtype=2 mwave=3 mshape=.55 moct=0 cut=.45 ad=.52 as=0 ar=.25 eint=.25 ed=.3",
"Druckkammer;v1wave=0 v1oct=0 v1shape=.5 lint=.4 ltgt=1 lrate=.28 mix2=.6 v2wave=0 v2oct=0 v2pitch=-9 cut=.38 drive=2 res=.1 as=.9",
"Asphalt;v1oct=0 sync=1 mix2=.9 v2pitch=850 eint=.45 etgt=1 ed=.4 cut=.5 drive=1 as=.6 vmode=1",
"Morsebass;v1wave=0 v1oct=0 cut=.3 res=.5 lint=.45 lwave=0 lmode=2 lrate=.66 as=1 drive=1 ar=.15",
"Magma;mix1=.3 v1oct=0 v1wave=1 mix3=.9 mtype=2 mwave=4 mshape=.6 mshift=.4 moct=0 cut=.42 eint=.3 ed=.5 lint=.15 lrate=.35 drive=2",
"Flüsterbass;v1wave=1 v1oct=0 cut=.3 mix3=.15 mtype=0 mnoise=0 mshape=.7 mroute=1 ad=.4 as=.3 ar=.2 cvel=.4",
"Gezeitenwerk;v1oct=0 v2oct=0 v2wave=0 mix2=.7 v2pitch=6 cut=.22 res=.3 eint=.45 ea=.45 ed=.6 aa=.1 as=.9 ar=.35 ron=1 rtype=4 rmix=.15",
// ---- Lead
"Leuchtfeuer;mix2=.7 v2pitch=9 cut=.6 res=.2 eint=.2 vmode=1 vdepth=.2 glide=.25 don=1 dtype=4 dtime=.72 dmix=.22 ron=1 rmix=.18",
"Solo für Ute;v1wave=0 v1shape=.2 cut=.58 res=.1 lint=.12 ltgt=2 lrate=.7 vmode=1 glide=.3 legato=1 don=1 dmix=.25 dtime=.75",
"Eispickel;sync=1 mix1=.2 mix2=.9 v2pitch=1100 eint=.55 etgt=1 ed=.55 cut=.75 vmode=1 vdepth=.1 ron=1 rtype=3 rmix=.2",
"Zündkerze;v1shape=.6 xmod=.3 mix2=.8 cut=.65 res=.3 drive=2 eint=.2 vmode=1 vdepth=.3 glide=.15",
"Pfeifkonzert;v1wave=1 v1oct=2 cut=.6 aa=.15 lint=.14 ltgt=2 lrate=.68 mix3=.12 mtype=0 mnoise=2 mshape=.8 moct=2 ron=1 rtype=0 rmix=.35 vmode=1 glide=.28",
"Neonröhre;v1wave=0 v1shape=.45 lint=.5 ltgt=1 lrate=.4 mix2=.6 v2wave=0 v2pitch=-12 v2oct=2 cut=.7 mfon=1 mftype=0 vmode=1 vdepth=.15 don=1 dtype=2 dsync=1 dtime=.6 dmix=.25",
"Drahtseil;mix1=.2 mix3=.9 mtype=1 mvpm=4 mshape=.6 cut=.8 lint=.1 ltgt=2 lrate=.7 vmode=1 glide=.25 legato=1 don=1 dtime=.7 dmix=.2",
"Hupkonzert;v1oct=0 v2oct=1 mix2=.9 v2pitch=15 v1wave=0 vmode=1 vdepth=.8 lint=.2 ltgt=1 lrate=.5 cut=.7 mfon=1 mftype=1 mfdepth=.7 ron=1 rmix=.2",
"Laserschwarm;mix1=0 mix3=1 mtype=2 mwave=0 mshape=.6 mshift=.7 cut=.82 eint=.1 as=.9 vmode=0 ron=1 rmix=.25 don=1 dsync=1 dtime=.5 dmix=.2",
"Gläserner Ton;v1wave=1 v1shape=.5 v1oct=2 mix2=.4 v2wave=1 v2oct=3 cut=.7 ad=.6 as=.5 don=1 dtype=2 dtime=.7 dmix=.3 vmode=1",
"Wespennest;ring=1 mix1=.4 mix2=.9 v2pitch=702 cut=.68 res=.4 lint=.2 lrate=.65 drive=1 vmode=1 vdepth=.2 mfon=1 mftype=3 mfdepth=.5",
"Schlangenlinie;v1wave=0 cut=.45 res=.7 eint=.35 ed=.5 ea=.3 vmode=1 glide=.45 legato=1 drive=1 don=1 dtype=4 dmix=.28 dtime=.74",
"Alter Plattenspieler;v1wave=1 v1shape=.3 mix2=.5 v2pitch=10 cut=.5 drift=1 lint=.06 ltgt=2 lrate=.45 mix3=.05 mtype=0 mnoise=0 mshape=.8 don=1 dtype=4 dmix=.3 dtime=.7",
"Vokalsolist;mix1=.15 mix3=.95 mtype=2 mwave=2 mshape=.2 lint=.5 ltgt=1 losc=3 lrate=.25 cut=.8 vmode=1 glide=.3 ron=1 rmix=.25",
"Funkspruch;mix1=0 mix3=.9 mtype=2 mwave=5 mshape=.7 mshift=.3 cut=.75 vmode=1 don=1 dsync=1 dtime=.3 dmix=.3 ddepth=.5",
"Bergspitze;v1oct=1 v2oct=2 mix2=.6 v2pitch=7 cut=.66 eint=.25 ed=.6 aa=.08 vmode=1 vdepth=.25 glide=.2 ron=1 rtype=2 rmix=.3 don=1 dmix=.2 dsync=1 dtime=.6",
// ---- Flächen
"Morgennebel;mix2=.8 v2pitch=8 cut=.45 res=.1 aa=.65 ar=.7 as=.9 lint=.12 lrate=.2 mfon=1 mftype=1 mfdepth=.7 ron=1 rtype=0 rtime=.6 rmix=.4",
"Polarlicht;v1wave=1 v1shape=.35 mix3=.5 mtype=2 mwave=7 mshape=.3 mshift=.2 lint=.5 ltgt=1 losc=3 lrate=.15 lvoice=1 aa=.7 ar=.75 cut=.6 ron=1 rtype=7 rtime=.6 rmix=.45",
"Wattenmeer;mix2=.7 v2wave=0 v2shape=.3 cut=.35 eint=.3 ea=.7 ed=.75 aa=.6 ar=.7 mix3=.12 mtype=0 mnoise=1 mshape=.4 ron=1 rtype=6 rmix=.4",
"Samtvorhang;v1wave=0 v1shape=.2 mix2=.75 v2wave=0 v2pitch=-7 lint=.35 ltgt=1 lrate=.22 cut=.46 aa=.55 ar=.65 mfon=1 mftype=0 mfsub=1 ron=1 rtype=1 rmix=.3",
"Kathedrale;mix1=.4 mix3=.9 mtype=2 mwave=1 mshape=.35 aa=.4 ar=.6 as=1 cut=.7 ron=1 rtype=2 rtime=.6 rmix=.5",
"Unterwasserkino;v1wave=1 mix2=.6 v2pitch=-14 cut=.36 lint=.2 lrate=.28 lvoice=1 aa=.6 ar=.7 mfon=1 mftype=2 mfdepth=.6 mfrate=.15 ron=1 rtype=8 rtime=.5 rmix=.45",
"Vokalchor;mix1=0 mix3=1 mtype=2 mwave=2 mshape=.05 lint=.2 ltgt=1 losc=3 lrate=.12 lvoice=1 aa=.55 ar=.6 cut=.75 mfon=1 mftype=1 mfdepth=.8 ron=1 rmix=.4",
"Seidenstraße;v1oct=1 v2oct=2 mix2=.4 v2pitch=5 cut=.55 aa=.5 ar=.65 mfon=1 mftype=2 mfrate=.2 mfdepth=.7 don=1 dtype=2 dmix=.25 dtime=.75 ron=1 rmix=.3",
"Dachboden;v1wave=1 v1shape=.15 mix2=.5 v2pitch=12 drift=1 cut=.4 aa=.5 ar=.6 don=1 dtype=4 ddepth=.55 dmix=.35 dtime=.76",
"Quintenmeer;mix2=.75 v2pitch=700 cut=.42 eint=.2 ea=.6 ed=.7 aa=.6 ar=.7 ron=1 rtype=6 rtime=.4 rmix=.4 mfon=1",
"Glaskuppel;mix1=.15 mix3=.85 mtype=1 mvpm=10 mshape=.4 aa=.5 ar=.75 as=.8 cut=.7 ron=1 rtype=7 rtime=.5 rmix=.4",
"Heizungsraum;v1oct=0 mix2=.6 v2oct=0 v2pitch=-18 cut=.3 res=.35 lint=.25 lrate=.12 aa=.6 ar=.7 drive=1 ron=1 rtype=9 rtime=.5 rmix=.4",
"Federwolke;mix1=0 mix3=.9 mtype=2 mwave=0 mshape=.5 mshift=.6 cut=.5 aa=.65 ar=.75 lint=.1 lrate=.2 ron=1 rtype=1 rtime=.7 rmix=.45",
"Schwebebalken;v1wave=0 v1shape=.1 mix2=.8 v2wave=1 v2pitch=4 cut=.5 lint=.15 lmode=2 lrate=.2 aa=.5 ar=.6 vdepth=.5 mfon=1 ron=1 rmix=.3",
"Dämmerung;cut=.25 eint=.5 ea=.85 ed=.85 mix2=.8 v2pitch=-9 aa=.5 ar=.75 res=.2 ron=1 rtype=0 rtime=.65 rmix=.4",
"Kometenschweif;mix1=.4 v1wave=1 mix3=.6 mtype=1 mvpm=14 mshape=.45 aa=.6 ar=.8 cut=.65 don=1 dtype=2 dmix=.3 dtime=.8 ddepth=.6 ron=1 rtype=7 rmix=.4",
// ---- Tasten
"Kaffeehaus;mix1=.1 v1wave=1 mix3=.9 mtype=1 mvpm=0 mshape=.45 ad=.6 as=.15 ar=.35 cut=.7 cvel=.4 avel=.6 mfon=1 mftype=0 mfsub=1 ron=1 rtype=4 rmix=.2",
"Stimmgabel;mix1=0 mix3=.95 mtype=1 mvpm=12 mshape=.5 ad=.62 as=.1 ar=.4 cut=.8 avel=.6 mfon=1 ron=1 rmix=.2",
"Kirchenmaus;mix1=0 mix3=1 mtype=2 mwave=1 mshape=.55 mshift=.5 as=1 ar=.12 cut=.8 mfon=1 mftype=2 mfsub=1 mfrate=.6 mfdepth=.4",
"Wurlmaschine;v1wave=1 v1shape=.35 mix3=.4 mtype=1 mvpm=4 mshape=.3 ad=.58 as=.1 ar=.3 cut=.55 cvel=.5 drive=1 lint=.1 lrate=.6",
"Nachbars Klavier;v1wave=0 v1shape=.55 mix2=.5 v2wave=2 cut=.45 eint=.3 ed=.5 ad=.62 as=0 ar=.3 cvel=.45 avel=.7 drift=.5 ron=1 rtype=4 rmix=.2",
"Cembalino;v1wave=0 v1shape=.75 v1oct=2 mix2=.6 v2wave=0 v2shape=.7 v2oct=1 cut=.8 ad=.5 as=0 ar=.2 ron=1 rtype=4 rmix=.15",
"Sonntagsorgel;mix1=.3 v1wave=1 mix3=.9 mtype=2 mwave=1 mshape=.15 as=1 ar=.15 aa=.1 cut=.65 mfon=1 mftype=0 mfsub=7 ron=1 rmix=.25",
"Glockenblume;mix1=0 mix3=.9 mtype=1 mvpm=13 mshape=.55 mshift=.2 moct=2 ad=.68 as=0 ar=.6 cut=.85 ron=1 rtype=1 rmix=.3",
"Poliertes Messing;cut=.35 eint=.35 ed=.55 ea=.2 mix2=.7 v2pitch=7 ad=.6 as=.5 ar=.3 mfon=1 mfdepth=.4",
"Spieluhr;v1wave=1 v1oct=3 v1shape=.2 mix3=.4 mtype=1 mvpm=10 mshape=.3 ad=.55 as=0 ar=.5 cut=.8 ron=1 rtype=3 rmix=.3 drift=.6",
"Clavinette;v1wave=0 v1shape=.6 cut=.45 res=.3 eint=.4 ed=.35 ad=.5 as=.1 ar=.1 drive=1 cvel=.5 mfon=1 mftype=2 mfrate=.4 mfdepth=.5",
"Regenpiano;mix1=.3 v1wave=1 mix3=.8 mtype=1 mvpm=0 mshape=.35 ad=.62 as=0 ar=.5 cut=.55 don=1 dtype=2 dsync=1 dtime=.6 ddepth=.5 dmix=.3 ron=1 rtype=1 rtime=.6 rmix=.35",
"Telefonzelle;mix1=0 mix3=.9 mtype=2 mwave=5 mshape=.5 mshift=.2 ad=.5 as=.2 ar=.2 cut=.6 res=.2",
"Duett;vdepth=.45 v1wave=1 v1shape=.25 mix2=.5 v2wave=0 cut=.5 eint=.2 ed=.45 ad=.6 as=.2 ar=.35 mfon=1",
"Harmonium;mix1=.6 v1wave=0 v1shape=.4 mix3=.6 mtype=2 mwave=1 mshape=.4 aa=.25 ar=.25 as=1 cut=.5 drift=.6 lint=.05 ltgt=2 lrate=.55",
"Blechspielzeug;ring=1 mix1=.3 mix2=.8 v2pitch=498 v2wave=1 v1wave=1 ad=.45 as=0 ar=.3 cut=.75 ron=1 rtype=4 rmix=.2",
// ---- Gezupft
"Regentropfen;v1wave=1 v1oct=2 ad=.42 as=0 ar=.4 cut=.5 eint=.3 ed=.3 don=1 dtype=2 dsync=1 dtime=.5 ddepth=.6 dmix=.35 ron=1 rmix=.3",
"Nylonfaden;mix1=0 mix3=1 mtype=2 mwave=3 mshape=.6 mshift=.2 ad=.75 as=0 ar=.45 cut=.65 cvel=.4 ron=1 rtype=4 rmix=.2",
"Harfenlicht;mix1=.15 v1wave=1 mix3=.95 mtype=2 mwave=3 mshape=.8 mshift=.5 ad=.85 as=0 ar=.6 cut=.75 ron=1 rtype=0 rmix=.35",
"Kieselstein;v1wave=0 cut=.2 res=.5 eint=.5 ed=.26 ad=.4 as=0 ar=.3 don=1 dsync=1 dtime=.4 dmix=.25",
"Trancefeder;mix2=.8 v2pitch=10 cut=.35 eint=.45 ed=.4 ad=.48 as=0 ar=.4 don=1 dtype=2 dsync=1 dtime=.6 ddepth=.55 dmix=.35 ron=1 rmix=.3",
"Bambus;mix1=.5 v1wave=1 v1shape=.3 mix3=.4 mtype=0 mnoise=2 mshape=.85 ad=.35 as=0 ar=.25 cut=.55 ron=1 rtype=4 rmix=.3",
"Kalimbalaya;v1wave=1 v1oct=1 mix3=.5 mtype=1 mvpm=12 mshape=.35 mshift=.3 ad=.5 as=0 ar=.4 cut=.6 ron=1 rtype=3 rmix=.2",
"Zitterpartie;mix1=.2 mix3=.9 mtype=2 mwave=3 mshape=.7 ad=.8 as=0 ar=.4 cut=.7 lint=.5 lrate=.75 mfon=1",
"Schnalzer;sync=1 mix1=0 mix2=.9 v2pitch=900 eint=.6 etgt=1 ed=.3 ad=.4 as=0 ar=.25 cut=.6 don=1 dsync=1 dtime=.5 dmix=.25",
"Mosaik;mix1=.3 v1wave=0 v1oct=2 mix3=.8 mtype=2 mwave=6 mshape=.4 cut=.4 eint=.4 ed=.35 ad=.45 as=0 ar=.35 ron=1 rtype=7 rmix=.3 rtime=.4",
"Tropfstein;v1wave=1 v1oct=2 cut=.7 eint=.2 etgt=2 ed=.12 ad=.35 as=0 ar=.45 ron=1 rtype=2 rtime=.5 rmix=.5",
"Laute Laute;mix1=0 mix3=1 mtype=2 mwave=3 mshape=.9 mshift=.8 ad=.7 as=0 ar=.3 cut=.8 drive=1 avel=.6",
"Papierflieger;v1wave=0 v1shape=.7 v1oct=2 cut=.5 eint=.3 ed=.3 ad=.4 as=0 ar=.35 mfon=1 mftype=3 mfdepth=.4 don=1 dtype=0 dsync=1 dtime=.6 dmix=.3",
"Kristallzucker;mix1=0 mix3=.9 mtype=1 mvpm=11 mshape=.4 moct=2 ad=.45 as=0 ar=.5 cut=.85 don=1 dtype=2 dtime=.7 dmix=.3 ron=1 rtype=7 rmix=.3",
"Dubakkord;vmode=2 vdepth=.38 mix2=.7 v2pitch=-7 cut=.38 res=.3 eint=.3 ed=.35 ad=.42 as=0 ar=.35 don=1 dtype=4 dsync=1 dtime=.6 ddepth=.75 dmix=.4 ron=1 rmix=.3",
"Saitensprung;mix1=.4 v1wave=2 mix3=.8 mtype=2 mwave=3 mshape=.5 moct=2 cut=.5 eint=.3 ed=.4 ad=.6 as=0 ar=.4 mfon=1 mftype=1 ron=1 rmix=.25",
// ---- Streicher & Bläser
"Kammerensemble;mix2=.8 v2pitch=6 cut=.55 aa=.4 ar=.45 as=.9 mfon=1 mftype=1 mfdepth=.8 mfrate=.4 ron=1 rmix=.3",
"Stringmaschine;v1oct=1 v2oct=2 mix2=.7 cut=.65 aa=.35 ar=.5 as=1 mfon=1 mftype=1 mfdepth=1 mfrate=.45 ktrk=0 ron=1 rtype=3 rmix=.2",
"Blechbläserei;mix2=.8 v2pitch=8 cut=.3 eint=.4 ea=.3 ed=.65 aa=.15 as=.8 ar=.3 cvel=.4 ron=1 rtype=4 rmix=.2",
"Fanfare;mix2=.8 v2pitch=-6 v2oct=0 cut=.35 eint=.45 ea=.22 ed=.6 as=.8 ar=.25 drive=1 vdepth=.4 ron=1 rtype=0 rmix=.25",
"Einsames Cello;v1oct=0 v1shape=.2 cut=.48 aa=.3 ar=.35 as=.9 lint=.08 ltgt=2 lrate=.62 vmode=1 glide=.25 ron=1 rmix=.3",
"Tiefe Streicher;v1oct=0 v2oct=0 mix2=.8 v2pitch=9 mix3=.3 mtype=2 mwave=0 mshape=.5 moct=0 cut=.46 aa=.42 ar=.5 mfon=1 mftype=1 ron=1 rmix=.3",
"Waldhorn;v1wave=1 v1shape=.35 mix2=.5 cut=.38 eint=.25 ea=.35 ed=.7 aa=.25 as=.9 ar=.3 ron=1 rtype=0 rmix=.35",
"Klarinette;v1wave=0 v1shape=0 cut=.48 aa=.18 as=.95 ar=.2 mix3=.06 mtype=0 mnoise=2 mshape=.4 lint=.05 ltgt=2 lrate=.65 vmode=1 ron=1 rtype=4 rmix=.25",
"Querflöte;v1wave=1 v1oct=2 cut=.55 aa=.22 as=.9 ar=.22 mix3=.15 mtype=0 mnoise=2 mshape=.6 moct=2 lint=.07 ltgt=2 lrate=.63 ron=1 rmix=.3",
"Pizzicato;mix2=.7 v2pitch=8 cut=.45 eint=.25 ed=.3 ad=.35 as=0 ar=.3 ron=1 rtype=0 rmix=.3",
"Zeitlupe;mix2=.8 v2pitch=-11 cut=.3 eint=.45 ea=.8 ed=.8 aa=.75 ar=.75 mfon=1 mftype=1 ron=1 rtype=6 rtime=.4 rmix=.4",
"Dampfkapelle;vmode=2 vdepth=.25 mix2=.8 v2pitch=12 cut=.4 eint=.4 ea=.2 ed=.5 as=.6 ar=.25 drive=1 ron=1 rtype=3 rmix=.2",
"Oboe d'Amour;v1wave=0 v1shape=.7 cut=.6 res=.25 aa=.15 as=.9 ar=.2 lint=.06 ltgt=2 lrate=.66 vmode=1 glide=.12 ron=1 rmix=.25",
"Synthbrass 84;mix2=.9 v2pitch=10 cut=.38 eint=.4 ea=.15 ed=.55 aa=.08 as=.75 ar=.3 mfon=1 mftype=0 mfdepth=.5 ron=1 rtype=3 rmix=.2",
"Bogenstrich;mix1=.5 mix3=.8 mtype=2 mwave=6 mshape=.35 cut=.52 aa=.35 ar=.45 lint=.06 ltgt=2 lrate=.6 lvoice=1 ron=1 rmix=.3",
"Nebelhorn;v1oct=0 v2oct=0 mix2=.8 v2pitch=-702 cut=.32 eint=.2 ea=.5 ed=.8 aa=.4 ar=.6 drive=1 ron=1 rtype=2 rtime=.7 rmix=.45",
// ---- Sequenz & Arp
"Fließband;v1oct=0 cut=.35 res=.5 eint=.35 ed=.35 as=.2 ad=.4 drive=1 bpm=124 don=1 dsync=1 dtime=.6 dmix=.2;48!,48,60,48,51!,48,58,48,48!,48,60,55,51!,46,48,58@cut:.3,.32,.35,.4,.42,.45,.5,.55,.6,.55,.5,.45,.4,.36,.33,.3",
"U-Bahn;v1wave=0 v1oct=0 cut=.3 res=.6 eint=.4 ed=.32 as=0 ad=.4 drive=2 bpm=130 slen=12;36!,-,48,36,-,39,36!,-,48,-,34,36@res:.4,.5,.6,.7,.8,.7,.6,.5,.4,.5,.6,.7,.6,.6,.6,.6",
"Laternenumzug;v1wave=1 v1oct=2 ad=.45 as=0 ar=.4 cut=.6 bpm=108 don=1 dtype=2 dsync=1 dtime=.6 dmix=.35 ron=1 rmix=.3;60,67,72,75,67,72,79,75,58,65,70,74,65,70,77,74",
"Akkordarbeit;mix2=.7 v2pitch=9 cut=.4 eint=.3 ed=.35 ad=.42 as=0 ar=.3 bpm=122 mfon=1 ron=1 rmix=.25;57+60+64!,-,-,57+60+64,-,-,55+59+64!,-,-,55+59+64,-,-,53+57+60!,-,53+57+60,-",
"Uhrmacher;v1wave=0 v1shape=.5 v1oct=2 ad=.3 as=0 ar=.2 cut=.6 bpm=116 sswing=.3 don=1 dsync=1 dtime=.4 dmix=.2;60,72,60,-,67,60,-,72,63,75,63,-,70,63,-,75",
"Nachtzug;v1oct=0 v2oct=0 mix2=.6 v2pitch=8 cut=.32 eint=.25 ed=.3 as=.4 ad=.4 bpm=96 ron=1 rtype=1 rmix=.25;45!,45,52,45,57,45,52,45,41!,41,48,41,53,41,48,43@cut:.25,.27,.3,.33,.36,.4,.45,.5,.5,.45,.4,.36,.33,.3,.27,.25",
"Wendeltreppe;vmode=3 vdepth=.5 v1wave=0 v1shape=.2 cut=.45 eint=.3 ed=.35 ad=.4 as=.1 ar=.3 arprate=4 don=1 dtype=2 dsync=1 dtime=.6 dmix=.3",
"Sternschnuppen;vmode=3 vdepth=.88 mix1=0 mix3=.9 mtype=1 mvpm=12 mshape=.4 moct=2 ad=.5 as=0 ar=.5 cut=.8 arprate=4 ron=1 rtype=7 rmix=.4 don=1 dtype=2 dsync=1 dtime=.5 dmix=.3",
"Morgengymnastik;vmode=3 vdepth=.2 mix2=.8 v2pitch=10 cut=.4 eint=.35 ed=.35 as=.2 ad=.4 ar=.25 arprate=4 arpgate=.5 mfon=1 ron=1 rmix=.2",
"Stottermotor;vmode=3 vdepth=.65 v1oct=0 cut=.35 res=.4 eint=.4 ed=.3 as=.2 ad=.35 ar=.15 arprate=4 arpgate=.35 drive=2",
"Einschlafhilfe;bpm=72 sres=5 slen=8 v1wave=1 v1shape=.2 aa=.2 ad=.6 as=.3 ar=.6 cut=.5 ron=1 rtype=1 rtime=.7 rmix=.45 don=1 dtype=4 dmix=.25 dsync=1 dtime=.7;60,64,67,71,69,64,62,59",
"Gleichstrom;v1oct=0 v1wave=0 cut=.35 res=.3 eint=.3 ed=.3 as=0 ad=.38 bpm=126 drive=1;36,36,48,36,36,48,36,36,48,36,36,48,36,48,36,48@v1shape:0,.05,.1,.2,.3,.4,.5,.6,.7,.6,.5,.4,.3,.2,.1,0",
"Tauchfahrt;bpm=90 sres=5 mix2=.8 v2pitch=-7 cut=.35 aa=.3 ar=.6 as=.8 lint=.1 ron=1 rtype=8 rtime=.5 rmix=.4;45+52+60_,45+52+60_,45+52+60_,45+52+60,41+48+57_,41+48+57_,41+48+57_,41+48+57,43+50+59_,43+50+59_,43+50+59_,43+50+59,40+47+55_,40+47+55_,40+47+55_,40+47+55",
"Bitparade;mix1=0 mix3=1 mtype=2 mwave=5 mshape=.8 ad=.35 as=0 ar=.15 cut=.8 bpm=140;60,64,67,72,64,67,72,76,62,65,69,74,65,69,74,77@mshift:0,0,.1,.1,.2,.2,.3,.3,.2,.2,.1,.1,0,0,.2,.4",
"Kettenkarussell;vmode=3 vdepth=.45 mix1=.2 mix3=.8 mtype=2 mwave=3 mshape=.75 ad=.7 as=0 ar=.5 cut=.7 arprate=5 ron=1 rtype=0 rmix=.3",
"Wackelkontakt;xmod=.5 mix2=.8 v2wave=1 ad=.35 as=.1 ar=.2 cut=.5 res=.3 bpm=118 sswing=.4 don=1 dtype=2 dsync=1 dtime=.4 dmix=.3;48!,-,60,51,-,48,63!,-,46,-,58,48,-,55!,-,60@xmod:.1,.8,.3,.6,0,.9,.2,.5,.7,.1,.4,.9,.3,.6,0,.5",
// ---- Perkussion & FX
"Bassschlag;v1wave=1 v1oct=0 cut=.6 eint=.8 etgt=2 ed=.16 ad=.42 as=0 ar=.3 drive=2 lkey=1 avel=.3",
"Teppichklopfer;v1wave=1 v1oct=1 mix1=.6 mix3=.8 mtype=0 mnoise=1 mshape=.7 eint=.55 etgt=2 ed=.12 ad=.35 as=0 ar=.25 cut=.75 ron=1 rtype=5 rmix=.2",
"Hutmacher;mix1=0 mix3=1 mtype=0 mnoise=0 mshape=.9 cut=1 ad=.28 as=0 ar=.2 ktrk=0",
"Konservendose;ring=1 mix1=.2 mix2=.9 v1wave=0 v2wave=0 v1oct=3 v2oct=3 v2pitch=560 ad=.4 as=0 ar=.35 cut=.85",
"Holzwurm;v1wave=1 v1oct=2 eint=.3 etgt=2 ed=.1 ad=.28 as=0 ar=.2 cut=.7",
"Trommelwirbel;v1wave=1 v1oct=0 mix3=.3 mtype=0 mnoise=1 mshape=.4 eint=.4 etgt=2 ed=.25 ad=.45 as=0 ar=.35 cut=.6 ron=1 rtype=4 rmix=.25",
"Raketenstart;mix1=0 mix3=1 mtype=0 mnoise=1 mshape=.9 cut=.15 res=.5 eint=.75 ea=.9 ed=.9 aa=.6 ar=.7 ron=1 rtype=2 rmix=.4",
"Sinkflug;sync=1 mix2=.9 v2pitch=1200 eint=.9 etgt=2 ed=.85 ad=.85 as=.2 ar=.6 cut=.7 don=1 dmix=.3 ron=1 rmix=.3",
"Brandung;mix1=0 mix3=1 mtype=0 mnoise=1 mshape=.8 cut=.4 lint=.4 lrate=.12 aa=.6 ar=.7 as=1 ron=1 rtype=6 rtime=.2 rmix=.3",
"Außerirdische Post;ring=1 mix1=.1 mix2=.9 v2pitch=330 lint=.5 ltgt=2 losc=2 lrate=.55 lwave=0 cut=.75 don=1 dtype=2 dtime=.65 ddepth=.7 dmix=.4",
"Kurzschluss;mix1=0 mix3=1 mtype=0 mnoise=3 mshape=.5 lint=.8 ltgt=1 losc=3 lrate=.8 lwave=0 cut=.8 ad=.5 as=.5 don=1 dtime=.4 dmix=.3",
"Geisterbahn;v1wave=1 xmod=.4 mix2=.8 v2wave=1 v2pitch=-330 lint=.2 ltgt=2 lrate=.3 lvoice=1 aa=.6 ar=.8 cut=.5 ron=1 rtype=9 rtime=.6 rmix=.55",
"Maschinenraum;v1oct=0 xmod=.7 mix2=.9 v2oct=0 cut=.35 res=.5 lint=.4 lmode=2 lrate=.66 lwave=2 drive=2 ron=1 rtype=2 rmix=.3",
"Murmelbahn;vmode=3 vdepth=1 v1wave=1 v1oct=2 eint=.2 etgt=2 ed=.1 ad=.3 as=0 ar=.3 cut=.7 arprate=6 ron=1 rtype=3 rmix=.35",
"Sirenengesang;mix1=0 mix3=1 mtype=2 mwave=2 mshape=.6 lint=.6 ltgt=2 lrate=.25 aa=.4 ar=.6 cut=.8 vmode=1 don=1 dtype=4 dmix=.35 dtime=.78 ddepth=.6 ron=1 rmix=.35",
"Leerlauf;v1oct=0 v1shape=.8 mix2=.8 v2oct=0 v2pitch=-23 lint=.3 ltgt=1 lrate=.2 cut=.3 res=.2 aa=.5 ar=.7 ron=1 rtype=8 rtime=.7 rmix=.5 drift=1",
};
inline const char* bankText(int i) { return i < 128 ? kBank[i] : kBankX[i - 128]; }
// Pegelausgleich (dB), gemessen mit Tests/EngineTest --levels
#include "PresetLevels.inc"

inline Patch factory(int idx)
{
    Patch o; std::string s = bankText(idx); const size_t a = s.find(';'); o.name = s.substr(0, a); o.cat = kCats[catOf(idx)];
    const size_t b = s.find(';', a + 1); std::string ps = s.substr(a + 1, b == std::string::npos ? b : b - a - 1), sq = b == std::string::npos ? "" : s.substr(b + 1);
    size_t i = 0;
    while (i < ps.size()) {
        size_t e = ps.find(' ', i); if (e == std::string::npos) e = ps.size();
        const size_t q = ps.find('=', i); if (q < e) { const int id = findParam(ps.substr(i, q - i).c_str()); if (id >= 0) { o.p[id] = (float)std::atof(ps.substr(q + 1, e - q - 1).c_str()); if (id == pFType) o.hasFType = true; } else o.name = "FEHLER " + ps.substr(i, e - i); }
        i = e + 1;
    }
    if ((idx / 16 == 2 || idx / 16 == 3 || idx / 16 == 5) && o.p[pVMode] < 0.5f) o.p[pVoices] = 1;       // 8 Stimmen, damit Akkorde ausklingen
    // Pegel = level^2, daher halbe dB im Exponenten
    o.p[pLevel] = clampf(0.5f * std::pow(10.f, kLevelDb[idx] / 40.f), 0.1f, 1.f);
    if (!sq.empty()) {                                                                 // Motion-Spur gehört zum Klang, die Noten zum Muster
        const size_t at = sq.find('@'); const std::string lanes = at == std::string::npos ? "" : sq.substr(at + 1);
        parseNotes(sq.substr(0, at), o.seq);
        const size_t c = lanes.find(':');
        if (c != std::string::npos) { o.seq.lane[0] = findParam(lanes.substr(0, c).c_str()); size_t k = c + 1; for (int n = 0; n < STEPS && k < lanes.size(); ++n) { o.seq.lval[0][n] = (float)std::atof(lanes.c_str() + k); k = lanes.find(',', k); if (k == std::string::npos) break; ++k; } }
        o.pat = idx < 128 ? std::string(kPat[idx]) : o.name; o.pat = o.pat.substr(0, o.pat.find('|')); { int r = 0, c = 0; detectKey(o.seq, r, c); o.p[pScRoot] = (float)r; o.p[pScale] = (float)c; }
    } else if (idx < 128) applyPattern(o, writtenPattern(idx));
    return o;
}

// Muster Nr. idx = die Sequenz, die Klang Nr. idx mitbringt
inline Pattern pattern(int idx) { if (idx >= NBANK) return progression(idx - NBANK); const Patch p = factory(idx); Pattern q; q.name = p.pat; q.seq = p.seq; q.slen = p.p[pSLen]; q.sres = p.p[pSRes]; q.swing = p.p[pSSwing]; q.root = (int)p.p[pScRoot]; q.scale = (int)p.p[pScale]; return q; }

} // namespace vk
