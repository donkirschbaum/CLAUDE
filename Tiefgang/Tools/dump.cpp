// Schreibt Parameter, Stile, Klänge und Tonleitern aus Engine.h als JSON für die Oberfläche
#include "../Source/Engine.h"
#include <cstdio>
using namespace tiefgang;
int main()
{
    std::printf ("{\"params\":["); for (int i = 0; i < NP; ++i) { const auto& k = kParams[i]; std::printf ("%s[\"%s\",\"%s\",\"%s\",\"%c\",%g,%g,%g,\"%s\"]", i ? "," : "", k.id, k.group, k.name, k.kind, k.min, k.max, k.def, k.info); }
    std::printf ("],\"styles\":["); for (int s = 0; s < 12; ++s) { float P[NP] = {}; const auto& y = kStyles[s]; loadStyle (P, s); std::printf ("%s{\"name\":\"%s\",\"bpm\":%d,\"sound\":%d,\"scale\":%d,\"p\":{", s ? "," : "", y.name, y.bpm, y.sound, y.scale); for (int i : { (int) p_style, (int) p_roots, (int) p_dens, (int) p_move, (int) p_sync, (int) p_jump, (int) p_slide, (int) p_len, (int) p_swing }) std::printf ("%s\"%s\":%g", i == p_style ? "" : ",", kParams[i].id, P[i]); std::printf ("}}"); }
    std::printf ("],\"sounds\":["); for (int s = 0; s < NSOUND; ++s) { std::printf ("%s[\"%s\"", s ? "," : "", kSounds[s].name); for (float v : kSounds[s].v) std::printf (",%g", v); std::printf (",%g]", kSounds[s].vol); }
    std::printf ("],\"scales\":["); for (int s = 0; s < 9; ++s) { std::printf ("%s[", s ? "," : ""); for (int i = 0; i < kScaleN[s]; ++i) std::printf ("%s%d", i ? "," : "", kScale[s][i]); std::printf ("]"); } std::printf ("]}");
}
