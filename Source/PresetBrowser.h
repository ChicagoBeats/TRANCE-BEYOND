// Full preset browser: Source (banks, Favorites, My Presets) -> Category -> Presets, plus search, stars,
// Save As / Delete / Import / Export for My Presets. Drawn over the interface when "Library" is open.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UserLibrary.h"
#include <algorithm>
#include <vector>

class PresetBrowser : public juce::Component, private juce::ChangeListener, private juce::TextEditor::Listener
{
public:
    explicit PresetBrowser (TranceProcessor& p) : proc (p)
    {
        setOpaque (false);
        setWantsKeyboardFocus (false);
        configure (sources, srcModel, "Sources");
        configure (cats, catModel, "Categories");
        configure (presets, preModel, "Presets");
        srcModel.n = [this] { return numSources(); };
        srcModel.paint = [this] (juce::Graphics& g, int r, int w, int h, bool sel) { paintRow (g, w, h, sel, sourceName (r), {}, false, false); };
        srcModel.sel = [this] (int r) { if (updating || r < 0) return; srcSel = r; catSel = 0; showingSimilar = false; rebuild(); };
        srcModel.click = [this] (int r, const juce::MouseEvent& e)
        {
            if (r < kFolder0 || r - kFolder0 >= folders.size() || ! e.mods.isPopupMenu()) return;
            const auto f = folders[r - kFolder0];
            juce::PopupMenu m; m.addItem (1, "Delete folder \"" + f + "\"");
            juce::Component::SafePointer<PresetBrowser> safe (this);
            m.showMenuAsync (juce::PopupMenu::Options(), [safe, f] (int id) { if (safe == nullptr || id != 1) return; tr::UserLibrary::removeFolder (f); safe->srcSel = kMine; safe->rebuild(); });
        };
        catModel.n = [this] { return numCats(); };
        catModel.paint = [this] (juce::Graphics& g, int r, int w, int h, bool sel) { paintRow (g, w, h, sel, catName (r), {}, false, false); };
        catModel.sel = [this] (int r) { if (updating || r < 0) return; catSel = r; showingSimilar = false; rebuild(); };
        preModel.n = [this] { return (int) entries.size(); };
        preModel.paint = [this] (juce::Graphics& g, int r, int w, int h, bool sel)
        {
            if (r < 0 || r >= (int) entries.size()) return;
            const auto& e = entries[(size_t) r];
            const auto tg = tagOf (e);
            paintRow (g, w, h, sel, (tg.isEmpty() ? juce::String() : tagCode (tg) + "  ") + e.name, e.sub, true, tr::UserLibrary::isFavorite (e.id), e.id == proc.currentId());
        };
        preModel.sel = [this] (int r) { if (! updating && r >= 0 && r < (int) entries.size()) load (entries[(size_t) r]); };
        preModel.click = [this] (int r, const juce::MouseEvent& e)
        {
            if (r >= 0 && r < (int) entries.size() && e.mods.isPopupMenu()) { rowMenu (r); return; }
            if (r < 0 || r >= (int) entries.size() || e.x >= 30) return;
            const auto& en = entries[(size_t) r];
            tr::UserLibrary::setFavorite (en.id, ! tr::UserLibrary::isFavorite (en.id));
            if (srcSel == kFavorites) rebuild(); else presets.repaint();
        };

        search.setTextToShowWhenEmpty ("Search all presets...", juce::Colour (0xff6f819c));
        search.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0a1226));
        search.setColour (juce::TextEditor::textColourId, juce::Colours::white);
        search.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xffa06bff));
        search.setFont (juce::Font (15.f));
        search.addListener (this);
        addAndMakeVisible (search);
        for (int i = 0; i < 10; ++i) tagBox.addItem (i == 0 ? juce::String ("All types") : juce::String (tagWord (i)), i + 1);
        tagBox.setSelectedId (1, juce::dontSendNotification);
        tagBox.onChange = [this] { tagSel = tagBox.getSelectedId() - 1; rebuild(); };
        addAndMakeVisible (tagBox);

        auto btn = [this] (juce::TextButton& b, const char* t, std::function<void()> f)
        {
            b.setButtonText (t); b.onClick = std::move (f);
            b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff111a33));
            b.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
            addAndMakeVisible (b);
        };
        btn (closeBtn,  "Close",       [this] { if (onClose) onClose(); });
        btn (favBtn,    "Star current", [this] { toggleCurrentFavorite(); });
        btn (saveBtn,   "Save as...",  [this] { askSave(); });
        btn (deleteBtn, "Delete",      [this] { askDelete(); });
        btn (importBtn, "Import...",   [this] { doImport(); });
        btn (exportBtn, "Export...",   [this] { doExport(); });
        btn (bmBtn,     "Bookmark current...", [this] { bookmarkCurrentMenu(); });
        btn (folderBtn, "New folder...", [this] { askNewFolder ({}); });
        btn (audBtn,    "Audition",    [this] { audition(); });
        proc.presetBroadcaster.addChangeListener (this);
    }
    ~PresetBrowser() override { proc.presetBroadcaster.removeChangeListener (this); search.removeListener (this); }

    std::function<void()> onClose;

    // Called when the panel is opened: jump to the current preset's bank/category.
    void showCurrent()
    {
        search.clear();
        followCurrent();
        rebuild();
        search.grabKeyboardFocus();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xf2060912)); g.fillRoundedRectangle (b, 10.f);
        g.setColour (juce::Colour (0xff3fd8e0).withAlpha (0.7f)); g.drawRoundedRectangle (b.reduced (0.5f), 10.f, 1.5f);
        g.setColour (juce::Colours::white); g.setFont (juce::Font (20.f, juce::Font::bold));
        g.drawText ("PRESET LIBRARY", 18, 10, 260, 30, juce::Justification::centredLeft);
        g.setFont (juce::Font (13.f)); g.setColour (juce::Colour (0xff9fb8d0));
        g.drawText (juce::String (rowsText), getWidth() - 440, getHeight() - 38, 420, 30, juce::Justification::centredRight);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (14);
        auto head = r.removeFromTop (36);
        closeBtn.setBounds (head.removeFromRight (90).reduced (0, 2));
        head.removeFromRight (8);
        tagBox.setBounds (head.removeFromRight (120).reduced (0, 2)); head.removeFromRight (8);
        search.setBounds (head.removeFromRight (juce::jmin (320, head.getWidth() - 270)).reduced (0, 2));
        r.removeFromTop (8);
        auto foot = r.removeFromBottom (36);
        r.removeFromBottom (8);
        favBtn.setBounds (foot.removeFromLeft (120).reduced (0, 3)); foot.removeFromLeft (8);
        saveBtn.setBounds (foot.removeFromLeft (110).reduced (0, 3)); foot.removeFromLeft (8);
        deleteBtn.setBounds (foot.removeFromLeft (80).reduced (0, 3)); foot.removeFromLeft (8);
        importBtn.setBounds (foot.removeFromLeft (100).reduced (0, 3)); foot.removeFromLeft (8);
        exportBtn.setBounds (foot.removeFromLeft (100).reduced (0, 3)); foot.removeFromLeft (8);
        bmBtn.setBounds (foot.removeFromLeft (170).reduced (0, 3)); foot.removeFromLeft (8);
        folderBtn.setBounds (foot.removeFromLeft (120).reduced (0, 3)); foot.removeFromLeft (8);
        audBtn.setBounds (foot.removeFromLeft (90).reduced (0, 3));
        const int w = r.getWidth();
        sources.setBounds (r.removeFromLeft (w * 22 / 100)); r.removeFromLeft (8);
        cats.setBounds (r.removeFromLeft (w * 26 / 100));    r.removeFromLeft (8);
        presets.setBounds (r);
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; }
        return false;
    }

