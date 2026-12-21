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

    // history: most recent first, at most 100 ids
    static juce::File histFile() { return root().getChildFile ("history.txt"); }
    static juce::StringArray history() { juce::StringArray a; a.addLines (histFile().loadFileAsString()); a.removeEmptyStrings(); return a; }
    static void pushHistory (const juce::String& id)
    {
        auto a = history(); a.removeString (id); a.insert (0, id);
        while (a.size() > 100) a.remove (a.size() - 1);
        histFile().replaceWithText (a.joinIntoString ("\n"));
    }
    // bookmark folders: one line per entry, "folder<TAB>id" (empty id = empty folder)
    static juce::File bmFile() { return root().getChildFile ("bookmarks.txt"); }
    static juce::StringArray bmLines() { juce::StringArray a; a.addLines (bmFile().loadFileAsString()); a.removeEmptyStrings(); return a; }
    static void bmSave (const juce::StringArray& a) { bmFile().replaceWithText (a.joinIntoString ("\n")); }
    static juce::String bmFolderOf (const juce::String& line) { return line.upToFirstOccurrenceOf ("\t", false, false); }
    static juce::StringArray bookmarkFolders() { juce::StringArray f; for (auto& l : bmLines()) f.addIfNotAlreadyThere (bmFolderOf (l)); return f; }
    static juce::StringArray bookmarkIds (const juce::String& folder)
    {
        juce::StringArray r;
        for (auto& l : bmLines()) if (bmFolderOf (l) == folder) { const auto id = l.fromFirstOccurrenceOf ("\t", false, false); if (id.isNotEmpty()) r.add (id); }
        return r;
    }
    static void addFolder (const juce::String& f) { if (f.isEmpty() || bookmarkFolders().contains (f)) return; auto a = bmLines(); a.add (f + "\t"); bmSave (a); }
    static void addBookmark (const juce::String& f, const juce::String& id)
    {
        addFolder (f); auto a = bmLines(); const auto line = f + "\t" + id;
        if (! a.contains (line)) { a.add (line); bmSave (a); }
    }
    static void removeBookmark (const juce::String& f, const juce::String& id) { auto a = bmLines(); a.removeString (f + "\t" + id); bmSave (a); }
    static void removeFolder (const juce::String& f) { auto a = bmLines(); for (int i = a.size(); --i >= 0;) if (bmFolderOf (a[i]) == f) a.remove (i); bmSave (a); }
    static void setFavorite (const juce::String& id, bool on)
    {
        auto a = favorites(); a.removeString (id); if (on) a.add (id);
        favFile().replaceWithText (a.joinIntoString ("\n"));
    }
};
} // namespace tr
