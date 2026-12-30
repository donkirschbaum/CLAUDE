// Schreibt die Tabellen fuer die Oberflaeche als JSON
#include "../Source/Sets.h"
using namespace sw;
static void def (const Def& d, int use) { printf ("[\"%s\",\"%s\",%g,%g,%g,%d,\"%s\",%d]", d.id, d.name, d.lo, d.hi, d.def, d.kind, d.choices, use); }
int main()
{
    printf ("{\"p\":["); for (int i = 0; i < NPT; ++i) { if (i) printf (","); def (defs[i], defs[i].use); } printf ("],\"g\":["); for (int i = 0; i < NG; ++i) { if (i) printf (","); def (gdefs[i], 0); } printf ("],\"s\":["); for (int i = 0; i < NSP; ++i) { if (i) printf (","); def (sdefs[i], 0); }
    printf ("],\"d\":["); for (int i = 0; i < NT * NPT + NG; ++i) printf (i ? ",%g" : "%g", defaultOf (i)); printf ("],\"smp\":["); for (int i = 0; i < nFactory(); ++i) printf ("%s[\"%s\",%d]", i ? "," : "", srcs[i].name, srcs[i].cat); printf ("],\"cat\":["); for (int i = 0; i < NCAT; ++i) printf ("%s\"%s\"", i ? "," : "", catNames[i]);
    printf ("],\"snd\":["); for (int i = 0; i < nBase(); ++i) printf ("%s[\"%s\",\"%s\",%d]", i ? "," : "", snds[i].name, snds[i].cat, snds[i].mach); printf ("],\"var\":["); for (int i = 0; i < NVAR; ++i) printf ("%s\"%s\"", i ? "," : "", varName (0, i)); printf ("],\"kvar\":["); for (int i = 0; i < NVAR; ++i) { int b = 0; while (snds[b].mach != 2) ++b; printf ("%s\"%s\"", i ? "," : "", varName (b, i)); }
    printf ("],\"sty\":["); for (int i = 0; i < nStyles(); ++i) printf ("%s\"%s\"", i ? "," : "", styles[i].name); printf ("],\"scl\":["); for (int i = 0; i < 10; ++i) { printf ("%s[", i ? "," : ""); for (int k = 0; k < scales[i][0]; ++k) printf ("%s%d", k ? "," : "", scales[i][k + 1]); printf ("]"); } printf ("],\"nf\":%d}", nFactory());
}
