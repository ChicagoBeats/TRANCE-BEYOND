// "My Presets" + favourites, stored as small XML files in <AppData>/Trance. Message thread only.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"

namespace tr
{
struct UserLibrary
{
    static juce::File root()       { auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Trance"); d.createDirectory(); return d; }
    static juce::File presetsDir() { auto d = root().getChildFile ("Presets"); d.createDirectory(); return d; }
    static juce::File fileFor (const juce::String& name) { return presetsDir().getChildFile (juce::File::createLegalFileName (name) + ".trancepreset"); }

    static juce::StringArray names()
    {
        juce::StringArray n;
        for (auto& f : presetsDir().findChildFiles (juce::File::findFiles, false, "*.trancepreset")) n.add (f.getFileNameWithoutExtension());
        n.sortNatural();
        return n;
    }
    static bool exists (const juce::String& name) { return fileFor (name).existsAsFile(); }

    static juce::String toXml (const juce::String& name, const float* v)
    {
        juce::XmlElement x ("TrancePreset");
        x.setAttribute ("name", name);
        for (int i = 0; i < kNumParams; ++i)
            if (i != pQuality) { auto* e = x.createNewChildElement ("P"); e->setAttribute ("id", kSpecs[i].id); e->setAttribute ("v", (double) v[i]); }
        return x.toString();
    }
    static bool save (const juce::String& name, const float* v)
    {
        if (name.trim().isEmpty()) return false;
        return fileFor (name.trim()).replaceWithText (toXml (name.trim(), v));
    }
    // Missing or unknown entries fall back to defaults; values are clamped. Returns false if the file is not a Trance preset.
    static bool load (const juce::File& f, juce::String& nameOut, float* v)
    {
        auto xml = juce::XmlDocument::parse (f);
        if (xml == nullptr || ! xml->hasTagName ("TrancePreset")) return false;
        for (int i = 0; i < kNumParams; ++i) v[i] = kSpecs[i].def;
        for (auto* e : xml->getChildWithTagNameIterator ("P"))
            for (int i = 0; i < kNumParams; ++i)
                if (i != pQuality && e->getStringAttribute ("id") == kSpecs[i].id)
                    v[i] = clampParam (i, (float) e->getDoubleAttribute ("v", kSpecs[i].def));
        nameOut = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
        return true;
    }
    static bool loadByName (const juce::String& name, float* v) { juce::String n; return load (fileFor (name), n, v); }
    static bool remove (const juce::String& name) { return fileFor (name).deleteFile(); }
    static bool importFile (const juce::File& f, juce::String& nameOut)
    {
        float v[kNumParams]; juce::String n;
        if (! load (f, n, v)) return false;
        nameOut = n; return save (n, v);
    }
    static bool exportTo (const juce::String& name, const juce::File& dest) { return fileFor (name).copyFileTo (dest); }

    // favourites: ids are "bank:cat:idx" for built-in presets or "u:<name>" for My Presets
    static juce::File favFile() { return root().getChildFile ("favorites.txt"); }
    static juce::StringArray favorites()
    {
        juce::StringArray a; a.addLines (favFile().loadFileAsString()); a.removeEmptyStrings(); a.removeDuplicates (false); return a;
    }
    static bool isFavorite (const juce::String& id) { return favorites().contains (id); }
    static void setFavorite (const juce::String& id, bool on)
    {
        auto a = favorites(); a.removeString (id); if (on) a.add (id);
        favFile().replaceWithText (a.joinIntoString ("\n"));
    }
};
} // namespace tr
