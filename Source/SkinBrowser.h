// Live Category / Preset lists drawn over the Browser skin's painted panel. Ten rows per page.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class SkinBrowser : public juce::Component, private juce::ChangeListener
{
public:
    explicit SkinBrowser (TranceProcessor& p) : proc (p) { proc.presetBroadcaster.addChangeListener (this); follow(); }
    ~SkinBrowser() override { proc.presetBroadcaster.removeChangeListener (this); }
    std::function<void()> onLibrary, onClose;
    bool overlay = false;     // opened over one of the other skins

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff0a0b2e));
        const int h = rowH(), x = split(), w = getWidth() - x;
        header (g, { 0, 0, x - 4, h }, overlay ? "Category  (close)" : "Category");
        header (g, { x, 0, w, h }, "Preset   (search)");
        header (g, { x, h, w / 3, h }, "< Prev 100");
        header (g, { x + w / 3, h, w / 3, h }, juce::String (page + 1) + " / " + juce::String (pages()));
        header (g, { x + 2 * w / 3, h, w - 2 * w / 3, h }, "Next 100 >");
        for (int i = 0; i < kRows; ++i)
        {
            const int y = h * (i + 2), c = catTop + i, n = page * 100 + top + i;
            if (c < (int) all().size())
            {
                const auto r = all()[(size_t) c];
                if (r.cat < 0) header (g, { 0, y, x - 4, h }, "- " + juce::String (tr::bankName (r.bank)) + " -");
                else row (g, { 0, y, x - 4, h }, tr::categoryName (r.bank, r.cat), r.bank == bank && r.cat == cat);
            }
            if (top + i < inPage()) row (g, { x, y, w - 12, h }, juce::String (tr::presetName ({ bank, cat, n })),
                                         ! proc.currentIsUser() && proc.currentRef() == tr::Ref { bank, cat, n });
        }
        g.setColour (juce::Colour (0xff8fe9ff));
        g.fillRect (getWidth() - 8, h * 2 + top * (h * kRows - 14) / juce::jmax (1, inPage()), 6, 14);
        header (g, { 0, h * (kRows + 2), getWidth(), getHeight() - h * (kRows + 2) }, proc.currentName());
    }
    void mouseDown (const juce::MouseEvent&) override { dragged = 0; }
    void mouseDrag (const juce::MouseEvent& e) override        // swipe: one row of travel = one row of scroll
    {
        const int steps = -e.getDistanceFromDragStartY() / rowH();
        if (steps != dragged) { scroll (e.getMouseDownX() >= split(), steps - dragged); dragged = steps; }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mouseWasDraggedSinceMouseDown()) return;
        const int line = e.y / rowH(), i = line - 2, x = e.x - split(), w = getWidth() - split();
        if (line == 0) { if (x >= 0) { if (onLibrary) onLibrary(); } else if (overlay && onClose) onClose(); return; }
        if (line == 1)
        {
            if (x >= 0 && (x < w / 3 || x >= 2 * w / 3)) { page = juce::jlimit (0, pages() - 1, page + (x < w / 3 ? -1 : 1)); top = 0; }
        }
        else if (i < kRows && x >= 0) { if (top + i < inPage()) proc.loadRef ({ bank, cat, page * 100 + top + i }); }
        else if (i < kRows && catTop + i < (int) all().size())
        {
            const auto r = all()[(size_t) (catTop + i)];
            if (r.cat >= 0) { bank = r.bank; cat = r.cat; page = top = 0; }
        }
        repaint();
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (w.deltaY != 0.f) scroll (e.x >= split(), w.deltaY > 0.f ? -1 : 1);
    }

private:
    static constexpr int kRows = 10;
    static const std::vector<tr::Ref>& all()     // every category of every bank, in bank order
    {
        static const std::vector<tr::Ref> v = [] {
            std::vector<tr::Ref> a;
            for (int b : { (int) tr::bNexus, (int) tr::bUniverse, (int) tr::bZen, (int) tr::bTranq, (int) tr::bSpc, (int) tr::bPalace, (int) tr::bTrinity, (int) tr::bTriVar,
                           (int) tr::bRnb, (int) tr::bAtmos, (int) tr::bBeau, (int) tr::bBlend,
                           (int) tr::bFactory, (int) tr::bZensphere, (int) tr::bTranquillity, (int) tr::bSpace, (int) tr::bFantasy })
            {
                a.push_back ({ b, -1, 0 });
                for (int c = 0; c < tr::numCategories (b); ++c) a.push_back ({ b, c, 0 });
            }
            return a;
        }();
        return v;
    }
    int rowH() const { return juce::jmax (1, getHeight() / (kRows + 3)); }
    int split() const { return getWidth() * 48 / 100; }
    int total() const { return tr::count (bank, cat); }
    void scroll (bool right, int d)
    {
        if (right) top = juce::jlimit (0, juce::jmax (0, inPage() - kRows), top + d);
        else catTop = juce::jlimit (0, juce::jmax (0, (int) all().size() - kRows), catTop + d);
        repaint();
    }
    void follow()     // show the page that holds the active preset: 1-10, 11-20, ...
    {
        if (proc.currentIsUser()) return;
        const auto r = proc.currentRef();
        bank = r.bank; cat = r.cat;
        page = r.idx / 100;
        top = r.idx % 100 / kRows * kRows;
        for (int i = 0; i < (int) all().size(); ++i)
            if (all()[(size_t) i].bank == bank && all()[(size_t) i].cat == cat) catTop = i / kRows * kRows;
    }
    void changeListenerCallback (juce::ChangeBroadcaster*) override { follow(); repaint(); }
    void header (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
    {
        g.setColour (juce::Colour (0xff15205a)); g.fillRoundedRectangle (r.reduced (1).toFloat(), 6.f);
        g.setColour (juce::Colour (0xff8fe9ff)); g.setFont (juce::Font ((float) rowH() * 0.55f, juce::Font::bold));
        g.drawText (t, r.reduced (10, 0), juce::Justification::centredLeft, true);
    }
    void row (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, bool on)
    {
        if (on)
        {
            g.setColour (juce::Colour (0xff7a22d8)); g.fillRoundedRectangle (r.reduced (1).toFloat(), 6.f);
            g.setColour (juce::Colour (0xffe08bff)); g.drawRoundedRectangle (r.reduced (1).toFloat(), 6.f, 1.5f);
        }
        g.setColour (juce::Colours::white); g.setFont (juce::Font ((float) rowH() * 0.55f));
        g.drawText (t, r.reduced (12, 0), juce::Justification::centredLeft, true);
    }
    TranceProcessor& proc;
    int inPage() const { return juce::jmin (100, total() - page * 100); }
    int pages() const { return (total() + 99) / 100; }
    int bank = tr::bNexus, cat = 2, page = 0, top = 0, catTop = 0, dragged = 0;
};
