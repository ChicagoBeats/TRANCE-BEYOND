// Live Category / Preset lists drawn over the Browser skin's painted panel. Ten rows per page.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class SkinBrowser : public juce::Component, private juce::ChangeListener
{
public:
    explicit SkinBrowser (TranceProcessor& p) : proc (p) { proc.presetBroadcaster.addChangeListener (this); follow(); }
    ~SkinBrowser() override { proc.presetBroadcaster.removeChangeListener (this); }
    std::function<void()> onLibrary;

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff0a0b2e));
        header (g, { 0, 0, split() - 4, rowH() }, "All categories (" + juce::String ((int) all().size()) + ")");
        header (g, { split(), 0, getWidth() - split(), rowH() }, "Presets " + juce::String (top + 1) + "-"
                + juce::String (juce::jmin (top + kRows, total())) + " of " + juce::String (total()) + "   (search)");
        for (int i = 0; i < kRows; ++i)
        {
            const int y = rowH() * (i + 1), c = catTop + i, n = top + i;
            if (c < (int) all().size())
            {
                const auto r = all()[(size_t) c];
                const auto bankShort = juce::String (tr::bankName (r.bank)).upToFirstOccurrenceOf (" (", false, false);
                row (g, { 0, y, split() - 4, rowH() }, (r.bank == tr::bFactory ? bankShort : bankShort + " / " + juce::String (tr::categoryName (r.bank, r.cat)))
                     + " (" + juce::String (tr::count (r.bank, r.cat)) + ")", r.bank == bank && r.cat == cat);
            }
            if (n < total()) row (g, { split(), y, getWidth() - split(), rowH() }, juce::String (tr::presetName ({ bank, cat, n })),
                                  ! proc.currentIsUser() && proc.currentRef() == tr::Ref { bank, cat, n });
        }
        g.setColour (juce::Colour (0x55ffffff)); g.fillRect (getWidth() - 8, rowH(), 6, rowH() * kRows);
        g.setColour (juce::Colour (0xff8fe9ff));
        g.fillRect (getWidth() - 10, rowH() + (int) ((double) top / juce::jmax (1, total()) * (rowH() * kRows - 14)), 10, 14);
        header (g, { 0, rowH() * (kRows + 1), getWidth(), getHeight() - rowH() * (kRows + 1) }, proc.currentName());
    }
    void mouseDown (const juce::MouseEvent&) override { dragged = 0; }
    void mouseDrag (const juce::MouseEvent& e) override        // swipe: one row of travel = one row of scroll
    {
        if (e.getMouseDownX() > getWidth() - 34)
        {
            const float f = juce::jlimit (0.f, 1.f, (float) (e.y - rowH()) / (float) (rowH() * kRows));
            top = (int) (f * (float) (total() - 1)) / kRows * kRows; top = juce::jlimit (0, juce::jmax (0, total() - kRows), top);
            repaint(); return;
        }
        const int steps = -e.getDistanceFromDragStartY() / rowH();
        if (steps != dragged) { scroll (e.getMouseDownX() >= split(), steps - dragged); dragged = steps; }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mouseWasDraggedSinceMouseDown()) return;
        const int i = e.y / rowH() - 1;
        const bool right = e.x >= split();
        if (i < 0)
        {
            if (right) { if (onLibrary) onLibrary(); return; }
            return;
        }
        else if (i < kRows && right) { if (top + i < total()) proc.loadRef ({ bank, cat, top + i }); }
        else if (i < kRows && catTop + i < (int) all().size()) { bank = all()[(size_t) (catTop + i)].bank; cat = all()[(size_t) (catTop + i)].cat; top = 0; }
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
            for (int b = 0; b < tr::kNumBanks; ++b)
                for (int c = 0; c < tr::numCategories (b); ++c) a.push_back ({ b, c, 0 });
            return a;
        }();
        return v;
    }
    int rowH() const { return juce::jmax (1, getHeight() / (kRows + 2)); }
    int split() const { return getWidth() * 48 / 100; }
    int total() const { return tr::count (bank, cat); }
    void scroll (bool right, int d)
    {
        if (right) top = juce::jlimit (0, juce::jmax (0, total() - kRows), top + d);
        else catTop = juce::jlimit (0, juce::jmax (0, (int) all().size() - kRows), catTop + d);
        repaint();
    }
    void follow()     // show the page that holds the active preset: 1-10, 11-20, ...
    {
        if (proc.currentIsUser()) return;
        const auto r = proc.currentRef();
        bank = r.bank; cat = r.cat;
        top = r.idx / kRows * kRows;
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
    int bank = 0, cat = 0, top = 0, catTop = 0, dragged = 0;
};
