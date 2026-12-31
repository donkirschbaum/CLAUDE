#include "SamApi.h"
#include "BinaryData.h"
#if JUCE_WINDOWS
 #include <windows.h>
#endif
SamApi::SamApi()
{
   #if JUCE_WINDOWS
    HMODULE self = nullptr; wchar_t path[2048] = {}; GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR) &SamApi::get, &self); GetModuleFileNameW (self, path, 2047);
    const auto f = juce::File (juce::String (path)).getSiblingFile ("sammelsurium-engine.dll");
    if (! dll.open (f.getFullPathName())) { why = "sammelsurium-engine.dll is missing next to the plugin. Copy the whole SAMMELSURIUM.vst3 folder."; return; }
    #define X(n) n = reinterpret_cast<decltype (n)> (dll.getFunction (#n)); if (n == nullptr) { why = "sammelsurium-engine.dll does not match this version."; return; }
    SAM_LIST (X)
    #undef X
   #else
    #define X(n) n = &::n;
    SAM_LIST (X)
    #undef X
   #endif
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    d = d.getChildFile ("SAMMELSURIUM").getChildFile ("res"); d.createDirectory(); sam_root (d.getFullPathName().toRawUTF8());
    const auto mark = d.getChildFile ("pack-" + juce::String (BinaryData::samples_packSize));
    if (! mark.existsAsFile()) { sam_pack (reinterpret_cast<const unsigned char*> (BinaryData::samples_pack), BinaryData::samples_packSize); mark.create(); }
    ok = true;
}
