// Automatisch erzeugt von Tools/params.py - nicht von Hand ändern.
#pragma once
namespace ks {
struct ParamInfo { const char* key; const char* name; float lo, hi, def; int isInt; };
enum { G_bpm, G_swing, G_master, G_mdrive, G_comp, G_djf, G_dtime, G_dfb, G_dtone, G_dlvl, G_rsize, G_rdamp, G_rlvl, G_morph, G_pdec, G_fill, G_pattern, G_chain, G_host, NG };
static const ParamInfo GINFO[NG] = {
  {"bpm", "Tempo", 40.0f, 220.0f, 124.0f, 1},
  {"swing", "Swing", 0.0f, 1.0f, 0.0f, 0},
  {"master", "Master", 0.0f, 1.0f, 0.8f, 0},
  {"mdrive", "Sättigung", 0.0f, 1.0f, 0.15f, 0},
  {"comp", "Kompressor", 0.0f, 1.0f, 0.3f, 0},
  {"djf", "DJ-Filter", 0.0f, 1.0f, 0.5f, 0},
  {"dtime", "Delay-Zeit", 1.0f, 16.0f, 3.0f, 1},
  {"dfb", "Delay-Feedback", 0.0f, 0.92f, 0.4f, 0},
  {"dtone", "Delay-Farbe", 0.0f, 1.0f, 0.5f, 0},
  {"dlvl", "Delay-Pegel", 0.0f, 1.0f, 0.7f, 0},
  {"rsize", "Hall-Größe", 0.0f, 1.0f, 0.5f, 0},
  {"rdamp", "Hall-Dämpfung", 0.0f, 1.0f, 0.4f, 0},
  {"rlvl", "Hall-Pegel", 0.0f, 1.0f, 0.6f, 0},
  {"morph", "Morph A-B", 0.0f, 1.0f, 0.0f, 0},
  {"pdec", "Pad Länge", 0.0f, 1.0f, 0.5f, 0},
  {"fill", "Fill", 0.0f, 1.0f, 0.0f, 1},
  {"pattern", "Pattern", 0.0f, 7.0f, 0.0f, 1},
  {"chain", "Kette", 0.0f, 255.0f, 0.0f, 1},
  {"host", "Host-Sync", 0.0f, 1.0f, 1.0f, 1},
};
enum { T_type, T_mode, T_pitch, T_decay, T_tone, T_shape, T_fm, T_noise, T_sweep, T_swt, T_atk, T_cut, T_res, T_ftype, T_drive, T_crush, T_level, T_pan, T_sdly, T_srev, T_lrate, T_ldep, T_ldest, T_len, T_pmode, T_mute, T_solo, NT };
static const ParamInfo TINFO[NT] = {
  {"type", "Instrument", 0.0f, 15.0f, 0.0f, 1},
  {"mode", "Variante", 0.0f, 3.0f, 0.0f, 1},
  {"pitch", "Tonhöhe", 0.0f, 1.0f, 0.5f, 0},
  {"decay", "Ausklang", 0.0f, 1.0f, 0.4f, 0},
  {"tone", "Klangfarbe", 0.0f, 1.0f, 0.5f, 0},
  {"shape", "Wellenform", 0.0f, 1.0f, 0.2f, 0},
  {"fm", "FM", 0.0f, 1.0f, 0.0f, 0},
  {"noise", "Rauschen", 0.0f, 1.0f, 0.1f, 0},
  {"sweep", "Pitch-Hüllk.", 0.0f, 1.0f, 0.3f, 0},
  {"swt", "Sweep-Zeit", 0.0f, 1.0f, 0.3f, 0},
  {"atk", "Attack", 0.0f, 1.0f, 0.0f, 0},
  {"cut", "Cutoff", 0.0f, 1.0f, 1.0f, 0},
  {"res", "Resonanz", 0.0f, 1.0f, 0.1f, 0},
  {"ftype", "Filtertyp", 0.0f, 2.0f, 0.0f, 1},
  {"drive", "Drive", 0.0f, 1.0f, 0.0f, 0},
  {"crush", "Bitcrush", 0.0f, 1.0f, 0.0f, 0},
  {"level", "Pegel", 0.0f, 1.0f, 0.8f, 0},
  {"pan", "Panorama", 0.0f, 1.0f, 0.5f, 0},
  {"sdly", "Delay-Send", 0.0f, 1.0f, 0.0f, 0},
  {"srev", "Hall-Send", 0.0f, 1.0f, 0.0f, 0},
  {"lrate", "LFO-Tempo", 0.0f, 1.0f, 0.3f, 0},
  {"ldep", "LFO-Tiefe", 0.0f, 1.0f, 0.0f, 0},
  {"ldest", "LFO-Ziel", 0.0f, 4.0f, 0.0f, 1},
  {"len", "Länge", 1.0f, 64.0f, 16.0f, 1},
  {"pmode", "Laufrichtung", 0.0f, 3.0f, 0.0f, 1},
  {"mute", "Mute", 0.0f, 1.0f, 0.0f, 1},
  {"solo", "Solo", 0.0f, 1.0f, 0.0f, 1},
};
}