private:
    struct Model : juce::ListBoxModel
    {
        std::function<int()> n;
        std::function<void (juce::Graphics&, int, int, int, bool)> paint;
        std::function<void (int)> sel;
        std::function<void (int, const juce::MouseEvent&)> click;
        int getNumRows() override { return n ? n() : 0; }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override { if (paint) paint (g, row, w, h, selected); }
        void selectedRowsChanged (int last) override { if (sel) sel (last); }
        void listBoxItemClicked (int row, const juce::MouseEvent& e) override { if (click) click (row, e); }
    };
    struct Entry { juce::String name, sub, id; bool user = false; tr::Ref ref; };
    static constexpr int kFavorites = tr::kNumBanks, kMine = tr::kNumBanks + 1, kHistory = tr::kNumBanks + 2, kFolder0 = tr::kNumBanks + 3;
    int numSources() const { return kFolder0 + folders.size(); }

    void configure (juce::ListBox& lb, Model& m, const char* name)
    {
        lb.setName (name); lb.setModel (&m); lb.setRowHeight (26);
        lb.setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0a1226));
        lb.setColour (juce::ListBox::outlineColourId, juce::Colour (0xff2a3558)); lb.setOutlineThickness (1);
        addAndMakeVisible (lb);
    }
    juce::String sourceName (int r) const
    {
        if (r == kFavorites) return juce::String (juce::CharPointer_UTF8 ("\xE2\x98\x85")) + "  Favorites";
        if (r == kMine) return "My Presets";
        if (r == kHistory) return "History (last 100)";
        if (r >= kFolder0 && r - kFolder0 < folders.size()) return juce::String (juce::CharPointer_UTF8 ("\xE2\x96\xB8")) + "  " + folders[r - kFolder0];
        return tr::bankName (r);
    }
    int numCats() const { return srcSel < tr::kNumBanks ? tr::numCategories (srcSel) : 1; }
    juce::String catName (int r) const
    {
        if (srcSel < tr::kNumBanks) return juce::String (tr::categoryName (srcSel, r)) + "  (" + juce::String (tr::count (srcSel, r)) + ")";
        return "All";
    }
    void paintRow (juce::Graphics& g, int w, int h, bool sel, const juce::String& text, const juce::String& sub, bool star, bool fav, bool current = false)
    {
        if (sel) { g.setColour (juce::Colour (0xff1c2c55)); g.fillRect (0, 0, w, h); g.setColour (juce::Colour (0xffa06bff)); g.fillRect (0, 0, 3, h); }
        int x = 8;
        if (star)
        {
            juce::Path p; p.addStar ({ 15.f, (float) h * 0.5f }, 5, 3.5f, 8.f);
            if (fav) { g.setColour (juce::Colour (0xffffc94a)); g.fillPath (p); }
            else     { g.setColour (juce::Colour (0xff4f6078)); g.strokePath (p, juce::PathStrokeType (1.f)); }
            x = 32;
        }
        g.setColour (current ? juce::Colour (0xff3fd8e0) : juce::Colours::white);
        g.setFont (juce::Font (15.f, current ? juce::Font::bold : juce::Font::plain));
        g.drawText (text, x, 0, w - x - (sub.isEmpty() ? 6 : 190), h, juce::Justification::centredLeft, true);
        if (sub.isNotEmpty()) { g.setColour (juce::Colour (0xff6f819c)); g.setFont (juce::Font (12.f)); g.drawText (sub, w - 186, 0, 180, h, juce::Justification::centredRight, true); }
    }

    void textEditorTextChanged (juce::TextEditor&) override { rebuild(); }
    void textEditorEscapeKeyPressed (juce::TextEditor&) override { if (search.getText().isNotEmpty()) { search.clear(); rebuild(); } else if (onClose) onClose(); }

    static Entry makeRefEntry (tr::Ref r)
    {
        Entry e; e.ref = r; e.name = juce::String (tr::presetName (r)); e.id = juce::String (tr::refId (r));
        e.sub = r.bank == tr::bFactory ? juce::String (tr::bankName (r.bank)) : juce::String (tr::bankName (r.bank)) + " / " + juce::String (tr::categoryName (r.bank, r.cat));
        return e;
    }
    static Entry makeUserEntry (const juce::String& n) { Entry e; e.user = true; e.name = n; e.sub = "My Presets"; e.id = "u:" + n; return e; }

    void rebuild()
    {
        entries.clear();
        folders = tr::UserLibrary::bookmarkFolders();
        const auto q = search.getText().trim().toLowerCase();
        if (q.isNotEmpty())
        {
            for (const auto& n : tr::UserLibrary::names()) if (n.toLowerCase().contains (q)) entries.push_back (makeUserEntry (n));
            for (int b = 0; b < tr::kNumBanks && entries.size() < 500; ++b)
                for (int c = 0; c < tr::numCategories (b) && entries.size() < 500; ++c)
                    for (int i = 0; i < juce::jmin (tr::count (b, c), b > tr::bUniverse ? 100 : 1600) && entries.size() < 500; ++i)
                        if (juce::String (tr::presetName ({ b, c, i })).toLowerCase().contains (q)) entries.push_back (makeRefEntry ({ b, c, i }));
            rowsText = juce::String ((int) entries.size()) + (entries.size() >= 500 ? "+ matches (showing first 500)" : " matches");
        }
        else if (showingSimilar)
        {
            entries = similarEntries;
            rowsText = juce::String ((int) entries.size()) + " sounds most like \"" + similarName + "\"  (pick a source to go back)";
        }
        else if (srcSel < tr::kNumBanks)
        {
            catSel = juce::jlimit (0, numCats() - 1, catSel);
            const auto cur = proc.currentRef();
            const int from = cur.bank == srcSel && cur.cat == catSel ? cur.idx / 1000 * 1000 : 0;
            for (int i = from; i < juce::jmin (from + 1000, tr::count (srcSel, catSel)); ++i) entries.push_back (makeRefEntry ({ srcSel, catSel, i }));
            rowsText = juce::String ((int) entries.size()) + " presets here, " + juce::String (tr::bankTotal (srcSel)) + " in " + tr::bankName (srcSel);
        }
        else if (srcSel == kHistory)
        {
            for (const auto& id : tr::UserLibrary::history()) pushId (id);
            rowsText = juce::String ((int) entries.size()) + " recently loaded presets";
        }
        else if (srcSel >= kFolder0 && srcSel - kFolder0 < folders.size())
        {
            for (const auto& id : tr::UserLibrary::bookmarkIds (folders[srcSel - kFolder0])) pushId (id);
            rowsText = juce::String ((int) entries.size()) + " bookmarks  (right-click a preset > Add to bookmarks)";
        }
        else if (srcSel == kFavorites)
        {
            for (const auto& id : tr::UserLibrary::favorites())
            {
                tr::Ref r;
                if (id.startsWith ("u:")) { if (tr::UserLibrary::exists (id.substring (2))) entries.push_back (makeUserEntry (id.substring (2))); }
                else if (tr::parseRef (id.toStdString(), r)) entries.push_back (makeRefEntry (r));
            }
            rowsText = juce::String ((int) entries.size()) + " favorites  (click the star on a row)";
        }
        else
        {
            for (const auto& n : tr::UserLibrary::names()) entries.push_back (makeUserEntry (n));
            rowsText = juce::String ((int) entries.size()) + " saved presets in " + tr::UserLibrary::presetsDir().getFullPathName();
        }
        if (tagSel > 0)
        {
            const juce::String want (tagWord (tagSel));
            entries.erase (std::remove_if (entries.begin(), entries.end(), [&] (const Entry& e) { return tagOf (e) != want; }), entries.end());
            rowsText += "   [" + want + " only: " + juce::String ((int) entries.size()) + "]";
        }
        updating = true;
        sources.updateContent(); cats.updateContent(); presets.updateContent();
        sources.selectRow (srcSel, true); cats.selectRow (catSel, true);
        selectCurrentRow();
        updating = false;
        repaint();
    }

    void selectCurrentRow()
    {
        const auto id = proc.currentId();
        for (int i = 0; i < (int) entries.size(); ++i)
            if (entries[(size_t) i].id == id) { presets.selectRow (i); return; }
        presets.deselectAllRows();
    }

    void followCurrent()
    {
        if (proc.currentIsUser()) { srcSel = kMine; catSel = 0; return; }
        const auto r = proc.currentRef(); srcSel = r.bank; catSel = r.cat;
    }

    void load (const Entry& e)
    {
        if (e.user) proc.loadUser (e.name); else proc.loadRef (e.ref);
    }

    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        if (! isVisible()) return;
        // follow ‹ › stepping: if the current preset is not in the visible list, jump to where it lives
        if (search.getText().isEmpty())
        {
            const auto id = proc.currentId(); bool found = false;
            for (const auto& e : entries) if (e.id == id) { found = true; break; }
            if (! found && srcSel != kFavorites) { followCurrent(); rebuild(); return; }
        }
        updating = true; selectCurrentRow(); updating = false; presets.repaint();
    }

    // ---- type tags (like NEXUS prefixes: BA, LD, PD ...), taken from the bank / category / preset name ----
    static const char* tagWord (int i) { static const char* t[] = { "All", "Bass", "Lead", "Pad", "Pluck", "Keys", "Arp", "Seq", "Bells", "FX" }; return t[i < 0 || i > 9 ? 0 : i]; }
    static juce::String tagCode (const juce::String& t)
    {
        if (t == "Bass") return "BA"; if (t == "Lead") return "LD"; if (t == "Pad") return "PD"; if (t == "Pluck") return "PL";
        if (t == "Keys") return "KY"; if (t == "Arp") return "ARP"; if (t == "Seq") return "SEQ"; if (t == "Bells") return "BL";
        return "FX";
    }
    static juce::String tagOf (const Entry& e)
    {
        const auto s = (e.sub + " " + e.name).toLowerCase();
        if (s.contains ("arp")) return "Arp";
        if (s.contains ("seq")) return "Seq";
        if (s.contains ("bass")) return "Bass";
        if (s.contains ("lead")) return "Lead";
        if (s.contains ("pad") || s.contains ("choir") || s.contains ("strings")) return "Pad";
        if (s.contains ("pluck")) return "Pluck";
        if (s.contains ("key") || s.contains ("piano") || s.contains ("organ")) return "Keys";
        if (s.contains ("bell") || s.contains ("chime") || s.contains ("mallet")) return "Bells";
        if (s.contains ("fx") || s.contains ("texture") || s.contains ("atmos") || s.contains ("drone") || s.contains ("swell") || s.contains ("riser")) return "FX";
        return {};
    }
    void pushId (const juce::String& id)
    {
        tr::Ref r;
        if (id.startsWith ("u:")) { if (tr::UserLibrary::exists (id.substring (2))) entries.push_back (makeUserEntry (id.substring (2))); }
        else if (tr::parseRef (id.toStdString(), r)) entries.push_back (makeRefEntry (r));
    }

    // ---- right-click menu, bookmarks, find similar, audition ----
    void rowMenu (int r)
    {
        const auto en = entries[(size_t) r];
        folders = tr::UserLibrary::bookmarkFolders();
        juce::PopupMenu m, bm;
        for (int i = 0; i < folders.size(); ++i) bm.addItem (100 + i, folders[i]);
        if (folders.size() > 0) bm.addSeparator();
        bm.addItem (99, "New folder...");
        m.addSubMenu ("Add to bookmarks", bm);
        m.addItem (1, "Find similar sounds", ! en.user);
        if (srcSel >= kFolder0) m.addItem (3, "Remove from this folder");
        if (en.user) m.addItem (4, "Rename...");
        juce::Component::SafePointer<PresetBrowser> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options(), [safe, en] (int id)
        {
            if (safe == nullptr || id == 0) return;
            if (id >= 100) { const int i = id - 100; if (i < safe->folders.size()) { tr::UserLibrary::addBookmark (safe->folders[i], en.id); safe->rowsText = "Bookmarked in \"" + safe->folders[i] + "\""; safe->repaint(); } }
            else if (id == 99) safe->askNewFolder (en.id);
            else if (id == 1) safe->findSimilar (en);
            else if (id == 3 && safe->srcSel - kFolder0 < safe->folders.size()) { tr::UserLibrary::removeBookmark (safe->folders[safe->srcSel - kFolder0], en.id); safe->rebuild(); }
            else if (id == 4) safe->askRename (en.name);
        });
    }

    void bookmarkCurrentMenu()
    {
        folders = tr::UserLibrary::bookmarkFolders();
        juce::PopupMenu m;
        for (int i = 0; i < folders.size(); ++i) m.addItem (100 + i, folders[i]);
        if (folders.size() > 0) m.addSeparator();
        m.addItem (99, "New folder...");
        const auto id = proc.currentId();
        juce::Component::SafePointer<PresetBrowser> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options(), [safe, id] (int pick)
        {
            if (safe == nullptr || pick == 0) return;
            if (pick == 99) safe->askNewFolder (id);
            else if (pick - 100 < safe->folders.size()) { tr::UserLibrary::addBookmark (safe->folders[pick - 100], id); safe->rowsText = "Bookmarked in \"" + safe->folders[pick - 100] + "\""; safe->rebuild(); }
        });
    }

    void askNewFolder (const juce::String& idToAdd)
    {
        auto* w = new juce::AlertWindow ("New bookmark folder", "Folder name:", juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor ("name", "Favorites 1");
        w->addButton ("Create", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<PresetBrowser> safe (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, idToAdd] (int r)
        {
            if (r != 1 || safe == nullptr) return;
            const auto name = w->getTextEditorContents ("name").trim().replaceCharacter ('\t', ' ');
            if (name.isEmpty()) return;
            if (idToAdd.isNotEmpty()) tr::UserLibrary::addBookmark (name, idToAdd); else tr::UserLibrary::addFolder (name);
            safe->folders = tr::UserLibrary::bookmarkFolders();
            const int i = safe->folders.indexOf (name);
            if (i >= 0) { safe->srcSel = kFolder0 + i; safe->catSel = 0; safe->showingSimilar = false; safe->search.clear(); }
            safe->rebuild();
        }), true);
    }

    void askRename (const juce::String& oldName)
    {
        auto* w = new juce::AlertWindow ("Rename preset", "New name:", juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor ("name", oldName);
        w->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<PresetBrowser> safe (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, oldName] (int r)
        {
            if (r != 1 || safe == nullptr) return;
            const auto nn = w->getTextEditorContents ("name").trim();
            if (nn.isEmpty() || nn == oldName) return;
            float v[tr::kNumParams];
            if (tr::UserLibrary::loadByName (oldName, v) && tr::UserLibrary::save (nn, v))
            {
                tr::UserLibrary::remove (oldName);
                if (tr::UserLibrary::isFavorite ("u:" + oldName)) { tr::UserLibrary::setFavorite ("u:" + oldName, false); tr::UserLibrary::setFavorite ("u:" + nn, true); }
                safe->rebuild();
            }
        }), true);
    }

    // the 100 presets in the same category whose settings are closest to this one (first 4000 of the category)
    void findSimilar (const Entry& en)
    {
        float base[tr::kNumParams]; tr::presetValues (en.ref, base);
        struct S { float d; int idx; };
        std::vector<S> v;
        const int n = juce::jmin (tr::count (en.ref.bank, en.ref.cat), 4000);
        for (int i = 0; i < n; ++i)
        {
            float a[tr::kNumParams]; tr::presetValues ({ en.ref.bank, en.ref.cat, i }, a);
            float d = 0.f;
            for (int p = 0; p < tr::pArpOn; ++p)
            {
                if (p == tr::pQuality) continue;
                const float range = tr::kSpecs[p].hi - tr::kSpecs[p].lo;
                if (range > 0.f) { const float x = (a[p] - base[p]) / range; d += x * x; }
            }
            v.push_back ({ d, i });
        }
        std::sort (v.begin(), v.end(), [] (const S& x, const S& y) { return x.d < y.d; });
        similarEntries.clear();
        for (const auto& s : v) { if (s.idx == en.ref.idx) continue; similarEntries.push_back (makeRefEntry ({ en.ref.bank, en.ref.cat, s.idx })); if (similarEntries.size() >= 100) break; }
        similarName = en.name; showingSimilar = true; search.clear(); rebuild();
    }

    void audition()
    {
        for (int n : { 60, 64, 67 }) proc.keyboardState.noteOn (1, n, 0.8f);
        juce::Component::SafePointer<PresetBrowser> safe (this);
        juce::Timer::callAfterDelay (1500, [safe] { if (safe != nullptr) for (int n : { 60, 64, 67 }) safe->proc.keyboardState.noteOff (1, n, 0.f); });
    }

    void toggleCurrentFavorite()
    {
        const auto id = proc.currentId();
        tr::UserLibrary::setFavorite (id, ! tr::UserLibrary::isFavorite (id));
        if (srcSel == kFavorites) rebuild(); else presets.repaint();
    }

    void askSave()
    {
        auto* w = new juce::AlertWindow ("Save to My Presets", "Name for this sound:", juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor ("name", proc.currentIsUser() ? proc.currentName() : proc.currentName() + " (mine)");
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<PresetBrowser> safe (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
        {
            if (r != 1 || safe == nullptr) return;
            const auto name = w->getTextEditorContents ("name").trim();
            if (name.isNotEmpty() && safe->proc.saveUser (name)) { safe->srcSel = kMine; safe->catSel = 0; safe->search.clear(); safe->rebuild(); }
        }), true);
    }

    void askDelete()
    {
        const int row = presets.getSelectedRow();
        if (row < 0 || row >= (int) entries.size() || ! entries[(size_t) row].user) { rowsText = "Select one of your own presets to delete it."; repaint(); return; }
        const auto name = entries[(size_t) row].name;
        juce::Component::SafePointer<PresetBrowser> safe (this);
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Delete preset", "Delete \"" + name + "\" from My Presets?", "Delete", "Cancel", this,
            juce::ModalCallbackFunction::create ([safe, name] (int r)
            {
                if (r != 1 || safe == nullptr) return;
                tr::UserLibrary::remove (name); tr::UserLibrary::setFavorite ("u:" + name, false); safe->rebuild();
            }));
    }

    void doImport()
    {
        chooser = std::make_unique<juce::FileChooser> ("Import Trance preset", juce::File(), "*.trancepreset");
        juce::Component::SafePointer<PresetBrowser> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr || fc.getResult() == juce::File()) return;
            juce::String name;
            if (tr::UserLibrary::importFile (fc.getResult(), name)) { safe->srcSel = kMine; safe->catSel = 0; safe->search.clear(); safe->rebuild(); safe->proc.loadUser (name); }
            else { safe->rowsText = "That file is not a Trance preset."; safe->repaint(); }
        });
    }

    void doExport()
    {
        const int row = presets.getSelectedRow();
        if (row < 0 || row >= (int) entries.size() || ! entries[(size_t) row].user) { rowsText = "Select one of your own presets to export it."; repaint(); return; }
        const auto name = entries[(size_t) row].name;
        chooser = std::make_unique<juce::FileChooser> ("Export Trance preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (name + ".trancepreset"), "*.trancepreset");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [name] (const juce::FileChooser& fc)
        {
            if (fc.getResult() != juce::File()) tr::UserLibrary::exportTo (name, fc.getResult());
        });
    }

    TranceProcessor& proc;
    Model srcModel, catModel, preModel;
    juce::ListBox sources, cats, presets;
    juce::TextEditor search;
    juce::TextButton closeBtn, favBtn, saveBtn, deleteBtn, importBtn, exportBtn, bmBtn, folderBtn, audBtn;
    juce::ComboBox tagBox;
    juce::StringArray folders;
    std::vector<Entry> similarEntries;
    juce::String similarName;
    bool showingSimilar = false;
    int tagSel = 0;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<Entry> entries;
    int srcSel = 0, catSel = 0;
    bool updating = false;
    juce::String rowsText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowser)
};
