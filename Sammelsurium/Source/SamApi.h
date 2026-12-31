#pragma once
// Zugang zum Klangkern: auf macOS/Linux fest eingebaut, auf Windows aus der DLL neben dem Plugin (mit MinGW gebaut)
#include <juce_core/juce_core.h>
#ifdef _MSC_VER // die Kopfdatei ist fuer GCC und Clang geschrieben
 #define __attribute__(x)
#endif
#include "../Engine/sam.h"
#ifdef _MSC_VER
 #undef __attribute__
#endif
#define SAM_LIST(X) X(sam_root) X(sam_create) X(sam_destroy) X(sam_rate) X(sam_add) X(sam_remove) X(sam_cable) X(sam_uncable) X(sam_param) X(sam_get) X(sam_params) X(sam_lights) X(sam_action) X(sam_state) X(sam_setstate) X(sam_transport) X(sam_tempo) X(sam_midi) X(sam_process) X(sam_meter) X(sam_load) X(sam_pack)
struct SamApi
{
#define X(n) decltype (&::n) n = nullptr;
    SAM_LIST (X)
#undef X
    bool ok = false; juce::String why;
    static SamApi& get() { static SamApi a; return a; }
private:
    SamApi();
   #if JUCE_WINDOWS
    juce::DynamicLibrary dll;
   #endif
};
