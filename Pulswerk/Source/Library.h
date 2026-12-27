// Eigene Preset-Bibliothek: eine XML-Datei je Preset, Ordner = Kategorie.
#pragma once
#include <juce_core/juce_core.h>

namespace pw
{
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String U (const std::string& s) { return U (s.c_str()); }

struct Library
{
    static juce::File& overrideDir() { static juce::File f; return f; }   // fuer Tests

    static juce::File root()
    {
        if (overrideDir() != juce::File()) return overrideDir();
       #if JUCE_MAC
        return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Presets/donkirschbaum/Pulswerk");
       #else
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Pulswerk/Presets");
       #endif
    }
    static constexpr const char* ext = ".pwpreset";

    static juce::Array<juce::File> files()
    {
        auto a = root().findChildFiles (juce::File::findFiles, true, juce::String ("*") + ext);
        std::sort (a.begin(), a.end(), [] (const juce::File& x, const juce::File& y)
                   { return x.getFileNameWithoutExtension().compareNatural (y.getFileNameWithoutExtension()) < 0; });
        return a;
    }
    static juce::String categoryOf (const juce::File& f) { return f.getParentDirectory() == root() ? juce::String() : f.getParentDirectory().getFileName(); }
    static juce::File fileFor (const juce::String& name, const juce::String& category)
    {
        auto dir = root();
        const auto c = juce::File::createLegalFileName (category.trim()).removeCharacters (".");
        if (c.isNotEmpty()) dir = dir.getChildFile (c);
        return dir.getChildFile (juce::File::createLegalFileName (name.trim()) + ext);
    }

    static juce::StringArray favourites()
    {
        juce::StringArray a; a.addLines (root().getChildFile ("favoriten.txt").loadFileAsString()); a.removeEmptyStrings(); return a;
    }
    static void toggleFavourite (const juce::String& key)
    {
        auto a = favourites();
        if (a.contains (key)) a.removeString (key); else a.add (key);
        root().createDirectory();
        root().getChildFile ("favoriten.txt").replaceWithText (a.joinIntoString ("\n"));
    }
};
} // namespace pw
