// Full preset browser: Source (banks, Favorites, My Presets) -> Category -> Presets, plus search, stars,
// Save As / Delete / Import / Export for My Presets. Drawn over the interface when "Library" is open.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UserLibrary.h"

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
        srcModel.n = [this] { return (int) kNumSources; };
        srcModel.paint = [this] (juce::Graphics& g, int r, int w, int h, bool sel) { paintRow (g, w, h, sel, sourceName (r), {}, false, false); };
        srcModel.sel = [this] (int r) { if (updating || r < 0) return; srcSel = r; catSel = 0; rebuild(); };
        catModel.n = [this] { return numCats(); };
        catModel.paint = [this] (juce::Graphics& g, int r, int w, int h, bool sel) { paintRow (g, w, h, sel, catName (r), {}, false, false); };
        catModel.sel = [this] (int r) { if (updating || r < 0) return; catSel = r; rebuild(); };
        preModel.n = [this] { return (int) entries.size(); };
        preModel.paint = [this] (juce::Graphics& g, int r, int w, int h, bool sel)
        {
            if (r < 0 || r >= (int) entries.size()) return;
            const auto& e = entries[(size_t) r];
            paintRow (g, w, h, sel, e.name, e.sub, true, tr::UserLibrary::isFavorite (e.id), e.id == proc.currentId());
        };
        preModel.sel = [this] (int r) { if (! updating && r >= 0 && r < (int) entries.size()) load (entries[(size_t) r]); };
        preModel.click = [this] (int r, const juce::MouseEvent& e)
        {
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
        search.setBounds (head.removeFromRight (juce::jmin (320, head.getWidth() - 270)).reduced (0, 2));
        r.removeFromTop (8);
        auto foot = r.removeFromBottom (36);
        r.removeFromBottom (8);
        favBtn.setBounds (foot.removeFromLeft (120).reduced (0, 3)); foot.removeFromLeft (8);
        saveBtn.setBounds (foot.removeFromLeft (110).reduced (0, 3)); foot.removeFromLeft (8);
        deleteBtn.setBounds (foot.removeFromLeft (80).reduced (0, 3)); foot.removeFromLeft (8);
        importBtn.setBounds (foot.removeFromLeft (100).reduced (0, 3)); foot.removeFromLeft (8);
        exportBtn.setBounds (foot.removeFromLeft (100).reduced (0, 3));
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
    static constexpr int kFavorites = tr::kNumBanks, kMine = tr::kNumBanks + 1, kNumSources = tr::kNumBanks + 2;

    void configure (juce::ListBox& lb, Model& m, const char* name)
    {
        lb.setName (name); lb.setModel (&m); lb.setRowHeight (26);
        lb.setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0a1226));
        lb.setColour (juce::ListBox::outlineColourId, juce::Colour (0xff2a3558)); lb.setOutlineThickness (1);
        addAndMakeVisible (lb);
    }
    static juce::String sourceName (int r)
    {
        if (r == kFavorites) return juce::String (juce::CharPointer_UTF8 ("\xE2\x98\x85")) + "  Favorites";
        if (r == kMine) return "My Presets";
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
        else if (srcSel < tr::kNumBanks)
        {
            catSel = juce::jlimit (0, numCats() - 1, catSel);
            const auto cur = proc.currentRef();
            const int from = cur.bank == srcSel && cur.cat == catSel ? cur.idx / 1000 * 1000 : 0;
            for (int i = from; i < juce::jmin (from + 1000, tr::count (srcSel, catSel)); ++i) entries.push_back (makeRefEntry ({ srcSel, catSel, i }));
            rowsText = juce::String ((int) entries.size()) + " presets here, " + juce::String (tr::bankTotal (srcSel)) + " in " + tr::bankName (srcSel);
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
    juce::TextButton closeBtn, favBtn, saveBtn, deleteBtn, importBtn, exportBtn;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<Entry> entries;
    int srcSel = 0, catSel = 0;
    bool updating = false;
    juce::String rowsText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowser)
};
